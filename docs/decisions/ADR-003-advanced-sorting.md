# ADR-003: Advanced sorting and metrics

Status: proposed for M3 review; design and implementation materially assisted by AI.

Both functions accept a borrowed `std::span<int>` and optional `AlgorithmMetrics*`, preserving M2 calls. Top-down merge sort allocates one `int[]` buffer before changing the input and reuses it in every recursive call. Allocation failure propagates before any input or metric modification; after allocation the integer operations do not throw. Quicksort copies a deterministic median-of-first/middle/last pivot, partitions into three ranges, recursively processes only the smaller unequal partition and iterates over the larger. It uses no dynamic allocation. Plain two-way partitioning can degrade on equal keys; allocating a buffer per merge adds unnecessary allocations. Introsort and insertion-sort cutoffs are deferred as separately measurable variants, not silently incorporated.

## Metrics extension

ADR-002's existing counts for M2 operations are unchanged. Counters accumulate across calls and use unsigned `std::size_t` modular arithmetic; reset with `{}`. `max_recursion_depth` is a maximum across calls, not a sum, and does not wrap. A null metrics pointer disables recording and does not allocate trace storage. Interpret only applicable counters; a default zero in an inapplicable field does not represent a measurement.

- `comparisons`: each value comparison, including merge's left-versus-right and quicksort's three median-selection comparisons and one or two comparisons per partition visit. Bounds and index comparisons are excluded. Existing search and insertion definitions remain unchanged.
- `writes`: assignments to the input span; merge copy-back counts once per slot; each actual quicksort exchange of distinct slots counts two. Pivot/local temporary assignments are not input writes.
- `auxiliary_writes`: merge writes to the reusable buffer, one per output slot; allocation itself and uninitialized slots do not count. Not applicable to quicksort.
- `swaps`: quicksort exchanges of distinct input indices; self-exchanges are skipped. Not applicable to merge sort. `shifts` retains its insertion-sort meaning and is not applicable to either new algorithm.
- `iterations`: merge counts one per value written to the auxiliary buffer; quicksort counts each examination in its partition loop. This extends the per-algorithm main-loop convention of ADR-002; it is not directly comparable across different algorithms as a universal work unit.
- `partitions`: one per quicksort partition, including all-equal ranges. Not applicable to merge sort.
- `recursive_calls`: helper invocations, including merge singleton leaves; quicksort counts only actual helper calls, not iterative larger-side continuations. Inputs of size less than two return before any helper invocation. `max_recursion_depth` is the largest simultaneous helper depth, with the initial helper at depth one and zero if no helper was invoked.

Instrumented counts are operation counts, not timing measurements; instrumentation changes runtime. No trace data or benchmark results are produced.
