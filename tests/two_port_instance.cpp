#include "two_port.hpp"

#include <array>
#include <cstdint>
#include <memory>
#include <string_view>
#include <vector>

namespace two_port {
	namespace {
		Hardware& shared_hardware()
		{
			static Hardware hardware;
			return hardware;
		}
	}

	opening<Instance> Instance::open(const vehiqlabs_vci_host&, std::string_view config)
	{
		if (!config.empty())
			return std::unexpected{vehiqlabs_VCI_INVALID};
		return std::make_unique<Instance>();
	}

	std::array<vehiqlabs_vci_module_type, 1> Instance::module_types() noexcept
	{
		std::array<vehiqlabs_vci_module_type, 1> types{};
		types[0].capabilities = capabilities;
		text{"Example_TwoPort"}.write(types[0].name);
		text{"Example"}.write(types[0].vendor);
		return types;
	}

	answer<std::array<vehiqlabs_vci_route, port_count>> Instance::module_routes(std::uint32_t type) noexcept
	{
		if (type != 0)
			return std::unexpected{vehiqlabs_VCI_INVALID};
		std::array<vehiqlabs_vci_route, port_count> routes{};
		for (std::uint32_t port = 0; port < port_count; ++port) {
			vehiqlabs_vci_route& route = routes[port];
			route.bus = vehiqlabs_VCI_BUS_CAN_HIGH_SPEED;
			route.controller = port;
			route.connector = vehiqlabs_VCI_CONNECTOR_VEHICLE;
			route.pin_count = 2;
			route.lowest_rate = rates.front();
			route.highest_rate = rates.back();
			route.pins[0] = {.role = vehiqlabs_VCI_PIN_CAN_HIGH, .pin = pins_of[port][0], .reserved = {}};
			route.pins[1] = {.role = vehiqlabs_VCI_PIN_CAN_LOW, .pin = pins_of[port][1], .reserved = {}};
		}
		return routes;
	}

	std::vector<vehiqlabs_vci_device_entry> Instance::devices()
	{
		std::vector<vehiqlabs_vci_device_entry> entries(1);
		entries[0].key = device_key;
		entries[0].flags = vehiqlabs_VCI_DEVICE_ENTRY_FLAG_AVAILABLE;
		text{"Example_TwoPort"}.write(entries[0].module_type);
		text{"two-port"}.write(entries[0].name);
		return entries;
	}

	opening<Device> Instance::device_open(std::uint64_t key, vehiqlabs_vci_device_info& info)
	{
		Hardware& hardware = shared_hardware();
		const std::scoped_lock lock{hardware.guard};
		if (key != device_key)
			return std::unexpected{vehiqlabs_VCI_INVALID};
		if (hardware.is_device_open)
			return std::unexpected{vehiqlabs_VCI_IN_USE};
		hardware.is_device_open = true;
		text{"Example two-port adapter"}.write(info.hardware_name);
		return std::make_unique<Device>(hardware);
	}
}

vehiqlabs_VCI_ENTRY(two_port_entry)
{
	return vehiqlabs::vci::enter<two_port::Instance>(host, table);
}
