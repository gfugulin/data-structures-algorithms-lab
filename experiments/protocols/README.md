# Reproduction of the recorded benchmark

The recorded run used source commit `67d013f4d88f1f3bd1d681c471b70339a5f4a01a`, seed 12345, two warmups, ten repetitions and a 300-second overall budget. From a clean checkout of that commit, use a new output directory:

```sh
python3 scripts/run_experiments.py --output-dir build/experiments-run --seed 12345 --repetitions 10 --budget-seconds 300
python3 scripts/analyze_benchmarks.py build/experiments-run/samples.csv build/experiments-run/analysis
python3 scripts/report_benchmarks.py build/experiments-run build/experiments-run/analysis/summary.csv build/experiments-run/analysis/report.md
```

The runner configures a fresh Release executable, verifies the source and binary, and records its metadata. Timings vary with environment and runtime conditions. See [ADR-004](../../docs/decisions/ADR-004-benchmark-methodology.md) for generation, timing boundaries, counters, budget and limitations. Run `sha256sum -c experiments/SHA256SUMS` from the repository root to check retained artifact bytes. The fresh build and temporary unverified condition files are excluded.
