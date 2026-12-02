# vehiqlabs VCI plug-in SDK

This SDK lets the maker of a vehicle communication interface (VCI) write a driver, called a plug-in, that connects that hardware to vehiqlabs software. A plug-in is a compiled library (a DLL on Windows, a shared object on Linux and Android, a dynamic library on macOS, a static library on iOS) that exports one C function. Everything else is reached through a table of function pointers. The interface is plain C (C11), so a plug-in can be written in any language that can export a C function; for C++23 the SDK has a header-only wrapper, and for Rust a crate.

A plug-in drives hardware only: it opens devices, sets up the physical layer of a bus, moves frames, characters and datagrams with hardware timestamps, executes timed line patterns, switches pins and reports facts such as battery voltage. It knows nothing about the diagnostic protocols that run above it.

A maker whose device already has an SAE J2534 driver does not need to write a plug-in: vehiqlabs can test and sign that driver for its maker instead, with the same signature and the same checks before loading as a plug-in, and it then runs with vehiqlabs software under the same maker terms.

The files of the SDK and their licences are listed in [the README of the repository](../README.md#what-is-here). The conformance kit `vehiqlabs-vci-check` is not in this repository; see [Getting the kit](#getting-the-kit).

- [Quick start](quickstart.md): from nothing to a plug-in that loads, starting from a sample.
- [The interface](abi.md): loading, versions, names, the table, records, ownership, threading, results, timestamps and pin routing.
- [Bus groups](groups.md): the contract of each group of buses.
- [The C++ wrapper](cpp.md): how a plug-in is written in C++23 with `vehiqlabs_vci.hpp`.
- [The Rust layer](rust.md): how a plug-in is written in Rust with the crate `vehiqlabs-vci`.
- [Plug-in signatures](signature.md): how a released plug-in is signed.
- [The conformance kit](check.md): how to run `vehiqlabs-vci-check` and what each check means.

## Getting the kit

The conformance kit is free of charge for registered developers. A VCI maker registers as a developer and accepts the vehiqlabs developer agreement for VCI makers; the kit then comes as a built program through a private repository in the open-vehiqlabs GitHub organisation. The interface headers and the samples need no registration.

## The samples

Three sample plug-ins simulate the same two devices, wired to each other: `example_vci` in C11 in `sample/`, `example_cpp_vci` in C++23 on the wrapper in `sample/cpp/` and `example_rust_vci` in Rust on the crate in `sample/rust/`. The facts they share, the names, pins, rates, queue size, timing and release of the simulated devices, are stated once in `sample/example_devices.h`; the Rust sample turns them into constants of the same names in its `build.rs`. They have the same files with the same roles: a header, the module types, routes, devices and entry (`example_vci.c`, `example_cpp_vci.cpp`, `example_rust_vci.rs`, which in Rust is the header too), the event queue with waiting and waking (`channel.c`, `channel.cpp`, `channel.rs`) and CAN (`can.c`, `can.cpp`, `can.rs`); the C sample also has the K-line (`uart.c`) and its lock (`lock.c`), and the C++ sample keeps its event queue in `event_queue.hpp` and the CAN checks that need none of its facts in `can_checks.hpp`, both of which the two-port test plug-in uses too.

The first device is of a full module type and the second of a basic one, which lacks some capabilities, so its functions for them answer `vehiqlabs_VCI_UNSUPPORTED`:

| Sample | Full module type | Basic module type lacks | Buses and routes | Also shows |
| --- | --- | --- | --- | --- |
| `example_vci` | `Example_Loopback` | `vehiqlabs_VCI_CAP_IDENTITY`, `vehiqlabs_VCI_CAP_CAN_RETIME`, `vehiqlabs_VCI_CAP_UART_FIVE_BAUD`, `vehiqlabs_VCI_CAP_UART_RETIME` | CAN with CAN FD on two routes of one controller, the K-line | an identity, `vehiqlabs_VCI_CAP_ROUTING` |
| `example_cpp_vci` | `Example_Can` | `vehiqlabs_VCI_CAP_CAN_RETIME` | classic CAN on one route | `capabilities()` of the wrapper, a lost device |
| `example_rust_vci` | `Example_Can` | `vehiqlabs_VCI_CAP_CAN_RETIME` | classic CAN on one route | `capabilities()` of the crate, a lost device, no `unsafe` code |

All allow one instance at a time and answer a second entry with `vehiqlabs_VCI_IN_USE`. The configuration text of `example_cpp_vci` and `example_rust_vci` may be `unplug-after=<n>`: after n frames on the bus both devices are gone, as if their cable was pulled, and their channels report `vehiqlabs_VCI_FAULT_LOST`.

Two host tests load a plug-in through its entry as the host does, and CTest runs both against every sample:

- The contract test, `tests/contract.cpp` with the `tests/contract_*.cpp` beside it, checks only what [the interface](abi.md) and [the bus groups](groups.md) promise. It learns the module types, routes, devices, capabilities and rates from the plug-in itself, so it runs against any plug-in, and it stops at the first step that fails. [The quick start](quickstart.md#5-check) shows how to run it against a plug-in of your own.
- The sample test, `tests/samples.cpp` with the `tests/samples_*.cpp` beside it, checks what the samples chose where the contract leaves the choice to the plug-in, from the facts in `sample/example_devices.h`: their names, keys, pins and rates, which valid setups run, that a frame nobody acknowledges first gives a bus fault and then comes back as given up, that a listen-only partner hears that bus fault, that a sender answers `vehiqlabs_VCI_BUSY` while its queue lacks room for the two events a frame can add, that a partner whose queue is full gets a bus fault with `driver_status` 1 after it, that one instance runs at a time, and the unplug option of the C++ and Rust samples. A plug-in of your own need not do any of this.

## Building the sample

The C sample needs only a C11 compiler and the `include/` folder. On Linux or macOS:

```
cc -std=c11 -O2 -fPIC -shared -fvisibility=hidden -Iinclude sample/*.c -o example_vci.so -lpthread
```

On Windows with MinGW-w64 link statically; with MSVC compile the same files as C11 with `/std:c11` and link the C runtime statically with `/MT`. For 32-bit x86 Windows also add `sample/exports.def` ([entry and loading](abi.md#entry-and-loading)). For a static build, as on iOS, define `vehiqlabs_VCI_STATIC`: the entry function then has the name given to `vehiqlabs_VCI_ENTRY`, here `example_vci_entry`, instead of `vehiqlabs_vci_entry`, so several plug-ins can be linked into one program. Name every other external symbol of a static plug-in with a prefix of its own, as the sample does with `example_`.

Then build the contract test and run it on the sample, with the second simulated device as partner:

```
c++ -std=c++23 -Iinclude tests/contract*.cpp -o contract -ldl -pthread
./contract ./example_vci.so --partner 2
```

The C++ sample builds as [the C++ wrapper](cpp.md#building) describes. [The conformance kit](check.md) checks more of the contract; it is for registered developers, see [getting the kit](#getting-the-kit).
