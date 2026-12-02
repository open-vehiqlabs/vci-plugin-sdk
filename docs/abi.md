# The plug-in interface

`vehiqlabs_vci.h` is the one header a plug-in includes. It holds the handles, the host record and the table. It includes `vehiqlabs_vci_core.h` (the other records of the core with their values), `vehiqlabs_vci_base.h` (macros, versions, results, capabilities, buses, connectors, and the event flag, event kinds and fault codes that several groups share) and one header per bus group (`vehiqlabs_vci_can.h`, `vehiqlabs_vci_uart.h`, `vehiqlabs_vci_j1850.h`, `vehiqlabs_vci_ethernet.h`). It includes nothing but `<stdint.h>`. This page describes the contract of the interface as a whole; [bus groups](groups.md) describes the contract of each bus group.

## Entry and loading

A plug-in exports exactly one function:

```c
vehiqlabs_VCI_ENTRY(example_entry)
{
	/* fill the table */
}
```

In a shared library the macro defines the exported function `vehiqlabs_vci_entry`; with `vehiqlabs_VCI_STATIC` defined it defines `example_entry` without export. Both have C linkage (`vehiqlabs_VCI_EXTERN_C`), also when the plug-in is written in C++. A program that links static plug-ins declares each entry with `vehiqlabs_VCI_STATIC_ENTRY(example_entry);`. On Windows the function uses `__stdcall` (`vehiqlabs_VCI_CALL`), and `vehiqlabs_VCI_EXPORT` exports it with `__declspec(dllexport)`. On 64-bit Windows that exports the name `vehiqlabs_vci_entry` unchanged; only on 32-bit x86 does `__stdcall` decorate the name (`_vehiqlabs_vci_entry@8`), so a plug-in for 32-bit x86 also lists `vehiqlabs_vci_entry` in a `.def` file such as `sample/exports.def`. The CMake build of the samples adds that file on every Windows build; on 64-bit it changes nothing. Every other symbol stays hidden. A plug-in links its language runtime statically and depends on no library outside the operating system. No exception, panic or other unwinding may leave the entry or any function of the table: a plug-in written in a language that has them catches them inside each function and returns a result.

The entry answers `vehiqlabs_VCI_INVALID` when `host` or `table` is null, when `host->size` is smaller than the offset of `reserved` in `vehiqlabs_vci_host` (so the record lacks `abi_major`, `abi_minor` or `revisions`), or when `table->size` is smaller than the offset of `close` in `vehiqlabs_vci_table` (so the table has no room for its version, capabilities, revisions and instance). It writes nothing in these cases, nor when it answers `vehiqlabs_VCI_UNSUPPORTED` for a version it cannot work with ([versions](#versions)). Otherwise it writes at most `table->size` bytes of the table and then sets `size` to the size of its own table.

The host finds a plug-in only by the entry name `vehiqlabs_vci_entry`, so a library that does not export it is refused before any call. The host never unloads a plug-in and may call the entry function again after it has closed the instance; the plug-in must then start a new instance. A plug-in allows either one instance at a time or several. One that allows one answers an entry while its instance is open with `vehiqlabs_VCI_IN_USE` and writes nothing. One that allows several opens another instance, which lists the same devices; a device that one instance has open is `vehiqlabs_VCI_IN_USE` in the others.

## Names

Every name of the interface is our own: functions, types and exported symbols start with `vehiqlabs_vci_`, macros and values with `vehiqlabs_VCI_`, and the headers are `vehiqlabs_vci*.h`. A plug-in names its own symbols, its entry and its files with a prefix of its own; the samples use `example_`.

A value names its group, then what it belongs to, then itself. The core values have no group; the CAN, UART and J1850 groups use `CAN_`, `UART_` and `J1850_`, and the Ethernet group uses `ETHERNET_` for its port and `IP_` for its sockets, as its functions do.

| Kind of value | Name | Example |
| --- | --- | --- |
| a bit of a `flags` field | group, the name of the record's type without `vehiqlabs_vci_` and without the group, `FLAG_`, name | `vehiqlabs_VCI_DEVICE_ENTRY_FLAG_AVAILABLE` of `vehiqlabs_vci_device_entry`, `vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY` of `vehiqlabs_vci_can_setup`, `vehiqlabs_VCI_CAN_CHANNEL_INFO_FLAG_FD` of `vehiqlabs_vci_channel_info` |
| an event kind | group, `EVENT_`, name | `vehiqlabs_VCI_UART_EVENT_BYTE`, `vehiqlabs_VCI_EVENT_FAULT` |
| the `code` of an event | group, the event kind, name | `vehiqlabs_VCI_FAULT_LOST`, `vehiqlabs_VCI_ETHERNET_LINK_UP` |
| any other value | group, what it belongs to, name | `vehiqlabs_VCI_CAN_TERMINATION_NONE`, `vehiqlabs_VCI_UART_PATTERN_BYTES`, `vehiqlabs_VCI_IP_DATA_CAPACITY` |

The event records of every group share their flags, so their flags take `EVENT` as the record: `vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP` for all of them, `vehiqlabs_VCI_UART_EVENT_FLAG_FIVE_BAUD` for the UART events only. A value used by several groups belongs to the core: the event kinds `vehiqlabs_VCI_EVENT_FRAME`, `vehiqlabs_VCI_EVENT_ECHO`, `vehiqlabs_VCI_EVENT_FAULT` and `vehiqlabs_VCI_EVENT_BREAK`, the fault codes, the buses and the pin roles. The numbers of all event kinds differ from each other, so a kind names one event in every group.

Two kinds of names follow other rules, and the rule above does not apply to them:

- The capability bits `vehiqlabs_VCI_CAP_*`, the group indices `vehiqlabs_VCI_GROUP_*` and the group revisions `vehiqlabs_VCI_REVISION_*` fill fields of the core table and host record, so they are core values: their kind comes first and the group follows, as in `vehiqlabs_VCI_CAP_CAN_FD`, and they are in `vehiqlabs_vci_base.h`.
- `flags` of `vehiqlabs_vci_can_id` takes the flag of the frame it selects, `vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED`, and has no values of its own.

A field that holds a duration or a voltage ends with its unit: `_ns` for nanoseconds, `_mv` for millivolts.

## The host record

`vehiqlabs_vci_host` carries the host's version (`size`, `abi_major`, `abi_minor`), the revision of each bus group the host knows (`revisions[]`, indexed by `vehiqlabs_VCI_GROUP_*`, 0 for a group it does not know) and `config`. `config` is the configuration of this installation of the plug-in, set by whoever installs it: UTF-8 text without NUL, ended by a NUL inside the array, so at most 4095 bytes, with every byte after the NUL zero. An empty text means no configuration. Its syntax and meaning are the plug-in's own; the host passes it on unread. Like every argument, the host record is valid only during the call: the plug-in copies what it needs.

## Versions

- `vehiqlabs_VCI_ABI_MAJOR` and `vehiqlabs_VCI_ABI_MINOR` version the interface as a whole: the table, the host record and the records of `vehiqlabs_vci.h`. `vehiqlabs_VCI_ABI_COMPATIBLE(major, minor)` states whether a version can work with the one a side was compiled with; a plug-in returns `vehiqlabs_VCI_UNSUPPORTED` for a host where it is false, and a host refuses such a table.
- **Before 1.0 (major 0).** Every 0.N is incompatible with every other: host and plug-in work together only at exactly the same 0.N. A plug-in of another 0.N version is refused, never called through a table of another layout.
- **From 1.0 (major 1 and later).** The version 1.0 freezes the interface. From then on both sides accept the same major with any minor. The table and the host record only grow at their end: each side writes the `size` it was compiled with; the host zero-fills the table and sets its `size` to the bytes it can take; the plug-in writes at most that many bytes and then sets `size` to its own table size; functions beyond the size a side received are absent. Every other record has a fixed size, with reserved fields that are zero when written, except `vehiqlabs_vci_challenge` and `vehiqlabs_vci_signature`, which are byte strings whose layout the cryptography fixes; a newer minor may give a reserved field of a core record a meaning or define a new core capability bit, and a side uses such an addition only when the other side's minor defines it.
- **Group revisions.** Each bus group has its own revision in `revisions[]` of the host record and of the table. The plug-in writes the revision of every group it declares and 0 for the others. Everything a group adds, its flags, fields, values, event kinds and capability bits, follows the group's revision, never the ABI minor.
  - `vehiqlabs_VCI_UNSTABLE` marks a revision that may still change. The host uses a group with an unstable revision only when the plug-in's revision equals its own exactly; otherwise it ignores that group and its features while the rest of the plug-in works.
  - A stable revision, one without `vehiqlabs_VCI_UNSTABLE`, only adds to the one before it: it gives a meaning to reserved fields and unused flag bits and adds values, event kinds and capability bits; nothing of an earlier revision changes. The host uses a stable group at the lower of its own and the plug-in's revision.
  - The plug-in reads `host->revisions[]`: for a stable group it reports and accepts nothing newer than the lower of the two revisions; for a group whose revision differs from its own while either is unstable it may still declare the group, but the host will not use it. A plug-in never refuses the entry because of a group revision.

## Capabilities

`capabilities` holds one bit per feature: bits 0 to 15 for the core, 16 to 23 for CAN, 24 to 31 for UART, 32 to 39 for J1850, 40 to 47 for Ethernet, and 48 to 63 for groups to come. A bit with functions is set if and only if all its functions are present; a host refuses a table where a bit and its functions disagree, a feature is declared without its group, or no bus group is declared. A host ignores every bit inside the range of a group it does not use, that is a group whose revision differs from its own while either is unstable, together with the functions of that group; it also ignores a bit of a newer ABI minor or a newer stable group revision. Any other bit it does not know makes the table invalid.

The functions of the table, in its order and grouped as `vehiqlabs_vci.h` groups them, and the bit that each needs:

| Functions | Bit |
| --- | --- |
| `close`, `module_types`, `module_routes`, `devices`, `device_open` | always present |
| `device_close` | always present |
| `device_reset` | `vehiqlabs_VCI_CAP_RESET` |
| `battery_voltage` | `vehiqlabs_VCI_CAP_BATTERY` |
| `set_programming_voltage`, `programming_voltage` | `vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE` |
| `ignition_state` | `vehiqlabs_VCI_CAP_IGNITION` |
| `device_identity` | `vehiqlabs_VCI_CAP_IDENTITY` |
| `device_sign` | `vehiqlabs_VCI_CAP_SIGN`, which needs `vehiqlabs_VCI_CAP_IDENTITY` |
| `channel_close`, `channel_wait`, `channel_wake` | always present |
| `channel_flush` | `vehiqlabs_VCI_CAP_FLUSH` |
| `can_running` | `vehiqlabs_VCI_CAP_CAN_RUNNING` |
| `can_check`, `can_open`, `can_transmit`, `can_receive` | `vehiqlabs_VCI_CAP_CAN` |
| `can_accept` | `vehiqlabs_VCI_CAP_CAN_FILTER` |
| `can_set_timing` | `vehiqlabs_VCI_CAP_CAN_RETIME` |
| `uart_check`, `uart_open`, `uart_send`, `uart_receive` | `vehiqlabs_VCI_CAP_UART` |
| `uart_set_baud_rate` | `vehiqlabs_VCI_CAP_UART_RETIME` |
| `j1850_check`, `j1850_open`, `j1850_transmit`, `j1850_receive` | `vehiqlabs_VCI_CAP_J1850` |
| `j1850_set_bit_rate` | `vehiqlabs_VCI_CAP_J1850_RETIME` |
| `ethernet_open`, `ethernet_state`, `ethernet_receive`, `ethernet_addresses` | `vehiqlabs_VCI_CAP_ETHERNET` |
| `set_ethernet_activation` | `vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION` |
| `ip_open`, `ip_send`, `ip_receive` | `vehiqlabs_VCI_CAP_ETHERNET` |

The bits without functions:

| Bit | Meaning |
| --- | --- |
| `vehiqlabs_VCI_CAP_ROUTING` | pins can be switched: a controller has more than one route, or a pin is reached by more than one controller |
| `vehiqlabs_VCI_CAP_CAN_FD` | CAN FD frames |
| `vehiqlabs_VCI_CAP_UART_FIVE_BAUD` | address patterns at 5 baud |
| `vehiqlabs_VCI_CAP_UART_AUTO_BAUD` | baud rate detection after a 5 baud address; needs `vehiqlabs_VCI_CAP_UART_FIVE_BAUD` |

Every bit of a group needs the bit of its group, such as `vehiqlabs_VCI_CAP_CAN` for `vehiqlabs_VCI_CAP_CAN_FD`. A module type declares the subset of the table's capabilities that its devices have. A function of a capability the device's module type lacks returns `vehiqlabs_VCI_UNSUPPORTED` without judging its arguments ([results](#results)).

## Listings

`module_types`, `module_routes`, `devices` and `ethernet_addresses` list records into an array the host provides. Each writes at most `capacity` records and sets `count` to the total number of records it has, which may be more than `capacity`. So a host can ask with `capacity` 0 and a null array for the total, and it detects a short array by `count` larger than `capacity`. A listing that fails returns an error; it is never an empty list.

## Module types, routes and devices

`module_types` lists the kinds of hardware the plug-in drives, at least one. A module type has a name `<Vendor>_<Model>` and a vendor (text, see below; the vendor `vehiqlabs` is the host's in any case of its letters) and its capabilities. `ignition_pins`, `programming_pins` and `activation_pins` are masks of the pins on `io_connector` that sense ignition, carry programming voltage or drive the Ethernet activation line: bit 0 is pin 1. The vehicle connector has the pins 1 to 16 (`vehiqlabs_VCI_VEHICLE_PINS`) and the device's own connector at most the pins 1 to 64 (`vehiqlabs_VCI_DEVICE_PINS`), so no bit beyond the last pin of `io_connector` is set. `programming_lowest_mv` and `programming_highest_mv` are the lowest and highest programming voltage the module type applies, in millivolts, from 1 to 60000; both are 0 without `vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE`.

`module_routes` lists the routes of the module type with the given index in the listing of `module_types` (another index: `vehiqlabs_VCI_INVALID`). A route is one exact way a hardware controller (`controller`, numbered from 0 within a device) reaches a connector: its bus (one `vehiqlabs_VCI_BUS_*` bit), its connector (`vehiqlabs_VCI_CONNECTOR_VEHICLE` for the 16-pin vehicle connector, `vehiqlabs_VCI_CONNECTOR_DEVICE` for the device's own connector), the rates its controller runs there and `pin_count` pairs of a role (`vehiqlabs_VCI_PIN_*`) and the pin number that serves it, numbered from 1 up to the last pin of the connector (16 or 64). A route names each role once and each pin once; pairs after `pin_count` are zero. `lowest_rate` and `highest_rate` are the lowest and highest rate of the controller on that route, at least 1: in bit/s on CAN and J1850 (the nominal rate on CAN), in baud on the UART buses and the link rate on Ethernet. A setup at either end is accepted and a setup outside them is `vehiqlabs_VCI_UNSUPPORTED`. A controller that sets only some rates in between, such as 125, 250 and 500 kbit/s, answers `vehiqlabs_VCI_UNSUPPORTED` for a rate inside the range that it cannot set; the host finds the rates it can use by trying them with the check function. `supplies` belongs to the truck and trailer CAN, whose bus levels follow the supply of the vehicles: the supply systems the route works on, `vehiqlabs_VCI_SUPPLY_12_V`, `vehiqlabs_VCI_SUPPLY_24_V` or both; it is 0 on every other bus. There is no implied pairing: a device that can switch a controller to several pin sets declares one route per set, and a multiplexer with many controllers and pin pairs simply has many routes. The roles of each bus:

| Bus | Roles |
| --- | --- |
| high-speed, fault-tolerant and truck and trailer CAN | `vehiqlabs_VCI_PIN_CAN_HIGH` and `vehiqlabs_VCI_PIN_CAN_LOW` |
| single-wire CAN | `vehiqlabs_VCI_PIN_SINGLE_WIRE` |
| K-line | `vehiqlabs_VCI_PIN_K`, and `vehiqlabs_VCI_PIN_L` when the route has an L-line |
| J1708 | `vehiqlabs_VCI_PIN_UART_A` and `vehiqlabs_VCI_PIN_UART_B` |
| SCI | `vehiqlabs_VCI_PIN_SCI_TRANSMIT` and `vehiqlabs_VCI_PIN_SCI_RECEIVE` |
| J1850 VPW | `vehiqlabs_VCI_PIN_J1850_PLUS` |
| J1850 PWM | `vehiqlabs_VCI_PIN_J1850_PLUS`, `vehiqlabs_VCI_PIN_J1850_MINUS` or both |
| Ethernet | the four pair pins `vehiqlabs_VCI_PIN_RX_PLUS`, `vehiqlabs_VCI_PIN_RX_MINUS`, `vehiqlabs_VCI_PIN_TX_PLUS` and `vehiqlabs_VCI_PIN_TX_MINUS` |

Every text field of a record (the name and vendor of a module type, the module type and name of a device entry, the hardware and firmware names of the device information and the serial number of the identity) holds printable ASCII, the bytes 0x20 to 0x7E without the apostrophe, ends with a NUL inside its 64-byte array (`vehiqlabs_VCI_TEXT_SIZE`), so it has at most 63 characters, and has every byte after the NUL zero. The firmware name may be empty; every other text has at least one character.

`devices` lists the attached devices: a 64-bit key unique in the instance, the name of one of the module types that `module_types` lists, a name, and flags: `vehiqlabs_VCI_DEVICE_ENTRY_FLAG_AVAILABLE` when no other program holds it, `vehiqlabs_VCI_DEVICE_ENTRY_FLAG_CABLE` when `cable_id` names the cable. `device_open` opens one device by key (unknown key: `vehiqlabs_VCI_INVALID`; already open: `vehiqlabs_VCI_IN_USE`) and fills its release data and names (`vehiqlabs_vci_device_info`). The serial number of a device is in its identity (`device_identity`), nowhere else.

Opening a channel names the bus, the connector and the pin of each role in its setup. The setup must name exactly the pins of one route of the device's module type, with 0 for a role the route does not have; anything else gives `vehiqlabs_VCI_INVALID`. The plug-in then switches its multiplexer to that route. When another open channel of the instance uses the route's controller, or a pin of the route on the same connector, the open gives `vehiqlabs_VCI_CONFLICT`. Channels on different controllers and disjoint pins open at the same time.

## Modelling common devices

A plug-in describes its hardware only through module types and routes. Three common cases:

- **A USB adapter with one CAN port on the vehicle connector.** One module type with one route: `vehiqlabs_VCI_BUS_CAN_HIGH_SPEED`, controller 0, `vehiqlabs_VCI_CONNECTOR_VEHICLE`, CAN high on pin 6 and CAN low on pin 14, the standard pins of the 16-pin connector, and the lowest and highest rate of the controller. No `vehiqlabs_VCI_CAP_ROUTING`.
- **The same adapter with two CAN ports.** Two routes, one per port: controller 0 on pins 6 and 14 and controller 1 on the pair the maker chose, such as 3 and 11, or on `vehiqlabs_VCI_CONNECTOR_DEVICE` when the second port has a socket of its own. Each controller has one route and no pin is shared, so there is still no `vehiqlabs_VCI_CAP_ROUTING`, and both channels open at the same time. The test plug-in `tests/two_port.cpp` is such an adapter, with its two ports looped to each other. When a controller can be switched to either pair, list a route for each pair it reaches and declare `vehiqlabs_VCI_CAP_ROUTING`.
- **A K-line.** A route with `vehiqlabs_VCI_BUS_K_LINE` on the controller of the UART, `vehiqlabs_VCI_PIN_K` on pin 7 and, when the hardware drives an L-line, `vehiqlabs_VCI_PIN_L` on pin 15. It shares no controller and no pin with the CAN routes, so it needs no `vehiqlabs_VCI_CAP_ROUTING` either and runs beside them. A UART that can also be switched to another pin has a second route on the same controller and needs `vehiqlabs_VCI_CAP_ROUTING`.

Which of these the hardware has follows from the routes alone: `vehiqlabs_VCI_CAP_ROUTING` is declared exactly when a controller has more than one route or a pin is reached by more than one controller.

## Ownership and lifetime

- The caller allocates every record and array a call fills and passes its capacity. A plug-in writes at most `capacity` records and keeps no pointer to an argument after the call returns. There is no allocator in the interface. An array may be null when its `capacity` is 0.
- A record that a plug-in writes has every reserved field zero and no flag bit that this interface does not define.
- Handles (`vehiqlabs_vci_instance`, `vehiqlabs_vci_device`, `vehiqlabs_vci_channel`) are opaque types the plug-in defines. The host only passes them back.
- Order: entry, `device_open`, channel open; closing in reverse. The host closes every channel before its device and every device before `close`. A close releases the hardware even when it reports an error. An IP socket is a channel opened on an Ethernet channel and is closed before it.

## Results

Every function except `channel_wake` returns one of `vehiqlabs_VCI_OK`, `vehiqlabs_VCI_BUSY` (try again soon; only sending functions), `vehiqlabs_VCI_UNSUPPORTED` (the hardware cannot do what was asked), `vehiqlabs_VCI_IO` (talking to the hardware failed), `vehiqlabs_VCI_LOST` (the hardware is gone), `vehiqlabs_VCI_IN_USE` (another program holds it), `vehiqlabs_VCI_INVALID` (an argument breaks this contract) and `vehiqlabs_VCI_CONFLICT` (pins or a controller are taken by another channel of this instance). Any other value counts as `vehiqlabs_VCI_IO`. Two levels decide between `vehiqlabs_VCI_INVALID` and `vehiqlabs_VCI_UNSUPPORTED`, the same for every function. First the function: a function whose capability bit the device's module type lacks answers `vehiqlabs_VCI_UNSUPPORTED` without judging its arguments, so `can_set_timing` on a module type without `vehiqlabs_VCI_CAP_CAN_RETIME` answers it also for a timing that is invalid. Then the arguments: within a function the module type has, an argument that is invalid on any device is answered with `vehiqlabs_VCI_INVALID` before a feature of the arguments that this device, its module type or the channel lacks is answered with `vehiqlabs_VCI_UNSUPPORTED`, so a setup with an invalid timing is invalid also at a rate the route lacks, a CAN FD frame with a length CAN FD does not have is invalid also on a classic channel, and a 5 baud address above 0xFF is invalid also on a module type without 5 baud. There is no error text. Each sending function (`can_transmit`, `uart_send`, `j1850_transmit`, `ip_send`) has the argument `driver_status`, a pointer to a word that it sets on every return: to the status that the hardware or its driver gave for this send, or to 0 when there is none. Each event record has the field `driver_status` with the status the hardware gave with that event, or 0. The host passes these words on untouched for traces and never reads a result from them.

`vehiqlabs_VCI_OK` from a sending function (`can_transmit`, `uart_send`, `j1850_transmit`, `ip_send`) always means that the hardware accepted the frame, pattern or datagram for sending, never that it has been sent. A fault with the code `vehiqlabs_VCI_FAULT_TRANSMISSION` means one thing only: the hardware has given up a frame or pattern it accepted and will not send it. It carries what it gave up, the frame on CAN and J1850 and the kind of the pattern on a UART bus, and accepted frames and patterns complete in the order they were accepted, so the host knows which one ended. An error while the hardware still repeats a frame (for example a CAN frame that nobody acknowledges) or continues a pattern is a `vehiqlabs_VCI_FAULT_BUS` fault, never `vehiqlabs_VCI_FAULT_TRANSMISSION`. On a channel with `vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO` every accepted frame, byte or pattern later completes as an echo or as a `vehiqlabs_VCI_FAULT_TRANSMISSION` fault; without it, only a frame or pattern that is given up is reported, as a `vehiqlabs_VCI_FAULT_TRANSMISSION` fault.

When a device is gone, `devices` no longer lists it, each of its open channels reports a fault with the code `vehiqlabs_VCI_FAULT_LOST`, and its closes still answer.

## Threading

The plug-in never calls the host and has no callbacks. The host makes its calls in three classes:

- **Instance calls**, serialised by the host, never two at once in one instance: the entry, `close`, the listings except `ethernet_addresses`, `device_open`, `device_close`, `device_reset`, the device values, `device_identity`, `device_sign`, every check and open function, `can_running` and `channel_close`. They may run while the reader and writer threads of open channels work.
- **The reader of a channel**: one thread calls the receive function of the channel's group and `channel_wait`.
- **The writer of a channel**: one thread calls the sending function of the channel's group and every other call on that channel: `channel_flush`, `can_accept`, `can_set_timing`, `uart_set_baud_rate`, `j1850_set_bit_rate`, `ethernet_state`, `ethernet_addresses` and `set_ethernet_activation`.

`channel_wake` may come from any thread while the channel is open, at the same time as any other call. Reader, writer and wake of one channel may run at the same time. The host makes no call on a channel, `channel_wake` included, while `channel_close` of that channel runs or after it began; it has stopped the reader and writer before.

Every function returns promptly without waiting for the bus, except `channel_wait`, which returns when an event is ready, when `channel_wake` was called (also when the wake came before the wait), or when its timeout in nanoseconds ends (`vehiqlabs_VCI_WAIT_FOREVER` has none). Returning early is allowed. Threads a plug-in starts end before the matching close returns.

## Timestamps

Every event record carries `timestamp_ns` in nanoseconds and the flag `vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP`. The channel information declares the source in `time_source`:

- `vehiqlabs_VCI_TIME_HARDWARE`: the interface hardware stamps the event when its controller completes it: the end of a CAN or J1850 frame on the bus, the stop bit of a UART character, the end of a line pattern, the reception of an Ethernet frame, a change of the Ethernet link.
- `vehiqlabs_VCI_TIME_DRIVER`: a kernel driver stamps it when the interrupt or the transfer of that completion is handled.
- `vehiqlabs_VCI_TIME_NONE`: no timestamps; no event carries one. A user-space reading of a host clock is not a timestamp.

All channels of one device use one clock with an arbitrary epoch that does not change while the device is open. Within a channel timestamps never decrease in delivery order. `time_resolution_ns` declares the granularity in nanoseconds, from 1 ns to 1 ms; the stamp must lie within one resolution step of the event it times. `delivery_latency_ns` declares, in nanoseconds and at most 100 ms, how much later than its timestamp an event can reach the host. Faults and measured baud rates may come without a timestamp.

## Device values, identity and signing

`battery_voltage` reports the battery voltage in millivolts. `ignition_state` reads a pin of `ignition_pins` (another pin: `vehiqlabs_VCI_INVALID`) as `vehiqlabs_VCI_IGNITION_OFF` or `vehiqlabs_VCI_IGNITION_ON`. `device_reset` restarts the device's controllers. The host closes every channel of the device before it resets the device, and a reset while a channel of the device is open is `vehiqlabs_VCI_INVALID`; channels opened after the reset run on the restarted controllers.

`set_programming_voltage(device, pin, mode, millivolts)` drives one pin of `programming_pins`: `vehiqlabs_VCI_PROGRAMMING_VOLTAGE` applies `millivolts`, `vehiqlabs_VCI_PROGRAMMING_GROUND` shorts the pin to ground, `vehiqlabs_VCI_PROGRAMMING_OFF` switches it off. One pin carries programming voltage at a time; driving another pin switches the first off. `vehiqlabs_VCI_INVALID` answers a pin outside `programming_pins`, an unknown mode, `vehiqlabs_VCI_PROGRAMMING_VOLTAGE` with 0 mV, and `vehiqlabs_VCI_PROGRAMMING_OFF` or `vehiqlabs_VCI_PROGRAMMING_GROUND` with a voltage other than 0. `vehiqlabs_VCI_UNSUPPORTED` answers a voltage outside `programming_lowest_mv` to `programming_highest_mv` of the module type and `vehiqlabs_VCI_PROGRAMMING_GROUND` on a device that cannot short the pin. `programming_voltage` reports the voltage on the driven pin in millivolts, 0 when it is off or grounded.

`device_identity` gives the same identity every time: the serial number as text and, with `vehiqlabs_VCI_DEVICE_IDENTITY_FLAG_SECURE_ELEMENT`, the device's ECDSA P-256 public key (`key_algorithm` `vehiqlabs_VCI_KEY_ECDSA_P256`, otherwise `vehiqlabs_VCI_KEY_NONE`) as 64 bytes (x then y, big-endian). `device_sign` signs a 32-byte challenge with that key: the device hashes with SHA-256 the 25 ASCII bytes of `vehiqlabs_VCI_SIGN_CONTEXT` (`vehiqlabs VCI challenge 1`, without a NUL) followed by the 32 challenge bytes, and signs that hash with ECDSA; the signature is r then s, 32 bytes each, big-endian. The key never leaves the device and signs nothing else. A device that also needs a key for another purpose, such as a TLS identity, uses a separate key, or this same rule with a context of its own that differs from `vehiqlabs_VCI_SIGN_CONTEXT`, so that no signature made for one purpose is valid for another.
