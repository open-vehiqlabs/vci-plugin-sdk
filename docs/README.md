# vehiqlabs VCI plug-in SDK

This SDK lets the maker of a vehicle communication interface (VCI) write a driver, called a plug-in, that connects that hardware to vehiqlabs software. A plug-in is a compiled library (a DLL on Windows, a shared object on Linux and Android, a dynamic library on macOS, a static library on iOS) that exports one C function. Everything else is reached through a table of function pointers. The interface is plain C (C11), so a plug-in can be written in any language that can export a C function; for C++23 the SDK has a header-only wrapper.

A plug-in drives hardware only: it opens devices, sets up the physical layer of a bus, moves frames, characters and datagrams with hardware timestamps, executes timed line patterns, switches pins and reports facts such as battery voltage. It knows nothing about the diagnostic protocols that run above it.

A maker whose device already has an SAE J2534 driver does not need to write a plug-in: vehiqlabs can test and sign that driver for its maker instead, with the same signature and the same checks before loading as a plug-in, and it then runs with vehiqlabs software under the same maker terms.

The files of the SDK and their licences are listed in [the README of the repository](../README.md#what-is-here). The conformance kit `vehiqlabs-vci-check` is not in this repository; see [Getting the kit](#getting-the-kit).

- [Quick start](quickstart.md): from nothing to a plug-in that loads, starting from a sample.
- [The interface](abi.md): loading, versions, names, the table, records, ownership, threading, results, timestamps and pin routing.
- [Bus groups](groups.md): the contract of each group of buses.
- [The C++ wrapper](cpp.md): how a plug-in is written in C++23 with `vehiqlabs_vci.hpp`.
- [Plug-in signatures](signature.md): how a released plug-in is signed.
- [The conformance kit](check.md): how to run `vehiqlabs-vci-check` and what each check means.

## Getting the kit

The conformance kit is free of charge for registered developers. A VCI maker registers as a developer and accepts the vehiqlabs developer agreement for VCI makers; the kit then comes as a built program through a private repository in the open-vehiqlabs GitHub organisation. The interface headers and the samples need no registration.

## The samples

Two sample plug-ins simulate the same two devices, wired to each other: `example_vci` in C11 in `sample/` and `example_cpp_vci` in C++23 on the wrapper in `sample/cpp/`. The facts they share, the names, pins, rates, queue size, timing and release of the simulated devices, are stated once in `sample/example_devices.h`. Both have the same files with the same roles: a header, the module types, routes, devices and entry (`example_vci.c`, `example_cpp_vci.cpp`), the event queue with waiting and waking (`channel.c`, `channel.cpp`) and CAN (`can.c`, `can.cpp`); the C sample also has the K-line (`uart.c`) and its lock (`lock.c`).

The first device is of a full module type and the second of a basic one, which lacks some capabilities, so its functions for them answer `vehiqlabs_VCI_UNSUPPORTED`:

| Sample | Full module type | Basic module type lacks | Buses and routes | Also shows |
| --- | --- | --- | --- | --- |
| `example_vci` | `Example_Loopback` | `vehiqlabs_VCI_CAP_IDENTITY`, `vehiqlabs_VCI_CAP_CAN_RETIME`, `vehiqlabs_VCI_CAP_UART_RETIME` | CAN with CAN FD on two routes, the K-line | an identity, one instance at a time |
| `example_cpp_vci` | `Example_Can` | `vehiqlabs_VCI_CAP_CAN_RETIME` | classic CAN on one route | `capabilities()` of the wrapper, a lost device |

The configuration text of `example_cpp_vci` may be `unplug-after=<n>`: after n frames on the bus both devices are gone, as if their cable was pulled, and their channels report `vehiqlabs_VCI_FAULT_LOST`.

`tests/samples.cpp` with the `tests/samples_*.cpp` beside it is one host test for every sample: it loads a sample plug-in through its entry and checks every path the plug-in declares, driven by a row per sample in its table `samples`. CTest runs it for both samples.

## Building the sample

The C sample needs only a C11 compiler and the `include/` folder. On Linux or macOS:

```
cc -std=c11 -O2 -fPIC -shared -fvisibility=hidden -Iinclude sample/*.c -o example_vci.so -lpthread
```

On Windows with MinGW-w64 add `sample/exports.def` and link statically; with MSVC compile the same files as C11 with `/std:c11`, link the C runtime statically with `/MT` and add the `.def` file. For a static build, as on iOS, define `vehiqlabs_VCI_STATIC`: the entry function then has the name given to `vehiqlabs_VCI_ENTRY`, here `example_vci_entry`, instead of `vehiqlabs_vci_entry`, so several plug-ins can be linked into one program. Name every other external symbol of a static plug-in with a prefix of its own, as the sample does with `example_`.

Then run the kit on it with its second simulated device as partner:

```
vehiqlabs-vci-check ./example_vci.so --partner 2
```

The C++ sample builds as [the C++ wrapper](cpp.md#building) describes.
