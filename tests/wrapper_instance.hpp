#ifndef WRAPPER_INSTANCE_HPP
#define WRAPPER_INSTANCE_HPP

#include "wrapper_plugin.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace wrapper_test {
	class Device {
	public:
		explicit Device(std::uint64_t opened_key) noexcept : key{opened_key}
		{
		}

		Device(const Device&) = delete;
		Device& operator=(const Device&) = delete;

		~Device()
		{
			++destroyed();
		}

		std::uint64_t capabilities() const noexcept
		{
			return key == 1 ? all : vehiqlabs_VCI_CAP_CAN;
		}

		result reset()
		{
			return vehiqlabs_VCI_OK;
		}

		answer<std::uint32_t> battery_voltage()
		{
			return 12000;
		}

		result set_programming_voltage(std::uint32_t pin, std::uint32_t, std::uint32_t)
		{
			return pin == 12 ? vehiqlabs_VCI_OK : vehiqlabs_VCI_INVALID;
		}

		answer<std::uint32_t> programming_voltage() const
		{
			if (key == 1)
				fail();
			return 0;
		}

		answer<std::uint32_t> ignition_state(std::uint32_t pin)
		{
			if (pin == 3)
				return std::unexpected{vehiqlabs_VCI_OK};
			if (pin != 1)
				return std::unexpected{vehiqlabs_VCI_INVALID};
			return vehiqlabs_VCI_IGNITION_ON;
		}

		answer<vehiqlabs_vci_device_identity> identity()
		{
			vehiqlabs_vci_device_identity record{};
			text{"SERIAL-1"}.write(record.serial);
			return record;
		}

		answer<vehiqlabs_vci_signature> sign(const vehiqlabs_vci_challenge& challenge)
		{
			vehiqlabs_vci_signature signature{};
			signature.bytes[0] = challenge.bytes[0];
			return signature;
		}

		result can_running(vehiqlabs_vci_can_setup& setup)
		{
			setup.nominal.bit_rate = 500000;
			return setup.pin_high == 6 ? vehiqlabs_VCI_OK : vehiqlabs_VCI_IO;
		}

		result can_check(const vehiqlabs_vci_can_setup& setup)
		{
			return setup.nominal.bit_rate == 0 ? vehiqlabs_VCI_INVALID : vehiqlabs_VCI_OK;
		}

		opening<Line> can_open(const vehiqlabs_vci_can_setup&, vehiqlabs_vci_channel_info& info)
		{
			info.flags = vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO;
			return std::make_unique<Line>();
		}

		result uart_check(const vehiqlabs_vci_uart_setup&)
		{
			return vehiqlabs_VCI_OK;
		}

		opening<Line> uart_open(const vehiqlabs_vci_uart_setup& setup, vehiqlabs_vci_channel_info&)
		{
			if (setup.baud_rate == 0)
				return nullptr;
			return std::make_unique<Line>();
		}

		result j1850_check(const vehiqlabs_vci_j1850_setup&)
		{
			return vehiqlabs_VCI_UNSUPPORTED;
		}

		opening<Line> j1850_open(const vehiqlabs_vci_j1850_setup&, vehiqlabs_vci_channel_info&)
		{
			return std::make_unique<Line>();
		}

		opening<Line> ethernet_open(const vehiqlabs_vci_ethernet_setup&, vehiqlabs_vci_channel_info&)
		{
			return std::make_unique<Line>();
		}

	private:
		std::uint64_t key;
	};

	class Entries {
	public:
		std::vector<vehiqlabs_vci_device_entry> entries;
		std::size_t total = 0;

		auto begin() const
		{
			return entries.begin();
		}

		auto end() const
		{
			return entries.end();
		}

		std::size_t size() const
		{
			return total;
		}
	};

	class Instance {
	public:
		static constexpr std::uint64_t capabilities = all;

		static opening<Instance> open(const vehiqlabs_vci_host&, std::string_view config)
		{
			if (config == "refuse")
				return std::unexpected{vehiqlabs_VCI_IN_USE};
			if (config == "throw")
				fail();
			if (config == "null")
				return nullptr;
			auto made = std::make_unique<Instance>();
			made->config = std::string{config};
			return made;
		}

		Instance() = default;
		Instance(const Instance&) = delete;
		Instance& operator=(const Instance&) = delete;

		~Instance()
		{
			++destroyed();
		}

		std::span<const vehiqlabs_vci_module_type> module_types() const noexcept
		{
			return types;
		}

		answer<std::vector<vehiqlabs_vci_route>> module_routes(std::uint32_t type) const
		{
			if (type != 0)
				return std::unexpected{vehiqlabs_VCI_INVALID};
			return std::vector<vehiqlabs_vci_route>(3);
		}

		answer<Entries> devices() const
		{
			if (config == "no devices")
				return std::unexpected{vehiqlabs_VCI_LOST};
			Entries listed{.entries = std::vector<vehiqlabs_vci_device_entry>(2), .total = 2};
			listed.entries[0].key = 1;
			listed.entries[1].key = 2;
			if (config == "too many devices")
				listed.total = std::size_t{UINT32_MAX} + 1;
			return listed;
		}

		opening<Device> device_open(std::uint64_t key, vehiqlabs_vci_device_info& info)
		{
			if (key == 3)
				fail();
			if (key == 4)
				return nullptr;
			if (key != 1 && key != 2)
				return std::unexpected{vehiqlabs_VCI_INVALID};
			text{"Hardware"}.write(info.hardware_name);
			return std::make_unique<Device>(key);
		}

	private:
		std::array<vehiqlabs_vci_module_type, 1> types{};
		std::string config;
	};
}

#endif
