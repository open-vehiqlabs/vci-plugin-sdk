#include "contract.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace contract_test {
	namespace {
		constexpr std::uint32_t unsupported_or_ok = 0xFFFFFFFFu;

		struct uart_change {
			const char* what;
			void (*apply)(vehiqlabs_vci_uart_setup& setup);
			std::uint32_t expected;
		};

		const std::array<uart_change, 14> changes{{
			{"a UART setup flag is invalid", [](vehiqlabs_vci_uart_setup& setup) { setup.flags = 1; }, vehiqlabs_VCI_INVALID},
			{"4 data bits are invalid", [](vehiqlabs_vci_uart_setup& setup) { setup.data_bits = 4; }, vehiqlabs_VCI_INVALID},
			{"10 data bits are invalid", [](vehiqlabs_vci_uart_setup& setup) { setup.data_bits = 10; }, vehiqlabs_VCI_INVALID},
			{"5 data bits are valid", [](vehiqlabs_vci_uart_setup& setup) { setup.data_bits = 5; }, unsupported_or_ok},
			{"9 data bits are valid", [](vehiqlabs_vci_uart_setup& setup) { setup.data_bits = 9; }, unsupported_or_ok},
			{"an unknown parity is invalid", [](vehiqlabs_vci_uart_setup& setup) { setup.parity = vehiqlabs_VCI_UART_PARITY_EVEN + 1; },
			 vehiqlabs_VCI_INVALID},
			{"even parity is valid", [](vehiqlabs_vci_uart_setup& setup) { setup.parity = vehiqlabs_VCI_UART_PARITY_EVEN; }, unsupported_or_ok},
			{"0 stop bits are invalid", [](vehiqlabs_vci_uart_setup& setup) { setup.stop_bits = 0; }, vehiqlabs_VCI_INVALID},
			{"3 stop bits are invalid", [](vehiqlabs_vci_uart_setup& setup) { setup.stop_bits = 3; }, vehiqlabs_VCI_INVALID},
			{"2 stop bits are valid", [](vehiqlabs_vci_uart_setup& setup) { setup.stop_bits = 2; }, unsupported_or_ok},
			{"0 is no pull-up", [](vehiqlabs_vci_uart_setup& setup) { setup.pull_up = 0; }, vehiqlabs_VCI_INVALID},
			{"an unknown pull-up is invalid", [](vehiqlabs_vci_uart_setup& setup) { setup.pull_up = vehiqlabs_VCI_UART_PULL_UP_24_V + 1; },
			 vehiqlabs_VCI_INVALID},
			{"a reserved field of a UART setup is invalid", [](vehiqlabs_vci_uart_setup& setup) { setup.reserved[1] = 1; }, vehiqlabs_VCI_INVALID},
			{"a baud rate of 0 is invalid", [](vehiqlabs_vci_uart_setup& setup) { setup.baud_rate = 0; }, vehiqlabs_VCI_INVALID},
		}};

		std::uint32_t primary_role(std::uint32_t bus)
		{
			if (bus == vehiqlabs_VCI_BUS_K_LINE)
				return vehiqlabs_VCI_PIN_K;
			return bus == vehiqlabs_VCI_BUS_J1708 ? vehiqlabs_VCI_PIN_UART_A : vehiqlabs_VCI_PIN_SCI_TRANSMIT;
		}

		std::uint32_t secondary_role(std::uint32_t bus)
		{
			if (bus == vehiqlabs_VCI_BUS_K_LINE)
				return vehiqlabs_VCI_PIN_L;
			return bus == vehiqlabs_VCI_BUS_J1708 ? vehiqlabs_VCI_PIN_UART_B : vehiqlabs_VCI_PIN_SCI_RECEIVE;
		}

		bool is_routed(const std::vector<vehiqlabs_vci_route>& routes, const vehiqlabs_vci_uart_setup& setup)
		{
			return std::ranges::any_of(routes, [&setup](const vehiqlabs_vci_route& route) {
				return route.bus == setup.bus && route.connector == setup.connector && pin_of(route, primary_role(route.bus)) == setup.pin_primary &&
					   pin_of(route, secondary_role(route.bus)) == setup.pin_secondary;
			});
		}

		void check_answer(const session& tested, const vehiqlabs_vci_uart_setup& setup, std::uint32_t expected, const char* what)
		{
			const int32_t result = tested.table.uart_check(tested.tester.handle, &setup);
			expect(expected == unsupported_or_ok ? result == vehiqlabs_VCI_OK || result == vehiqlabs_VCI_UNSUPPORTED
												 : result == static_cast<int32_t>(expected),
				   what);
		}

		void check_route_setups(const session& tested, const vehiqlabs_vci_route& route)
		{
			std::optional<vehiqlabs_vci_uart_setup> setup = runnable_uart_setup(tested.table, tested.tester.handle, route, route.lowest_rate);
			expect(setup.has_value(), "a UART setup at the route's lowest rate is accepted");
			if (setup && route.lowest_rate > 1) {
				setup->baud_rate = route.lowest_rate - 1;
				check_answer(tested, *setup, vehiqlabs_VCI_UNSUPPORTED, "a baud rate below the route is unsupported");
			}
			setup = runnable_uart_setup(tested.table, tested.tester.handle, route, route.highest_rate);
			if (!expect(setup.has_value(), "a UART setup at the route's highest rate is accepted"))
				return;
			for (const uart_change& change : changes) {
				vehiqlabs_vci_uart_setup changed = *setup;
				change.apply(changed);
				check_answer(tested, changed, change.expected, change.what);
			}
			std::array<vehiqlabs_vci_uart_setup, 3> unrouted{*setup, *setup, *setup};
			unrouted[0].pin_primary = vehiqlabs_VCI_DEVICE_PINS + 1;
			unrouted[1].pin_secondary = setup->pin_secondary == 0 ? setup->pin_primary + 1 : 0;
			unrouted[2].connector = setup->connector == vehiqlabs_VCI_CONNECTOR_VEHICLE ? vehiqlabs_VCI_CONNECTOR_DEVICE : vehiqlabs_VCI_CONNECTOR_VEHICLE;
			for (const vehiqlabs_vci_uart_setup& changed : unrouted)
				if (!is_routed(routes_of(tested, tested.tester), changed))
					check_answer(tested, changed, vehiqlabs_VCI_INVALID, "a UART setup that names no route of the module type is invalid");
			if (route.bus != vehiqlabs_VCI_BUS_K_LINE) {
				vehiqlabs_vci_uart_setup pulled = *setup;
				pulled.pull_up = vehiqlabs_VCI_UART_PULL_UP_12_V;
				check_answer(tested, pulled, vehiqlabs_VCI_INVALID, "a pull-up is invalid on J1708 and SCI");
			}
			if (route.highest_rate < UINT32_MAX) {
				setup->baud_rate = route.highest_rate + 1;
				check_answer(tested, *setup, vehiqlabs_VCI_UNSUPPORTED, "a baud rate above the route is unsupported");
			}
		}
	}

	std::optional<vehiqlabs_vci_uart_setup> runnable_uart_setup(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* device,
																const vehiqlabs_vci_route& route, std::uint32_t rate)
	{
		const std::array pull_ups{vehiqlabs_VCI_UART_PULL_UP_12_V, vehiqlabs_VCI_UART_PULL_UP_24_V, vehiqlabs_VCI_UART_PULL_UP_NONE};
		for (const std::uint32_t pull_up : pull_ups) {
			vehiqlabs_vci_uart_setup setup{};
			setup.baud_rate = rate;
			setup.bus = route.bus;
			setup.data_bits = 8;
			setup.parity = vehiqlabs_VCI_UART_PARITY_NONE;
			setup.stop_bits = 1;
			setup.pull_up = route.bus == vehiqlabs_VCI_BUS_K_LINE ? pull_up : vehiqlabs_VCI_UART_PULL_UP_NONE;
			setup.connector = route.connector;
			setup.pin_primary = pin_of(route, primary_role(route.bus));
			setup.pin_secondary = pin_of(route, secondary_role(route.bus));
			if (table.uart_check(device, &setup) == vehiqlabs_VCI_OK)
				return setup;
		}
		return std::nullopt;
	}

	int32_t open_uart(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* device, const vehiqlabs_vci_uart_setup& setup, channel& opened)
	{
		opened.table = &table;
		opened.rate = setup.baud_rate;
		const int32_t result = table.uart_open(device, &setup, &opened.handle, &opened.info);
		if (result != vehiqlabs_VCI_OK)
			opened.handle = nullptr;
		return result;
	}

	outcome check_uart_setups(session& tested)
	{
		for (const vehiqlabs_vci_route& route : routes_of(tested, tested.tester))
			if (is_uart_bus(route.bus))
				check_route_setups(tested, route);
		const std::optional<peers> pair = peers_of(tested, is_uart_bus);
		const std::optional<vehiqlabs_vci_uart_setup> setup =
			pair ? runnable_uart_setup(tested.table, tested.tester.handle, pair->tester_route, pair->tester_route.highest_rate) : std::nullopt;
		if (!pair)
			return outcome::passed;
		if (!setup)
			return outcome::failed;
		vehiqlabs_vci_channel* refused = nullptr;
		vehiqlabs_vci_channel_info info{};
		vehiqlabs_vci_uart_setup invalid = *setup;
		invalid.flags = 1;
		return passed_if(expect(tested.table.uart_open(tested.tester.handle, &invalid, &refused, &info) == vehiqlabs_VCI_INVALID,
								"an invalid UART setup opens no channel"));
	}
}
