# Data Structures & Algorithms Lab

A C++20 research and learning project exploring first-principles data structures, algorithm correctness, complexity and reproducible experiments. The publication candidate is local and has not been released.

## Research objectives

Implement core operations explicitly, check them against standard-library reference implementations, and investigate how input size and distribution affect observed behavior without treating timings as proofs of complexity.

## Implemented components

- Move-only `IntVector` with geometric growth and bounds-checked access.
- Linear and first-occurrence binary search over borrowed spans.
- Insertion sort, top-down merge sort and three-way quicksort, with optional counters.
- A benchmark CLI, deterministic datasets, bounded experiments and Python analysis.

## Architecture

```mermaid
flowchart LR
  Library["C++20 library"] --> Tests["GoogleTest and CTest"]
  Library --> CLI["Benchmark CLI"]
  CLI --> Raw["Validated CSV and run metadata"]
  Raw --> Analysis["Python analysis"]
  Analysis --> Report["Statistics and SVG charts"]
```

| Operation | Time | Auxiliary space |
| --- | --- | --- |
| IntVector append | amortized O(1); O(n) on growth | O(n) on growth |
| Linear search | O(n) | O(1) |
| Binary search on sorted input | O(log n) | O(1) |
| Insertion sort | O(n) best; O(n²) average and worst | O(1) |
| Merge sort | O(n log n) | O(n) |
| Three-way quicksort | O(n log n) average under stated assumptions; O(n²) worst | O(log n) stack |

See the [theory documents](docs/theory/), [specification](docs/specification.md), and [design decisions](docs/decisions/) for assumptions and contracts.

## Build and test

Requirements: a C++20 compiler, CMake 3.21+, Ninja, Git and Python 3.9+. Configuring tests downloads pinned GoogleTest unless an equivalent local source checkout is supplied.

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
cmake --preset release
cmake --build --preset release
ctest --preset release
cmake --preset sanitizers
cmake --build --preset sanitizers
ctest --preset sanitizers
./build/debug/int_vector_example
./build/debug/search_example
./build/debug/sorting_example
```

The sanitizer preset requires GCC or Clang on a supported non-Windows platform. See [environment and debugging](docs/environment.md). GitHub Actions is configured but has not run for this publication candidate.

## CLI and experiments

```sh
./build/release/csel_bench list
./build/release/csel_bench run --algorithm quick --distribution random --size 1000 --repetitions 10 --metrics
python3 scripts/run_experiments.py --output-dir build/experiments-run --seed 12345 --repetitions 10 --budget-seconds 300
python3 scripts/analyze_benchmarks.py build/experiments-run/samples.csv build/experiments-run/analysis
python3 scripts/report_benchmarks.py build/experiments-run build/experiments-run/analysis/summary.csv build/experiments-run/analysis/report.md
```

The runner requires a clean committed source revision and records a fresh Release build, two warmups, timings, distinct untimed counters and provenance. The source revision and raw samples must be retained unchanged. See the [benchmark protocol](docs/benchmark-protocol.md) and [ADR-004](docs/decisions/ADR-004-benchmark-methodology.md). The [experiment report](experiments/reports/report.md), [raw samples](experiments/raw/samples.csv), [summary](experiments/processed/summary.csv) and [reproduction notes](experiments/protocols/README.md) record one run against source commit `67d013f4d88f1f3bd1d681c471b70339a5f4a01a`.


## Observed results

On one Ubuntu WSL2 environment with GCC 15.2.0, the bounded Release run collected 4,680 valid timing samples and explicitly skipped 120 insertion-sort records above 10,000 elements. The IntVector growth trace had 21 transitions and reached capacity 1,048,576 after one million appends. For random inputs of one million integers, median hit timings were 20.49 ns per binary query and 228,315.13 ns per linear query over ten repetitions. The linear-query interquartile range was about 204,386 ns. Search input was sorted in advance, sorting cost was excluded, and the two methods use different batch sizes; cache behavior and batching limit interpretation. These observations do not establish a universal ranking or prove asymptotic complexity.

![Random input sorting scalability](experiments/figures/scaling-019.svg)

![Random input search hit scalability](experiments/figures/scaling-017.svg)

## Limitations and roadmap

Benchmarks are observations for their recorded workload and environment, not universal rankings or complexity proofs. Search preprocessing is excluded; allocation boundaries and batch sizes are documented in ADR-004. Stability for distinguishable equal keys is supported by code inspection, not directly demonstrated by integer-only tests. The roadmap includes additional structures and graph algorithms; they are not implemented here.

## License and attribution

Original project material is licensed under [MIT](LICENSE) to the extent the owner has the necessary rights; see [third-party notices](THIRD_PARTY_NOTICES.md) and [provenance](docs/provenance.md). GoogleTest is a separately licensed test dependency. AI assistance materially contributed to design, code, testing, review and documentation. No individual mastery or independent implementation is claimed.
