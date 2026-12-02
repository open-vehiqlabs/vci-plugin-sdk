#include "contract.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace contract_test {
	namespace {
		constexpr unsigned char unwritten = 0xAB;

		struct bus_roles {
			std::uint32_t bus;
			std::uint32_t required;
			std::uint32_t optional;
		};

		constexpr std::uint32_t role_bit(std::uint32_t role)
		{
			return 1u << role;
		}

		constexpr std::array roles_of_bus{
			bus_roles{vehiqlabs_VCI_BUS_CAN_HIGH_SPEED, role_bit(vehiqlabs_VCI_PIN_CAN_HIGH) | role_bit(vehiqlabs_VCI_PIN_CAN_LOW), 0},
			bus_roles{vehiqlabs_VCI_BUS_CAN_FAULT_TOLERANT, role_bit(vehiqlabs_VCI_PIN_CAN_HIGH) | role_bit(vehiqlabs_VCI_PIN_CAN_LOW), 0},
			bus_roles{vehiqlabs_VCI_BUS_CAN_TRUCK_TRAILER, role_bit(vehiqlabs_VCI_PIN_CAN_HIGH) | role_bit(vehiqlabs_VCI_PIN_CAN_LOW), 0},
			bus_roles{vehiqlabs_VCI_BUS_CAN_SINGLE_WIRE, role_bit(vehiqlabs_VCI_PIN_SINGLE_WIRE), 0},
			bus_roles{vehiqlabs_VCI_BUS_K_LINE, role_bit(vehiqlabs_VCI_PIN_K), role_bit(vehiqlabs_VCI_PIN_L)},
			bus_roles{vehiqlabs_VCI_BUS_J1708, role_bit(vehiqlabs_VCI_PIN_UART_A) | role_bit(vehiqlabs_VCI_PIN_UART_B), 0},
			bus_roles{vehiqlabs_VCI_BUS_SCI, role_bit(vehiqlabs_VCI_PIN_SCI_TRANSMIT) | role_bit(vehiqlabs_VCI_PIN_SCI_RECEIVE), 0},
			bus_roles{vehiqlabs_VCI_BUS_J1850_VPW, role_bit(vehiqlabs_VCI_PIN_J1850_PLUS), 0},
			bus_roles{vehiqlabs_VCI_BUS_J1850_PWM, 0, role_bit(vehiqlabs_VCI_PIN_J1850_PLUS) | role_bit(vehiqlabs_VCI_PIN_J1850_MINUS)},
			bus_roles{vehiqlabs_VCI_BUS_ETHERNET,
					  role_bit(vehiqlabs_VCI_PIN_RX_PLUS) | role_bit(vehiqlabs_VCI_PIN_RX_MINUS) | role_bit(vehiqlabs_VCI_PIN_TX_PLUS) |
						  role_bit(vehiqlabs_VCI_PIN_TX_MINUS),
					  0},
		};

		const bus_roles* roles_of(std::uint32_t bus)
		{
			for (const bus_roles& roles : roles_of_bus)
				if (roles.bus == bus)
					return &roles;
			return nullptr;
		}

		std::uint32_t last_pin_of(std::uint32_t connector)
		{
			if (connector == vehiqlabs_VCI_CONNECTOR_VEHICLE)
				return vehiqlabs_VCI_VEHICLE_PINS;
			if (connector == vehiqlabs_VCI_CONNECTOR_DEVICE)
				return vehiqlabs_VCI_DEVICE_PINS;
			return 0;
		}

		bool fits_connector(std::uint64_t pins, std::uint32_t connector)
		{
			const std::uint32_t last = last_pin_of(connector);
			return last >= 64 || (pins >> last) == 0;
		}

		void check_route(const vehiqlabs_vci_route& route)
		{
			const bus_roles* const roles = roles_of(route.bus);
			if (!expect(roles != nullptr, "a route has one known bus"))
				return;
			const std::uint32_t last = last_pin_of(route.connector);
			expect(last != 0, "a route names a known connector");
			expect(route.pin_count >= 1 && route.pin_count <= vehiqlabs_VCI_ROUTE_PINS, "a route has 1 to 6 pins");
			std::uint32_t seen_roles = 0;
			std::set<std::uint32_t> seen_pins;
			for (std::uint32_t index = 0; index < vehiqlabs_VCI_ROUTE_PINS; ++index) {
				const vehiqlabs_vci_route_pin& pair = route.pins[index];
				expect(is_zero(pair.reserved, sizeof pair.reserved), "the reserved fields of a route pin are zero");
				if (index >= route.pin_count) {
					expect(pair.role == 0 && pair.pin == 0, "the pairs after pin_count are zero");
					continue;
				}
				expect(pair.role < 32 && (seen_roles & role_bit(pair.role)) == 0, "a route names each role once");
				seen_roles |= pair.role < 32 ? role_bit(pair.role) : 0;
				expect(pair.pin >= 1 && pair.pin <= last && seen_pins.insert(pair.pin).second, "a route names each pin once, within its connector");
			}
			const bool has_roles = (seen_roles & roles->required) == roles->required && (seen_roles & ~(roles->required | roles->optional)) == 0;
			expect(has_roles && seen_roles != 0, "a route has the pin roles of its bus");
			expect(route.lowest_rate >= 1 && route.lowest_rate <= route.highest_rate, "a route's lowest rate is at least 1 and not above its highest");
			const bool is_truck = route.bus == vehiqlabs_VCI_BUS_CAN_TRUCK_TRAILER;
			const std::uint32_t supplies = vehiqlabs_VCI_SUPPLY_12_V | vehiqlabs_VCI_SUPPLY_24_V;
			expect(is_truck ? route.supplies != 0 && (route.supplies & ~supplies) == 0 : route.supplies == 0,
				   "a route names supplies on the truck and trailer CAN only");
			expect(is_zero(route.reserved, sizeof route.reserved), "the reserved fields of a route are zero");
		}

		bool is_switched(const std::vector<vehiqlabs_vci_route>& routes)
		{
			std::set<std::uint32_t> controllers;
			std::map<std::pair<std::uint32_t, std::uint32_t>, std::uint32_t> controller_of_pin;
			for (const vehiqlabs_vci_route& route : routes) {
				if (!controllers.insert(route.controller).second)
					return true;
				for (std::uint32_t index = 0; index < std::min(route.pin_count, vehiqlabs_VCI_ROUTE_PINS); ++index) {
					const auto [found, is_new] = controller_of_pin.try_emplace({route.connector, route.pins[index].pin}, route.controller);
					if (!is_new && found->second != route.controller)
						return true;
				}
			}
			return false;
		}

		bool check_routes(session& tested, std::uint32_t type)
		{
			const vehiqlabs_vci_table& table = tested.table;
			std::uint32_t count = 0;
			if (!expect(table.module_routes(table.instance, type, nullptr, 0, &count) == vehiqlabs_VCI_OK, "the routes of a module type are counted"))
				return false;
			std::vector<vehiqlabs_vci_route> routes(count + 1);
			std::memset(routes.data(), unwritten, routes.size() * sizeof(vehiqlabs_vci_route));
			std::uint32_t listed = 0;
			if (count > 1) {
				expect(table.module_routes(table.instance, type, routes.data(), 1, &listed) == vehiqlabs_VCI_OK && listed == count,
					   "a short listing of routes reports the total");
				expect(reinterpret_cast<const unsigned char*>(&routes[1])[0] == unwritten, "a short listing of routes writes only what fits");
			}
			if (!expect(table.module_routes(table.instance, type, routes.data(), count, &listed) == vehiqlabs_VCI_OK && listed == count,
						"the routes of a module type are listed"))
				return false;
			routes.resize(count);
			for (const vehiqlabs_vci_route& route : routes)
				check_route(route);
			expect(has(tested.types[type].capabilities, vehiqlabs_VCI_CAP_ROUTING) == is_switched(routes),
				   "vehiqlabs_VCI_CAP_ROUTING is declared exactly when a controller has several routes or a pin is reached by several controllers");
			tested.routes_of.push_back(routes);
			return true;
		}

		void check_type(const vehiqlabs_vci_module_type& type, std::uint64_t table_capabilities)
		{
			const std::string_view vendor = text_of(type.vendor);
			std::string lower{vendor};
			std::ranges::transform(lower, lower.begin(), [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
			expect(is_text(type.name, false) && is_text(type.vendor, false), "a module type has a name and a vendor as text");
			expect(text_of(type.name).starts_with(std::string{vendor} + "_") && lower != "vehiqlabs",
				   "a module type is named <Vendor>_<Model> of its own vendor");
			expect((type.capabilities & ~table_capabilities) == 0, "a module type declares only capabilities of the table");
			check_capability_rules(type.capabilities);
			expect(fits_connector(type.ignition_pins, type.io_connector) && fits_connector(type.programming_pins, type.io_connector) &&
					   fits_connector(type.activation_pins, type.io_connector),
				   "the pin masks of a module type fit its connector");
			const bool has_programming = has(type.capabilities, vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE);
			constexpr std::uint32_t highest_mv = 60'000;
			expect(has_programming ? type.programming_lowest_mv >= 1 && type.programming_lowest_mv <= type.programming_highest_mv &&
										 type.programming_highest_mv <= highest_mv
								   : type.programming_lowest_mv == 0 && type.programming_highest_mv == 0,
				   "the programming voltages are 1 to 60000 mV with the capability and 0 without");
			expect(is_zero(type.reserved, sizeof type.reserved), "the reserved fields of a module type are zero");
		}
	}

	void check_capability_rules(std::uint64_t capabilities)
	{
		const std::uint64_t known =
			vehiqlabs_VCI_CAP_RESET | vehiqlabs_VCI_CAP_BATTERY | vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE | vehiqlabs_VCI_CAP_IGNITION |
			vehiqlabs_VCI_CAP_IDENTITY | vehiqlabs_VCI_CAP_SIGN | vehiqlabs_VCI_CAP_FLUSH | vehiqlabs_VCI_CAP_ROUTING | vehiqlabs_VCI_CAP_CAN |
			vehiqlabs_VCI_CAP_CAN_FD | vehiqlabs_VCI_CAP_CAN_FILTER | vehiqlabs_VCI_CAP_CAN_RUNNING | vehiqlabs_VCI_CAP_CAN_RETIME |
			vehiqlabs_VCI_CAP_UART | vehiqlabs_VCI_CAP_UART_FIVE_BAUD | vehiqlabs_VCI_CAP_UART_AUTO_BAUD | vehiqlabs_VCI_CAP_UART_RETIME |
			vehiqlabs_VCI_CAP_J1850 | vehiqlabs_VCI_CAP_J1850_RETIME | vehiqlabs_VCI_CAP_ETHERNET | vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION;
		const std::array features{
			std::pair{vehiqlabs_VCI_CAP_CAN_FD | vehiqlabs_VCI_CAP_CAN_FILTER | vehiqlabs_VCI_CAP_CAN_RUNNING | vehiqlabs_VCI_CAP_CAN_RETIME,
					  vehiqlabs_VCI_CAP_CAN},
			std::pair{vehiqlabs_VCI_CAP_UART_FIVE_BAUD | vehiqlabs_VCI_CAP_UART_RETIME, vehiqlabs_VCI_CAP_UART},
			std::pair{vehiqlabs_VCI_CAP_UART_AUTO_BAUD, vehiqlabs_VCI_CAP_UART_FIVE_BAUD},
			std::pair{vehiqlabs_VCI_CAP_J1850_RETIME, vehiqlabs_VCI_CAP_J1850},
			std::pair{vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION, vehiqlabs_VCI_CAP_ETHERNET},
			std::pair{vehiqlabs_VCI_CAP_SIGN, vehiqlabs_VCI_CAP_IDENTITY},
		};
		expect((capabilities & ~known) == 0, "the capabilities hold only bits that vehiqlabs_vci_base.h defines");
		for (const auto& [feature, needed] : features)
			expect((capabilities & feature) == 0 || has(capabilities, needed), "every feature is declared with the bit it needs");
	}

	outcome check_module_types(session& tested)
	{
		const vehiqlabs_vci_table& table = tested.table;
		std::uint32_t count = 0;
		if (!expect(table.module_types(table.instance, nullptr, 0, &count) == vehiqlabs_VCI_OK && count >= 1,
					"the module types are counted, at least one"))
			return outcome::failed;
		tested.types.assign(count + 1, vehiqlabs_vci_module_type{});
		std::memset(tested.types.data(), unwritten, tested.types.size() * sizeof(vehiqlabs_vci_module_type));
		std::uint32_t listed = 0;
		if (count > 1)
			expect(table.module_types(table.instance, tested.types.data(), 1, &listed) == vehiqlabs_VCI_OK && listed == count &&
					   reinterpret_cast<const unsigned char*>(&tested.types[1])[0] == unwritten,
				   "a short listing of module types reports the total and writes only what fits");
		if (!expect(table.module_types(table.instance, tested.types.data(), count, &listed) == vehiqlabs_VCI_OK && listed == count,
					"the module types are listed"))
			return outcome::failed;
		tested.types.resize(count);
		for (std::uint32_t type = 0; type < count; ++type) {
			check_type(tested.types[type], table.capabilities);
			if (!check_routes(tested, type))
				return outcome::failed;
		}
		std::vector<vehiqlabs_vci_route> unknown(1);
		return passed_if(expect(table.module_routes(table.instance, count, unknown.data(), 1, &listed) == vehiqlabs_VCI_INVALID,
								"an index beyond the module types is invalid"));
	}
}
