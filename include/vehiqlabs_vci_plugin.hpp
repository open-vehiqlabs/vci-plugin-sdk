#ifndef vehiqlabs_VCI_PLUGIN_HPP
#define vehiqlabs_VCI_PLUGIN_HPP

#include "vehiqlabs_vci_channel_functions.hpp"
#include "vehiqlabs_vci_device_functions.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <span>
#include <string_view>

namespace vehiqlabs::vci::detail {
	template <class I>
	class plugin {
		using contract = capability_contract<I>;
		using device_calls = device_functions<I>;
		using channel_calls = channel_functions<I>;

		static_assert(contract::is_satisfied);
		static_assert(channel_classes<I>::is_satisfied);

		static vehiqlabs_vci_table table_of(I* instance) noexcept
		{
			vehiqlabs_vci_table table{};
			table.size = sizeof table;
			table.abi_major = vehiqlabs_VCI_ABI_MAJOR;
			table.abi_minor = vehiqlabs_VCI_ABI_MINOR;
			table.capabilities = contract::declared;
			table.instance = handle_of<vehiqlabs_vci_instance>(instance);
			table.close = device_calls::close;
			table.module_types = device_calls::module_types;
			table.module_routes = device_calls::module_routes;
			table.devices = device_calls::devices;
			table.device_open = device_calls::device_open;
			table.device_close = device_calls::device_close;
			table.channel_close = channel_calls::channel_close;
			table.channel_wait = channel_calls::channel_wait;
			table.channel_wake = channel_calls::channel_wake;
			if constexpr (contract::has(vehiqlabs_VCI_CAP_RESET))
				table.device_reset = device_calls::device_reset;
			if constexpr (contract::has(vehiqlabs_VCI_CAP_BATTERY))
				table.battery_voltage = device_calls::battery_voltage;
			if constexpr (contract::has(vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE)) {
				table.set_programming_voltage = device_calls::set_programming_voltage;
				table.programming_voltage = device_calls::programming_voltage;
			}
			if constexpr (contract::has(vehiqlabs_VCI_CAP_IGNITION))
				table.ignition_state = device_calls::ignition_state;
			if constexpr (contract::has(vehiqlabs_VCI_CAP_IDENTITY))
				table.device_identity = device_calls::device_identity;
			if constexpr (contract::has(vehiqlabs_VCI_CAP_SIGN))
				table.device_sign = device_calls::device_sign;
			if constexpr (contract::has(vehiqlabs_VCI_CAP_FLUSH))
				table.channel_flush = channel_calls::channel_flush;
			if constexpr (contract::has(vehiqlabs_VCI_CAP_CAN)) {
				table.revisions[vehiqlabs_VCI_GROUP_CAN] = vehiqlabs_VCI_REVISION_CAN;
				table.can_check = device_calls::can_check;
				table.can_open = device_calls::can_open;
				table.can_transmit = channel_calls::can_transmit;
				table.can_receive = channel_calls::can_receive;
			}
			if constexpr (contract::has(vehiqlabs_VCI_CAP_CAN_RUNNING))
				table.can_running = device_calls::can_running;
			if constexpr (contract::has(vehiqlabs_VCI_CAP_CAN_FILTER))
				table.can_accept = channel_calls::can_accept;
			if constexpr (contract::has(vehiqlabs_VCI_CAP_CAN_RETIME))
				table.can_set_timing = channel_calls::can_set_timing;
			if constexpr (contract::has(vehiqlabs_VCI_CAP_UART)) {
				table.revisions[vehiqlabs_VCI_GROUP_UART] = vehiqlabs_VCI_REVISION_UART;
				table.uart_check = device_calls::uart_check;
				table.uart_open = device_calls::uart_open;
				table.uart_send = channel_calls::uart_send;
				table.uart_receive = channel_calls::uart_receive;
			}
			if constexpr (contract::has(vehiqlabs_VCI_CAP_UART_RETIME))
				table.uart_set_baud_rate = channel_calls::uart_set_baud_rate;
			if constexpr (contract::has(vehiqlabs_VCI_CAP_J1850)) {
				table.revisions[vehiqlabs_VCI_GROUP_J1850] = vehiqlabs_VCI_REVISION_J1850;
				table.j1850_check = device_calls::j1850_check;
				table.j1850_open = device_calls::j1850_open;
				table.j1850_transmit = channel_calls::j1850_transmit;
				table.j1850_receive = channel_calls::j1850_receive;
			}
			if constexpr (contract::has(vehiqlabs_VCI_CAP_J1850_RETIME))
				table.j1850_set_bit_rate = channel_calls::j1850_set_bit_rate;
			if constexpr (contract::has(vehiqlabs_VCI_CAP_ETHERNET)) {
				table.revisions[vehiqlabs_VCI_GROUP_ETHERNET] = vehiqlabs_VCI_REVISION_ETHERNET;
				table.ethernet_open = device_calls::ethernet_open;
				table.ethernet_state = channel_calls::ethernet_state;
				table.ethernet_receive = channel_calls::ethernet_receive;
				table.ethernet_addresses = channel_calls::ethernet_addresses;
				table.ip_open = channel_calls::ip_open;
				table.ip_send = channel_calls::ip_send;
				table.ip_receive = channel_calls::ip_receive;
			}
			if constexpr (contract::has(vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION))
				table.set_ethernet_activation = channel_calls::set_ethernet_activation;
			return table;
		}

		static bool is_compatible(const vehiqlabs_vci_host& host) noexcept
		{
			return vehiqlabs_VCI_ABI_COMPATIBLE(host.abi_major, host.abi_minor);
		}

		static std::optional<std::string_view> config_of(const vehiqlabs_vci_host& host) noexcept
		{
			if (host.size < sizeof host)
				return std::string_view{};
			const std::span<const char, vehiqlabs_VCI_CONFIG_SIZE> config{host.config};
			const auto end = std::ranges::find(config, '\0');
			if (end == config.end() || !std::all_of(end, config.end(), [](char byte) { return byte == '\0'; }))
				return std::nullopt;
			return std::string_view{config.begin(), end};
		}

	public:
		static result enter(const vehiqlabs_vci_host* host, vehiqlabs_vci_table* table) noexcept
		{
			if (host == nullptr || table == nullptr || host->size < offsetof(vehiqlabs_vci_host, reserved) ||
				table->size < offsetof(vehiqlabs_vci_table, close))
				return vehiqlabs_VCI_INVALID;
			if (!is_compatible(*host))
				return vehiqlabs_VCI_UNSUPPORTED;
			const std::optional<std::string_view> config = config_of(*host);
			if (!config)
				return vehiqlabs_VCI_INVALID;
			return guarded([host, table, &config]() -> result {
				opening<I> opened = I::open(*host, *config);
				if (!opened)
					return failure_of(opened.error());
				if (*opened == nullptr)
					return vehiqlabs_VCI_IO;
				const vehiqlabs_vci_table own = table_of(opened->get());
				std::memcpy(table, &own, std::min<std::size_t>(table->size, sizeof own));
				table->size = sizeof own;
				(void)opened->release();
				return vehiqlabs_VCI_OK;
			});
		}
	};
}

#endif
