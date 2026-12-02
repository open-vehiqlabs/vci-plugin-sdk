#include "samples.hpp"

#include <array>
#include <cstdint>
#include <iostream>
#include <string>
#include <string_view>
#include <utility>

namespace samples_test {
	constexpr std::array samples{
		sample{.plugin = "example_vci",
			   .full_type = "Example_Loopback",
			   .basic_type = "Example_Loopback_Basic",
			   .full_capabilities = vehiqlabs_VCI_CAP_ROUTING | vehiqlabs_VCI_CAP_IDENTITY | vehiqlabs_VCI_CAP_CAN | vehiqlabs_VCI_CAP_CAN_FD |
									vehiqlabs_VCI_CAP_CAN_RETIME | vehiqlabs_VCI_CAP_UART | vehiqlabs_VCI_CAP_UART_FIVE_BAUD |
									vehiqlabs_VCI_CAP_UART_RETIME,
			   .basic_capabilities = vehiqlabs_VCI_CAP_ROUTING | vehiqlabs_VCI_CAP_CAN | vehiqlabs_VCI_CAP_CAN_FD | vehiqlabs_VCI_CAP_UART |
									 vehiqlabs_VCI_CAP_UART_FIVE_BAUD,
			   .route_count = 3,
			   .is_single_instance = true,
			   .can_unplug = false},
		sample{.plugin = "example_cpp_vci",
			   .full_type = "Example_Can",
			   .basic_type = "Example_Can_Basic",
			   .full_capabilities = vehiqlabs_VCI_CAP_CAN | vehiqlabs_VCI_CAP_CAN_RETIME,
			   .basic_capabilities = vehiqlabs_VCI_CAP_CAN,
			   .route_count = 1,
			   .is_single_instance = false,
			   .can_unplug = true},
	};

	void check_capabilities(const vehiqlabs_vci_table& table)
	{
		const std::array functions{
			std::pair{vehiqlabs_VCI_CAP_RESET, table.device_reset != nullptr},
			std::pair{vehiqlabs_VCI_CAP_BATTERY, table.battery_voltage != nullptr},
			std::pair{vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE, table.set_programming_voltage != nullptr && table.programming_voltage != nullptr},
			std::pair{vehiqlabs_VCI_CAP_IGNITION, table.ignition_state != nullptr},
			std::pair{vehiqlabs_VCI_CAP_IDENTITY, table.device_identity != nullptr},
			std::pair{vehiqlabs_VCI_CAP_SIGN, table.device_sign != nullptr},
			std::pair{vehiqlabs_VCI_CAP_FLUSH, table.channel_flush != nullptr},
			std::pair{vehiqlabs_VCI_CAP_CAN_RUNNING, table.can_running != nullptr},
			std::pair{vehiqlabs_VCI_CAP_CAN,
					  table.can_check != nullptr && table.can_open != nullptr && table.can_transmit != nullptr && table.can_receive != nullptr},
			std::pair{vehiqlabs_VCI_CAP_CAN_FILTER, table.can_accept != nullptr},
			std::pair{vehiqlabs_VCI_CAP_CAN_RETIME, table.can_set_timing != nullptr},
			std::pair{vehiqlabs_VCI_CAP_UART,
					  table.uart_check != nullptr && table.uart_open != nullptr && table.uart_send != nullptr && table.uart_receive != nullptr},
			std::pair{vehiqlabs_VCI_CAP_UART_RETIME, table.uart_set_baud_rate != nullptr},
		};
		for (const auto& [bit, is_present] : functions)
			expect(has(table.capabilities, bit) == is_present, "a capability is declared exactly when its functions are present");
		expect(table.close != nullptr && table.module_types != nullptr && table.module_routes != nullptr && table.devices != nullptr &&
				   table.device_open != nullptr && table.device_close != nullptr && table.channel_close != nullptr && table.channel_wait != nullptr &&
				   table.channel_wake != nullptr,
			   "every function that is always present is there");
	}

	void check_listings(const vehiqlabs_vci_table& table, const sample& tested)
	{
		std::array<vehiqlabs_vci_module_type, 4> types{};
		std::uint32_t count = 0;
		expect(table.module_types(table.instance, nullptr, 0, &count) == vehiqlabs_VCI_OK && count == EXAMPLE_MODULE_TYPE_COUNT,
			   "the module types are counted");
		expect(table.module_types(table.instance, types.data(), static_cast<std::uint32_t>(types.size()), &count) == vehiqlabs_VCI_OK &&
				   count == EXAMPLE_MODULE_TYPE_COUNT,
			   "both module types are listed");
		const vehiqlabs_vci_module_type& full = types[EXAMPLE_FULL_TYPE];
		const vehiqlabs_vci_module_type& basic = types[EXAMPLE_BASIC_TYPE];
		expect(std::string_view{full.name} == tested.full_type && std::string_view{basic.name} == tested.basic_type, "the module types have their names");
		expect(std::string_view{full.vendor} == EXAMPLE_VENDOR && std::string_view{basic.vendor} == EXAMPLE_VENDOR,
			   "the vendor is the vendor of the samples");
		expect(full.capabilities == tested.full_capabilities && basic.capabilities == tested.basic_capabilities,
			   "each module type declares its capabilities");
		expect((full.capabilities | basic.capabilities) == table.capabilities, "the table declares every capability of a module type");

		for (std::uint32_t type = 0; type < EXAMPLE_MODULE_TYPE_COUNT; ++type) {
			std::array<vehiqlabs_vci_route, 4> listed{};
			expect(table.module_routes(table.instance, type, listed.data(), static_cast<std::uint32_t>(listed.size()), &count) == vehiqlabs_VCI_OK &&
					   count == tested.route_count,
				   "a module type lists its routes");
			expect(listed[0].bus == vehiqlabs_VCI_BUS_CAN_HIGH_SPEED && listed[0].pin_count == 2 && listed[0].pins[0].pin == EXAMPLE_CAN_HIGH_PIN &&
					   listed[0].pins[1].pin == EXAMPLE_CAN_LOW_PIN && listed[0].lowest_rate == EXAMPLE_CAN_LOWEST_RATE &&
					   listed[0].highest_rate == EXAMPLE_CAN_HIGHEST_RATE,
				   "the first route is high-speed CAN on the CAN pins of the samples");
			std::array<vehiqlabs_vci_route, 1> short_room{};
			expect(table.module_routes(table.instance, type, short_room.data(), 1, &count) == vehiqlabs_VCI_OK && count == tested.route_count,
				   "a short listing reports the total");
		}
		std::array<vehiqlabs_vci_route, 4> unknown{};
		expect(table.module_routes(table.instance, EXAMPLE_MODULE_TYPE_COUNT, unknown.data(), static_cast<std::uint32_t>(unknown.size()), &count) ==
				   vehiqlabs_VCI_INVALID,
			   "a module type beyond the listing is invalid");

		std::array<vehiqlabs_vci_device_entry, 4> entries{};
		expect(table.devices(table.instance, entries.data(), 1, &count) == vehiqlabs_VCI_OK && count == EXAMPLE_DEVICE_COUNT && entries[1].key == 0,
			   "a short device listing writes what fits and reports the total");
		expect(table.devices(table.instance, entries.data(), static_cast<std::uint32_t>(entries.size()), &count) == vehiqlabs_VCI_OK &&
				   count == EXAMPLE_DEVICE_COUNT,
			   "both devices are listed");
		expect(entries[0].key == 1 && entries[1].key == 2 && (entries[0].flags & vehiqlabs_VCI_DEVICE_ENTRY_FLAG_AVAILABLE) != 0,
			   "the devices have the keys 1 and 2 and are available");
		expect(std::string_view{entries[0].name} == EXAMPLE_FIRST_DEVICE_NAME && std::string_view{entries[1].name} == EXAMPLE_SECOND_DEVICE_NAME,
			   "the devices have their names");
		expect(std::string_view{entries[0].module_type} == tested.full_type && std::string_view{entries[1].module_type} == tested.basic_type,
			   "the first device is of the full module type and the second of the basic one");
	}

	void check_devices(const vehiqlabs_vci_table& table)
	{
		vehiqlabs_vci_device* device = nullptr;
		vehiqlabs_vci_device_info info{};
		expect(table.device_open(table.instance, 0, &device, &info) == vehiqlabs_VCI_INVALID, "the key 0 is invalid");
		expect(table.device_open(table.instance, EXAMPLE_DEVICE_COUNT + 1, &device, &info) == vehiqlabs_VCI_INVALID, "an unknown key is invalid");
		device = open_device(table, 1);
		vehiqlabs_vci_device* again = nullptr;
		expect(table.device_open(table.instance, 1, &again, &info) == vehiqlabs_VCI_IN_USE, "an open device is in use");
		expect(table.device_close(device) == vehiqlabs_VCI_OK, "the device closes");
	}

	void check_identity(const vehiqlabs_vci_table& table, const sample& tested)
	{
		vehiqlabs_vci_device* const full = open_device(table, 1);
		vehiqlabs_vci_device* const basic = open_device(table, 2);
		vehiqlabs_vci_device_identity identity{};
		expect(table.device_identity(full, &identity) == vehiqlabs_VCI_OK && std::string_view{identity.serial} == EXAMPLE_FIRST_DEVICE_SERIAL &&
				   identity.key_algorithm == vehiqlabs_VCI_KEY_NONE,
			   "the full module type gives its serial number");
		expect(table.device_identity(basic, &identity) ==
				   (has(tested.basic_capabilities, vehiqlabs_VCI_CAP_IDENTITY) ? vehiqlabs_VCI_OK : vehiqlabs_VCI_UNSUPPORTED),
			   "a module type without identity gives none");
		expect(table.device_close(full) == vehiqlabs_VCI_OK && table.device_close(basic) == vehiqlabs_VCI_OK, "the devices close");
	}

	void check_sample(vehiqlabs_vci_entry_function entry, const sample& tested)
	{
		check_entry(entry, tested);
		vehiqlabs_vci_table table{};
		expect(enter(entry, "", table) == vehiqlabs_VCI_OK, "the entry opens an instance");
		check_capabilities(table);
		check_listings(table, tested);
		check_devices(table);
		if (has(table.capabilities, vehiqlabs_VCI_CAP_IDENTITY))
			check_identity(table, tested);
		check_can(table, tested);
		if (has(table.capabilities, vehiqlabs_VCI_CAP_UART))
			check_uart(table, tested);
		expect(table.close(table.instance) == vehiqlabs_VCI_OK, "the instance closes");
		if (tested.can_unplug) {
			check_configuration(entry);
			check_unplug(entry);
		}
	}

	int run(std::string_view path, std::string_view name)
	{
		const vehiqlabs_vci_entry_function entry = entry_of(std::string{path}.c_str());
		if (entry == nullptr) {
			std::cerr << path << " does not load or has no entry\n";
			return 2;
		}
		for (const sample& tested : samples) {
			if (tested.plugin != name)
				continue;
			check_sample(entry, tested);
			if (failures() != 0)
				return 1;
			std::cout << "every check of " << name << " passed\n";
			return 0;
		}
		std::cerr << name << " is no sample of this test\n";
		return 2;
	}
}

int main(int argc, char** argv)
{
	if (argc != 3) {
		std::cerr << "usage: samples <plug-in file> <sample name>\n";
		return 2;
	}
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
	try {
		return samples_test::run(argv[1], argv[2]);
	}
	catch (...) {
		std::cerr << "an exception left the test\n";
		return 1;
	}
#else
	return samples_test::run(argv[1], argv[2]);
#endif
}
