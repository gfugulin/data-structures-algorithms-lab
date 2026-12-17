# ADR-001: IntVector ownership and contract

Status: accepted for M1, subject to review. AI materially assisted the design and implementation.

`IntVector` exclusively owns a contiguous `std::unique_ptr<int[]>`; it tracks size and capacity separately. The empty default has zero capacity and no buffer. Growth starts at one and doubles, saturating at `max_size()`; a request beyond that limit throws `std::length_error`. The maximum is `PTRDIFF_MAX / sizeof(int)` elements, an arithmetic limit rather than a promise that allocation will succeed. Allocation can fail earlier.

`at` throws `std::out_of_range` for invalid indices, and `pop_back` throws the same exception on empty. `reserve` never shrinks. Copy construction and assignment are deleted; explicit `noexcept` move operations transfer ownership and reset the source to the empty zero-capacity state. Self move-assignment is a no-op. The invariant is size <= capacity, buffer exists exactly when capacity is positive, and only [0, size) contains logical elements in order.

Reallocation allocates and copies into a temporary before replacing the buffer; failed allocation and over-limit requests leave the vector unchanged. `push_back` has the strong guarantee because copying and assigning `int` do not throw. `reserve` has the same guarantee; index and empty-pop errors leave the object unchanged. Destruction releases the owned array automatically.

Alternatives: raw owning pointers require manual cleanup and error handling; a standard dynamic container would delegate the learning objective; deep copy adds a contract and tests without being needed for the first slice. A move-only RAII type keeps ownership explicit, at the cost of requiring an explicit copy feature later if needed.
