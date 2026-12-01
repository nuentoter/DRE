#!/usr/bin/env python3
"""Retest World Lab presets and compare individual material settings."""
import argparse
import csv
import subprocess
import sys

SIZES = {100: "1366x768", 75: "1025x576", 50: "683x384"}
PIPELINES = {
    "serial": (),
    "bands": ("--row-bands",),
    "layers": ("--lab-layered",),
    "retain": ("--lab-retain",),
}
PRESETS = [
    ("native_detail", 100, 10, "layers", "retain"),
    ("native_motion", 100, 6, "bands", "bands"),
    ("balanced", 75, 6, "bands", "bands"),
    ("scene_detail", 50, 10, "layers", "layers"),
    ("max_fps", 50, 3, "bands", "bands"),
]


def cases():
    for name, scale, relief, moving, fixed in PRESETS:
        yield name, "moving", scale, relief, moving, 0, 0, 0
        yield name, "fixed", scale, relief, fixed, 0, 0, 0

    for rate in (0, 1, 2):
        yield f"authored_serial_{rate}", "moving", 75, 6, "serial", rate, 0, 0
    for rate in (1, 2):
        yield f"authored_bands_{rate}", "moving", 75, 6, "bands", rate, 0, 0
    for texture in (0, 1, 2):
        yield f"texture_{texture}", "moving", 75, 6, "layers", 0, texture, 0
    for rate in (1, 2):
        yield f"flat_bands_{rate}", "moving", 75, 6, "bands", rate, 2, 0
    for shine in range(1, 7):
        yield f"shine_{shine}", "moving", 75, 6, "layers", 0, 0, shine


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("benchmark", help="Path to the Release dre_chamber_bench")
    parser.add_argument("--flat-only", action="store_true",
                        help="Check how Flat dispatches Full, Adaptive and Coarse in row bands")
    args = parser.parse_args()
    wanted = ("width height frames warmup median_ms p95_ms p99_ms payload_bytes checksum "
              "depth_checksum faces_submitted samples_tested source_triangles cpu logical_cpus "
              "ram_bytes os compiler build").split()
    suite = ([(f"flat_bands_{rate}", "moving", 75, 6, "bands", rate, 2, 0)
              for rate in (0, 1, 2)] if args.flat_only else list(cases()))
    writer = None
    for run, order in enumerate((suite, reversed(suite)), 1):
        for name, route, scale, relief, pipeline, rate, texture, shine in order:
            command = [
                args.benchmark, "--room", "lab", "--size", SIZES[scale],
                "--frames", "20", "--warmup", "8", "--lab-relief", str(relief),
                "--lab-rate", str(rate), "--lab-texture", str(texture),
                "--lab-shine", str(shine), "--lab-open", *PIPELINES[pipeline],
            ]
            if route == "moving":
                command.extend(("--lab-route", "--lab-stride", "18"))
            result = subprocess.check_output(command, text=True)
            sample = next(csv.DictReader(result.splitlines()))
            row = dict(run=run, case=name, route=route, scale=scale, relief=relief,
                       pipeline=pipeline, rate=rate, texture=texture, shine=shine,
                       **{key: sample[key] for key in wanted})
            if writer is None:
                writer = csv.DictWriter(sys.stdout, fieldnames=list(row), lineterminator="\n")
                writer.writeheader()
            writer.writerow(row)
            sys.stdout.flush()


if __name__ == "__main__":
    main()
