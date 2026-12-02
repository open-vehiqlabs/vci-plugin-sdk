# Quick start

This page takes a VCI maker from nothing to a plug-in that loads, in five steps. It starts from a sample, because a sample already does everything the interface asks for; the work is to replace its simulated hardware with yours.

## 1. Pick a sample and copy it

Copy the files of one sample into one folder of your own, here `yours/`, and keep `include/` as it is:

| You write | Copy into `yours/` |
| --- | --- |
| C11 | `sample/example_devices.h`, `sample/example_vci.h`, `sample/example_vci.c`, `sample/channel.c`, `sample/lock.c`, `sample/can.c`, `sample/uart.c` and `sample/exports.def` |
| C++23 | `sample/example_devices.h`, `sample/cpp/can_checks.hpp`, `sample/cpp/event_queue.hpp`, `sample/cpp/example_cpp_vci.hpp`, `sample/cpp/example_cpp_vci.cpp`, `sample/cpp/channel.cpp`, `sample/cpp/can.cpp` and `sample/exports.def` |
| Rust | `sample/example_devices.h`, `sample/rust/Cargo.toml`, `sample/rust/build.rs`, `sample/rust/example_rust_vci.rs`, `sample/rust/channel.rs` and `sample/rust/can.rs` |

For Rust, also set the path of `vehiqlabs-vci` in `yours/Cargo.toml` to the crate in `rust/vehiqlabs-vci`, seen from `yours/`: `path = "../rust/vehiqlabs-vci"`.

`example_devices.h` holds the facts of the simulated devices: names, pins, rates and the size of the event queue. Replace them with the facts of your hardware; nothing else needs the file, and the contract test of step 5 learns those facts from your plug-in. To drop a bus from the C sample, remove its file (`can.c` or `uart.c`), its call of `example_fill_can` or `example_fill_uart`, its routes and its capability bits. [Modelling common devices](abi.md#modelling-common-devices) shows the routes of a CAN adapter with one or two ports and of a K-line.

The files have the same roles in every language: the header declares what the files share, `example_vci.c` or `example_cpp_vci.cpp` lists the module types, routes and devices and holds the entry, `channel.c` or `channel.cpp` holds the event queue, waiting and waking (the C++ sample keeps its queue in `event_queue.hpp` and the CAN checks that need none of its facts in `can_checks.hpp`), and `can.c` or `can.cpp` checks setups and frames and moves them. The Rust sample has the same roles in `example_rust_vci.rs`, `channel.rs` and `can.rs`, and its `build.rs` turns `example_devices.h` into Rust constants of the same names.

## 2. Rename

Replace the prefix `example_` and `EXAMPLE_` with one of your own in every name, the entry `example_vci_entry`, `example_cpp_vci_entry` or `example_rust_vci_entry` and the Rust crate `example_rust_vci` included, and the vendor `Example` with your company's name. Names that start with `vehiqlabs_` belong to the interface and stay. A module type is named `<Vendor>_<Model>`.

## 3. Replace the simulation

Each function of the table has one job; [the interface](abi.md) and [the bus groups](groups.md) state it completely. In the order the host calls them:

| Function | First thing it must do |
| --- | --- |
| the entry | refuse a null or too short host record or table with `vehiqlabs_VCI_INVALID` and another ABI version with `vehiqlabs_VCI_UNSUPPORTED`, then fill the table |
| `module_types`, `module_routes`, `devices` | list what the hardware is and where its controllers reach the connector; report the total even when the array is shorter |
| `device_open`, `device_close` | open the USB, network or serial connection to one device, close it |
| `can_check`, `can_open` | answer `vehiqlabs_VCI_INVALID` for a setup that breaks the contract, `vehiqlabs_VCI_UNSUPPORTED` for one the hardware cannot run, such as a rate it cannot set, then switch the pins and start the controller |
| `can_transmit` | hand the frame to the hardware, write its status word to `driver_status` (0 when it has none) and answer `vehiqlabs_VCI_BUSY` when the hardware or the event queue has no room for everything the frame can produce |
| `can_receive`, `channel_wait`, `channel_wake` | give the events the hardware reported, each with the hardware's timestamp, and let a waiting thread sleep until one is ready |
| `channel_close` | stop the controller and release the pins |

A function that the hardware of a module type cannot do answers `vehiqlabs_VCI_UNSUPPORTED`; the samples show this with their second, basic module type. When the device is gone, its channels report `vehiqlabs_VCI_FAULT_LOST`; the C++ sample shows this.

## 4. Build

With CMake, add this repository with `add_subdirectory`, link your plug-in, a `MODULE` library, to `vehiqlabs::vci`, and build. Without CMake, on Linux:

```
cc -std=c11 -O2 -fPIC -shared -fvisibility=hidden -Iinclude yours/*.c -o yours_vci.so -lpthread
c++ -std=c++23 -O2 -fPIC -shared -fvisibility=hidden -Iinclude yours/*.cpp -o yours_vci.so -static-libstdc++ -static-libgcc -Wl,--exclude-libs,ALL -lpthread
```

For Rust, `cargo build --release --manifest-path yours/Cargo.toml` builds `yours/target/release/libyours_rust_vci.so`. On macOS use the same commands with `.dylib`. On Windows with MinGW-w64 add `-static`; with MSVC compile with `/std:c11` or `/std:c++latest` and link the runtime statically with `/MT`, or for Rust with `-C target-feature=+crt-static`, which `.cargo/config.toml` of this repository sets ([the Rust layer](rust.md#building)). `vehiqlabs_VCI_ENTRY` already exports the entry under its plain name; only a plug-in for 32-bit x86 Windows also needs your copy of `exports.def` ([entry and loading](abi.md#entry-and-loading)). A plug-in exports one symbol, `vehiqlabs_vci_entry`, and depends on no library outside the operating system; a Rust plug-in on Linux also needs `libgcc_s.so.1`, which every Linux system with the GNU C library has ([the Rust layer](rust.md#building)).

## 5. Check

The contract test in `tests/contract.cpp` and the `tests/contract_*.cpp` beside it is a host that loads a plug-in through its entry and checks what [the interface](abi.md) and [the bus groups](groups.md) promise. It learns the module types, routes, devices, capabilities and rates from the plug-in, so you change nothing in it. Build it once and run it against your library:

```
c++ -std=c++23 -Iinclude tests/contract*.cpp -o contract -ldl -pthread
./contract ./yours_vci.so
./contract yours/target/release/libyours_rust_vci.so
```

The second line runs it against the Rust plug-in. With MSVC: `cl /std:c++latest /EHsc /Iinclude tests\contract*.cpp /Fecontract.exe`. Its options:

| Option | Meaning |
| --- | --- |
| `--device <key>` | the device to test; default: the first available one |
| `--partner <key>` | another device of the plug-in, wired to the tested one on the same pins |
| `--partner-controller <n>` | a controller of the tested device wired to another of its controllers on the same bus, such as the second port of a two-port adapter looped to the first; that controller is then never the tested one |
| `--acknowledged` | another node on the bus acknowledges every frame, so no frame is given up |
| `--config <text>` | the configuration text passed to the plug-in |

Without a partner it checks everything but the frames and characters that travel between two channels; name a partner when your bench wires one. It waits for an event at most the delivery latency the channel declares plus the time the frames or characters take on the bus, at least 1 s and at most 10 s, and retries a send that answers `vehiqlabs_VCI_BUSY` for as long, reading the events of the sender in between. It prints `PASS` or `SKIP` for each step and `FAIL` for each broken rule, stops at the first step that fails and exits with 0 when every step passed, 1 when one failed and 2 when the plug-in does not load or an option is wrong. The samples' own choices, which `tests/samples*.cpp` checks, are not rules for your plug-in ([the samples](README.md#the-samples)).

Then, as a registered developer, run [the conformance kit](check.md), which checks the rest of the contract, on a bench, and send the plug-in for [signing](signature.md).
