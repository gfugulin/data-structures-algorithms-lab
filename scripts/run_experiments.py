"""Build and execute bounded experiments from a clean, committed checkout.

Outputs go under the ignored build directory; reviewed artifacts can later be
copied into experiments/ and committed separately from their source revision.
"""
import argparse
import csv
import datetime
import hashlib
import json
import os
import platform
import random
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / "build"
ALGORITHMS = ("intvector", "std-vector", "linear", "binary", "std-find", "std-lower-bound", "insertion", "merge", "quick", "std-sort")
SEARCHES = ("linear", "binary", "std-find", "std-lower-bound")
APPENDS = ("intvector", "std-vector")
DISTRIBUTIONS = ("random", "sorted", "reverse", "nearly", "duplicates", "equal")
SIZES = (100, 1000, 10000, 100000, 1000000)
FIELDS = ("experiment_id,commit,algorithm,distribution,n,seed,repetition,elapsed_ns,operations,valid,status,dirty,scenario,reservation,dataset_checksum,comparisons,writes,shifts,auxiliary_writes,partitions,max_recursion_depth,iterations,swaps,recursive_calls,capacity_changes,final_capacity,reason,build_type,batch_size,query_set_checksum,search_data_checksum,provenance,configured_dirty").split(",")


def command(*args, cwd=ROOT, **kwargs):
    return subprocess.run(args, cwd=cwd, text=True, check=True, **kwargs)


def git(*args):
    return command("git", "-c", f"safe.directory={ROOT}", *args, capture_output=True).stdout.strip()


def assert_clean(revision):
    if git("rev-parse", "HEAD") != revision or git("status", "--porcelain", "--untracked-files=normal"):
        raise RuntimeError("source revision changed or working tree is not clean")


def system_metadata():
    result = {"os": platform.system(), "kernel": platform.release(), "architecture": platform.machine()}
    cpuinfo, meminfo = Path("/proc/cpuinfo"), Path("/proc/meminfo")
    if cpuinfo.exists():
        for line in cpuinfo.read_text(encoding="utf-8").splitlines():
            if line.startswith("model name"):
                result["cpu_model"] = line.split(":", 1)[1].strip()
                break
    if meminfo.exists():
        for line in meminfo.read_text(encoding="utf-8").splitlines():
            if line.startswith("MemTotal:"):
                result["memory_total_to_os"] = line.split(":", 1)[1].strip()
            if line.startswith("MemAvailable:"):
                result["memory_available_at_start"] = line.split(":", 1)[1].strip()
    result["cmake"] = command("cmake", "--version", capture_output=True).stdout.splitlines()[0]
    result["python"] = platform.python_version()
    result["timer"] = "std::chrono::steady_clock"
    return result


def conditions():
    for distribution in DISTRIBUTIONS:
        for size in SIZES:
            yield distribution, size, "hit", False, None
            for algorithm in SEARCHES:
                yield distribution, size, "miss", False, algorithm
            for algorithm in APPENDS:
                yield distribution, size, "hit", True, algorithm


def read_complete_rows(path):
    text = path.read_text(encoding="utf-8")
    # A terminated process may leave an incomplete last record; retain only complete lines.
    if text and not text.endswith("\n"):
        text = text.rpartition("\n")[0] + "\n" if "\n" in text else ""
    if not text:
        return []
    reader = csv.DictReader(text.splitlines())
    if reader.fieldnames != FIELDS:
        raise RuntimeError("inconsistent CSV schema")
    rows = list(reader)
    if any(None in row or any(value is None for value in row.values()) for row in rows):
        raise RuntimeError("incomplete CSV record")
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-dir", required=True, help="new directory under ignored build/")
    parser.add_argument("--seed", type=int, default=12345)
    parser.add_argument("--repetitions", type=int, default=10)
    parser.add_argument("--budget-seconds", type=int, default=300)
    args = parser.parse_args()
    if not 0 <= args.seed <= 2**32 - 1 or not 1 <= args.repetitions <= 100 or not 1 <= args.budget_seconds <= 3600:
        parser.error("seed, repetitions or budget out of range")
    output = Path(args.output_dir).resolve()
    if not output.is_relative_to(BUILD.resolve()) or output == BUILD.resolve() or output.exists():
        parser.error("output must be a new directory inside build/")
    revision = git("rev-parse", "HEAD")
    assert_clean(revision)
    output.mkdir(parents=True)
    state_path = output / "run_state.json"
    state_path.write_text(json.dumps({"state": "building", "commit": revision}) + "\n", encoding="utf-8")
    build = output / "fresh-release-build"
    command("cmake", "--preset", "release", "-B", str(build), "-DBUILD_TESTING=OFF")
    command("cmake", "--build", str(build), "-j", "2")
    assert_clean(revision)
    executable = build / ("csel_bench.exe" if os.name == "nt" else "csel_bench")
    stamp = command(str(executable), "info", capture_output=True).stdout.strip()
    if stamp != f"{revision},false,Release":
        raise RuntimeError("binary configuration stamp does not match a clean Release checkout")
    metadata = system_metadata()
    metadata.update({"commit": revision, "dirty": False, "build_type": "Release",
                     "binary_sha256": hashlib.sha256(executable.read_bytes()).hexdigest(),
                     "seed": args.seed, "repetitions": args.repetitions, "warmups": 2,
                     "started_utc": datetime.datetime.now(datetime.timezone.utc).isoformat(), "logical_cpus": os.cpu_count(),
                     "budget_seconds": args.budget_seconds, "runtime_budget_note": "checked between conditions; individual operations are not preempted"})
    cache = (build / "CMakeCache.txt").read_text(encoding="utf-8")
    for line in cache.splitlines():
        if line.startswith("CMAKE_CXX_COMPILER:FILEPATH="):
            compiler = line.split("=", 1)[1]
            metadata["compiler"] = command(compiler, "--version", capture_output=True).stdout.splitlines()[0]
        if line.startswith(("CMAKE_CXX_FLAGS:STRING=", "CMAKE_CXX_FLAGS_RELEASE:STRING=")):
            key, value = line.split("=", 1)
            # Flags containing a path can disclose local machine information.
            metadata[key.split(":", 1)[0]] = "[omitted: path]" if "/" in value or "\\" in value else value
    (output / "environment.json").write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    growth = command(str(executable), "growth", "--size", "1000000", capture_output=True).stdout
    (output / "growth.csv").write_text(growth, encoding="utf-8")
    deadline = time.monotonic() + args.budget_seconds
    state_path.write_text(json.dumps({"state": "running", "commit": revision}) + "\n", encoding="utf-8")
    not_started = []
    observed_failures = []
    def missing_rows(item, seen=frozenset()):
        selected = ALGORITHMS if item["algorithm"] == "suite" else (item["algorithm"],)
        for algorithm in selected:
            for repetition in range(args.repetitions):
                if (algorithm, repetition) in seen:
                    continue
                missing = {name: "" for name in FIELDS}
                missing.update(experiment_id="EXP-002" if algorithm in APPENDS else ("EXP-003" if algorithm in SEARCHES else "EXP-004"),
                               commit=revision, algorithm=algorithm, distribution=item["distribution"], n=item["n"], seed=args.seed,
                               repetition=repetition, status=item["status"], dirty="unknown", build_type="Release", reason=item["reason"],
                               provenance="configuration_only", configured_dirty="false")
                if algorithm in SEARCHES:
                    missing["scenario"] = item["scenario"]
                if algorithm in APPENDS:
                    missing["reservation"] = item["reservation"]
                if item["status"] == "failed":
                    missing["valid"] = "false"
                yield missing
    row_count = 0
    raw_path = output / "samples.unverified.csv"
    with raw_path.open("w", encoding="utf-8", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=FIELDS)
        writer.writeheader()
        stream.flush()
        plan = list(conditions())
        random.Random(args.seed).shuffle(plan)
        (output / "plan.json").write_text(json.dumps(plan, indent=2) + "\n", encoding="utf-8")
        for condition_index, (distribution, size, scenario, reserve, algorithm) in enumerate(plan):
            remaining = int(deadline - time.monotonic())
            item = {"distribution": distribution, "n": size, "scenario": scenario,
                    "reservation": "reserved" if reserve else "unreserved", "algorithm": algorithm or "suite"}
            condition_rows = []
            if remaining <= 0:
                item.update(status="skipped", reason="global_runtime_budget")
                not_started.append(item)
                condition_rows = list(missing_rows(item))
            else:
                cmd = [str(executable), "run", "--distribution", distribution, "--size", str(size), "--seed", str(args.seed),
                       "--repetitions", str(args.repetitions), "--scenario", scenario, "--metrics", "--budget-seconds", str(max(1, min(30, remaining)))]
                cmd += ["--algorithm", algorithm] if algorithm else ["--suite"]
                if reserve:
                    cmd.append("--reserve")
                partial = output / f"condition-{condition_index:03d}.unverified.csv"
                reason = ""
                with partial.open("w", encoding="utf-8", newline="") as condition_stream:
                    try:
                        result = subprocess.run(cmd, cwd=ROOT, text=True, check=False, stdout=condition_stream,
                                                stderr=subprocess.DEVNULL, timeout=remaining + 10)
                        if result.returncode:
                            reason = "process_failed"
                    except subprocess.TimeoutExpired:
                        reason = "process_timeout"
                condition_rows = read_complete_rows(partial)
                selected = set(ALGORITHMS if algorithm is None else (algorithm,))
                expected = {(name, rep) for name in selected for rep in range(args.repetitions)}
                try:
                    seen = {(row["algorithm"], int(row["repetition"])) for row in condition_rows}
                except (KeyError, ValueError) as exc:
                    raise RuntimeError("invalid condition record") from exc
                if len(seen) != len(condition_rows) or not seen.issubset(expected):
                    raise RuntimeError("unexpected or duplicate condition record")
                if reason:
                    item.update(status="failed", reason=reason)
                    not_started.append(item)
                    condition_rows.extend(missing_rows(item, seen))
                    observed_failures.append(item)
                elif seen != expected:
                    raise RuntimeError("condition completed with missing samples")
            writer.writerows(condition_rows)
            row_count += len(condition_rows)
            stream.flush()
            os.fsync(stream.fileno())
    assert_clean(revision)
    if hashlib.sha256(executable.read_bytes()).hexdigest() != metadata["binary_sha256"]:
        raise RuntimeError("benchmark binary changed during execution")
    # Promote only after the final source check; interrupted runs retain unverified samples.
    with raw_path.open(encoding="utf-8", newline="") as source, (output / "samples.tmp.csv").open("w", encoding="utf-8", newline="") as target:
        reader = csv.DictReader(source)
        writer = csv.DictWriter(target, fieldnames=FIELDS)
        writer.writeheader()
        for row in reader:
            if row["commit"] != revision or row["configured_dirty"] != "false" or row["build_type"] != "Release":
                raise RuntimeError("sample provenance does not match the clean build")
            row["dirty"] = "false"
            row["provenance"] = "verified_clean"
            writer.writerow(row)
    (output / "samples.tmp.csv").replace(output / "samples.csv")
    metadata["samples_sha256"] = hashlib.sha256((output / "samples.csv").read_bytes()).hexdigest()
    metadata["growth_sha256"] = hashlib.sha256((output / "growth.csv").read_bytes()).hexdigest()
    metadata["plan_sha256"] = hashlib.sha256((output / "plan.json").read_bytes()).hexdigest()
    (output / "environment.json").write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    (output / "unrun_conditions.json").write_text(json.dumps(not_started, indent=2) + "\n", encoding="utf-8")
    (output / "failed_conditions.json").write_text(json.dumps(observed_failures, indent=2) + "\n", encoding="utf-8")
    failed = bool(observed_failures or any(item["status"] == "failed" for item in not_started))
    state_path.write_text(json.dumps({"state": "completed_with_failures" if failed else "completed", "commit": revision}) + "\n", encoding="utf-8")
    print(f"Recorded {row_count} rows; {len(not_started)} conditions skipped or failed. Output directory is under build/.")
    return 1 if failed else 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (RuntimeError, subprocess.CalledProcessError, OSError) as error:
        print(f"error: {error}", file=sys.stderr)
        sys.exit(1)
