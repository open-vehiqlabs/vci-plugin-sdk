#include "wrapper.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace wrapper_test {
	int& failures()
	{
		static int count = 0;
		return count;
	}

	void expect(bool is_met, const char* what)
	{
		if (!is_met) {
			std::cerr << "FAIL " << what << '\n';
			++failures();
		}
	}

	vehiqlabs_vci_host host_of(std::string_view config)
	{
		vehiqlabs_vci_host host{};
		host.size = sizeof host;
		host.abi_major = vehiqlabs_VCI_ABI_MAJOR;
		host.abi_minor = vehiqlabs_VCI_ABI_MINOR;
		std::memcpy(host.config, config.data(), config.size());
		return host;
	}

	vehiqlabs_vci_table entered(std::string_view config, result expected)
	{
		const vehiqlabs_vci_host host = host_of(config);
		vehiqlabs_vci_table table{};
		table.size = sizeof table;
		expect(vehiqlabs::vci::enter<Instance>(&host, &table) == expected, "the entry gives the expected result");
		return table;
	}

	void check_text()
	{
		constexpr text literal{"Example_Name"};
		static_assert(literal.view() == "Example_Name");
		expect(!text::of("").has_value(), "an empty text is refused");
		expect(!text::of("it's").has_value(), "an apostrophe is refused");
		expect(!text::of(std::string_view{"a\0b", 3}).has_value(), "a NUL inside is refused");
		expect(!text::of("tab\t").has_value(), "a control character is refused");
		expect(!text::of("del\x7F").has_value(), "a character above 0x7E is refused");
		expect(!text::of(std::string(64, 'x')).has_value(), "64 characters are refused");
		const std::optional<text> longest = text::of(std::string(63, 'x'));
		expect(longest.has_value() && longest->view() == std::string(63, 'x'), "63 characters are a text");
		std::array<char, vehiqlabs_VCI_TEXT_SIZE> field{};
		field.fill('x');
		text{"ab"}.write(field);
		expect(field[0] == 'a' && field[1] == 'b' && std::all_of(field.begin() + 2, field.end(), [](char byte) { return byte == 0; }),
			   "a written text ends with a NUL and zeros");
	}

	void check_entry()
	{
		vehiqlabs_vci_host host = host_of("");
		vehiqlabs_vci_table table{};
		table.size = sizeof table;
		expect(vehiqlabs::vci::enter<Instance>(nullptr, &table) == vehiqlabs_VCI_INVALID, "a null host is invalid");
		expect(vehiqlabs::vci::enter<Instance>(&host, nullptr) == vehiqlabs_VCI_INVALID, "a null table is invalid");
		host.abi_major = vehiqlabs_VCI_ABI_MAJOR + 1;
		expect(vehiqlabs::vci::enter<Instance>(&host, &table) == vehiqlabs_VCI_UNSUPPORTED, "another major version is unsupported");
		host = host_of("");
		host.abi_minor = vehiqlabs_VCI_ABI_MINOR + 1;
		expect(vehiqlabs::vci::enter<Instance>(&host, &table) == vehiqlabs_VCI_UNSUPPORTED, "another minor version is unsupported before 1.0");
		host = host_of("");
		std::memset(host.config, 'x', sizeof host.config);
		expect(vehiqlabs::vci::enter<Instance>(&host, &table) == vehiqlabs_VCI_INVALID, "a configuration without NUL is invalid");
		host = host_of("");
		host.config[10] = 'x';
		expect(vehiqlabs::vci::enter<Instance>(&host, &table) == vehiqlabs_VCI_INVALID, "a byte after the NUL is invalid");
		const vehiqlabs_vci_table refused = entered("refuse", vehiqlabs_VCI_IN_USE);
		expect(refused.instance == nullptr && refused.close == nullptr && refused.size == sizeof refused, "a refused entry writes no table");
		const vehiqlabs_vci_table thrown = entered("throw", can_throw ? vehiqlabs_VCI_IO : vehiqlabs_VCI_OK);
		if (can_throw)
			expect(thrown.instance == nullptr && thrown.close == nullptr && thrown.size == sizeof thrown, "an entry that throws writes no table");
		else
			expect(thrown.close(thrown.instance) == vehiqlabs_VCI_OK, "an entry that cannot throw opens");
		const vehiqlabs_vci_table null = entered("null", vehiqlabs_VCI_IO);
		expect(null.instance == nullptr && null.close == nullptr, "an instance that opens as null is IO and writes no table");

		host = host_of("refuse");
		host.size = offsetof(vehiqlabs_vci_host, reserved);
		vehiqlabs_vci_table short_host_table{};
		short_host_table.size = sizeof short_host_table;
		expect(vehiqlabs::vci::enter<Instance>(&host, &short_host_table) == vehiqlabs_VCI_OK,
			   "a host record without the configuration opens with an empty configuration");
		expect(short_host_table.close(short_host_table.instance) == vehiqlabs_VCI_OK, "the instance of a short host record closes");
		host.size = offsetof(vehiqlabs_vci_host, reserved) - 1;
		expect(vehiqlabs::vci::enter<Instance>(&host, &table) == vehiqlabs_VCI_INVALID, "a host record without its revisions is invalid");
		host = host_of("");
		vehiqlabs_vci_table tiny{};
		tiny.size = offsetof(vehiqlabs_vci_table, close) - 1;
		expect(vehiqlabs::vci::enter<Instance>(&host, &tiny) == vehiqlabs_VCI_INVALID, "a table without room for its instance is invalid");

		host = host_of("");
		std::vector<unsigned char> room(sizeof(vehiqlabs_vci_table) + 16, 0xAB);
		auto* const small = reinterpret_cast<vehiqlabs_vci_table*>(room.data());
		small->size = offsetof(vehiqlabs_vci_table, close) + sizeof(void*);
		expect(vehiqlabs::vci::enter<Instance>(&host, small) == vehiqlabs_VCI_OK, "a short table is filled");
		expect(small->size == sizeof(vehiqlabs_vci_table), "the table size is the full size");
		expect(room[offsetof(vehiqlabs_vci_table, close) + sizeof(void*)] == 0xAB, "nothing is written beyond the room");
		const vehiqlabs_vci_table full = entered("", vehiqlabs_VCI_OK);
		const int before = destroyed();
		expect(full.close(small->instance) == vehiqlabs_VCI_OK, "the short instance closes");
		expect(destroyed() == before + 1, "closing destroys the instance");
		expect(full.close(full.instance) == vehiqlabs_VCI_OK, "the full instance closes");
	}

	void check_table(const vehiqlabs_vci_table& table)
	{
		expect(table.size == sizeof table && table.abi_major == vehiqlabs_VCI_ABI_MAJOR && table.abi_minor == vehiqlabs_VCI_ABI_MINOR,
			   "the table version");
		expect(table.capabilities == all, "the capabilities are those declared");
		expect(table.revisions[vehiqlabs_VCI_GROUP_CAN] == vehiqlabs_VCI_REVISION_CAN &&
				   table.revisions[vehiqlabs_VCI_GROUP_UART] == vehiqlabs_VCI_REVISION_UART &&
				   table.revisions[vehiqlabs_VCI_GROUP_J1850] == vehiqlabs_VCI_REVISION_J1850 &&
				   table.revisions[vehiqlabs_VCI_GROUP_ETHERNET] == vehiqlabs_VCI_REVISION_ETHERNET && table.revisions[4] == 0,
			   "every declared group has its revision");
		const std::array present{table.close != nullptr,
								 table.module_types != nullptr,
								 table.module_routes != nullptr,
								 table.devices != nullptr,
								 table.device_open != nullptr,
								 table.device_close != nullptr,
								 table.device_reset != nullptr,
								 table.battery_voltage != nullptr,
								 table.set_programming_voltage != nullptr,
								 table.programming_voltage != nullptr,
								 table.ignition_state != nullptr,
								 table.device_identity != nullptr,
								 table.device_sign != nullptr,
								 table.channel_close != nullptr,
								 table.channel_wait != nullptr,
								 table.channel_wake != nullptr,
								 table.channel_flush != nullptr,
								 table.can_running != nullptr,
								 table.can_check != nullptr,
								 table.can_open != nullptr,
								 table.can_transmit != nullptr,
								 table.can_receive != nullptr,
								 table.can_accept != nullptr,
								 table.can_set_timing != nullptr,
								 table.uart_check != nullptr,
								 table.uart_open != nullptr,
								 table.uart_send != nullptr,
								 table.uart_receive != nullptr,
								 table.uart_set_baud_rate != nullptr,
								 table.j1850_check != nullptr,
								 table.j1850_open != nullptr,
								 table.j1850_transmit != nullptr,
								 table.j1850_receive != nullptr,
								 table.j1850_set_bit_rate != nullptr,
								 table.ethernet_open != nullptr,
								 table.ethernet_state != nullptr,
								 table.ethernet_receive != nullptr,
								 table.ethernet_addresses != nullptr,
								 table.set_ethernet_activation != nullptr,
								 table.ip_open != nullptr,
								 table.ip_send != nullptr,
								 table.ip_receive != nullptr};
		const bool is_complete = std::ranges::all_of(present, [](bool is_present) { return is_present; });
		expect(is_complete, "every function of a declared capability is present");
	}
}

namespace wrapper_test {
	int run()
	{
		check_text();
		check_entry();
		const vehiqlabs_vci_table table = entered("", vehiqlabs_VCI_OK);
		check_table(table);
		check_listings(table);
		check_device(table);
		check_channels(table);
		expect(table.close(table.instance) == vehiqlabs_VCI_OK, "the instance closes");
		if (failures() != 0)
			return 1;
		std::cout << "every check of the C++ wrapper passed\n";
		return 0;
	}
}

int main()
{
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
	try {
		return wrapper_test::run();
	}
	catch (...) {
		std::cerr << "an exception left the test\n";
		return 1;
	}
#else
	return wrapper_test::run();
#endif
}
