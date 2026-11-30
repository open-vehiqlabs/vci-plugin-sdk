# vehiqlabs VCI plug-in SDK

This SDK lets the maker of a vehicle communication interface (VCI) write a driver, called a plug-in, that connects that hardware to vehiqlabs software. A plug-in is a compiled library (a DLL on Windows, a shared object on Linux and Android, a dynamic library on macOS, a static library on iOS) that exports one C function. Everything else is reached through a table of function pointers. The interface is plain C (C11), so a plug-in can be written in any language that can export a C function; for C++23 the SDK has a header-only wrapper.

A plug-in drives hardware only: it opens devices, sets up the physical layer of a bus, moves frames, characters and datagrams with hardware timestamps, executes timed line patterns, switches pins and reports facts such as battery voltage. It knows nothing about the diagnostic protocols that run above it.

A maker whose device already has an SAE J2534 driver does not need to write a plug-in: vehiqlabs can test and sign that driver for its maker instead, with the same signature and the same checks before loading as a plug-in, and it then runs with vehiqlabs software under the same maker terms.

## What is here

| Folder | Content | Licence |
| --- | --- | --- |
| `include/` | The interface: `vehiqlabs_vci.h` and the headers it includes, and the C++ wrapper `vehiqlabs_vci.hpp` | Apache-2.0 (`include/LICENSE`, `include/NOTICE`) |
| `sample/` | A sample plug-in in C11: two simulated devices with a small pin multiplexer, CAN and a K-line; in `sample/cpp/` a sample plug-in in C++23 with the same two devices and CAN only | Apache-2.0 (`sample/LICENSE`, `sample/NOTICE`) |
| `docs/` | This documentation, published for anyone to read | © vehiqlabs, published for reference, all rights reserved (`docs/LICENSE`) |

The conformance kit `vehiqlabs-vci-check` is not in this repository; see [Getting the kit](#getting-the-kit).

- [The interface](abi.md): loading, versions, the table, records, ownership, threading, results, timestamps and pin routing.
- [Bus groups](groups.md): the contract of each group of buses.
- [The C++ wrapper](cpp.md): how a plug-in is written in C++23 with `vehiqlabs_vci.hpp`.
- [Plug-in signatures](signature.md): how a released plug-in is signed.
- [The conformance kit](check.md): how to run `vehiqlabs-vci-check` and what each check means.

## Getting the kit

The conformance kit is free of charge for registered developers. A VCI maker registers as a developer and accepts the vehiqlabs developer agreement for VCI makers; the kit then comes as a built program through a private repository in the open-vehiqlabs GitHub organisation. The interface headers and the samples need no registration.

## Status

The version of the SDK carries its state; the compatibility policy is in [Versions](abi.md#versions) and the root README.

## Building the sample

The sample needs only a C11 compiler and the `include/` folder. On Linux or macOS:

```
cc -std=c11 -O2 -fPIC -shared -fvisibility=hidden -Iinclude sample/*.c -o example_vci.so -lpthread
```

On Windows with MinGW-w64 add `sample/vehiqlabs_vci_sample.def` and link statically; with MSVC compile the same files as C11 with `/std:c11`, link the C runtime statically with `/MT` and add the `.def` file. For a static build, as on iOS, define `vehiqlabs_VCI_STATIC`: the entry function then has the name given to `vehiqlabs_VCI_ENTRY` instead of `vehiqlabs_vci_entry`, so several plug-ins can be linked into one program. Name every other external symbol of a static plug-in with a prefix of its own.

Then run the kit on it with its second simulated device as partner:

```
vehiqlabs-vci-check ./example_vci.so --partner 2
```

The C++ sample builds as [the C++ wrapper](cpp.md#building) describes.
