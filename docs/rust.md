# The Rust layer

The crate `vehiqlabs-vci` in `rust/vehiqlabs-vci/` lets a VCI maker write a plug-in in Rust. Its module `abi` is the interface of `vehiqlabs_vci.h` with the C names of its records, values, handles and table; the rest of the crate is a safe layer with Rust names. The plug-in implements a trait for its instance, one for its devices and traits for the channels of each bus group it drives, declares its capabilities, and the crate fills the table of [the interface](abi.md) from them. The exported entry and every function of the table stay that C interface: no Rust type, name or panic crosses it, and every contract of [the interface](abi.md) and of the [bus groups](groups.md) holds unchanged.

The crate needs Rust 1.85 or later (edition 2024) and nothing else. `rust-toolchain.toml` pins the toolchain that the CI of this repository uses, Rust 1.100.1, on Linux, Windows with MSVC and macOS; the CI also builds the crate and the sample with Rust 1.85. A plug-in needs no `unsafe` code: the Rust sample builds with `unsafe_code = "deny"`.

## An example

```rust
use vehiqlabs_vci::abi::{
	vehiqlabs_vci_can_event, vehiqlabs_vci_can_frame, vehiqlabs_vci_can_setup, vehiqlabs_vci_channel_info, vehiqlabs_vci_device_entry,
	vehiqlabs_vci_device_info, vehiqlabs_vci_host, vehiqlabs_vci_module_type, vehiqlabs_vci_route,
};
use vehiqlabs_vci::{CanChannel, CanDevice, Capabilities, Channel, Device, Events, Instance, Result};

struct Can;
struct Gadget;
struct Plugin;

impl Channel for Can {
	fn wait(&self, timeout_ns: u64) -> Result { todo!() }
	fn wake(&self) { todo!() }
}

impl CanChannel for Can {
	fn transmit(&self, frame: &vehiqlabs_vci_can_frame, driver_status: &mut u32) -> Result { todo!() }
	fn receive(&self, events: &mut Events<'_, vehiqlabs_vci_can_event>) -> Result { todo!() }
}

impl Device for Gadget {}

impl CanDevice for Gadget {
	type Channel = Can;
	fn can_check(&self, setup: &vehiqlabs_vci_can_setup) -> Result { todo!() }
	fn can_open(&mut self, setup: &vehiqlabs_vci_can_setup, info: &mut vehiqlabs_vci_channel_info) -> Result<Can> { todo!() }
}

impl Instance for Plugin {
	type Device = Gadget;
	const CAPABILITIES: Capabilities<Self> = Capabilities::new().can();

	fn open(host: &vehiqlabs_vci_host, config: &str) -> Result<Self> { todo!() }
	fn module_types(&self) -> Result<Vec<vehiqlabs_vci_module_type>> { todo!() }
	fn module_routes(&self, module_type: u32) -> Result<Vec<vehiqlabs_vci_route>> { todo!() }
	fn devices(&self) -> Result<Vec<vehiqlabs_vci_device_entry>> { todo!() }
	fn device_open(&mut self, key: u64, info: &mut vehiqlabs_vci_device_info) -> Result<Gadget> { todo!() }
}

vehiqlabs_vci::entry!(Plugin, example_entry);
```

`sample/rust/` is a complete plug-in written this way, `example_rust_vci`. It models the devices of the C++ sample with the same module types, routes, configuration option and lost device, and its files have the roles of the files of the other samples ([the samples](README.md#the-samples)).

## Traits

A trait method has the name of the function of the table it serves, without the prefix of the object it belongs to, as in [the C++ wrapper](cpp.md#members). The functions that check a setup or open a channel keep their group.

| Function of the table | Trait | Method |
| --- | --- | --- |
| the entry | `Instance` | `open(host, config)` |
| `close` | `Instance` | `close(self)`, by default `Ok(())`; the instance is then dropped |
| `module_types`, `module_routes`, `devices` | `Instance` | `module_types()`, `module_routes(module_type)`, `devices()` |
| `device_open` | `Instance` | `device_open(key, info)`, which returns `Instance::Device` |
| `device_close` | `Device` | `close(self)`, by default `Ok(())`; the device is then dropped |
| `device_reset` | `Reset` | `reset()` |
| `battery_voltage` | `Battery` | `battery_voltage()` |
| `set_programming_voltage`, `programming_voltage` | `ProgrammingVoltage` | `set_programming_voltage(pin, mode, millivolts)`, `programming_voltage()` |
| `ignition_state` | `Ignition` | `ignition_state(pin)` |
| `device_identity`, `device_sign` | `Identity`, `Sign` | `identity()`, `sign(challenge)` |
| `channel_close` | `Channel` | `close(self)`, by default `Ok(())`; the channel is then dropped |
| `channel_wait`, `channel_wake` | `Channel` | `wait(timeout_ns)`, `wake()` |
| `channel_flush` | `Flush` | `flush()` |
| `can_check`, `can_open` | `CanDevice` | `can_check(setup)`, `can_open(setup, info)`, which returns `CanDevice::Channel` |
| `can_running` | `CanRunning` | `can_running(setup)` |
| `can_transmit`, `can_receive` | `CanChannel` | `transmit(frame, driver_status)`, `receive(events)` |
| `can_accept`, `can_set_timing` | `CanFilter`, `CanRetime` | `accept(ids)`, `set_timing(nominal, data)` |
| `uart_check`, `uart_open` | `UartDevice` | `uart_check(setup)`, `uart_open(setup, info)` |
| `uart_send`, `uart_receive`, `uart_set_baud_rate` | `UartChannel`, `UartRetime` | `send(pattern, driver_status)`, `receive(events)`, `set_baud_rate(baud_rate)` |
| `j1850_check`, `j1850_open` | `J1850Device` | `j1850_check(setup)`, `j1850_open(setup, info)` |
| `j1850_transmit`, `j1850_receive`, `j1850_set_bit_rate` | `J1850Channel`, `J1850Retime` | `transmit(frame, driver_status)`, `receive(events)`, `set_bit_rate(bit_rate)` |
| `ethernet_open` | `EthernetDevice` | `ethernet_open(setup, info)` |
| `ethernet_state`, `ethernet_receive`, `ethernet_addresses`, `ip_open` | `EthernetChannel` | `state()`, `receive(events)`, `addresses()`, `ip_open(setup, info)`, which returns `EthernetChannel::Socket` |
| `set_ethernet_activation` | `EthernetActivation` | `set_activation(is_active)` |
| `ip_send`, `ip_receive` | `IpSocket` | `send(packet, driver_status)`, `receive(events)` |

- A method answers `vehiqlabs_vci::Result<T>`: `Ok` is `vehiqlabs_VCI_OK` with its value, and `Error` holds every other result of the interface, so no error is `vehiqlabs_VCI_OK`; it implements `std::error::Error`, and `Display` shows the name of its result.
- A listing answers a `Vec` of records; the crate writes at most the capacity the host gave and the total, as [listings](abi.md#listings) state. A receive method pushes events into `Events`, the host's array: `push` answers `false` when the array is full, and the crate gives the host the number of events pushed.
- An open method fills `info`, which starts all zero, and answers the object it opens. A sending method gets the host's `driver_status` as a `&mut u32` that starts at 0, and the crate writes it on every return. `can_running` gets the setup the host named and the host gets it back only on `Ok`. `set_activation` gets a `bool`; a value above 1 is `vehiqlabs_VCI_INVALID` without a call.
- Apart from `driver_status` and the events of a receive method, the crate writes a record, a value, a count or a handle to the host only when the method answers `Ok`. `push` writes each event into the host's array at once; when the method then answers an error or panics, the host gets no count, so it reads none of them.
- A record starts all zero with `ZERO`, such as `vehiqlabs_vci_route::ZERO`, also in a constant.

## Capabilities

`Instance::CAPABILITIES` declares the capabilities one by one, such as `Capabilities::new().can().can_retime()`, and the crate puts into the table the functions of exactly the declared bits. Each declaration needs the trait of its members: `.reset()` needs `Reset` on the device, `.can()` needs `CanDevice` on the device and `CanChannel` on its channel, `.can_retime()` needs `CanRetime` on the CAN channel, and so on; `.routing()`, `.can_fd()`, `.uart_five_baud()` and `.uart_auto_baud()` have no function. `vehiqlabs_VCI_CAP_FLUSH` concerns every channel, so it is declared once per group, `.can_flush()`, `.uart_flush()`, `.j1850_flush()` and `.ethernet_flush()`, which needs `Flush` on the Ethernet channel and on its socket; when one is declared, every declared group needs its own. `bits()` gives the declared bits.

A plug-in that breaks a rule does not compile, and the error says what is missing and what to add:

- a declaration whose trait is missing, such as `vehiqlabs_VCI_CAP_RESET is declared, so the device `Gadget` needs: impl Reset { fn reset(&mut self) -> Result }`;
- a feature without its group, such as `vehiqlabs_VCI_CAP_CAN_RETIME needs vehiqlabs_VCI_CAP_CAN: add .can()`, and `vehiqlabs_VCI_CAP_SIGN` without `.identity()`;
- a declared group without its flush while another group flushes, and a flush without its group;
- no bus group: `the capabilities declare no bus group: add .can(), .uart(), .j1850() or .ethernet()`.

`rust/vehiqlabs-vci/tests/rejected/` holds a plug-in for each kind of error with the message the compiler gives. A trait that is implemented without its declaration is not used: its functions stay out of the table.

`Device::capabilities()` gives the capabilities of the device's module type, by default every declared bit. For a function whose bit that device lacks, the crate answers `vehiqlabs_VCI_UNSUPPORTED` without calling the method and without judging the arguments, on the device and on its channels and sockets, as [results](abi.md#results) asks.

## Arguments

The crate answers `vehiqlabs_VCI_INVALID`, before it calls the method and after the capability check, for an argument that breaks a rule that holds on every device: a null pointer where the host passes a record, and for each record the unknown flags and values, the non-zero reserved fields and the rules [the bus groups](groups.md) state for it. They are the timings, bus, connector, termination and delay compensation of a CAN setup, a CAN data timing without CAN FD, the identifier, length, bit rate switch and bytes after the length of a CAN frame, the CAN identifiers to accept, the baud rate, bus, data bits, parity, stop bits and pull-up of a UART setup, the kind, length, characters after the length and 5 baud address of a pattern, a baud rate or bit rate of 0, the bus, bit rate and lines of a J1850 setup, the length of a J1850 frame, the Ethernet setup, the kind of a socket and the family of its remote, which only a datagram socket may leave 0, the length, the family of the remote, which only a stream socket may leave 0, and the bytes after the length of a packet, and a programming mode with a voltage that does not fit it. So a method gets only arguments that are valid on some device, and an `Error::Unsupported` it answers comes after these. What depends on the device or the channel stays with the method, which answers it before anything it cannot run: a setup that names no route, a pin outside the module type's pins, a frame on a listen-only channel or with the wake-up flag off single-wire CAN, a data timing on a classic channel, a character above the channel's data bits.

## Handles, threads and panics

- The instance handle and a device handle point to the object, boxed by the crate. A channel handle points to an object of the crate that owns the channel and keeps the capabilities of the device it was opened on; an IP socket keeps those of its Ethernet channel. A handle of another group than the function's, such as an IP socket passed to `can_transmit`, is `vehiqlabs_VCI_INVALID`.
- The host serialises its instance calls ([threading](abi.md#threading)), so the instance and device methods that change their object take `&mut self`. The reader, the writer and the waker of a channel call it at the same time, so every channel method takes `&self` and a channel type is `Send + Sync`; it keeps its state behind a lock, as the sample does. The crate adds no lock and no state shared between calls.
- A panic never leaves a function of the table: the crate catches it, drops its payload, also a payload that panics as it is dropped, and answers `vehiqlabs_VCI_IO`, because the interface defines no code of its own for a failure inside a plug-in; a panic in `wake()` is dropped, because `channel_wake` returns nothing. The object of a close is dropped also when its `close` panics. This needs the default `panic = "unwind"`; with `panic = "abort"` a panic ends the host's process.

## Text fields

`Text` holds the text of a 64-byte field: 1 to 63 printable ASCII characters without the apostrophe. `Text::new` checks a text in a constant, which does not compile for a text that breaks the rule (`a text holds 1 to 63 printable ASCII characters without apostrophe`); `Text::of` checks a text at run time and gives `None` for one that breaks the rule. `write` fills a field with the text, its NUL and zeros after it. The firmware name, the one text that may be empty, stays all zero when it is not written.

## Building

The crate type of a plug-in is `cdylib`. A plug-in links the C runtime statically: with MSVC set `-C target-feature=+crt-static`, as `.cargo/config.toml` of this repository does for every MSVC target. The Rust sample builds and runs the contract test with:

```
cargo build --release --manifest-path sample/rust/Cargo.toml
./contract sample/rust/target/release/libexample_rust_vci.so --partner 2
```

| System | Target | Library |
| --- | --- | --- |
| Linux | `x86_64-unknown-linux-gnu` and others | `libexample_rust_vci.so` |
| Windows | `x86_64-pc-windows-msvc` | `example_rust_vci.dll`, which exports the plain name `vehiqlabs_vci_entry` |
| macOS | `aarch64-apple-darwin`, `x86_64-apple-darwin` | `libexample_rust_vci.dylib` |
| Android | `aarch64-linux-android` and others, linked with the NDK | `libexample_rust_vci.so` |
| iOS | `aarch64-apple-ios` | `libexample_rust_vci.a` with `cargo rustc --release --features static --crate-type staticlib` |

The feature `static` of the crate makes `entry!` define the entry under the name it is given, here `example_rust_vci_entry`, instead of `vehiqlabs_vci_entry`, as `vehiqlabs_VCI_STATIC` does in C. A plug-in in Rust exports one symbol, `vehiqlabs_vci_entry`, and depends on no library outside the operating system. On Linux it needs `libgcc_s.so.1` besides the C library and its loader, because the Rust standard library unwinds through it and stable Rust cannot link it statically into a `cdylib`; every Linux system with the GNU C library has it. With MSVC it imports only from `KERNEL32.dll`, `ntdll.dll` and `api-ms-win-core-synch-l1-2-0.dll`, which are part of Windows and which the Rust standard library uses for its locks and its output; a C or C++ plug-in imports from `KERNEL32.dll` alone.

The CI of this repository checks the libraries a plug-in needs on Linux and Windows, checks the format with `cargo fmt --check`, runs `cargo clippy --all-targets -- -D warnings` with the pedantic lints, the tests of the crate, which compare every record, value and table slot with the C headers by compiling a C program generated from them, call every function of a table and compile each plug-in of `tests/rejected/` for its message, the contract test and the sample test against the Rust sample, full coverage of the lines, functions and regions of the crate and of the sample with `cargo llvm-cov`, and the tests of the crate under Miri.
