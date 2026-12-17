import importlib.util
import csv
import hashlib
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

ROOT = Path(__file__).resolve().parent.parent


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


analysis = load("analysis", ROOT / "scripts" / "analyze_benchmarks.py")
runner = load("runner", ROOT / "scripts" / "run_experiments.py")


def row(**overrides):
    result = {k: "" for k in analysis.REQUIRED}
    result.update(commit="a" * 40, dirty="false", build_type="Release", provenance="verified_clean", algorithm="quick", distribution="random",
                  n="100", seed="1", scenario="", reservation="", dataset_checksum="42", elapsed_ns="100",
                  operations="2", valid="true", status="measured")
    result.update(overrides)
    return result


class AnalysisTests(unittest.TestCase):
    def test_valid_and_incomplete_samples(self):
        rows = [row(elapsed_ns="100"), row(elapsed_ns="200"), row(status="skipped", elapsed_ns=""),
                row(status="failed", elapsed_ns=""), row(valid="false"), row(operations="0"), row(elapsed_ns="bad")]
        result = analysis.summarize(rows)[0]
        self.assertEqual((result["samples"], result["skipped"], result["failed"], result["invalid"]), (2, 1, 1, 3))
        self.assertEqual(result["median_ns_per_op"], 75)
        self.assertEqual((result["q1_ns_per_op"], result["q3_ns_per_op"], result["iqr_ns_per_op"]), (62.5, 87.5, 25))

    def test_empty_measurements_and_metric_batch(self):
        rows = [row(status="skipped", elapsed_ns=""), row(status="failed", elapsed_ns="")]
        self.assertEqual(analysis.summarize(rows)[0]["median_ns_per_op"], "")
        search = row(algorithm="linear", scenario="hit", comparisons="30", operations="3", query_set_checksum="17", search_data_checksum="20")
        self.assertEqual(analysis.summarize([search])[0]["median_comparisons"], 10)

    def test_skipped_row_joins_same_workload_and_distinct_data_is_rejected(self):
        result = analysis.summarize([row(), row(status="skipped", elapsed_ns="", dataset_checksum="")])
        self.assertEqual(len(result), 1)
        self.assertEqual((result[0]["samples"], result[0]["skipped"]), (1, 1))
        with self.assertRaises(ValueError):
            analysis.summarize([row(), row(dataset_checksum="different")])

    def test_cross_algorithm_workload_mismatch_is_rejected(self):
        summary = analysis.summarize([row(), row(algorithm="merge", dataset_checksum="different")])
        with self.assertRaises(ValueError):
            analysis.validate_cross_workloads(summary)
        summary = analysis.summarize([row(algorithm="linear", scenario="hit", query_set_checksum="1", search_data_checksum="20"),
                                      row(algorithm="binary", scenario="hit", query_set_checksum="2", search_data_checksum="20")])
        with self.assertRaises(ValueError):
            analysis.validate_cross_workloads(summary)
        summary = analysis.summarize([row(algorithm="linear", scenario="hit", query_set_checksum="1", search_data_checksum="20"),
                                      row(algorithm="binary", scenario="hit", query_set_checksum="1", search_data_checksum="21")])
        with self.assertRaises(ValueError):
            analysis.validate_cross_workloads(summary)

    def test_chart_escapes_labels(self):
        sample = analysis.summarize([row(algorithm="<bad>")])
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "plot.svg"
            self.assertTrue(analysis.svg_chart(sample, path, "median_ns_per_op", "test", "ns"))
            self.assertIn("&lt;bad&gt;", path.read_text(encoding="utf-8"))

    def test_provenance_guard(self):
        with patch.object(runner, "git", side_effect=["abc", " M file"]):
            with self.assertRaises(RuntimeError):
                runner.assert_clean("abc")
        with patch.object(runner, "git", side_effect=["changed"]):
            with self.assertRaises(RuntimeError):
                runner.assert_clean("abc")
        self.assertEqual(len(list(runner.conditions())), 210)

    def test_interrupted_condition_retains_complete_rows(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "partial.csv"
            header = ",".join(runner.FIELDS)
            complete = ",".join("value" for _ in runner.FIELDS)
            path.write_text(header + "\n" + complete + "\nincomplete", encoding="utf-8")
            rows = runner.read_complete_rows(path)
            self.assertEqual(len(rows), 1)
            self.assertEqual(rows[0]["algorithm"], "value")

    def test_report_requires_verified_provenance(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / "run_state.json").write_text(json.dumps({"state": "completed", "commit": "a" * 40}), encoding="utf-8")
            (root / "growth.csv").write_text("size,capacity\n0,0\n1,1\n", encoding="utf-8")
            (root / "plan.json").write_text("[]\n", encoding="utf-8")
            sample = row(repetition="0")
            with (root / "samples.csv").open("w", encoding="utf-8", newline="") as stream:
                writer = csv.DictWriter(stream, fieldnames=list(sample))
                writer.writeheader()
                writer.writerow(sample)
            environment = {"commit": "a" * 40, "seed": 1, "repetitions": 1}
            for name, key in (("samples.csv", "samples_sha256"), ("growth.csv", "growth_sha256"), ("plan.json", "plan_sha256")):
                environment[key] = hashlib.sha256((root / name).read_bytes()).hexdigest()
            (root / "environment.json").write_text(json.dumps(environment), encoding="utf-8")
            summary = root / "summary.csv"
            item = analysis.summarize([sample])[0]
            with summary.open("w", encoding="utf-8", newline="") as stream:
                writer = csv.DictWriter(stream, fieldnames=list(item))
                writer.writeheader()
                writer.writerow(item)
            script = ROOT / "scripts" / "report_benchmarks.py"
            output = root / "report.md"
            result = subprocess.run([sys.executable, str(script), str(root), str(summary), str(output)], capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn("EXP-001", output.read_text(encoding="utf-8"))
            other = analysis.summarize([row(repetition="0", elapsed_ns="300")])[0]
            with summary.open("w", encoding="utf-8", newline="") as stream:
                writer = csv.DictWriter(stream, fieldnames=list(other))
                writer.writeheader()
                writer.writerow(other)
            result = subprocess.run([sys.executable, str(script), str(root), str(summary), str(output)], capture_output=True, text=True)
            self.assertNotEqual(result.returncode, 0)
            item["provenance"] = "configuration_only"
            with summary.open("w", encoding="utf-8", newline="") as stream:
                writer = csv.DictWriter(stream, fieldnames=list(item))
                writer.writeheader()
                writer.writerow(item)
            result = subprocess.run([sys.executable, str(script), str(root), str(summary), str(output)], capture_output=True, text=True)
            self.assertNotEqual(result.returncode, 0)


if __name__ == "__main__":
    unittest.main()
