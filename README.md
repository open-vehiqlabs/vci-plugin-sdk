# vehiqlabs VCI plug-in SDK

The vehiqlabs VCI plug-in SDK lets the maker of a vehicle communication interface (VCI) write a small driver, called a plug-in, so that the device works with vehiqlabs software. The plug-in drives the hardware; vehiqlabs software provides everything above it.

A plug-in is a compiled library (a DLL on Windows, a shared object on Linux and Android, a dynamic library on macOS, a static library on iOS) that exports one C function. The interface is plain C (C11), so a plug-in can be written in any language that can export a C function. For C++23 the SDK has a header-only wrapper, and for Rust a crate.

To write a plug-in, start with the [quick start](docs/quickstart.md). The documentation is in [`docs/`](docs/README.md) and on [vehiqlabs.com/sdk](https://vehiqlabs.com/sdk/).

## What is here

| Path | Content | Licence |
| --- | --- | --- |
| `include/` | The interface: `vehiqlabs_vci.h` and the headers it includes | Apache-2.0 (`include/LICENSE`, `include/NOTICE`) |
| `include/vehiqlabs_vci.hpp` and `include/vehiqlabs_vci_*.hpp` | The header-only C++23 wrapper: a plug-in in C++ writes classes and the wrapper fills the table from them | Apache-2.0 (`include/LICENSE`, `include/NOTICE`) |
| `sample/` | `example_vci`, a sample plug-in in C11, and `example_devices.h`, the facts of the simulated devices that the samples share | Apache-2.0 (`sample/LICENSE`, `sample/NOTICE`) |
| `sample/cpp/` | `example_cpp_vci`, a sample plug-in in C++23 on the wrapper, with the same file roles as the C sample | Apache-2.0 (`sample/LICENSE`, `sample/NOTICE`) |
| `rust/vehiqlabs-vci/` | The crate `vehiqlabs-vci`: the interface in Rust under its C names and a safe layer whose traits a plug-in in Rust implements, with its tests | Apache-2.0 (`rust/vehiqlabs-vci/LICENSE`, `rust/vehiqlabs-vci/NOTICE`) |
| `sample/rust/` | `example_rust_vci`, a sample plug-in in Rust on the crate, with the same file roles as the other samples | Apache-2.0 (`sample/LICENSE`, `sample/NOTICE`) |
| `tests/` | The test of the C++ wrapper, the contract test that any plug-in can run, a two-port plug-in for its `--partner-controller` case, the test of what the samples chose, and the plug-ins that must not compile with the message each must give | Apache-2.0 (`LICENSE`, `NOTICE`) |
| `tools/` | The checks of CI that need more than CMake: the format, clang-tidy, full coverage of the C and C++ code and of the Rust crate and sample, the tests under AddressSanitizer and UndefinedBehaviorSanitizer, the contract test against variants of the C sample, and the quick start followed as it is written | Apache-2.0 (`LICENSE`, `NOTICE`) |
| `.clang-format`, `.clang-tidy`, `sample/cpp/.clang-tidy`, `tests/.clang-tidy`, `tools/tidy-c.yaml`, `rustfmt.toml`, `rust-toolchain.toml`, `.cargo/config.toml` | The format and the static analysis every source follows, the same as vehiqlabs software uses, with the naming of this SDK, and the Rust toolchain and its static C runtime with MSVC | Apache-2.0 (`LICENSE`, `NOTICE`) |
| `docs/` | The SDK documentation: the interface, the bus groups, the C++ wrapper, the Rust layer, plug-in signatures and how the conformance kit checks a plug-in | © vehiqlabs, published for reference, all rights reserved (`docs/LICENSE`) |
| `CMakeLists.txt` | The build of the sample plug-ins and the tests | Apache-2.0 (`LICENSE`, `NOTICE`) |

The conformance kit `vehiqlabs-vci-check`, which loads a plug-in and checks it against the interface, is not in this repository. It is free of charge for registered developers; see [the conformance kit](docs/check.md). Without registration, the contract test in `tests/` checks a plug-in against a part of the interface; see [the quick start](docs/quickstart.md#5-check).

## Building the samples

With CMake 3.24 or later, a C11 compiler and, for the C++ sample, a C++23 compiler ([the C++ wrapper](docs/cpp.md) names them):

```
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release
```

This builds the plug-in `example_vci` (`.so`, `.dll` or `.dylib`), the static library `example_vci_static`, the C++ plug-in `example_cpp_vci`, the test of the C++ wrapper, the contract test and the sample test, which `ctest` runs. With `-Dvehiqlabs_VCI_RUST_SAMPLE=ON` and Rust installed it also builds the Rust plug-in `example_rust_vci` with cargo and runs the contract test and the sample test against it; [the Rust layer](docs/rust.md#building) builds it without CMake. `--config Release` and `-C Release` choose the configuration of a generator that holds several, such as Visual Studio, and change nothing with one that holds one. Add `-DCMAKE_COMPILE_WARNING_AS_ERROR=ON` to treat warnings as errors, as the CI does. To use the interface from another CMake project, add this repository with `add_subdirectory` and link the target `vehiqlabs::vci`. The options `vehiqlabs_VCI_SAMPLE` (the C sample) and `vehiqlabs_VCI_CPP_SAMPLE` (the C++ sample and the tests) are on when this repository is the top-level project and off when it is added to another one. `vehiqlabs_VCI_STATIC_RUNTIME` (on) links the language runtime of the sample plug-ins statically, as a released plug-in does; the sanitizer builds turn it off, because a sanitizer in the host cannot read the type information of a runtime that a plug-in keeps hidden.

CI also runs `tools/format.sh` (clang-format 18 over `include/`, `sample/` and `tests/`), `tools/tidy.sh` (clang-tidy 18 over the same, the C sources with `tools/tidy-c.yaml`), `tools/coverage.sh` (every region, function, line and branch of the samples and of the C++ wrapper must run) and `tools/sanitizers.sh` (every test under AddressSanitizer and UndefinedBehaviorSanitizer, with clang and with GCC, and once with `-fno-exceptions -fno-rtti`), `tools/variants.sh` (the contract test must pass a variant of the C sample that the contract allows and fail two that break it) and `tools/quickstart.sh` (the quick start, done as it is written, gives plug-ins that pass the contract test, the Rust one included). These run on Linux; the first four need clang 18 with libc++, its runtime, llvm-cov and clang-tidy, `tools/variants.sh` needs Python 3 and `tools/quickstart.sh` also Rust. For Rust, CI checks the format, clippy and the tests on Linux, Windows and macOS, and on Linux also Rust 1.85, Miri and `tools/rust-coverage.sh` (every line, function and region of the crate and of the Rust sample must run), which needs `cargo-llvm-cov` and the `llvm-tools` component of the toolchain.

Without CMake, one compiler command is enough; see [Building the sample](docs/README.md#building-the-sample) and, for the C++ sample, [the C++ wrapper](docs/cpp.md#building).

## Versions and compatibility

- Releases follow [Semantic Versioning](https://semver.org/). Each release declares its ABI version in `vehiqlabs_VCI_ABI_MAJOR` and `vehiqlabs_VCI_ABI_MINOR` of its header and names it in the changelog entry of the release. A release that changes the ABI raises the ABI version; a release that only adds to the SDK keeps it, and a patch release never changes it.
- Before ABI 1.0 every minor ABI version may change the ABI. Release 1.0.0 of the SDK freezes it and declares ABI 1.0; from then on a new minor ABI version only adds to it.
- vehiqlabs software refuses a plug-in built for another ABI version: before ABI 1.0, host and plug-in must declare exactly the same ABI major and minor version. Each bus group also has a revision of its own; the details are in [Versions](docs/abi.md#versions).
- Every change is listed in [CHANGELOG.md](CHANGELOG.md).

## Licence

The interface headers, the sample plug-ins and the build files are licensed under the [Apache License 2.0](LICENSE). The documentation in `docs/` is published for reference and is not open source; its terms are in [`docs/LICENSE`](docs/LICENSE).

Names of standards and of other companies' products, such as SAE J2534, appear only to say what the SDK works with. vehiqlabs is not affiliated with or endorsed by ISO, SAE or any other body named here.

## Contact

To take part as a VCI maker, to receive the conformance kit, or to tell us about your device, write to [contact@vehiqlabs.com](mailto:contact@vehiqlabs.com).
