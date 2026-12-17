# Insertion sort

Insertion sort grows a sorted prefix: for each index `i`, save its value as a key, shift strictly larger preceding elements one position right, and write the key into the resulting gap. Before each outer iteration `[0, i)` is sorted and contains the original prefix's multiset. Shifting preserves order and inserting the key maintains that invariant; after the final iteration the full range is sorted and its multiset preserved.

The strict greater-than shift leaves equal keys in their existing order, so the algorithm is stable. Identical integers do not expose record identity, so these integer-only tests cannot experimentally distinguish the order of equal records; stability follows from inspection of the strict comparison.

Already sorted input makes one comparison per outer iteration and takes Θ(n) time. Reverse input shifts all preceding elements, taking Θ(n²); average time is Θ(n²) for common random permutation models. The number of shifts equals the input's inversion count (pairs out of order), explaining its adaptive behavior on nearly sorted data. Auxiliary space is O(1). These are theoretical bounds rather than benchmark results.
