# Changelog

Every change to the SDK is listed here; versions and compatibility are in the README.

## 0.2.0 - 2026-11-30

Adds a C++ wrapper; ABI 0.1, unchanged, so plug-ins and hosts built with 0.1.0 work with this release.

- `vehiqlabs_vci.hpp`, a header-only C++23 wrapper: a plug-in in C++ writes classes for its instance, devices and channels, and the wrapper fills the table from them. It checks when the plug-in compiles that the declared capabilities match the members of the classes, answers `UNSUPPORTED` for a function a module type lacks and turns every exception into `IO`.
- A sample plug-in in C++23 in `sample/cpp/` that uses the wrapper: the two simulated devices of the C sample with CAN only.
- Tests of the wrapper, run by CTest: one calls every function of a table, the others are plug-ins that must not compile.
- The documentation of the wrapper.
- The C sample fills its text fields without `strncpy` and links the C runtime statically with MSVC, so it builds with MSVC with warnings as errors; CI now builds it with MSVC as well.

## 0.1.0 - 2026-11-30

The first public release, ABI 0.1.

- The interface: `vehiqlabs_vci.h` with the core (entry, devices, device values, identity, pin routing, channel waiting) and the bus groups CAN, UART, J1850 and Ethernet, each at revision 1.
- A sample plug-in in C11 with two simulated devices, a small pin multiplexer, CAN and a K-line, built as a plug-in and as a static library.
- The documentation: the interface, the bus groups, plug-in signatures and how the conformance kit checks a plug-in.
