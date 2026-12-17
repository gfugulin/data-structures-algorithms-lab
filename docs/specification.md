# Project specification

## Purpose and release boundary

This project studies the relationship between representation, correctness, complexity and observed execution cost. The v0.1 candidate provides a C++20 integer container, search and sorting routines, an executable benchmark harness, tests and technical explanations. Later ideas such as graph algorithms and visualization are outside this release.

## Library contracts

`csel::IntVector` owns a contiguous dynamically allocated buffer. Its logical size does not exceed capacity. It is move-only and exposes checked access, append, removal, reservation and borrowed spans limited to logical elements. Views do not extend the owner's lifetime and can be invalidated by mutation; accessors on temporary vectors are disabled. Ownership, error conditions and complexity are specified in [ADR-001](decisions/ADR-001-memory-ownership.md) and [ADR-002](decisions/ADR-002-algorithm-interfaces.md).

Linear search and binary search return the first matching index or an empty optional. Binary search requires nondecreasing input and does not check that precondition on every invocation. Insertion sort, merge sort and quicksort order integer spans in ascending order while preserving the input multiset. Insertion and merge use stable selection rules; integer-only tests do not establish stability for distinguishable equal-key records. Quicksort is not stable. Optional metrics and advanced sorting contracts appear in [ADR-002](decisions/ADR-002-algorithm-interfaces.md) and [ADR-003](decisions/ADR-003-advanced-sorting.md).

## Engineering requirements

- Build with CMake 3.21 or later, a C++20 compiler and Ninja. Separate Debug, Release and supported ASan/UBSan configurations are available.
- Run unit, boundary, seeded randomized and differential tests through GoogleTest and CTest. Reference-library algorithms may serve as test or experimental baselines; core algorithms are implemented in the project.
- The CLI validates workload arguments and provides deterministic synthetic inputs, algorithm selection, metrics and CSV output.
- Benchmark evidence must identify its committed implementation, configuration, workloads, timing boundaries, correctness checks and limitations. [Benchmark protocol](benchmark-protocol.md) and [ADR-004](decisions/ADR-004-benchmark-methodology.md) define the procedure.
- Documentation describes contracts, theoretical costs, actual validation, reproducibility, attribution and material AI assistance. Untested claims and individual mastery are not assumed.
- Release preparation requires a clean checkout, passing relevant tests, a review of rights and privacy, and explicit owner authorization before public distribution.

## Quality boundaries

Input sizes and experiment duration are bounded; sanitizer findings must not be hidden. Linux is the configured CI platform. Other platforms require separate validation. Measurements do not prove asymptotic complexity or portability of a performance ranking. The project does not require a network service or private datasets.
