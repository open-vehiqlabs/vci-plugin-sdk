#include "contract.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <optional>
#include <span>
#include <thread>
#include <vector>

namespace contract_test {
	namespace {
		std::span<const vehiqlabs_vci_route_pin> pins_of(const vehiqlabs_vci_route& route)
		{
			return std::span{route.pins}.first(std::min<std::size_t>(route.pin_count, vehiqlabs_VCI_ROUTE_PINS));
		}

		bool has_same_pins(const vehiqlabs_vci_route& one, const vehiqlabs_vci_route& other)
		{
			return one.bus == other.bus && one.connector == other.connector &&
				   std::ranges::equal(pins_of(one), pins_of(other), [](const vehiqlabs_vci_route_pin& left, const vehiqlabs_vci_route_pin& right) {
					   return left.role == right.role && left.pin == right.pin;
				   });
		}

		std::optional<vehiqlabs_vci_route> partner_route_of(const session& tested, const vehiqlabs_vci_route& route)
		{
			const std::vector<vehiqlabs_vci_route>& own = routes_of(tested, tested.tester);
			const std::optional<std::uint32_t> controller = tested.chosen.partner_controller;
			if (tested.partner) {
				const std::vector<vehiqlabs_vci_route>& other = routes_of(tested, *tested.partner);
				const auto same = std::ranges::find_if(other, [&route](const vehiqlabs_vci_route& candidate) { return has_same_pins(candidate, route); });
				return same == other.end() ? std::nullopt : std::optional{*same};
			}
			if (!controller)
				return std::nullopt;
			const auto wired = std::ranges::find_if(own, [&route, controller](const vehiqlabs_vci_route& candidate) {
				return candidate.controller == *controller && candidate.bus == route.bus && candidate.connector == route.connector;
			});
			return wired == own.end() ? std::nullopt : std::optional{*wired};
		}
	}

	std::uint32_t pin_of(const vehiqlabs_vci_route& route, std::uint32_t role)
	{
		const std::span<const vehiqlabs_vci_route_pin> pins = pins_of(route);
		const auto found = std::ranges::find(pins, role, &vehiqlabs_vci_route_pin::role);
		return found == pins.end() ? 0 : found->pin;
	}

	bool is_can_bus(std::uint32_t bus)
	{
		return (bus & (vehiqlabs_VCI_BUS_CAN_HIGH_SPEED | vehiqlabs_VCI_BUS_CAN_FAULT_TOLERANT | vehiqlabs_VCI_BUS_CAN_SINGLE_WIRE |
					   vehiqlabs_VCI_BUS_CAN_TRUCK_TRAILER)) != 0;
	}

	bool is_uart_bus(std::uint32_t bus)
	{
		return (bus & (vehiqlabs_VCI_BUS_K_LINE | vehiqlabs_VCI_BUS_J1708 | vehiqlabs_VCI_BUS_SCI)) != 0;
	}

	bool shares_hardware(const vehiqlabs_vci_route& one, const vehiqlabs_vci_route& other)
	{
		if (one.controller == other.controller)
			return true;
		if (one.connector != other.connector)
			return false;
		return std::ranges::any_of(pins_of(one), [&other](const vehiqlabs_vci_route_pin& used) {
			return std::ranges::find(pins_of(other), used.pin, &vehiqlabs_vci_route_pin::pin) != pins_of(other).end();
		});
	}

	std::optional<peers> peers_of(const session& tested, bool (*is_bus)(std::uint32_t bus))
	{
		std::optional<peers> without_partner;
		for (const vehiqlabs_vci_route& route : routes_of(tested, tested.tester)) {
			if (!is_bus(route.bus) || (tested.chosen.partner_controller && route.controller == *tested.chosen.partner_controller))
				continue;
			peers found{.tester_route = route, .partner_route = partner_route_of(tested, route), .partner_handle = nullptr};
			if (found.partner_route) {
				found.partner_handle = tested.partner ? tested.partner->handle : tested.tester.handle;
				return found;
			}
			if (!without_partner)
				without_partner = found;
		}
		return without_partner;
	}

	channel::~channel()
	{
		(void)close();
	}

	bool channel::is_open() const
	{
		return handle != nullptr;
	}

	bool channel::close()
	{
		if (handle == nullptr)
			return true;
		const int32_t result = table->channel_close(handle);
		handle = nullptr;
		return result == vehiqlabs_VCI_OK;
	}

	bool deadline::has_passed() const
	{
		return std::chrono::steady_clock::now() >= at;
	}

	void deadline::wait_on(const vehiqlabs_vci_table& table, const channel& waited) const
	{
		constexpr std::chrono::milliseconds longest_step{100};
		constexpr std::chrono::milliseconds pause{1};
		const auto started = std::chrono::steady_clock::now();
		const auto step = std::min<std::chrono::nanoseconds>(at - started, longest_step);
		(void)table.channel_wait(waited.handle, static_cast<std::uint64_t>(std::max<std::chrono::nanoseconds>(step, std::chrono::nanoseconds{0}).count()));
		if (std::chrono::steady_clock::now() - started < pause)
			std::this_thread::sleep_for(pause);
	}

	deadline deadline_of(const vehiqlabs_vci_channel_info& info, std::uint64_t transfer_ns)
	{
		constexpr std::uint64_t shortest_ns = 1'000'000'000;
		constexpr std::uint64_t longest_ns = 10'000'000'000;
		const std::uint64_t budget_ns = std::clamp<std::uint64_t>(std::uint64_t{info.delivery_latency_ns} + transfer_ns, shortest_ns, longest_ns);
		return {.at = std::chrono::steady_clock::now() + std::chrono::nanoseconds{budget_ns}};
	}

	std::uint64_t can_frames_ns(std::size_t frames, std::uint32_t bit_rate)
	{
		constexpr std::uint64_t longest_frame_bits = 2 * (64 + 8 * vehiqlabs_VCI_CAN_FRAME_CAPACITY);
		return frames * longest_frame_bits * 1'000'000'000 / std::max<std::uint32_t>(bit_rate, 1);
	}

	std::uint64_t uart_pattern_ns(const vehiqlabs_vci_uart_pattern& pattern, std::uint32_t baud_rate)
	{
		constexpr std::uint64_t character_bits = 13;
		constexpr std::uint64_t five_baud_ns = 2'500'000'000;
		const std::uint64_t character_ns = character_bits * 1'000'000'000 / std::max<std::uint32_t>(baud_rate, 1);
		const std::uint64_t address_ns = pattern.kind == vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD ? five_baud_ns : 0;
		return std::uint64_t{pattern.idle_ns} + pattern.low_ns + pattern.high_ns + address_ns +
			   (std::uint64_t{pattern.length} + 1) * (character_ns + pattern.gap_ns);
	}

	void check_waits(const vehiqlabs_vci_table& table, const channel& waited)
	{
		constexpr std::uint64_t long_wait_ns = 5'000'000'000;
		constexpr auto prompt = std::chrono::seconds{2};
		expect(table.channel_wait(waited.handle, 0) == vehiqlabs_VCI_OK, "a wait without timeout returns");
		expect(table.channel_wait(waited.handle, 1'000'000) == vehiqlabs_VCI_OK, "a wait without events returns by its timeout");
		table.channel_wake(waited.handle);
		auto started = std::chrono::steady_clock::now();
		expect(table.channel_wait(waited.handle, long_wait_ns) == vehiqlabs_VCI_OK && std::chrono::steady_clock::now() - started < prompt,
			   "a wait after a wake returns at once");
		std::thread waker{[&table, &waited] {
			std::this_thread::sleep_for(std::chrono::milliseconds{20});
			table.channel_wake(waited.handle);
		}};
		started = std::chrono::steady_clock::now();
		expect(table.channel_wait(waited.handle, long_wait_ns) == vehiqlabs_VCI_OK && std::chrono::steady_clock::now() - started < prompt,
			   "a wait returns when another thread wakes the channel");
		waker.join();
	}

	void check_conflicts(const session& tested, const vehiqlabs_vci_route& used)
	{
		const vehiqlabs_vci_table& table = tested.table;
		vehiqlabs_vci_device* const device = tested.tester.handle;
		const std::uint64_t capabilities = type_of(tested).capabilities & tested.usable_groups;
		for (const vehiqlabs_vci_route& route : routes_of(tested, tested.tester)) {
			if (std::memcmp(&route, &used, sizeof route) == 0)
				continue;
			channel other;
			int32_t result = vehiqlabs_VCI_UNSUPPORTED;
			if (is_can_bus(route.bus) && has(capabilities, vehiqlabs_VCI_CAP_CAN)) {
				const std::optional<vehiqlabs_vci_can_setup> setup = runnable_can_setup(table, device, route, route.highest_rate);
				result = setup ? open_can(table, device, *setup, other) : result;
			}
			else if (is_uart_bus(route.bus) && has(capabilities, vehiqlabs_VCI_CAP_UART)) {
				const std::optional<vehiqlabs_vci_uart_setup> setup = runnable_uart_setup(table, device, route, route.highest_rate);
				result = setup ? open_uart(table, device, *setup, other) : result;
			}
			else
				continue;
			if (shares_hardware(route, used))
				expect(result == vehiqlabs_VCI_CONFLICT, "a route that shares a controller or a pin with an open channel conflicts");
			else
				expect(result == vehiqlabs_VCI_OK, "a route on another controller and other pins opens beside an open channel");
		}
	}

	outcome close_all(session& tested)
	{
		bool is_closed = true;
		if (tested.partner && tested.partner->handle != nullptr) {
			is_closed = expect(tested.table.device_close(tested.partner->handle) == vehiqlabs_VCI_OK, "the partner device closes") && is_closed;
			tested.partner->handle = nullptr;
		}
		if (tested.tester.handle != nullptr) {
			is_closed = expect(tested.table.device_close(tested.tester.handle) == vehiqlabs_VCI_OK, "the tested device closes") && is_closed;
			tested.tester.handle = nullptr;
		}
		if (tested.table.close != nullptr) {
			is_closed = expect(tested.table.close(tested.table.instance) == vehiqlabs_VCI_OK, "the instance closes") && is_closed;
			tested.table = vehiqlabs_vci_table{};
		}
		return passed_if(is_closed);
	}
}
