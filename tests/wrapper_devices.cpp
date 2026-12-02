#include "wrapper.hpp"

#include <array>
#include <cstdint>
#include <string_view>

namespace wrapper_test {
	void check_listings(const vehiqlabs_vci_table& table)
	{
		std::uint32_t count = 0;
		expect(table.module_types(table.instance, nullptr, 0, &count) == vehiqlabs_VCI_OK && count == 1, "the module types are counted");
		std::array<vehiqlabs_vci_route, 2> routes{};
		expect(table.module_routes(table.instance, 0, routes.data(), 2, &count) == vehiqlabs_VCI_OK && count == 3, "a short listing reports the total");
		expect(table.module_routes(table.instance, 1, routes.data(), 2, &count) == vehiqlabs_VCI_INVALID, "an unknown module type is invalid");
		std::array<vehiqlabs_vci_device_entry, 2> entries{};
		expect(table.devices(table.instance, entries.data(), 1, &count) == vehiqlabs_VCI_OK && count == 2 && entries[0].key == 1 && entries[1].key == 0,
			   "a short device listing writes what fits");
		expect(table.devices(table.instance, entries.data(), 2, &count) == vehiqlabs_VCI_OK && count == 2 && entries[1].key == 2,
			   "the devices are listed");
		const vehiqlabs_vci_table failing = entered("no devices", vehiqlabs_VCI_OK);
		expect(failing.devices(failing.instance, entries.data(), 2, &count) == vehiqlabs_VCI_LOST, "a failed listing gives its result");
		expect(failing.close(failing.instance) == vehiqlabs_VCI_OK, "the instance without devices closes");
		const vehiqlabs_vci_table crowded = entered("too many devices", vehiqlabs_VCI_OK);
		expect(crowded.devices(crowded.instance, entries.data(), 2, &count) == vehiqlabs_VCI_IO, "a listing too long to count is IO");
		expect(crowded.close(crowded.instance) == vehiqlabs_VCI_OK, "the instance with too many devices closes");
	}

	vehiqlabs_vci_device* opened(const vehiqlabs_vci_table& table, std::uint64_t key)
	{
		vehiqlabs_vci_device* device = nullptr;
		vehiqlabs_vci_device_info info{};
		expect(table.device_open(table.instance, key, &device, &info) == vehiqlabs_VCI_OK && device != nullptr, "the device opens");
		expect(std::string_view{info.hardware_name} == "Hardware", "the device information is passed on");
		return device;
	}

	void check_device(const vehiqlabs_vci_table& table)
	{
		vehiqlabs_vci_device* device = nullptr;
		vehiqlabs_vci_device_info info{};
		expect(table.device_open(table.instance, 3, &device, &info) == (can_throw ? vehiqlabs_VCI_IO : vehiqlabs_VCI_INVALID),
			   "an exception in device_open is IO");
		expect(table.device_open(table.instance, 4, &device, &info) == vehiqlabs_VCI_IO, "a null device is IO");
		expect(table.device_open(table.instance, 9, &device, &info) == vehiqlabs_VCI_INVALID && device == nullptr, "an unknown key is invalid");
		vehiqlabs_vci_device* const first = opened(table, 1);
		vehiqlabs_vci_device* const second = opened(table, 2);
		std::uint32_t value = 0;
		expect(table.device_reset(first) == vehiqlabs_VCI_OK, "reset");
		expect(table.device_reset(second) == vehiqlabs_VCI_UNSUPPORTED, "reset without the capability of the module type is unsupported");
		expect(table.battery_voltage(first, &value) == vehiqlabs_VCI_OK && value == 12000, "battery voltage");
		expect(table.battery_voltage(second, &value) == vehiqlabs_VCI_UNSUPPORTED, "battery voltage without the capability is unsupported");
		expect(table.set_programming_voltage(first, 12, vehiqlabs_VCI_PROGRAMMING_VOLTAGE, 5000) == vehiqlabs_VCI_OK, "programming voltage");
		expect(table.programming_voltage(first, &value) == (can_throw ? vehiqlabs_VCI_IO : vehiqlabs_VCI_OK), "an exception in a value is IO");
		expect(table.ignition_state(first, 1, &value) == vehiqlabs_VCI_OK && value == vehiqlabs_VCI_IGNITION_ON, "ignition");
		value = 77;
		expect(table.ignition_state(first, 2, &value) == vehiqlabs_VCI_INVALID && value == 77, "a refused value writes nothing");
		expect(table.ignition_state(first, 3, &value) == vehiqlabs_VCI_IO && value == 77, "an error of vehiqlabs_VCI_OK is IO and writes nothing");
		vehiqlabs_vci_device_identity identity{};
		expect(table.device_identity(first, &identity) == vehiqlabs_VCI_OK && std::string_view{identity.serial} == "SERIAL-1", "identity");
		vehiqlabs_vci_challenge challenge{};
		challenge.bytes[0] = 0x5A;
		vehiqlabs_vci_signature signature{};
		expect(table.device_sign(first, &challenge, &signature) == vehiqlabs_VCI_OK && signature.bytes[0] == 0x5A, "sign");
		expect(table.device_sign(second, &challenge, &signature) == vehiqlabs_VCI_UNSUPPORTED, "sign without the capability is unsupported");
		vehiqlabs_vci_can_setup setup{};
		setup.pin_high = 6;
		expect(table.can_running(first, &setup) == vehiqlabs_VCI_OK && setup.nominal.bit_rate == 500000, "the running setup is read");
		setup = {};
		expect(table.can_running(first, &setup) == vehiqlabs_VCI_IO && setup.nominal.bit_rate == 0, "a failed read leaves the setup");
		expect(table.can_running(second, &setup) == vehiqlabs_VCI_UNSUPPORTED, "the running setup without the capability is unsupported");
		expect(table.can_check(second, &setup) == vehiqlabs_VCI_INVALID, "a check passes on the result of the device");
		const vehiqlabs_vci_uart_setup uart{};
		expect(table.uart_check(second, &uart) == vehiqlabs_VCI_UNSUPPORTED, "a group the module type lacks is unsupported");
		expect(table.uart_check(first, &uart) == vehiqlabs_VCI_OK, "a UART check is passed on");
		const int before = destroyed();
		expect(table.device_close(second) == vehiqlabs_VCI_OK && destroyed() == before + 1, "the device closes and is destroyed");
		expect(table.device_close(first) == vehiqlabs_VCI_OK, "the first device closes");
	}
}
