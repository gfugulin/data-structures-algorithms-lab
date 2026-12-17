# Evidence for the publication candidate

This repository was prepared from a reviewed source snapshot in a new Git history. Previous private experimental measurements were excluded. The entries below record the evidence available at each stage. AI assistance materially contributed to implementation, review, tests and documentation.

## Local pre-commit validation

The directly inherited Starter Kit specification, benchmark protocol and ignore file were replaced by newly written candidate documents based on the implemented contracts and existing technical methodology. At the time of this validation, ownership and licensing of remaining material still required confirmation and the MIT text was a draft. The owner subsequently clarified the Starter Kit provenance and authorized MIT for material for which they have rights; see provenance.md.

On Ubuntu WSL2 with GCC 15.2.0, CMake 4.2.3 and Ninja 1.13.2, the Debug, Release and combined ASan/UBSan presets were configured using the previously provisioned GoogleTest source at the pinned revision, then built with `cmake --build --preset <preset> -j 2` and checked with `ctest --preset <preset> --output-on-failure`. Each configuration passed 31/31 tests. `csel_app`, `int_vector_example`, `search_example` and `sorting_example` executed successfully in all three configurations. No sanitizer diagnostic was observed. The GoogleTest dependency emitted CMake deprecation warnings. These checks were performed before an initial candidate commit and do not constitute a clean-clone or remote CI validation. No candidate benchmark experiment had been run at that point.

The owner later clarified that ChatGPT generated the Starter Kit for this project and authorized MIT for original material over which they have rights. At that point the candidate remained local; third-party terms continue to apply. See [provenance](provenance.md).

## Public-candidate benchmark

A bounded Release experiment ran from clean source commit `67d013f4d88f1f3bd1d681c471b70339a5f4a01a`, with seed 12345, two warmups, ten repetitions and a 300-second budget. It produced 4,680 valid measured rows and 120 intentionally skipped insertion-sort rows above 10,000 elements. No condition process failed. The analysis and report scripts completed successfully; see the retained [report](../experiments/reports/report.md), metadata and raw samples. Different search batch sizes and excluded preprocessing limit comparison. No remote CI result had been observed at the time of the experiment.

## Clean-clone validation

A fresh local clone at results commit `13ef390c5cfc9c21c9addc2dfcbcf0c027bea2be` was configured and built separately in Debug, Release and ASan/UBSan. Each configuration passed 31/31 CTest tests. The Release application, all three examples, benchmark list command and a 100-element quicksort run executed successfully. There were no observed sanitizer diagnostics. The pinned GoogleTest source was supplied from an already provisioned local checkout, so this does not test a fresh dependency download. Its CMake configuration emitted deprecation warnings.

`sha256sum -c experiments/SHA256SUMS` verified 92 retained files in the clone. The report generator independently checked the run metadata and raw hashes and regenerated the report. The measured source commit resolves in the clone and is an ancestor of the results commit. Remote CI had not run at the time of the local clone validation.
