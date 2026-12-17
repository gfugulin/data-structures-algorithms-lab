# Environment and reproduction

The configured Linux toolchain requires a C++20 compiler, CMake 3.21 or newer, Ninja, Git and Python 3.9 or newer. CMake fetches the pinned GoogleTest dependency when tests are enabled. If using an already provisioned matching source tree, set `FETCHCONTENT_SOURCE_DIR_GOOGLETEST` at configure time.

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
```

The combined ASan/UBSan preset requires GCC or Clang on a supported non-Windows platform; undefined behavior is configured to be fatal. Native Windows has not been verified for this candidate. On a Windows checkout shared with WSL, the two Git configurations must agree about line endings for the clean-tree provenance check. See [evidence](evidence.md) for candidate-specific results.

For interactive debugging, run `gdb build/debug/csel_app`, use `break main`, `run`, and `backtrace`. A benchmark run requires a clean committed source tree and a new output directory beneath ignored `build/`; see the [protocol](benchmark-protocol.md).
