#ifndef vehiqlabs_VCI_CHANNEL_FUNCTIONS_HPP
#define vehiqlabs_VCI_CHANNEL_FUNCTIONS_HPP

#include "vehiqlabs_vci_boundary.hpp"
#include "vehiqlabs_vci_channel_classes.hpp"

#include <cstdint>
#include <memory>
#include <span>
#include <utility>

namespace vehiqlabs::vci::detail {
	template <class I>
	struct channel_functions {
		using classes = channel_classes<I>;
		using can_class = typename classes::can_class;
		using uart_class = typename classes::uart_class;
		using j1850_class = typename classes::j1850_class;
		using ethernet_class = typename classes::ethernet_class;
		using socket_class = typename classes::socket_class;

		static constexpr std::uint64_t always_present = 0;

		template <class C, std::uint64_t Bit, class F>
		static result on_channel(vehiqlabs_vci_channel* handle, F&& call) noexcept
		{
			return guarded([handle, &call]() -> result {
				if ((capabilities_of(handle) & Bit) != Bit)
					return vehiqlabs_VCI_UNSUPPORTED;
				return std::forward<F>(call)(channel_from<C>(handle));
			});
		}

		static result vehiqlabs_VCI_CALL channel_close(vehiqlabs_vci_channel* channel) noexcept
		{
			const std::unique_ptr<channel_box> owned{&object_of<channel_box>(channel)};
			return owned->close();
		}

		static result vehiqlabs_VCI_CALL channel_wait(vehiqlabs_vci_channel* channel, std::uint64_t timeout_ns) noexcept
		{
			return object_of<channel_box>(channel).wait(timeout_ns);
		}

		static void vehiqlabs_VCI_CALL channel_wake(vehiqlabs_vci_channel* channel) noexcept
		{
			object_of<channel_box>(channel).wake();
		}

		static result vehiqlabs_VCI_CALL channel_flush(vehiqlabs_vci_channel* channel) noexcept
		{
			auto& box = object_of<channel_box>(channel);
			if ((box.capabilities & vehiqlabs_VCI_CAP_FLUSH) == 0)
				return vehiqlabs_VCI_UNSUPPORTED;
			return box.flush(box);
		}

		template <class C, class Frame>
		static result transmit(vehiqlabs_vci_channel* channel, const Frame* frame, std::uint32_t* driver_status) noexcept
		{
			return on_channel<C, always_present>(channel, [frame, driver_status](C& own) -> result {
				*driver_status = 0;
				return own.transmit(*frame, *driver_status);
			});
		}

		template <class C, class Pattern>
		static result send(vehiqlabs_vci_channel* channel, const Pattern* pattern, std::uint32_t* driver_status) noexcept
		{
			return on_channel<C, always_present>(channel, [pattern, driver_status](C& own) -> result {
				*driver_status = 0;
				return own.send(*pattern, *driver_status);
			});
		}

		template <class C, class Event>
		static result receive(vehiqlabs_vci_channel* channel, Event* events, std::uint32_t capacity, std::uint32_t* count) noexcept
		{
			return on_channel<C, always_present>(
				channel, [events, capacity, count](C& own) { return received(own.receive(std::span<Event>{events, capacity}), capacity, count); });
		}

		static result vehiqlabs_VCI_CALL can_transmit(vehiqlabs_vci_channel* channel, const vehiqlabs_vci_can_frame* frame,
													  std::uint32_t* driver_status) noexcept
		{
			return transmit<can_class>(channel, frame, driver_status);
		}

		static result vehiqlabs_VCI_CALL can_receive(vehiqlabs_vci_channel* channel, vehiqlabs_vci_can_event* events, std::uint32_t capacity,
													 std::uint32_t* count) noexcept
		{
			return receive<can_class>(channel, events, capacity, count);
		}

		static result vehiqlabs_VCI_CALL can_accept(vehiqlabs_vci_channel* channel, const vehiqlabs_vci_can_id* ids, std::uint32_t count) noexcept
		{
			return on_channel<can_class, vehiqlabs_VCI_CAP_CAN_FILTER>(
				channel, [ids, count](can_class& own) { return own.accept(std::span<const vehiqlabs_vci_can_id>{ids, count}); });
		}

		static result vehiqlabs_VCI_CALL can_set_timing(vehiqlabs_vci_channel* channel, const vehiqlabs_vci_can_timing* nominal,
														const vehiqlabs_vci_can_timing* data) noexcept
		{
			return on_channel<can_class, vehiqlabs_VCI_CAP_CAN_RETIME>(channel,
																	   [nominal, data](can_class& own) { return own.set_timing(*nominal, *data); });
		}

		static result vehiqlabs_VCI_CALL uart_send(vehiqlabs_vci_channel* channel, const vehiqlabs_vci_uart_pattern* pattern,
												   std::uint32_t* driver_status) noexcept
		{
			return send<uart_class>(channel, pattern, driver_status);
		}

		static result vehiqlabs_VCI_CALL uart_receive(vehiqlabs_vci_channel* channel, vehiqlabs_vci_uart_event* events, std::uint32_t capacity,
													  std::uint32_t* count) noexcept
		{
			return receive<uart_class>(channel, events, capacity, count);
		}

		static result vehiqlabs_VCI_CALL uart_set_baud_rate(vehiqlabs_vci_channel* channel, std::uint32_t baud_rate) noexcept
		{
			return on_channel<uart_class, vehiqlabs_VCI_CAP_UART_RETIME>(channel, [baud_rate](uart_class& own) { return own.set_baud_rate(baud_rate); });
		}

		static result vehiqlabs_VCI_CALL j1850_transmit(vehiqlabs_vci_channel* channel, const vehiqlabs_vci_j1850_frame* frame,
														std::uint32_t* driver_status) noexcept
		{
			return transmit<j1850_class>(channel, frame, driver_status);
		}

		static result vehiqlabs_VCI_CALL j1850_receive(vehiqlabs_vci_channel* channel, vehiqlabs_vci_j1850_event* events, std::uint32_t capacity,
													   std::uint32_t* count) noexcept
		{
			return receive<j1850_class>(channel, events, capacity, count);
		}

		static result vehiqlabs_VCI_CALL j1850_set_bit_rate(vehiqlabs_vci_channel* channel, std::uint32_t bit_rate) noexcept
		{
			return on_channel<j1850_class, vehiqlabs_VCI_CAP_J1850_RETIME>(channel, [bit_rate](j1850_class& own) { return own.set_bit_rate(bit_rate); });
		}

		static result vehiqlabs_VCI_CALL ethernet_state(vehiqlabs_vci_channel* channel, vehiqlabs_vci_ethernet_state* state) noexcept
		{
			return on_channel<ethernet_class, always_present>(
				channel, [state](ethernet_class& own) { return give<vehiqlabs_vci_ethernet_state>(own.state(), state); });
		}

		static result vehiqlabs_VCI_CALL ethernet_receive(vehiqlabs_vci_channel* channel, vehiqlabs_vci_ethernet_event* events, std::uint32_t capacity,
														  std::uint32_t* count) noexcept
		{
			return receive<ethernet_class>(channel, events, capacity, count);
		}

		static result vehiqlabs_VCI_CALL ethernet_addresses(vehiqlabs_vci_channel* channel, vehiqlabs_vci_interface_address* addresses,
															std::uint32_t capacity, std::uint32_t* count) noexcept
		{
			return on_channel<ethernet_class, always_present>(channel, [addresses, capacity, count](ethernet_class& own) {
				return list<vehiqlabs_vci_interface_address>(own.addresses(), addresses, capacity, count);
			});
		}

		static result vehiqlabs_VCI_CALL set_ethernet_activation(vehiqlabs_vci_channel* channel, std::uint32_t is_active) noexcept
		{
			return on_channel<ethernet_class, vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION>(channel, [is_active](ethernet_class& own) -> result {
				if (is_active > 1)
					return vehiqlabs_VCI_INVALID;
				return own.set_activation(is_active == 1);
			});
		}

		static result vehiqlabs_VCI_CALL ip_open(vehiqlabs_vci_channel* ethernet, const vehiqlabs_vci_ip_setup* setup, vehiqlabs_vci_channel** socket,
												 vehiqlabs_vci_channel_info* info) noexcept
		{
			return on_channel<ethernet_class, always_present>(ethernet, [ethernet, setup, socket, info](ethernet_class& own) {
				vehiqlabs_vci_channel_info filled{};
				return open_channel(own.ip_open(*setup, filled), capabilities_of(ethernet), filled, socket, info);
			});
		}

		static result vehiqlabs_VCI_CALL ip_send(vehiqlabs_vci_channel* socket, const vehiqlabs_vci_ip_packet* packet,
												 std::uint32_t* driver_status) noexcept
		{
			return send<socket_class>(socket, packet, driver_status);
		}

		static result vehiqlabs_VCI_CALL ip_receive(vehiqlabs_vci_channel* socket, vehiqlabs_vci_ip_event* events, std::uint32_t capacity,
													std::uint32_t* count) noexcept
		{
			return receive<socket_class>(socket, events, capacity, count);
		}
	};
}

#endif
