#ifndef vehiqlabs_VCI_CHANNEL_CLASSES_HPP
#define vehiqlabs_VCI_CHANNEL_CLASSES_HPP

#include "vehiqlabs_vci_channel_concepts.hpp"
#include "vehiqlabs_vci_contract.hpp"

#include <algorithm>
#include <array>
#include <cstdint>

namespace vehiqlabs::vci::detail {
	template <class I>
	struct channel_classes {
		using contract = capability_contract<I>;
		using device_class = typename contract::device_class;

		using can_class = opened_class_t<device_class, can_opening>;
		using uart_class = opened_class_t<device_class, uart_opening>;
		using j1850_class = opened_class_t<device_class, j1850_opening>;
		using ethernet_class = opened_class_t<device_class, ethernet_opening>;
		using socket_class = opened_class_t<ethernet_class, ip_opening>;

		struct channel_members {
			bool is_declared;
			bool has_wait;
			bool has_wake;
			bool has_flush;
		};

		template <class C>
		static consteval channel_members members_of(std::uint64_t group) noexcept
		{
			return {.is_declared = contract::has(group), .has_wait = has_wait<C>, .has_wake = has_wake<C>, .has_flush = has_flush<C>};
		}

		static constexpr std::array members{members_of<can_class>(vehiqlabs_VCI_CAP_CAN), members_of<uart_class>(vehiqlabs_VCI_CAP_UART),
											members_of<j1850_class>(vehiqlabs_VCI_CAP_J1850), members_of<ethernet_class>(vehiqlabs_VCI_CAP_ETHERNET),
											members_of<socket_class>(vehiqlabs_VCI_CAP_ETHERNET)};

		static consteval bool every_declared_channel_waits() noexcept
		{
			return std::ranges::all_of(members, [](channel_members channel) { return !channel.is_declared || channel.has_wait; });
		}

		static consteval bool every_declared_channel_wakes() noexcept
		{
			return std::ranges::all_of(members, [](channel_members channel) { return !channel.is_declared || channel.has_wake; });
		}

		static consteval bool every_declared_channel_flushes() noexcept
		{
			return std::ranges::all_of(members, [](channel_members channel) { return !channel.is_declared || channel.has_flush; });
		}

		static consteval bool any_declared_channel_flushes() noexcept
		{
			return std::ranges::any_of(members, [](channel_members channel) { return channel.is_declared && channel.has_flush; });
		}

		static_assert(!contract::has(vehiqlabs_VCI_CAP_ETHERNET) || has_ip_open<ethernet_class>,
					  "vehiqlabs_VCI_CAP_ETHERNET is declared, so the Ethernet channel class needs: opening<Socket> ip_open(const "
					  "vehiqlabs_vci_ip_setup& setup, vehiqlabs_vci_channel_info& info)");
		static_assert(every_declared_channel_waits(), "every channel class needs: result wait(std::uint64_t timeout_ns)");
		static_assert(every_declared_channel_wakes(), "every channel class needs: void wake()");
		static_assert(!contract::has(vehiqlabs_VCI_CAP_CAN) || has_transmit<can_class, vehiqlabs_vci_can_frame>,
					  "vehiqlabs_VCI_CAP_CAN is declared, so the CAN channel class needs: result transmit(const vehiqlabs_vci_can_frame& "
					  "frame, std::uint32_t& driver_status)");
		static_assert(!contract::has(vehiqlabs_VCI_CAP_CAN) || has_receive<can_class, vehiqlabs_vci_can_event>,
					  "vehiqlabs_VCI_CAP_CAN is declared, so the CAN channel class needs: answer<std::size_t> "
					  "receive(std::span<vehiqlabs_vci_can_event> events)");
		static_assert(!contract::has(vehiqlabs_VCI_CAP_UART) || has_send<uart_class, vehiqlabs_vci_uart_pattern>,
					  "vehiqlabs_VCI_CAP_UART is declared, so the UART channel class needs: result send(const vehiqlabs_vci_uart_pattern& "
					  "pattern, std::uint32_t& driver_status)");
		static_assert(!contract::has(vehiqlabs_VCI_CAP_UART) || has_receive<uart_class, vehiqlabs_vci_uart_event>,
					  "vehiqlabs_VCI_CAP_UART is declared, so the UART channel class needs: answer<std::size_t> "
					  "receive(std::span<vehiqlabs_vci_uart_event> events)");
		static_assert(!contract::has(vehiqlabs_VCI_CAP_J1850) || has_transmit<j1850_class, vehiqlabs_vci_j1850_frame>,
					  "vehiqlabs_VCI_CAP_J1850 is declared, so the J1850 channel class needs: result transmit(const vehiqlabs_vci_j1850_frame& "
					  "frame, std::uint32_t& driver_status)");
		static_assert(!contract::has(vehiqlabs_VCI_CAP_J1850) || has_receive<j1850_class, vehiqlabs_vci_j1850_event>,
					  "vehiqlabs_VCI_CAP_J1850 is declared, so the J1850 channel class needs: answer<std::size_t> "
					  "receive(std::span<vehiqlabs_vci_j1850_event> events)");
		static_assert(!contract::has(vehiqlabs_VCI_CAP_ETHERNET) || has_state<ethernet_class>,
					  "vehiqlabs_VCI_CAP_ETHERNET is declared, so the Ethernet channel class needs: answer<vehiqlabs_vci_ethernet_state> "
					  "state()");
		static_assert(!contract::has(vehiqlabs_VCI_CAP_ETHERNET) || has_receive<ethernet_class, vehiqlabs_vci_ethernet_event>,
					  "vehiqlabs_VCI_CAP_ETHERNET is declared, so the Ethernet channel class needs: answer<std::size_t> "
					  "receive(std::span<vehiqlabs_vci_ethernet_event> events)");
		static_assert(!contract::has(vehiqlabs_VCI_CAP_ETHERNET) || has_addresses<ethernet_class>,
					  "vehiqlabs_VCI_CAP_ETHERNET is declared, so the Ethernet channel class needs: addresses(), which returns a sized range "
					  "of vehiqlabs_vci_interface_address or an answer of one");
		static_assert(!contract::has(vehiqlabs_VCI_CAP_ETHERNET) || has_send<socket_class, vehiqlabs_vci_ip_packet>,
					  "vehiqlabs_VCI_CAP_ETHERNET is declared, so the IP socket class needs: result send(const vehiqlabs_vci_ip_packet& "
					  "packet, std::uint32_t& driver_status)");
		static_assert(!contract::has(vehiqlabs_VCI_CAP_ETHERNET) || has_receive<socket_class, vehiqlabs_vci_ip_event>,
					  "vehiqlabs_VCI_CAP_ETHERNET is declared, so the IP socket class needs: answer<std::size_t> "
					  "receive(std::span<vehiqlabs_vci_ip_event> events)");
		static_assert(!contract::has(vehiqlabs_VCI_CAP_CAN_FILTER) || has_accept<can_class>,
					  "vehiqlabs_VCI_CAP_CAN_FILTER is declared, so the CAN channel class needs: result accept(std::span<const "
					  "vehiqlabs_vci_can_id> ids)");
		static_assert(contract::has(vehiqlabs_VCI_CAP_CAN_FILTER) || !has_accept<can_class>,
					  "the CAN channel class has accept(), so declare vehiqlabs_VCI_CAP_CAN_FILTER or remove accept()");
		static_assert(!contract::has(vehiqlabs_VCI_CAP_CAN_RETIME) || has_set_timing<can_class>,
					  "vehiqlabs_VCI_CAP_CAN_RETIME is declared, so the CAN channel class needs: result set_timing(const "
					  "vehiqlabs_vci_can_timing& nominal, const vehiqlabs_vci_can_timing& data)");
		static_assert(contract::has(vehiqlabs_VCI_CAP_CAN_RETIME) || !has_set_timing<can_class>,
					  "the CAN channel class has set_timing(), so declare vehiqlabs_VCI_CAP_CAN_RETIME or remove set_timing()");
		static_assert(!contract::has(vehiqlabs_VCI_CAP_UART_RETIME) || has_set_baud_rate<uart_class>,
					  "vehiqlabs_VCI_CAP_UART_RETIME is declared, so the UART channel class needs: result set_baud_rate(std::uint32_t "
					  "baud_rate)");
		static_assert(contract::has(vehiqlabs_VCI_CAP_UART_RETIME) || !has_set_baud_rate<uart_class>,
					  "the UART channel class has set_baud_rate(), so declare vehiqlabs_VCI_CAP_UART_RETIME or remove set_baud_rate()");
		static_assert(!contract::has(vehiqlabs_VCI_CAP_J1850_RETIME) || has_set_bit_rate<j1850_class>,
					  "vehiqlabs_VCI_CAP_J1850_RETIME is declared, so the J1850 channel class needs: result set_bit_rate(std::uint32_t "
					  "bit_rate)");
		static_assert(contract::has(vehiqlabs_VCI_CAP_J1850_RETIME) || !has_set_bit_rate<j1850_class>,
					  "the J1850 channel class has set_bit_rate(), so declare vehiqlabs_VCI_CAP_J1850_RETIME or remove set_bit_rate()");
		static_assert(!contract::has(vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION) || has_set_activation<ethernet_class>,
					  "vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION is declared, so the Ethernet channel class needs: result set_activation(bool "
					  "is_active)");
		static_assert(contract::has(vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION) || !has_set_activation<ethernet_class>,
					  "the Ethernet channel class has set_activation(), so declare vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION or remove "
					  "set_activation()");
		static_assert(!contract::has(vehiqlabs_VCI_CAP_FLUSH) || every_declared_channel_flushes(),
					  "vehiqlabs_VCI_CAP_FLUSH is declared, so every channel class needs: result flush()");
		static_assert(contract::has(vehiqlabs_VCI_CAP_FLUSH) || !any_declared_channel_flushes(),
					  "a channel class has flush(), so declare vehiqlabs_VCI_CAP_FLUSH or remove flush()");

		static constexpr bool is_satisfied = true;
	};
}

#endif
