# vehiqlabs VCI plug-in SDK

The vehiqlabs VCI plug-in SDK lets the maker of a vehicle communication interface (VCI) write a small driver, called a plug-in, so that the device works with vehiqlabs software. The plug-in drives the hardware; vehiqlabs software provides everything above it.

A plug-in is a compiled library (a DLL on Windows, a shared object on Linux and Android, a dynamic library on macOS, a static library on iOS) that exports one C function. The interface is plain C (C11), so a plug-in can be written in any language that can export a C function. For C++23 the SDK has a header-only wrapper.

The documentation is in [`docs/`](docs/README.md) and on [vehiqlabs.com/sdk](https://vehiqlabs.com/sdk/).

## What is here

| Path | Content | Licence |
| --- | --- | --- |
| `include/` | The interface: `vehiqlabs_vci.h` and the headers it includes | Apache-2.0 (`include/LICENSE`, `include/NOTICE`) |
| `include/vehiqlabs_vci.hpp` | The header-only C++23 wrapper: a plug-in in C++ writes classes and the wrapper fills the table from them | Apache-2.0 (`include/LICENSE`, `include/NOTICE`) |
| `sample/` | `example_vci`, a sample plug-in in C11: two simulated devices of two module types, wired to each other, with a small pin multiplexer, CAN with two routes and CAN FD, a K-line and an identity | Apache-2.0 (`sample/LICENSE`, `sample/NOTICE`) |
| `sample/cpp/` | `example_cpp_vci`, a sample plug-in in C++23 that uses the wrapper: two simulated devices of two module types, wired to each other on one CAN route, that can be unplugged through the configuration text | Apache-2.0 (`sample/LICENSE`, `sample/NOTICE`) |
| `tests/` | Tests of the C++ wrapper and a host that loads and checks both sample plug-ins | Apache-2.0 (`LICENSE`, `NOTICE`) |
| `docs/` | The SDK documentation: the interface, the bus groups, the C++ wrapper, plug-in signatures and how the conformance kit checks a plug-in | © vehiqlabs, published for reference, all rights reserved (`docs/LICENSE`) |
| `CMakeLists.txt` | The build of the sample plug-ins and the tests | Apache-2.0 (`LICENSE`, `NOTICE`) |

The conformance kit `vehiqlabs-vci-check`, which loads a plug-in and checks it against the interface, is not in this repository. It is free of charge for registered developers; see [the conformance kit](docs/check.md).

## Building the samples

With CMake 3.24 or later, a C11 compiler and, for the C++ sample, a C++23 compiler ([the C++ wrapper](docs/cpp.md) names them):

```
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release
```

This builds the plug-in `example_vci` (`.so`, `.dll` or `.dylib`), the static library `example_vci_static`, the C++ plug-in `example_cpp_vci`, the tests of the C++ wrapper and the test of the samples, which `ctest` runs. `--config Release` and `-C Release` choose the configuration of a generator that holds several, such as Visual Studio, and change nothing with one that holds one. Add `-DCMAKE_COMPILE_WARNING_AS_ERROR=ON` to treat warnings as errors, as the CI does. To use the interface from another CMake project, add this repository with `add_subdirectory` and link the target `vehiqlabs::vci`. The options `VEHIQLABS_VCI_SAMPLE` (the C sample) and `VEHIQLABS_VCI_CPP_SAMPLE` (the C++ sample and the tests) are on when this repository is the top-level project and off when it is added to another one.

Without CMake, one compiler command is enough; see [the C sample](docs/README.md#the-c-sample) and, for the C++ sample, [the C++ wrapper](docs/cpp.md#building).

## Versions and compatibility

- Releases follow [Semantic Versioning](https://semver.org/). Each release declares its ABI version in `vehiqlabs_VCI_ABI_MAJOR` and `vehiqlabs_VCI_ABI_MINOR` of its header and names it in the changelog entry of the release. A release that changes the ABI raises the ABI version; a release that only adds to the SDK keeps it, and a patch release never changes it.
- Before ABI 1.0 every minor ABI version may change the ABI. Release 1.0.0 of the SDK freezes it and declares ABI 1.0; from then on a new minor ABI version only adds to it.
- vehiqlabs software refuses a plug-in built for another ABI version: before ABI 1.0, host and plug-in must declare exactly the same ABI major and minor version. Each bus group also has a revision of its own; the details are in [Versions](docs/abi.md#versions).
- Every change is listed in [CHANGELOG.md](CHANGELOG.md).

## Licence

The interface headers, the sample plug-in and the build files are licensed under the [Apache License 2.0](LICENSE). The documentation in `docs/` is published for reference and is not open source; its terms are in [`docs/LICENSE`](docs/LICENSE).

Names of standards and of other companies' products, such as SAE J2534, appear only to say what the SDK works with. vehiqlabs is not affiliated with or endorsed by ISO, SAE or any other body named here.

## Contact

To take part as a VCI maker, to receive the conformance kit, or to tell us about your device, write to [contact@vehiqlabs.com](mailto:contact@vehiqlabs.com).
