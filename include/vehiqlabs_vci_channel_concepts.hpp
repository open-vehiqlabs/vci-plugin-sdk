#ifndef vehiqlabs_VCI_CHANNEL_CONCEPTS_HPP
#define vehiqlabs_VCI_CHANNEL_CONCEPTS_HPP

#include "vehiqlabs_vci_concepts.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

namespace vehiqlabs::vci::detail {
	template <class C>
	concept has_wait = requires(C& channel, std::uint64_t timeout_ns) {
		{ channel.wait(timeout_ns) } -> outcome;
	};

	template <class C>
	concept has_wake = requires(C& channel) {
		{ channel.wake() } -> std::same_as<void>;
	};

	template <class C>
	concept has_flush = requires(C& channel) {
		{ channel.flush() } -> outcome;
	};

	template <class C, class Frame>
	concept has_transmit = requires(C& channel, const Frame& frame, std::uint32_t& driver_status) {
		{ channel.transmit(frame, driver_status) } -> outcome;
	};

	template <class C, class Pattern>
	concept has_send = requires(C& channel, const Pattern& pattern, std::uint32_t& driver_status) {
		{ channel.send(pattern, driver_status) } -> outcome;
	};

	template <class C, class Event>
	concept has_receive = requires(C& channel, std::span<Event> events) {
		{ channel.receive(events) } -> answers<std::size_t>;
	};

	template <class C>
	concept has_accept = requires(C& channel, std::span<const vehiqlabs_vci_can_id> ids) {
		{ channel.accept(ids) } -> outcome;
	};

	template <class C>
	concept has_set_timing = requires(C& channel, const vehiqlabs_vci_can_timing& timing) {
		{ channel.set_timing(timing, timing) } -> outcome;
	};

	template <class C>
	concept has_set_baud_rate = requires(C& channel, std::uint32_t baud_rate) {
		{ channel.set_baud_rate(baud_rate) } -> outcome;
	};

	template <class C>
	concept has_set_bit_rate = requires(C& channel, std::uint32_t bit_rate) {
		{ channel.set_bit_rate(bit_rate) } -> outcome;
	};

	template <class C>
	concept has_state = requires(C& channel) {
		{ channel.state() } -> answers<vehiqlabs_vci_ethernet_state>;
	};

	template <class C>
	concept has_addresses = requires(C& channel) {
		{ channel.addresses() } -> listing<vehiqlabs_vci_interface_address>;
	};

	template <class E>
	using ip_opening = decltype(std::declval<E&>().ip_open(std::declval<const vehiqlabs_vci_ip_setup&>(), std::declval<vehiqlabs_vci_channel_info&>()));

	template <class C>
	concept has_ip_open = opener<ip_opening<C>>;

	template <class C>
	concept has_set_activation = requires(C& channel, bool is_active) {
		{ channel.set_activation(is_active) } -> outcome;
	};
}

#endif
