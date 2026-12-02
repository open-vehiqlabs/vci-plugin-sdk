#include "contract.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace contract_test {
	namespace {
		constexpr std::uint32_t unsupported_or_ok = 0xFFFFFFFFu;

		struct setup_change {
			const char* what;
			void (*apply)(vehiqlabs_vci_can_setup& setup);
			std::uint32_t expected;
		};

		bool is_routed(const std::vector<vehiqlabs_vci_route>& routes, const vehiqlabs_vci_can_setup& setup)
		{
			return std::ranges::any_of(routes, [&setup](const vehiqlabs_vci_route& route) {
				const bool is_single_wire = route.bus == vehiqlabs_VCI_BUS_CAN_SINGLE_WIRE;
				const std::uint32_t high = pin_of(route, is_single_wire ? vehiqlabs_VCI_PIN_SINGLE_WIRE : vehiqlabs_VCI_PIN_CAN_HIGH);
				return route.bus == setup.bus && route.connector == setup.connector && setup.pin_high == high &&
					   setup.pin_low == pin_of(route, vehiqlabs_VCI_PIN_CAN_LOW);
			});
		}

		void check_answer(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* device, const vehiqlabs_vci_can_setup& setup, std::uint32_t expected,
						  const char* what)
		{
			const int32_t result = table.can_check(device, &setup);
			expect(expected == unsupported_or_ok ? result == vehiqlabs_VCI_OK || result == vehiqlabs_VCI_UNSUPPORTED
												 : result == static_cast<int32_t>(expected),
				   what);
		}

		const std::array<setup_change, 24> changes{{
			{"a bit rate of 0 is invalid", [](vehiqlabs_vci_can_setup& setup) { setup.nominal.bit_rate = 0; }, vehiqlabs_VCI_INVALID},
			{"a sample point of 0 is invalid", [](vehiqlabs_vci_can_setup& setup) { setup.nominal.sample_point = 0; }, vehiqlabs_VCI_INVALID},
			{"a sample point of a whole bit is invalid", [](vehiqlabs_vci_can_setup& setup) { setup.nominal.sample_point = 1000; }, vehiqlabs_VCI_INVALID},
			{"a jump width of 0 is invalid", [](vehiqlabs_vci_can_setup& setup) { setup.nominal.jump_width = 0; }, vehiqlabs_VCI_INVALID},
			{"a jump width of a whole bit is invalid", [](vehiqlabs_vci_can_setup& setup) { setup.nominal.jump_width = 1000; }, vehiqlabs_VCI_INVALID},
			{"0 samples are invalid", [](vehiqlabs_vci_can_setup& setup) { setup.nominal.samples = 0; }, vehiqlabs_VCI_INVALID},
			{"2 samples are invalid", [](vehiqlabs_vci_can_setup& setup) { setup.nominal.samples = 2; }, vehiqlabs_VCI_INVALID},
			{"3 samples are valid", [](vehiqlabs_vci_can_setup& setup) { setup.nominal.samples = 3; }, unsupported_or_ok},
			{"a reserved field of a timing is invalid", [](vehiqlabs_vci_can_setup& setup) { setup.nominal.reserved[1] = 1; }, vehiqlabs_VCI_INVALID},
			{"an unknown setup flag is invalid", [](vehiqlabs_vci_can_setup& setup) { setup.flags = 0x100; }, vehiqlabs_VCI_INVALID},
			{"a reserved field of a setup is invalid", [](vehiqlabs_vci_can_setup& setup) { setup.reserved[0] = 1; }, vehiqlabs_VCI_INVALID},
			{"0 is no termination", [](vehiqlabs_vci_can_setup& setup) { setup.termination = 0; }, vehiqlabs_VCI_INVALID},
			{"a termination after the last is invalid",
			 [](vehiqlabs_vci_can_setup& setup) { setup.termination = vehiqlabs_VCI_CAN_TERMINATION_SINGLE_WIRE_LOAD + 1; }, vehiqlabs_VCI_INVALID},
			{"a delay offset without compensation is invalid", [](vehiqlabs_vci_can_setup& setup) { setup.delay_offset_ns = 100; }, vehiqlabs_VCI_INVALID},
			{"a delay compensation without CAN FD is invalid",
			 [](vehiqlabs_vci_can_setup& setup) {
				 setup.delay_compensation = vehiqlabs_VCI_CAN_DELAY_COMPENSATION_MEASURED;
				 setup.delay_offset_ns = 100;
			 },
			 vehiqlabs_VCI_INVALID},
			{"a data timing on a classic setup is invalid", [](vehiqlabs_vci_can_setup& setup) { setup.data = setup.nominal; }, vehiqlabs_VCI_INVALID},
			{"a delay compensation without an offset is invalid",
			 [](vehiqlabs_vci_can_setup& setup) {
				 setup.flags = vehiqlabs_VCI_CAN_SETUP_FLAG_FD;
				 setup.data = setup.nominal;
				 setup.delay_compensation = vehiqlabs_VCI_CAN_DELAY_COMPENSATION_FIXED;
			 },
			 vehiqlabs_VCI_INVALID},
			{"an unknown delay compensation is invalid",
			 [](vehiqlabs_vci_can_setup& setup) {
				 setup.flags = vehiqlabs_VCI_CAN_SETUP_FLAG_FD;
				 setup.data = setup.nominal;
				 setup.delay_compensation = vehiqlabs_VCI_CAN_DELAY_COMPENSATION_FIXED + 1;
				 setup.delay_offset_ns = 100;
			 },
			 vehiqlabs_VCI_INVALID},
			{"an invalid data timing is invalid",
			 [](vehiqlabs_vci_can_setup& setup) {
				 setup.flags = vehiqlabs_VCI_CAN_SETUP_FLAG_FD;
				 setup.data = setup.nominal;
				 setup.data.samples = 0;
			 },
			 vehiqlabs_VCI_INVALID},
			{"a CAN FD setup without a data timing is invalid", [](vehiqlabs_vci_can_setup& setup) { setup.flags = vehiqlabs_VCI_CAN_SETUP_FLAG_FD; },
			 vehiqlabs_VCI_INVALID},
			{"listen-only is valid", [](vehiqlabs_vci_can_setup& setup) { setup.flags = vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY; }, unsupported_or_ok},
			{"one-shot is valid", [](vehiqlabs_vci_can_setup& setup) { setup.flags = vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT; }, unsupported_or_ok},
			{"stop at own error is valid", [](vehiqlabs_vci_can_setup& setup) { setup.flags = vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR; },
			 unsupported_or_ok},
			{"a valid data timing is valid",
			 [](vehiqlabs_vci_can_setup& setup) {
				 setup.flags = vehiqlabs_VCI_CAN_SETUP_FLAG_FD;
				 setup.data = setup.nominal;
			 },
			 unsupported_or_ok},
		}};

		void check_routing_changes(const session& tested, const vehiqlabs_vci_can_setup& base)
		{
			const vehiqlabs_vci_table& table = tested.table;
			const std::vector<vehiqlabs_vci_route>& routes = routes_of(tested, tested.tester);
			std::array<vehiqlabs_vci_can_setup, 7> changed{base, base, base, base, base, base, base};
			changed[0].pin_high = base.pin_low;
			changed[0].pin_low = base.pin_high;
			changed[1].connector = base.connector == vehiqlabs_VCI_CONNECTOR_VEHICLE ? vehiqlabs_VCI_CONNECTOR_DEVICE : vehiqlabs_VCI_CONNECTOR_VEHICLE;
			changed[2].bus = base.bus == vehiqlabs_VCI_BUS_CAN_HIGH_SPEED ? vehiqlabs_VCI_BUS_CAN_FAULT_TOLERANT : vehiqlabs_VCI_BUS_CAN_HIGH_SPEED;
			changed[3].pin_high = vehiqlabs_VCI_DEVICE_PINS + 1;
			changed[4].pin_high = base.pin_high - 1;
			changed[5].pin_low = base.pin_low == 0 ? base.pin_high + 1 : base.pin_low - 1;
			changed[6].bus = base.bus == vehiqlabs_VCI_BUS_CAN_SINGLE_WIRE ? vehiqlabs_VCI_BUS_CAN_HIGH_SPEED : vehiqlabs_VCI_BUS_CAN_SINGLE_WIRE;
			for (const vehiqlabs_vci_can_setup& setup : changed)
				if (!is_routed(routes, setup))
					check_answer(table, tested.tester.handle, setup, vehiqlabs_VCI_INVALID, "a setup that names no route of the module type is invalid");
		}

		void check_rates(const session& tested, const vehiqlabs_vci_route& route)
		{
			const vehiqlabs_vci_table& table = tested.table;
			vehiqlabs_vci_device* const device = tested.tester.handle;
			std::optional<vehiqlabs_vci_can_setup> setup = runnable_can_setup(table, device, route, route.lowest_rate);
			expect(setup.has_value(), "a setup at the route's lowest rate is accepted");
			if (setup && route.lowest_rate > 1) {
				setup->nominal.bit_rate = route.lowest_rate - 1;
				check_answer(table, device, *setup, vehiqlabs_VCI_UNSUPPORTED, "a rate below the route is unsupported");
			}
			setup = runnable_can_setup(table, device, route, route.highest_rate);
			if (!expect(setup.has_value(), "a setup at the route's highest rate is accepted") || route.highest_rate == UINT32_MAX)
				return;
			setup->nominal.bit_rate = route.highest_rate + 1;
			check_answer(table, device, *setup, vehiqlabs_VCI_UNSUPPORTED, "a rate above the route is unsupported");
			setup->nominal.sample_point = 0;
			check_answer(table, device, *setup, vehiqlabs_VCI_INVALID, "an invalid setup is invalid even when its rate is unsupported");
		}
	}

	vehiqlabs_vci_can_setup can_setup_of(const vehiqlabs_vci_route& route, std::uint32_t rate, std::uint32_t termination, std::uint32_t sample_point)
	{
		const bool is_single_wire = route.bus == vehiqlabs_VCI_BUS_CAN_SINGLE_WIRE;
		vehiqlabs_vci_can_setup setup{};
		setup.nominal = {.bit_rate = rate, .sample_point = sample_point, .jump_width = 100, .samples = 1, .reserved = {}};
		setup.bus = route.bus;
		setup.connector = route.connector;
		setup.pin_high = pin_of(route, is_single_wire ? vehiqlabs_VCI_PIN_SINGLE_WIRE : vehiqlabs_VCI_PIN_CAN_HIGH);
		setup.pin_low = pin_of(route, vehiqlabs_VCI_PIN_CAN_LOW);
		setup.termination = termination;
		return setup;
	}

	std::optional<vehiqlabs_vci_can_setup> runnable_can_setup(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* device,
															  const vehiqlabs_vci_route& route, std::uint32_t rate)
	{
		const std::array terminations = route.bus == vehiqlabs_VCI_BUS_CAN_SINGLE_WIRE
											? std::array{vehiqlabs_VCI_CAN_TERMINATION_SINGLE_WIRE_LOAD, vehiqlabs_VCI_CAN_TERMINATION_NONE, 0u, 0u}
											: std::array{vehiqlabs_VCI_CAN_TERMINATION_NONE, vehiqlabs_VCI_CAN_TERMINATION_120_OHM,
														 vehiqlabs_VCI_CAN_TERMINATION_60_OHM, vehiqlabs_VCI_CAN_TERMINATION_AC};
		for (const std::uint32_t termination : terminations)
			for (const std::uint32_t sample_point : {800u, 750u, 875u}) {
				const vehiqlabs_vci_can_setup setup = can_setup_of(route, rate, termination, sample_point);
				if (termination != 0 && table.can_check(device, &setup) == vehiqlabs_VCI_OK)
					return setup;
			}
		return std::nullopt;
	}

	outcome check_can_setups(session& tested)
	{
		const vehiqlabs_vci_table& table = tested.table;
		vehiqlabs_vci_device* const device = tested.tester.handle;
		for (const vehiqlabs_vci_route& route : routes_of(tested, tested.tester))
			if (is_can_bus(route.bus))
				check_rates(tested, route);
		const std::optional<peers> pair = peers_of(tested, is_can_bus);
		const std::optional<vehiqlabs_vci_can_setup> base =
			pair ? runnable_can_setup(table, device, pair->tester_route, pair->tester_route.highest_rate) : std::nullopt;
		if (!pair)
			return outcome::passed;
		if (!base)
			return outcome::failed;
		const bool has_fd = has(type_of(tested).capabilities, vehiqlabs_VCI_CAP_CAN_FD);
		for (const setup_change& tested_change : changes) {
			vehiqlabs_vci_can_setup setup = *base;
			tested_change.apply(setup);
			const bool is_fd = (setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_FD) != 0;
			const std::uint32_t expected =
				is_fd && !has_fd && tested_change.expected == unsupported_or_ok ? vehiqlabs_VCI_UNSUPPORTED : tested_change.expected;
			check_answer(table, device, setup, expected, tested_change.what);
		}
		vehiqlabs_vci_can_setup wrong_termination = *base;
		wrong_termination.termination =
			base->bus == vehiqlabs_VCI_BUS_CAN_SINGLE_WIRE ? vehiqlabs_VCI_CAN_TERMINATION_120_OHM : vehiqlabs_VCI_CAN_TERMINATION_SINGLE_WIRE_LOAD;
		check_answer(table, device, wrong_termination, vehiqlabs_VCI_INVALID, "a termination of another bus is invalid");
		check_routing_changes(tested, *base);
		vehiqlabs_vci_channel* refused = nullptr;
		vehiqlabs_vci_channel_info info{};
		vehiqlabs_vci_can_setup invalid = *base;
		invalid.termination = 0;
		expect(table.can_open(device, &invalid, &refused, &info) == vehiqlabs_VCI_INVALID, "an invalid setup opens no channel");
		if (base->nominal.bit_rate < UINT32_MAX) {
			vehiqlabs_vci_can_setup unsupported = *base;
			unsupported.nominal.bit_rate = base->nominal.bit_rate + 1;
			expect(table.can_open(device, &unsupported, &refused, &info) == vehiqlabs_VCI_UNSUPPORTED, "an unsupported setup opens no channel");
		}
		return outcome::passed;
	}
}
