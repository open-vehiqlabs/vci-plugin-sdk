# Changelog

Every change to the SDK is listed here; versions and compatibility are in the README.

## 0.4.3 - 2026-12-02

Corrects the licence statement of the documentation and the iOS check of the CI; ABI 0.1, unchanged, and no change to the headers, the wrapper, the crate or the samples.

- `docs/LICENSE` now names the C++ wrapper and the Rust crate among the parts licensed under the Apache License 2.0, as their own licence files already state.
- The CI step that builds the Rust sample as a static library for iOS reads the symbols of the library even when `nm` reports a member that is no object file, and says so when the library was not built.

## 0.4.2 - 2026-12-02

Runs the macOS jobs of the CI on the Intel runner macos-15-intel, since the hosted macOS arm64 runners took no job; ABI 0.1, unchanged, and no change to the headers, the wrapper, the crate or the samples.

## 0.4.1 - 2026-12-02

Runs the macOS jobs of the CI on macOS 26 instead of macOS 15, whose hosted runners no longer took the jobs; ABI 0.1, unchanged, and no change to the headers, the wrapper, the crate or the samples.

## 0.4.0 - 2026-12-02

Adds a Rust layer and a sample plug-in in Rust; ABI 0.1, unchanged, so plug-ins and hosts built with 0.1.0, 0.2.0 or 0.3.0 work with this release.

- `rust/vehiqlabs-vci/`, the crate `vehiqlabs-vci`, which needs Rust 1.85 or later and is not published to a registry ([the Rust layer](docs/rust.md)):
  - its module `abi` is the interface of `vehiqlabs_vci.h` under its C names: every record with `#[repr(C)]` and its fields, every value, the handles, the host record and the table. A test generates a C program from the records, values and table slots of the crate, compiles it against the headers and so compares the size, alignment, offsets and types of every field, every value, every slot of the table and `vehiqlabs_VCI_ABI_COMPATIBLE` with the headers; another checks that the headers declare no record and no value the crate lacks;
  - its safe layer has a trait for the instance, one for the devices and traits for each bus group and feature, such as `CanDevice`, `CanChannel` and `CanRetime`. A plug-in declares its capabilities one by one, such as `Capabilities::new().can().can_retime()`, and the crate puts the functions of exactly those bits into the table. A declaration without the trait of its members, a feature without its group, a group without its flush when another flushes and a plug-in without a bus group do not compile, each with a message that names what to add;
  - the crate answers `vehiqlabs_VCI_UNSUPPORTED` for a function whose bit the device's module type lacks before it judges an argument, and `vehiqlabs_VCI_INVALID` for an argument that breaks a rule that holds on every device before it calls the method, so a method answers `vehiqlabs_VCI_UNSUPPORTED` only for valid arguments;
  - an error is never `vehiqlabs_VCI_OK`, a panic becomes `vehiqlabs_VCI_IO` and never leaves a function of the table, also when its payload panics as it is dropped, `Error` implements `Display` and `std::error::Error`, a handle of another group is `vehiqlabs_VCI_INVALID` also when two groups share one channel type, and `entry!` exports the entry, or with the feature `static` defines it under the name it is given, as `vehiqlabs_VCI_STATIC` does in C. A plug-in needs no `unsafe` code.
- `sample/rust/`, the plug-in `example_rust_vci` in Rust on the crate. It models the devices of the C++ sample, `Example_Can` and `Example_Can_Basic` with classic CAN on one route, the configuration `unplug-after=<n>` and one instance at a time, in the files `example_rust_vci.rs`, `channel.rs` and `can.rs`, which have the roles of the files of the other samples. Its `build.rs` turns `sample/example_devices.h` into Rust constants of the same names, so the facts stay in one file, and stops with the line of any definition but the include guard that it cannot turn into a constant. It builds as a `cdylib` with the C runtime linked statically with MSVC (`.cargo/config.toml`) and, for iOS, as a static library.
- Tests: the CMake option `vehiqlabs_VCI_RUST_SAMPLE` (off) builds the Rust sample with cargo, and CTest runs the contract test against it as `example_rust_vci_contract` and, on its basic device, `example_rust_vci_contract_basic`, and the sample test as `example_rust_vci_sample`, which knows the Rust sample. The tests of the crate call every function of a table, also with null pointers, handles of another group, panics and arguments that break a rule, and compile each plug-in of `rust/vehiqlabs-vci/tests/rejected/` for its message.
- CI:
  - a new job `rust` on Linux, Windows with MSVC and macOS with the toolchain of `rust-toolchain.toml`, Rust 1.100.1: `cargo fmt --check`, `cargo clippy --all-targets -- -D warnings` with the pedantic lints, the tests of the crate, the contract test and the sample test against the Rust sample, and its exports: one symbol, `vehiqlabs_vci_entry`, on Linux no library but `libgcc_s.so.1` and the C library, which the Rust standard library needs and every Linux system with the GNU C library has, and with MSVC no import but `KERNEL32.dll`, `ntdll.dll` and `api-ms-win-core-synch-l1-2-0.dll`, which are part of Windows. It also builds the sample for Android and as a static library for iOS;
  - a new job `rust-checks` builds and tests with Rust 1.85, requires every line, function and region of the crate and of the Rust sample to run (`tools/rust-coverage.sh`), runs the tests of the crate under Miri and checks that the Rust sample does not build when `example_devices.h` holds a definition it cannot turn into a constant;
  - the quick start is also followed with the Rust sample, and the version check also checks the versions in the two `Cargo.toml` files;
  - the macOS jobs may wait up to 60 minutes for a hosted runner.
- Documentation: [the Rust layer](docs/rust.md) maps every function of the table to its trait and method and states the handles, errors, panics, the rules the crate checks and how to build per system; the quick start, the READMEs and [the samples](docs/README.md#the-samples) name the Rust sample next to the others.

## 0.3.0 - 2026-12-02

Makes the interface, the samples and the documentation easier to read; ABI 0.1, unchanged. Every record keeps its layout and every value its number, so plug-ins and hosts built with 0.1.0 or 0.2.0 work with this release. The renames below change the source: a plug-in that moves to 0.3.0 uses the new names.

- Every value names its group and its kind: a bit of a `flags` field carries the name of its record's type and `FLAG_`, an event kind `EVENT_`, and a value that belongs to one group carries the name of the group and is in the header of the group. [Names](docs/abi.md#names) states the rule and its two exceptions. The values of the core records moved from `vehiqlabs_vci_base.h` to `vehiqlabs_vci_core.h`, next to their records (the pin roles, `vehiqlabs_VCI_ROUTE_PINS`, the supplies, `vehiqlabs_VCI_TEXT_SIZE`, the flags of the device entry, identity and channel information, the key algorithms, `vehiqlabs_VCI_SIGN_CONTEXT` and the time sources), and the values that only arguments of the table use moved to `vehiqlabs_vci.h` (`vehiqlabs_VCI_CONFIG_SIZE`, the ignition states, the programming voltage modes and `vehiqlabs_VCI_WAIT_FOREVER`); the event kinds, fault codes and the timestamp flag that several groups share stay in `vehiqlabs_vci_base.h`. The renamed values:

| Before | Now | Header |
| --- | --- | --- |
| `vehiqlabs_VCI_DEVICE_AVAILABLE` | `vehiqlabs_VCI_DEVICE_ENTRY_FLAG_AVAILABLE` | `vehiqlabs_vci_base.h`, now `vehiqlabs_vci_core.h` |
| `vehiqlabs_VCI_DEVICE_CABLE` | `vehiqlabs_VCI_DEVICE_ENTRY_FLAG_CABLE` | `vehiqlabs_vci_base.h`, now `vehiqlabs_vci_core.h` |
| `vehiqlabs_VCI_IDENTITY_SECURE_ELEMENT` | `vehiqlabs_VCI_DEVICE_IDENTITY_FLAG_SECURE_ELEMENT` | `vehiqlabs_vci_base.h`, now `vehiqlabs_vci_core.h` |
| `vehiqlabs_VCI_CHANNEL_ECHO` | `vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO` | `vehiqlabs_vci_base.h`, now `vehiqlabs_vci_core.h` |
| `vehiqlabs_VCI_EVENT_TIMESTAMP` | `vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP` | `vehiqlabs_vci_base.h` |
| `vehiqlabs_VCI_CHANNEL_FD` | `vehiqlabs_VCI_CAN_CHANNEL_INFO_FLAG_FD` | `vehiqlabs_vci_base.h`, now `vehiqlabs_vci_can.h` |
| `vehiqlabs_VCI_EVENT_LINE` | `vehiqlabs_VCI_CAN_EVENT_LINE` | `vehiqlabs_vci_base.h`, now `vehiqlabs_vci_can.h` |
| `vehiqlabs_VCI_EVENT_BYTE` | `vehiqlabs_VCI_UART_EVENT_BYTE` | `vehiqlabs_vci_base.h`, now `vehiqlabs_vci_uart.h` |
| `vehiqlabs_VCI_EVENT_START` | `vehiqlabs_VCI_UART_EVENT_START` | `vehiqlabs_vci_base.h`, now `vehiqlabs_vci_uart.h` |
| `vehiqlabs_VCI_EVENT_DONE` | `vehiqlabs_VCI_UART_EVENT_DONE` | `vehiqlabs_vci_base.h`, now `vehiqlabs_vci_uart.h` |
| `vehiqlabs_VCI_EVENT_BAUD` | `vehiqlabs_VCI_UART_EVENT_BAUD` | `vehiqlabs_vci_base.h`, now `vehiqlabs_vci_uart.h` |
| `vehiqlabs_VCI_EVENT_DATA` | `vehiqlabs_VCI_IP_EVENT_DATA` | `vehiqlabs_vci_base.h`, now `vehiqlabs_vci_ethernet.h` |
| `vehiqlabs_VCI_EVENT_CONNECTED` | `vehiqlabs_VCI_IP_EVENT_CONNECTED` | `vehiqlabs_vci_base.h`, now `vehiqlabs_vci_ethernet.h` |
| `vehiqlabs_VCI_EVENT_CLOSED` | `vehiqlabs_VCI_IP_EVENT_CLOSED` | `vehiqlabs_vci_base.h`, now `vehiqlabs_vci_ethernet.h` |
| `vehiqlabs_VCI_EVENT_LINK` | `vehiqlabs_VCI_ETHERNET_EVENT_LINK` | `vehiqlabs_vci_base.h`, now `vehiqlabs_vci_ethernet.h` |
| `vehiqlabs_VCI_EVENT_ADDRESS` | `vehiqlabs_VCI_ETHERNET_EVENT_ADDRESS` | `vehiqlabs_vci_base.h`, now `vehiqlabs_vci_ethernet.h` |
| `vehiqlabs_VCI_SETUP_LISTEN_ONLY` | `vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY` | `vehiqlabs_vci_can.h` |
| `vehiqlabs_VCI_SETUP_STOP_AT_OWN_ERROR` | `vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR` | `vehiqlabs_vci_can.h` |
| `vehiqlabs_VCI_SETUP_ONE_SHOT` | `vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT` | `vehiqlabs_vci_can.h` |
| `vehiqlabs_VCI_SETUP_FD` | `vehiqlabs_VCI_CAN_SETUP_FLAG_FD` | `vehiqlabs_vci_can.h` |
| `vehiqlabs_VCI_TERMINATION_NONE` | `vehiqlabs_VCI_CAN_TERMINATION_NONE` | `vehiqlabs_vci_can.h` |
| `vehiqlabs_VCI_TERMINATION_AC` | `vehiqlabs_VCI_CAN_TERMINATION_AC` | `vehiqlabs_vci_can.h` |
| `vehiqlabs_VCI_TERMINATION_60_OHM` | `vehiqlabs_VCI_CAN_TERMINATION_60_OHM` | `vehiqlabs_vci_can.h` |
| `vehiqlabs_VCI_TERMINATION_120_OHM` | `vehiqlabs_VCI_CAN_TERMINATION_120_OHM` | `vehiqlabs_vci_can.h` |
| `vehiqlabs_VCI_TERMINATION_SINGLE_WIRE_LOAD` | `vehiqlabs_VCI_CAN_TERMINATION_SINGLE_WIRE_LOAD` | `vehiqlabs_vci_can.h` |
| `vehiqlabs_VCI_DELAY_COMPENSATION_OFF` | `vehiqlabs_VCI_CAN_DELAY_COMPENSATION_OFF` | `vehiqlabs_vci_can.h` |
| `vehiqlabs_VCI_DELAY_COMPENSATION_MEASURED` | `vehiqlabs_VCI_CAN_DELAY_COMPENSATION_MEASURED` | `vehiqlabs_vci_can.h` |
| `vehiqlabs_VCI_DELAY_COMPENSATION_FIXED` | `vehiqlabs_VCI_CAN_DELAY_COMPENSATION_FIXED` | `vehiqlabs_vci_can.h` |
| `vehiqlabs_VCI_FRAME_EXTENDED` | `vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED` | `vehiqlabs_vci_can.h` |
| `vehiqlabs_VCI_FRAME_FD` | `vehiqlabs_VCI_CAN_FRAME_FLAG_FD` | `vehiqlabs_vci_can.h` |
| `vehiqlabs_VCI_FRAME_BIT_RATE_SWITCH` | `vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH` | `vehiqlabs_vci_can.h` |
| `vehiqlabs_VCI_FRAME_ERROR_PASSIVE` | `vehiqlabs_VCI_CAN_FRAME_FLAG_ERROR_PASSIVE` | `vehiqlabs_vci_can.h` |
| `vehiqlabs_VCI_FRAME_WAKE_UP` | `vehiqlabs_VCI_CAN_FRAME_FLAG_WAKE_UP` | `vehiqlabs_vci_can.h` |
| `vehiqlabs_VCI_LINE_NORMAL` | `vehiqlabs_VCI_CAN_LINE_NORMAL` | `vehiqlabs_vci_can.h` |
| `vehiqlabs_VCI_LINE_ONE_WIRE` | `vehiqlabs_VCI_CAN_LINE_ONE_WIRE` | `vehiqlabs_vci_can.h` |
| `vehiqlabs_VCI_PARITY_NONE` | `vehiqlabs_VCI_UART_PARITY_NONE` | `vehiqlabs_vci_uart.h` |
| `vehiqlabs_VCI_PARITY_ODD` | `vehiqlabs_VCI_UART_PARITY_ODD` | `vehiqlabs_vci_uart.h` |
| `vehiqlabs_VCI_PARITY_EVEN` | `vehiqlabs_VCI_UART_PARITY_EVEN` | `vehiqlabs_vci_uart.h` |
| `vehiqlabs_VCI_PULL_UP_NONE` | `vehiqlabs_VCI_UART_PULL_UP_NONE` | `vehiqlabs_vci_uart.h` |
| `vehiqlabs_VCI_PULL_UP_12_V` | `vehiqlabs_VCI_UART_PULL_UP_12_V` | `vehiqlabs_vci_uart.h` |
| `vehiqlabs_VCI_PULL_UP_24_V` | `vehiqlabs_VCI_UART_PULL_UP_24_V` | `vehiqlabs_vci_uart.h` |
| `vehiqlabs_VCI_PATTERN_BYTES` | `vehiqlabs_VCI_UART_PATTERN_BYTES` | `vehiqlabs_vci_uart.h` |
| `vehiqlabs_VCI_PATTERN_WAKE_UP` | `vehiqlabs_VCI_UART_PATTERN_WAKE_UP` | `vehiqlabs_vci_uart.h` |
| `vehiqlabs_VCI_PATTERN_FIVE_BAUD` | `vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD` | `vehiqlabs_vci_uart.h` |
| `vehiqlabs_VCI_PATTERN_BREAK` | `vehiqlabs_VCI_UART_PATTERN_BREAK` | `vehiqlabs_vci_uart.h` |
| `vehiqlabs_VCI_PATTERN_AUTO_BAUD` | `vehiqlabs_VCI_UART_PATTERN_FLAG_AUTO_BAUD` | `vehiqlabs_vci_uart.h` |
| `vehiqlabs_VCI_UART_FIVE_BAUD_BYTE` | `vehiqlabs_VCI_UART_EVENT_FLAG_FIVE_BAUD` | `vehiqlabs_vci_uart.h` |
| `vehiqlabs_VCI_PATTERN_CAPACITY` | `vehiqlabs_VCI_UART_PATTERN_CAPACITY` | `vehiqlabs_vci_uart.h` |
| `vehiqlabs_VCI_J1850_IN_FRAME_RESPONSE` | `vehiqlabs_VCI_J1850_FRAME_FLAG_IN_FRAME_RESPONSE` | `vehiqlabs_vci_j1850.h` |
| `vehiqlabs_VCI_J1850_BREAK` | `vehiqlabs_VCI_J1850_FRAME_FLAG_BREAK` | `vehiqlabs_vci_j1850.h` |
| `vehiqlabs_VCI_J1850_CAPACITY` | `vehiqlabs_VCI_J1850_FRAME_CAPACITY` | `vehiqlabs_vci_j1850.h` |
| `vehiqlabs_VCI_ETHERNET_ACTIVATE` | `vehiqlabs_VCI_ETHERNET_SETUP_FLAG_ACTIVATE` | `vehiqlabs_vci_ethernet.h` |
| `vehiqlabs_VCI_ETHERNET_LINK_UP` | `vehiqlabs_VCI_ETHERNET_STATE_FLAG_LINK_UP` | `vehiqlabs_vci_ethernet.h` |
| `vehiqlabs_VCI_ETHERNET_ACTIVATED` | `vehiqlabs_VCI_ETHERNET_STATE_FLAG_ACTIVATED` | `vehiqlabs_vci_ethernet.h` |
| `vehiqlabs_VCI_LINK_UP` | `vehiqlabs_VCI_ETHERNET_LINK_UP` | `vehiqlabs_vci_ethernet.h` |
| `vehiqlabs_VCI_LINK_DOWN` | `vehiqlabs_VCI_ETHERNET_LINK_DOWN` | `vehiqlabs_vci_ethernet.h` |
| `vehiqlabs_VCI_FAMILY_IPV4` | `vehiqlabs_VCI_IP_FAMILY_IPV4` | `vehiqlabs_vci_ethernet.h` |
| `vehiqlabs_VCI_FAMILY_IPV6` | `vehiqlabs_VCI_IP_FAMILY_IPV6` | `vehiqlabs_vci_ethernet.h` |
| `vehiqlabs_VCI_SOCKET_DATAGRAM` | `vehiqlabs_VCI_IP_SOCKET_DATAGRAM` | `vehiqlabs_vci_ethernet.h` |
| `vehiqlabs_VCI_SOCKET_STREAM` | `vehiqlabs_VCI_IP_SOCKET_STREAM` | `vehiqlabs_vci_ethernet.h` |
| `vehiqlabs_VCI_SOCKET_BROADCAST` | `vehiqlabs_VCI_IP_SETUP_FLAG_BROADCAST` | `vehiqlabs_vci_ethernet.h` |
| `vehiqlabs_VCI_DATA_TRUNCATED` | `vehiqlabs_VCI_IP_EVENT_FLAG_TRUNCATED` | `vehiqlabs_vci_ethernet.h` |
| `vehiqlabs_VCI_DATA_CAPACITY` | `vehiqlabs_VCI_IP_DATA_CAPACITY` | `vehiqlabs_vci_ethernet.h` |

- New: `vehiqlabs_VCI_CAN_FRAME_CAPACITY` (64), the size of `data` of `vehiqlabs_vci_can_frame`.
- A field that holds a duration or a voltage ends with its unit, and the table names its Ethernet activation function as a setter:

| Record | Before | Now |
| --- | --- | --- |
| `vehiqlabs_vci_can_event`, `vehiqlabs_vci_uart_event`, `vehiqlabs_vci_j1850_event`, `vehiqlabs_vci_ethernet_event`, `vehiqlabs_vci_ip_event` | `timestamp` | `timestamp_ns` |
| `vehiqlabs_vci_channel_info` | `time_resolution` | `time_resolution_ns` |
| `vehiqlabs_vci_channel_info` | `delivery_latency` | `delivery_latency_ns` |
| `vehiqlabs_vci_module_type` | `programming_lowest` | `programming_lowest_mv` |
| `vehiqlabs_vci_module_type` | `programming_highest` | `programming_highest_mv` |
| `vehiqlabs_vci_table` | `ethernet_activation` | `set_ethernet_activation` |

- `vehiqlabs_VCI_ETHERNET_LINK_UP` changed its meaning. Before, it was the flag of `vehiqlabs_vci_ethernet_state` (0x1); now it is the code of a link event (1), which was `vehiqlabs_VCI_LINK_UP`, and the flag is `vehiqlabs_VCI_ETHERNET_STATE_FLAG_LINK_UP`. Code written for 0.2.0 that tests the state with the old name still compiles and still works only because both values are 1; change it to the new name.
- `vehiqlabs_vci.h` groups the functions of the table by blank lines: the instance, the device, the channel and each bus group; [capabilities](docs/abi.md#capabilities) lists them in the same order with the bit each needs.
- The C++ wrapper:
  - `activation()` of the Ethernet channel class is now `set_activation()`, after `set_ethernet_activation`;
  - every error at compile time names what is missing and which member to add or bit to declare, one message per member and bit, such as `vehiqlabs_VCI_CAP_RESET is declared, so the device class needs: result reset()`; before, several members shared one message and a missing instance member gave one general message. A text literal that breaks the rule names `a_text_holds_1_to_63_printable_ascii_characters_without_apostrophe` (before `invalid_text_literal`);
  - the header is split by responsibility into `vehiqlabs_vci_text.hpp`, `vehiqlabs_vci_concepts.hpp`, `vehiqlabs_vci_channel_concepts.hpp`, `vehiqlabs_vci_boundary.hpp`, `vehiqlabs_vci_contract.hpp`, `vehiqlabs_vci_channel_classes.hpp`, `vehiqlabs_vci_device_functions.hpp`, `vehiqlabs_vci_channel_functions.hpp` and `vehiqlabs_vci_plugin.hpp`; a plug-in still includes `vehiqlabs_vci.hpp` alone. One trait finds the channel class of each group, the checks of the capabilities run at compile time and are instantiated before anything else, a channel keeps a function for `flush()` only when its class has the member, the empty `catch` of `wake()` is gone, no lambda captures by default, and a named constant replaces the bare 0 of the functions every channel has;
  - it works without C++ exceptions and without RTTI: built with `-fno-exceptions`, it catches nothing and a member reports every failure through its result; with exceptions, an exception that leaves a member still becomes `vehiqlabs_VCI_IO`. Before, the header refused to compile without exceptions;
  - `text` is made from a string literal by an explicit `consteval` constructor that takes anything that converts to `std::string_view` (before, an implicit one that took a reference to a `char` array), and `write()` takes a `std::span<char, vehiqlabs_VCI_TEXT_SIZE>`, to which a text field of a record converts as before. `text{"Example"}` and `text::of()` are unchanged; a literal that is converted to `text` without naming it no longer compiles. Its behaviour at run time is unchanged.
  - an `answer` or `opening` whose error is `vehiqlabs_VCI_OK` makes the function answer `vehiqlabs_VCI_IO` and write nothing; before, it answered `vehiqlabs_VCI_OK` without writing the record, value or handle.
- The samples share one structure and one set of facts:
  - `sample/example_devices.h` states the facts of the simulated devices once: names, serials, vendor, firmware name, release, pins, rates, queue size, timing and the most events a frame can queue; both samples and the sample test include it, and nothing else does;
  - both samples have the same files with the same roles: a header, the module types, routes, devices and entry, the event queue with waiting and waking, and CAN. The C++ sample is now `sample/cpp/example_cpp_vci.hpp`, `example_cpp_vci.cpp`, `channel.cpp` and `can.cpp`, and its functions have the names and order of the C sample;
  - the macros of the C sample name what they count (`EXAMPLE_DEVICE_COUNT`, `EXAMPLE_QUEUE_CAPACITY`, `EXAMPLE_CAN_LOWEST_RATE`, `EXAMPLE_FULL_TYPE` and the like), and its texts are arrays of the size of a text field, copied whole.
- The C sample is the plug-in `example_vci`: the files `sample/example_vci.c` and `sample/example_vci.h` (before `sample/sample.c` and `sample/sample.h`), the targets `example_vci` and `example_vci_static` (before `vehiqlabs_vci_sample` and `vehiqlabs_vci_sample_static`), the static entry `example_vci_entry` (before `vehiqlabs_vci_sample_entry`), and the prefixes `example_` and `EXAMPLE_` for its own symbols and macros (before `sample_` and `SAMPLE_`). Its behaviour changes:
  - its second device has a second module type, `Example_Loopback_Basic`, without `vehiqlabs_VCI_CAP_IDENTITY`, `vehiqlabs_VCI_CAP_CAN_RETIME`, `vehiqlabs_VCI_CAP_UART_FIVE_BAUD` and `vehiqlabs_VCI_CAP_UART_RETIME`, whose functions answer `vehiqlabs_VCI_UNSUPPORTED` there; the first device stays `Example_Loopback`;
  - it no longer declares `vehiqlabs_VCI_CAP_FLUSH`: its simulated controllers send every frame at once and never hold one to flush;
  - its channels declare a delivery latency of 1 ms;
  - `can_transmit` answers `vehiqlabs_VCI_BUSY` unless the queue has room for every event the frame can produce, a bus fault and the given-up frame; before, it admitted a frame while one slot was free, so a frame given up at a nearly full queue never completed;
  - a frame on a listen-only channel is `vehiqlabs_VCI_INVALID` before any other check; before, a CAN FD frame on a listen-only classic channel was `vehiqlabs_VCI_UNSUPPORTED`;
  - a CAN FD frame on a classic channel is checked before it is refused: one with a length CAN FD does not have, or with a non-zero byte after its length, is `vehiqlabs_VCI_INVALID`, and only a valid one is `vehiqlabs_VCI_UNSUPPORTED`; before, every CAN FD frame on a classic channel was `vehiqlabs_VCI_UNSUPPORTED`;
  - a CAN frame with a non-zero byte after its length is `vehiqlabs_VCI_INVALID`;
  - a CAN setup must name a route of the CAN controller; before, the pin of the K-line route was accepted for CAN;
  - `can_check` and `can_set_timing` judge timings alike: an invalid nominal or data timing is `vehiqlabs_VCI_INVALID` before any unsupported rate;
  - `uart_send` answers `vehiqlabs_VCI_BUSY` when the queue lacks room for the start, the end, the echo of each character and, for a 5 baud pattern, the echo of the address; before, it always reserved room for three more events, so a pattern that is not a 5 baud pattern may now be admitted with one free slot less;
  - each device points to its instance, so every function works from its handle alone; the entry decides and fills the table while it holds the lock;
  - its devices report the hardware name of their module type and the release date 2026-12-01;
  - a valid 5 baud pattern on its basic module type, which no longer declares 5 baud, is `vehiqlabs_VCI_UNSUPPORTED`.
- The C++ sample is the plug-in `example_cpp_vci`: the files in `sample/cpp/` (before `sample/cpp/loopback.cpp`), the target `example_cpp_vci` (before `vehiqlabs_vci_cpp_sample`) and the static entry `example_cpp_vci_entry` (before `vehiqlabs_vci_cpp_sample_entry`). Its behaviour changes:
  - its devices have two module types, `Example_Can` with `vehiqlabs_VCI_CAP_CAN_RETIME` and `Example_Can_Basic` without it (before, both were `Example_Loopback`), which the device class reports through `capabilities()`, and report the hardware names `Example CAN` and `Example CAN basic` (before `Example loopback`);
  - its configuration text may be `unplug-after=<n>`: after n frames both devices are gone and their channels report `vehiqlabs_VCI_FAULT_LOST`; any other non-empty text makes the entry answer `vehiqlabs_VCI_INVALID`;
  - `transmit()` answers `vehiqlabs_VCI_BUSY` unless the queue has room for a bus fault and the given-up frame, and a frame on a listen-only channel is `vehiqlabs_VCI_INVALID` before any other check, as in the C sample;
  - its channel and device classes leave the bus in `close()`, which the wrapper calls before it destroys them;
  - its channels declare a delivery latency of 1 ms, and its devices report the release date 2026-12-01;
  - it allows one instance at a time, as the C sample does: an entry while its instance is open answers `vehiqlabs_VCI_IN_USE`; before, every entry opened another instance;
  - its event queue, with waiting and waking, is the class `EventQueue` in `sample/cpp/event_queue.hpp`, and its checks of CAN setups, timings and frames that need none of its facts are in `sample/cpp/can_checks.hpp`; the two-port test plug-in uses both;
  - it includes `example_devices.h` by its name, as the C sample does, so the repository builds it with `sample/` as an include directory and a copy in one folder, as the quick start makes, builds without one.
  - The two samples now give the same answer for the same CAN FD frame on a classic channel. A CAN FD frame of 0 to 8 bytes was already `vehiqlabs_VCI_UNSUPPORTED` in 0.2.0 and still is.
- Both samples export their entry on Windows through `sample/exports.def` (before `sample/vehiqlabs_vci_sample.def`).
- Tests:
  - the contract test, `tests/contract.cpp` and the `tests/contract_*.cpp` beside it and the target `vehiqlabs_vci_contract_test`, loads any plug-in through its entry as a host does and checks only what `docs/abi.md` and `docs/groups.md` state: the entry, the table, the listings, the devices, the identity, and the setups, channels, frames, patterns, conflicts, waits and retiming of CAN and the UART buses. It learns the module types, routes, devices, capabilities and rates from the plug-in, takes as partner another device (`--partner`) or another controller of the same device that has a route on the same bus (`--partner-controller`), accepts every answer the contract allows, also `vehiqlabs_VCI_BUSY`, which it retries while it reads the events of the sender, and events that become readable later than a wait returns, for as long as the channel's declared delivery latency plus the time the frames or characters take on the bus, at least 1 s and at most 10 s, and a pattern that ends given up, checks that a function the module type lacks answers `vehiqlabs_VCI_UNSUPPORTED` whatever its arguments, checks the reserved fields and flags of every event it receives, bounds every wait, reads text fields only within their 64 bytes, reports a step that checked nothing as `SKIP`, and stops at the first step that fails. CTest runs it against both samples as `example_vci_contract` and `example_cpp_vci_contract`, against the basic devices of the samples as `example_vci_contract_basic` and `example_cpp_vci_contract_basic`, and against `vehiqlabs_vci_two_port`, a plug-in of one device with two CAN ports looped to each other, discrete rates and several instances, with `--partner-controller 1` as `vehiqlabs_vci_two_port_contract`;
  - the sample test, `tests/samples.cpp` and the `tests/samples_*.cpp` beside it, checks only what the samples chose where the contract leaves the choice open, from the facts in `sample/example_devices.h`; CTest runs it as `example_vci_sample` and `example_cpp_vci_sample`;
  - the test of the C++ wrapper now calls every function of a table, and its plug-in throws a plain exception type instead of the exceptions of the standard library;
  - `tests/rejected.cpp` is one plug-in with every capability; each of the 75 cases in `tests/rejected.cmake` removes one member or one bit, and CTest checks that the compiler gives the message for it. The one that must compile is the target `vehiqlabs_vci_accepted` (before `vehiqlabs_vci_rejected_none`). The cases share one lock, so `ctest -j` runs them one after another in their common build tree.
- Checks in CI, in a new job `checks`: the format of `.clang-format` over `include/`, `sample/` and `tests/` (`tools/format.sh`), clang-tidy with the committed `.clang-tidy` and `tools/tidy-c.yaml` (`tools/tidy.sh`), full coverage of every region, function, line and branch of both samples and of the C++ wrapper (`tools/coverage.sh`), and every test under AddressSanitizer and UndefinedBehaviorSanitizer with clang, with clang without exceptions and RTTI, and with GCC (`tools/sanitizers.sh`). The CMake option `vehiqlabs_VCI_STATIC_RUNTIME` (on) links the runtime of the sample plug-ins statically; the sanitizer builds turn it off, because a sanitizer in the host cannot read the type information of a runtime that a plug-in keeps hidden.
- Conventions: the sources follow the format, static analysis and file rules that vehiqlabs software uses: tabs, 155 columns and one order of includes (`.clang-format`), the clang-tidy checks of `.clang-tidy` and, for C, `tools/tidy-c.yaml`, with `readability-identifier-naming` set to the naming of this SDK: lower case for everything, and in `sample/cpp/` and `tests/`, whose classes stand for the classes of a plug-in, CamelCase for classes (`sample/cpp/.clang-tidy`, `tests/.clang-tidy`). No source has more than 250 lines, so the tests are split into files, and the records of the core moved from `vehiqlabs_vci.h` to `vehiqlabs_vci_core.h`, which `vehiqlabs_vci.h` includes.
- The CMake options write the brand in lower case, as every other name does: `vehiqlabs_VCI_SAMPLE` and `vehiqlabs_VCI_CPP_SAMPLE` (before with the brand in capitals); a build that sets them by their old names sets them again with the new ones.
- CMake builds the C sample first and gives every target the same settings through one function, so the C sample is now also built with `-Wshadow`; CI compiles the documented commands with `-Wshadow` too, and also builds the contract test with them and runs it against both samples. CI runs CTest in parallel, follows the quick start as it is written (`tools/quickstart.sh`), and runs the contract test against variants of the C sample (`tools/variants.sh`): one that sends a frame or pattern only while its queue is empty and one whose events become readable 5 ms after they happen while its waits return at once must pass, two that answer `vehiqlabs_VCI_UNSUPPORTED` before an invalid CAN FD length or 5 baud address must fail, and so must one that judges the timing before it answers that its module type cannot retime. The Windows jobs may take 30 minutes for the compile checks.
- Documentation:
  - a [quick start](docs/quickstart.md) takes a VCI maker from nothing to a plug-in that loads; the READMEs link it first;
  - [names](docs/abi.md#names) states the naming rule exactly and its two exceptions: the capability bits, group indices and group revisions put their kind first and are core values, and `flags` of `vehiqlabs_vci_can_id` takes `vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED`;
  - the documentation states the smallest host record and table the entry accepts, that `flags` of `vehiqlabs_vci_can_id` holds `vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED` for a 29-bit identifier, as the conformance kit already sends it, which class and member serve each function of the table in the C++ wrapper, and that a channel handle of the wrapper is not the channel object itself;
  - the contract states what it left unsaid: the entry writes at most `table->size` bytes and nothing when it answers `vehiqlabs_VCI_UNSUPPORTED` for a version; a plug-in allows one instance at a time or several, with the answers of each; a sending function writes a status word or 0 to `driver_status` on every return, and an event carries one; `vehiqlabs_VCI_EXPORT` exports the plain entry name on 64-bit Windows, so a `.def` file is needed on 32-bit x86 only; a controller with discrete rates answers `vehiqlabs_VCI_UNSUPPORTED` for a rate inside its range that it cannot set, and the host finds its rates by trying; channels on different controllers and pins open at the same time (before, they may); two levels decide between `vehiqlabs_VCI_INVALID` and `vehiqlabs_VCI_UNSUPPORTED` in every function: a function whose capability bit the module type lacks answers `vehiqlabs_VCI_UNSUPPORTED` without judging its arguments, and within a function the module type has, an argument that is invalid on any device is `vehiqlabs_VCI_INVALID` before a feature of the arguments that the device lacks is `vehiqlabs_VCI_UNSUPPORTED`, so a CAN FD frame with a length CAN FD does not have is invalid also on a classic channel and a 5 baud address above 0xFF also on a module type without 5 baud; the CAN bit rate is at least 1 and the sample point and jump width are 1 to 999 thousandths; a CAN frame whose identifier does not fit is invalid and an echo carries its frame; a UART baud rate is at least 1, a 5 baud address is 0 to 0xFF, and a 5 baud pattern or baud rate detection without its capability is `vehiqlabs_VCI_UNSUPPORTED`; a plug-in lists at least one module type, a device names a listed one, a record a plug-in writes has zero reserved fields and no undefined flag bits, and the identity of a device does not change. None of this changes the ABI;
  - [modelling common devices](docs/abi.md#modelling-common-devices) gives the routes of a USB adapter with one or two CAN ports and of a K-line, and when `vehiqlabs_VCI_CAP_ROUTING` is needed;
  - the quick start copies a sample into one folder, builds it there without `sample/` as an include directory, and runs the contract test without a partner first;
  - the conformance kit is stated to be for registered developers, and [its `--partner`](docs/check.md) to be another device, which the kit opens on the same bus, connector and pins; the quick start and the build instructions run the contract test instead of the kit;
  - the README gives `ctest -C Release`, which also works with generators that hold several configurations; `docs/README.md` no longer repeats the file list of the README and has no status section, and describes both samples side by side.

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
