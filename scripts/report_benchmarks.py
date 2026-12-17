"""Create a factual Markdown report from verified, summarized samples."""
import argparse
import csv
import hashlib
import importlib.util
import json
from pathlib import Path

spec = importlib.util.spec_from_file_location("benchmark_analysis", Path(__file__).with_name("analyze_benchmarks.py"))
analysis = importlib.util.module_from_spec(spec)
spec.loader.exec_module(analysis)


def table(rows, columns, limit=24):
    if not rows:
        return "No valid measurements were available for this selection.\n"
    lines = ["| " + " | ".join(columns) + " |", "| " + " | ".join("---" for _ in columns) + " |"]
    for row in rows[:limit]:
        values = []
        for column in columns:
            value = str(row.get(column, ""))
            values.append(value.replace("|", "\\|").replace("\n", " "))
        lines.append("| " + " | ".join(values) + " |")
    if len(rows) > limit:
        lines.append(f"\nShowing {limit} of {len(rows)} matching groups; see the full summary CSV.")
    return "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("run_dir", type=Path)
    parser.add_argument("summary_csv", type=Path)
    parser.add_argument("output_md", type=Path)
    args = parser.parse_args()
    environment = json.loads((args.run_dir / "environment.json").read_text(encoding="utf-8"))
    state = json.loads((args.run_dir / "run_state.json").read_text(encoding="utf-8"))
    if state.get("state") not in ("completed", "completed_with_failures") or state.get("commit") != environment.get("commit"):
        parser.error("run is incomplete or inconsistent")
    for name, key in (("samples.csv", "samples_sha256"), ("growth.csv", "growth_sha256"), ("plan.json", "plan_sha256")):
        if hashlib.sha256((args.run_dir / name).read_bytes()).hexdigest() != environment.get(key):
            parser.error(f"{name} does not match run metadata")
    with (args.run_dir / "samples.csv").open(encoding="utf-8", newline="") as stream:
        samples = list(csv.DictReader(stream))
    if any(str(row.get("seed")) != str(environment.get("seed")) or not str(row.get("repetition", "")).isdigit() or
           int(row["repetition"]) >= int(environment.get("repetitions", 0)) for row in samples):
        parser.error("sample seed or repetition does not match run metadata")
    expected = analysis.summarize(samples)
    analysis.validate_cross_workloads(expected)
    with args.summary_csv.open(encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream))
    if len(rows) != len(expected) or any(row != {key: str(value) for key, value in item.items()} for row, item in zip(rows, expected)):
        parser.error("summary does not match this run's samples")
    if any(row.get("commit") != environment.get("commit") or row.get("dirty") != "false" or
           row.get("build_type") != "Release" or row.get("provenance") != "verified_clean" for row in rows):
        parser.error("summary includes unverified or mixed provenance")
    measured = [r for r in rows if int(r.get("samples") or 0) > 0]
    random_rows = [r for r in measured if r.get("distribution") == "random"]
    columns = ("algorithm", "distribution", "n", "scenario", "reservation", "samples", "median_ns_per_op", "q1_ns_per_op", "q3_ns_per_op", "iqr_ns_per_op")
    growth = list(csv.DictReader((args.run_dir / "growth.csv").open(encoding="utf-8", newline="")))
    lines = ["# Benchmark report", "", f"Source commit: `{environment['commit']}`; build: Release; seed: {environment['seed']}; target repetitions: {environment['repetitions']}.",
             f"Run status: {state['state']}. Results are observations from one environment, not universal performance guarantees.",
             f"Environment: {environment.get('os', 'unknown')} / {environment.get('kernel', 'unknown')}; CPU: {environment.get('cpu_model', 'unknown')}; memory available at start: {environment.get('memory_available_at_start', 'unknown')}; compiler: {environment.get('compiler', 'unknown')}; timer: {environment.get('timer', 'unknown')}.",
             "", "## EXP-001 — IntVector growth", "",
             f"Observed {max(0, len(growth) - 1)} capacity transitions; last recorded capacity: {growth[-1]['capacity'] if growth else 'unavailable'}. See growth.csv for the full trace.",
             "", "## EXP-002 — Append and reservation", "", table([r for r in random_rows if r['algorithm'] in ('intvector', 'std-vector')], columns),
             "Reserved setup is outside timing. Capacity changes are observed proxies, not process-level allocation measurements.",
             "", "## EXP-003 — Searches", "", table([r for r in random_rows if r['algorithm'] in ('linear', 'binary', 'std-find', 'std-lower-bound')], columns),
             "All four search the same sorted sequence; preprocessing is excluded. Batch sizes differ, which can affect cache warming and isolated-query interpretation.",
             "", "## EXP-004 — Sorting scalability", "", table([r for r in random_rows if r['algorithm'] in ('insertion', 'merge', 'quick', 'std-sort')], columns),
             "", "## EXP-005 — Distribution sensitivity", "", table([r for r in measured if r['algorithm'] in ('insertion', 'merge', 'quick') and r['n'] == '1000'], columns),
             "", "## EXP-006 — Standard-library baselines", "", table([r for r in random_rows if r['algorithm'] in ('std-vector', 'std-find', 'std-lower-bound', 'std-sort')], columns),
             "", "## EXP-007 — Operation counts", "", table([r for r in measured if r.get('median_comparisons')], ("algorithm", "distribution", "n", "scenario", "samples", "median_comparisons", "median_writes")),
             "Counters come from separate untimed runs; unavailable fields remain blank.",
             "", "## EXP-008 — Storage and recursion", "", table([r for r in measured if r.get('median_max_recursion_depth') or r.get('median_final_capacity')],
                                                                  ("algorithm", "distribution", "n", "reservation", "samples", "median_max_recursion_depth", "median_final_capacity")),
             "Depth and capacities are observed counters. Auxiliary memory bounds are analytical; process-level memory consumption was not measured.",
             "", "Skipped, failed and invalid samples are excluded from statistics and are counted in the summary. Percentiles use linear interpolation. See ADR-004 for workload definitions, timing boundaries and limitations.", ""]
    args.output_md.parent.mkdir(parents=True, exist_ok=True)
    args.output_md.write_text("\n".join(lines), encoding="utf-8")


if __name__ == "__main__":
    main()
