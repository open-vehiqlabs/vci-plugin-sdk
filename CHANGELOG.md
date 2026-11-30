# Changelog

Every change to the SDK is listed here. Releases follow [Semantic Versioning](https://semver.org/); before 1.0.0 the ABI may change between minor versions.

## 0.1.0 - 2026-11-30

The first public release, ABI 0.1.

- The interface: `vehiqlabs_vci.h` with the core (entry, devices, device values, identity, pin routing, channel waiting) and the bus groups CAN, UART, J1850 and Ethernet, each at revision 1.
- A sample plug-in in C11 with two simulated devices, a small pin multiplexer, CAN and a K-line, built as a plug-in and as a static library.
- The documentation: the interface, the bus groups, plug-in signatures and how the conformance kit checks a plug-in.
