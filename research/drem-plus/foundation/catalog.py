"""Build an offline evidence catalog without executing any experiments."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import sqlite3

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
LOCK = HERE / "sha256.json"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def records(name, first, last):
    with (HERE / name).open() as stream:
        rows = list(csv.DictReader(stream, delimiter="\t"))
    require([r["id"] for r in rows] == [f"{i:03}" for i in range(first, last + 1)],
            f"{name} needs one ordered row per iteration")
    for row in rows:
        require(None not in row and all(v and v.strip() for v in row.values()), name)
    return rows


def members(label):
    for group in label.split(","):
        ends = list(map(int, group.split("-")))
        yield from range(ends[0], ends[-1] + 1)


def build():
    db = sqlite3.connect(":memory:")
    db.executescript("""
        PRAGMA foreign_keys=ON;
        CREATE TABLE iteration(id INTEGER PRIMARY KEY, topic TEXT, background TEXT,
            status TEXT, preparation TEXT, rejection TEXT);
        CREATE TABLE prior(id INTEGER REFERENCES iteration, parent INTEGER REFERENCES iteration,
            PRIMARY KEY(id,parent), CHECK(parent<id));
        CREATE TABLE artifact(path TEXT PRIMARY KEY, sha256 TEXT);
        CREATE TABLE evidence(id INTEGER REFERENCES iteration, path TEXT REFERENCES artifact,
            PRIMARY KEY(id,path));
        CREATE TABLE sample(id INTEGER REFERENCES iteration, family INTEGER, round INTEGER,
            mode TEXT, ns INTEGER CHECK(ns>0), rss_kib INTEGER, bytes INTEGER,
            queries INTEGER, updates INTEGER, selected TEXT, switches INTEGER, rollback INTEGER,
            PRIMARY KEY(id,family,round,mode));
    """)
    hashes = {}

    def attach(i, path):
        if path not in hashes:
            hashes[path] = hashlib.sha256((ROOT / path).read_bytes()).hexdigest()
            db.execute("INSERT INTO artifact VALUES(?,?)", (path, hashes[path]))
        db.execute("INSERT INTO evidence VALUES(?,?)", (i, path))

    batches = {}
    for batch in json.loads((ROOT / "historical/manifest.json").read_text()):
        for i in members(batch["ids"]):
            require(i not in batches, f"duplicate batch for {i}")
            batches[i] = batch
    reviews = {51: "audit", 65: "synthesis", 80: "synthesis"}
    require(set(batches) == set(range(1, 96)) - reviews.keys(), "historical coverage")
    for row in records("history.tsv", 1, 95):
        i = int(row["id"])
        db.execute("INSERT INTO iteration VALUES(?,?,?,?,NULL,NULL)",
                   (i, row["topic"], row["background"], reviews.get(i, "batch screen")))
        if i in reviews:
            attach(i, {51: "051", 65: "053-065", 80: "073-080"}[i] + "/README.md")
            continue
        batch = batches[i]
        attach(i, "historical/" + batch["source"])
        attach(i, "historical/recheck/" + batch["ids"] + ".json")
        attach(i, "historical/recheck/environment.json")
    questions = (ROOT / "epoch5/questions").read_text().splitlines()
    require(len(questions) == 15, "missing questions")
    for row, question in zip(records("restart.tsv", 96, 110), questions, strict=True):
        label = row["id"]
        i = int(label)
        db.execute("INSERT INTO iteration VALUES(?,?,?,?,?,?)",
                   (i, question.split("|")[0], row["background"], "exposed screen",
                    row["preparation"], row["rejection"]))
        for parent in row["prior"].split(","):
            db.execute("INSERT INTO prior VALUES(?,?)", (i, int(parent)))
        for name in ("protocol.md", "README.md", "environment.json", "summary.json"):
            attach(i, f"{label}/{name}")
        summary = json.loads((ROOT / label / "summary.json").read_text())
        require(summary, f"empty summary {label}")
        for family, result in summary.items():
            path = f"{label}/{family}.csv"
            attach(i, path)
            with (ROOT / path).open() as stream:
                samples = list(csv.DictReader(stream))
            expected = {(m, n) for m in result["times"] for n in range(22)}
            require(expected and {(s["mode"], int(s["round"])) for s in samples} == expected,
                    f"incomplete rounds in {path}")
            for s in samples:
                db.execute("INSERT INTO sample VALUES(?,?,?,?,?,?,?,?,?,?,?,?)",
                           (i, int(family), int(s["round"]), s["mode"], int(s["ns"]),
                            int(s["rssKiB"]), int(s["bytes"]), int(s["queries"]),
                            int(s["updates"]), s["selected"], int(s["switches"]),
                            int(s["rollback"])))
    attach(107, "107/preflight.md")
    attach(110, "110/independent.txt")
    for name in ("history.tsv", "restart.tsv"):
        path = "foundation/" + name
        hashes[path] = hashlib.sha256((ROOT / path).read_bytes()).hexdigest()
    for path in ("epoch5/questions", "historical/manifest.json", "epoch5/protocol.md"):
        hashes[path] = hashlib.sha256((ROOT / path).read_bytes()).hexdigest()
    require(hashes == json.loads(LOCK.read_text()), "evidence changed since foundation v1")
    db.commit()
    return db


def brief(db, i):
    topic, context, status, prep, reject = db.execute(
        "SELECT topic,background,status,preparation,rejection FROM iteration WHERE id=?", (i,)
    ).fetchone()
    lines = [f"# DREM+{i:03} — {topic}", "", status, "", context]
    if prep:
        lines.extend(["", "## Before a fresh experiment", "", prep, "", reject, "",
                      "## Earlier evidence", ""])
        for parent, title, note in db.execute(
                "SELECT parent,topic,background FROM prior JOIN iteration ON parent=iteration.id "
                "WHERE prior.id=? ORDER BY parent", (i,)):
            lines.append(f"- {parent:03} {title} — {note}")
    lines.extend(["", "## Archived paths relative to research/drem-plus", ""])
    lines.extend(f"- {p}" for p, in db.execute(
        "SELECT path FROM evidence WHERE id=? ORDER BY path", (i,)))
    return "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--show", type=int, metavar="ID")
    parser.add_argument("--export", type=Path, metavar="NEW_DIRECTORY")
    args = parser.parse_args()
    if args.show is not None and not 1 <= args.show <= 110:
        parser.error("choose 001 through 110")
    db = build()
    if args.show is not None:
        print(brief(db, args.show))
    if args.export:
        args.export.mkdir(parents=True, exist_ok=False)
        with sqlite3.connect(args.export / "catalog.sqlite") as dest:
            db.backup(dest)
        for i in range(1, 111):
            (args.export / f"{i:03}.md").write_text(brief(db, i))
    print("Verified", *(f"{db.execute('SELECT count(*) FROM '+t).fetchone()[0]} {t}"
                        for t in ("iteration", "prior", "sample")))


if __name__ == "__main__":
    main()
