import csv
import importlib.util
import io
import subprocess
import sys
import tempfile
from pathlib import Path
import unittest

BIN = sys.argv.pop(1)
spec = importlib.util.spec_from_file_location("runner_schema", Path(__file__).resolve().parent.parent / "scripts" / "run_experiments.py")
runner = importlib.util.module_from_spec(spec)
spec.loader.exec_module(runner)


def run(*args):
    return subprocess.run([BIN, *args], text=True, capture_output=True, check=False)


class BenchmarkCLI(unittest.TestCase):
    def test_invalid_input(self):
        for args in (("run", "--size", "-1"), ("run", "--size", "1000001"),
                     ("run", "--seed", "4294967296"), ("run", "--repetitions", "0"),
                     ("run", "--algorithm", "bogus"), ("run", "--distribution", "bogus"),
                     ("run", "--suite", "--algorithm", "quick"),
                     ("run", "--wat", "1"), ("list", "unexpected")):
            with self.subTest(args=args):
                self.assertNotEqual(run(*args).returncode, 0)

    def test_suite_schema_and_validation(self):
        result = run("run", "--suite", "--size", "30", "--repetitions", "1", "--metrics")
        self.assertEqual(result.returncode, 0, result.stderr)
        rows = list(csv.DictReader(io.StringIO(result.stdout)))
        self.assertEqual(len(rows), 10)
        self.assertEqual(list(rows[0]), runner.FIELDS)
        self.assertEqual({r["status"] for r in rows}, {"measured"})
        self.assertEqual({r["valid"] for r in rows}, {"true"})
        self.assertTrue(all(int(r["operations"]) > 0 for r in rows))
        self.assertEqual(len({r["dataset_checksum"] for r in rows}), 1)
        searches = [r for r in rows if r["scenario"] == "hit"]
        self.assertEqual(len(searches), 4)
        self.assertEqual(len({r["query_set_checksum"] for r in searches}), 1)
        self.assertEqual(len({r["search_data_checksum"] for r in searches}), 1)
        self.assertEqual({r["provenance"] for r in rows}, {"configuration_only"})
        self.assertEqual({r["dirty"] for r in rows}, {"unknown"})

    def test_duplicate_searches_use_same_data_and_queries(self):
        result = run("run", "--suite", "--distribution", "duplicates", "--size", "100", "--repetitions", "1")
        self.assertEqual(result.returncode, 0, result.stderr)
        searches = [row for row in csv.DictReader(io.StringIO(result.stdout)) if row["scenario"] == "hit"]
        self.assertEqual(len(searches), 4)
        self.assertEqual({row["valid"] for row in searches}, {"true"})
        self.assertEqual(len({row["search_data_checksum"] for row in searches}), 1)
        self.assertEqual(len({row["query_set_checksum"] for row in searches}), 1)

    def test_quadratic_skip_has_no_measurement(self):
        result = run("run", "--algorithm", "insertion", "--size", "10001", "--repetitions", "1")
        self.assertEqual(result.returncode, 0, result.stderr)
        row = next(csv.DictReader(io.StringIO(result.stdout)))
        self.assertEqual((row["status"], row["elapsed_ns"], row["reason"]), ("skipped", "", "quadratic_size_limit"))

    def test_append_growth_and_reservation(self):
        for extra, expected in (((), "4"), (("--reserve",), "1")):
            result = run("run", "--algorithm", "intvector", "--size", "5", "--repetitions", "1", "--metrics", *extra)
            self.assertEqual(result.returncode, 0, result.stderr)
            row = next(csv.DictReader(io.StringIO(result.stdout)))
            self.assertEqual(row["capacity_changes"], expected)

    def test_growth_sequence(self):
        result = run("growth", "--size", "5")
        self.assertEqual(result.returncode, 0, result.stderr)
        rows = list(csv.DictReader(io.StringIO(result.stdout)))
        self.assertEqual([(r["size"], r["capacity"]) for r in rows], [("0", "0"), ("1", "1"), ("2", "2"), ("3", "4"), ("5", "8")])

    def test_existing_csv_is_not_overwritten(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "existing.csv"
            path.write_text("keep", encoding="utf-8")
            self.assertNotEqual(run("run", "--csv", str(path), "--repetitions", "1").returncode, 0)
            self.assertEqual(path.read_text(encoding="utf-8"), "keep")


if __name__ == "__main__":
    unittest.main()
