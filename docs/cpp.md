# The C++ wrapper

`vehiqlabs_vci.hpp` lets a VCI maker write a plug-in in C++23. It is a set of headers, `vehiqlabs_vci.hpp` and the `vehiqlabs_vci_*.hpp` it includes, on top of `vehiqlabs_vci.h`, and needs nothing else. The plug-in writes a class for its instance, one for its devices and one for the channels of each bus group it drives; the header fills the table of [the interface](abi.md) from them. The exported entry and every function of the table stay that C interface: no C++ type, name or exception crosses it, and every contract of [the interface](abi.md) and of the [bus groups](groups.md) holds unchanged.

It needs C++23 with `std::expected`. It works with and without C++ exceptions and needs no RTTI, so a plug-in may build with `-fno-exceptions -fno-rtti`; the CI of this repository runs every test in both modes. The CI of this repository builds it with GCC 13 on Ubuntu 24.04, the GCC of MSYS2 on Windows, the MSVC of the Visual Studio on the Windows Server 2025 runner and Apple clang on macOS 15 on Intel. Clang before version 19 has `std::expected` only with libc++.

## An example

```cpp
#include <vehiqlabs_vci.hpp>

#include <vector>

using vehiqlabs::vci::answer;
using vehiqlabs::vci::opening;
using vehiqlabs::vci::result;

class Can {
public:
	result wait(std::uint64_t timeout_ns);
	void wake();
	result transmit(const vehiqlabs_vci_can_frame& frame, std::uint32_t& driver_status);
	answer<std::size_t> receive(std::span<vehiqlabs_vci_can_event> events);
};

class Device {
public:
	result can_check(const vehiqlabs_vci_can_setup& setup) const;
	opening<Can> can_open(const vehiqlabs_vci_can_setup& setup, vehiqlabs_vci_channel_info& info);
};

class Instance {
public:
	static constexpr std::uint64_t capabilities = vehiqlabs_VCI_CAP_CAN;

	static opening<Instance> open(const vehiqlabs_vci_host& host, std::string_view config);
	std::span<const vehiqlabs_vci_module_type> module_types() const;
	answer<std::vector<vehiqlabs_vci_route>> module_routes(std::uint32_t type) const;
	std::vector<vehiqlabs_vci_device_entry> devices() const;
	opening<Device> device_open(std::uint64_t key, vehiqlabs_vci_device_info& info);
};

vehiqlabs_VCI_ENTRY(example_entry)
{
	return vehiqlabs::vci::enter<Instance>(host, table);
}
```

`sample/cpp/` is a complete plug-in written this way, `example_cpp_vci`. Its device class tells the header through `capabilities()` which capabilities each of its two module types has, and its channels report a lost device; [the samples](README.md#the-samples) describe it next to the C sample.

## Members

A member has the name of the function of the table it serves, without the prefix of the object it belongs to: `device_reset` is `reset()` of the device class, `channel_flush` is `flush()` of a channel class, `can_transmit` is `transmit()` and `can_set_timing` is `set_timing()` of the CAN channel class. The functions that read or check a setup or open a channel keep their group. The channel class of a group is the class its open function returns; one class may serve several groups.

| Function of the table | Class | Member |
| --- | --- | --- |
| `close` | instance | `close()` if it has one, then the destructor |
| `module_types`, `module_routes`, `devices` | instance | `module_types()`, `module_routes(type)`, `devices()` |
| `device_open` | instance | `device_open(key, info)`, which returns the device class |
| `device_close` | device | `close()` if it has one, then the destructor |
| `device_reset` | device | `reset()` |
| `battery_voltage` | device | `battery_voltage()` |
| `set_programming_voltage`, `programming_voltage` | device | `set_programming_voltage(pin, mode, millivolts)`, `programming_voltage()` |
| `ignition_state` | device | `ignition_state(pin)` |
| `device_identity`, `device_sign` | device | `identity()`, `sign(challenge)` |
| `channel_close` | every channel class | `close()` if it has one, then the destructor |
| `channel_wait`, `channel_wake` | every channel class | `wait(timeout_ns)`, `wake()` |
| `channel_flush` | every channel class | `flush()` |
| `can_running`, `can_check`, `can_open` | device | `can_running(setup)`, `can_check(setup)`, `can_open(setup, info)` |
| `can_transmit`, `can_receive` | CAN channel | `transmit(frame, driver_status)`, `receive(events)` |
| `can_accept`, `can_set_timing` | CAN channel | `accept(ids)`, `set_timing(nominal, data)` |
| `uart_check`, `uart_open` | device | `uart_check(setup)`, `uart_open(setup, info)` |
| `uart_send`, `uart_receive`, `uart_set_baud_rate` | UART channel | `send(pattern, driver_status)`, `receive(events)`, `set_baud_rate(baud_rate)` |
| `j1850_check`, `j1850_open` | device | `j1850_check(setup)`, `j1850_open(setup, info)` |
| `j1850_transmit`, `j1850_receive`, `j1850_set_bit_rate` | J1850 channel | `transmit(frame, driver_status)`, `receive(events)`, `set_bit_rate(bit_rate)` |
| `ethernet_open` | device | `ethernet_open(setup, info)` |
| `ethernet_state`, `ethernet_receive`, `ethernet_addresses` | Ethernet channel | `state()`, `receive(events)`, `addresses()` |
| `set_ethernet_activation` | Ethernet channel | `set_activation(is_active)` |
| `ip_open` | Ethernet channel | `ip_open(setup, info)`, which returns the IP socket class |
| `ip_send`, `ip_receive` | IP socket | `send(packet, driver_status)`, `receive(events)` |

- The instance class also has `capabilities` and `open()`. Each entry calls `open()` with the host record and the configuration text and fills a new table; an instance that cannot exist twice answers `vehiqlabs_VCI_IN_USE` there.
- A member that returns a result code returns `result`, a code of the interface. A member that gives a value returns `answer<T>`, which is `std::expected<T, result>`; a member that opens an object returns `opening<T>`, an `answer` of a `std::unique_ptr<T>`. A listing returns a sized range of records, such as an array, a `std::span` or a `std::vector`, or an `answer` of one. A receive function writes into the `std::span` it is given and returns the number of events it wrote.
- A sending member, `transmit()` or `send()`, gets the host's `driver_status` word as a reference that the header has set to 0, so the word is always written. `set_activation()` of the Ethernet channel class gets the value of `set_ethernet_activation` as a `bool`; a value above 1 is `vehiqlabs_VCI_INVALID` without a call.
- Apart from `driver_status`, the header writes a record, a value, a count or a handle to the host only when the member answers `vehiqlabs_VCI_OK`, and it writes a listing as [listings](abi.md#listings) state. An `answer` or `opening` whose error is `vehiqlabs_VCI_OK` is no answer: the header passes `vehiqlabs_VCI_IO` on and writes nothing.

## Capabilities

`capabilities` of the instance class is the `capabilities` field of the table. A bit with functions ([capabilities](abi.md#capabilities)) is declared exactly when the classes have the members of those functions, and anything else does not compile: a declared bit whose member is missing, a member whose bit is not declared, a feature without its group, and a class that lacks a member every plug-in has. Each of these errors says in plain words what is missing and which member to add or bit to declare, such as `vehiqlabs_VCI_CAP_RESET is declared, so the device class needs: result reset()`; `tests/rejected.cmake` lists every message with the plug-in that triggers it. `vehiqlabs_VCI_CAP_FLUSH` concerns every channel: when it is declared, the channel class of each declared group has `flush()`, and with `vehiqlabs_VCI_CAP_ETHERNET` the IP socket class has it too. Only the functions of declared bits are in the table.

A device class may have `std::uint64_t capabilities() const`, the capabilities of the device's module type. For a function whose bit that device lacks, the header answers `vehiqlabs_VCI_UNSUPPORTED` without calling the class and without judging the arguments, as [results](abi.md#results) asks, on the device and on its channels and sockets. Without the member, a device has every declared bit.

## Handles, threads and failures

- The instance handle and a device handle are the object of the class itself. A channel handle is an object of the header that owns the object of the channel class and keeps the capabilities of the device the channel was opened on; an IP socket keeps those of its Ethernet channel. A close function calls `close()` of the class when it has one and returns its result; in any case it then destroys the object, so its destructor releases the hardware. An open function that gives a null pointer answers `vehiqlabs_VCI_IO`.
- The header calls the members on the threads the host uses for their functions ([threading](abi.md#threading)) and adds no lock and no state shared between calls; a class follows the same rules as a plug-in in C.
- With C++ exceptions, an exception that leaves a member becomes `vehiqlabs_VCI_IO`, because the interface defines no code of its own for a failure inside a plug-in and counts every value it does not define as `vehiqlabs_VCI_IO` ([results](abi.md#results)). An exception from `wake()` is dropped, because `channel_wake` returns nothing. A destructor does not throw. Without exceptions the header catches nothing, and a member reports every failure through its result.

## Text fields

`vehiqlabs::vci::text` holds the text of a 64-byte field of a record; it is made explicitly from a string literal or by `text::of()`. It accepts 1 to 63 printable ASCII characters without the apostrophe: a string literal is checked when the plug-in compiles (`text{"Example_Model"}`), and `text::of()` checks text at run time and gives no value for one that breaks the rule. A literal that breaks the rule does not compile; the error names `a_text_holds_1_to_63_printable_ascii_characters_without_apostrophe`. `write()` fills a field with the text, its NUL and zeros after it. The firmware name, the one text that may be empty, stays all zero when it is empty.

## Building

The C++ sample builds with CMake as the target `example_cpp_vci` (option `vehiqlabs_VCI_CPP_SAMPLE`), together with the tests that CTest runs: one calls every function of a table through the header, the contract test and the sample test load the C and C++ samples as a host does ([the samples](README.md#the-samples)), and the others are plug-ins that must not compile, each checked for its message. A plug-in links its language runtime statically: `/MT` with MSVC, `-static` with MinGW-w64, and on Linux `-static-libstdc++ -static-libgcc` with `-Wl,--exclude-libs,ALL`, which keeps the symbols of the runtime hidden. On Linux:

```
c++ -std=c++23 -O2 -fPIC -shared -fvisibility=hidden -Iinclude -Isample sample/cpp/*.cpp -o example_cpp_vci.so -static-libstdc++ -static-libgcc -Wl,--exclude-libs,ALL -lpthread
./contract ./example_cpp_vci.so --partner 2
```

The second line runs the contract test, built as [building the sample](README.md#building-the-sample) shows. For 32-bit x86 Windows add `sample/exports.def`.
