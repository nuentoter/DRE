import sqlite3
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import catalog


class Foundation(unittest.TestCase):
    def test_coverage(self):
        db = catalog.build()
        self.assertEqual(db.execute("SELECT count(*) FROM iteration").fetchone(), (110,))
        self.assertEqual(db.execute("SELECT count(DISTINCT id) FROM prior").fetchone(), (15,))
        self.assertEqual(db.execute("SELECT count(*) FROM sample").fetchone(), (5214,))
        self.assertEqual(db.execute("PRAGMA foreign_key_check").fetchall(), [])
        self.assertIn("synthesis", catalog.brief(db, 65))
        self.assertIn("068 Workload forecasting", catalog.brief(db, 105))
        self.assertIn("107/preflight.md", catalog.brief(db, 107))

    def test_missing_record(self):
        with self.assertRaises(ValueError):
            catalog.records("history.tsv", 1, 96)

    def test_altered_measurement(self):
        original = Path.read_bytes

        def changed(path):
            return original(path) + (b" " if path.name == "12.csv" else b"")

        with patch.object(Path, "read_bytes", changed):
            with self.assertRaisesRegex(ValueError, "evidence changed"):
                catalog.build()

    def test_export_once(self):
        with tempfile.TemporaryDirectory() as folder:
            out = Path(folder) / "archive"
            cmd = [sys.executable, catalog.__file__, "--export", out]
            subprocess.run(cmd, check=True, capture_output=True)
            self.assertEqual(len(list(out.glob("*.md"))), 110)
            with sqlite3.connect(out / "catalog.sqlite") as db:
                self.assertEqual(db.execute("PRAGMA integrity_check").fetchone(), ("ok",))
            before = (out / "catalog.sqlite").read_bytes()
            self.assertNotEqual(subprocess.run(cmd, capture_output=True).returncode, 0)
            self.assertEqual((out / "catalog.sqlite").read_bytes(), before)


if __name__ == "__main__":
    unittest.main()
