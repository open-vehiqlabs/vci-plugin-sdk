#include "contract.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

namespace contract_test {
	namespace {
		vehiqlabs_vci_table room_of(std::uint32_t size)
		{
			vehiqlabs_vci_table room{};
			room.size = size;
			return room;
		}

		bool is_untouched(const vehiqlabs_vci_table& table)
		{
			return table.abi_major == 0 && table.abi_minor == 0 && table.capabilities == 0 && is_zero(table.revisions, sizeof table.revisions) &&
				   table.instance == nullptr && table.close == nullptr && table.module_types == nullptr;
		}

		void check_refusals(const session& tested)
		{
			const vehiqlabs_vci_entry_function entry = tested.entry;
			const vehiqlabs_vci_host host = host_of(tested.chosen.config);
			vehiqlabs_vci_table room = room_of(sizeof(vehiqlabs_vci_table));
			expect(entry(nullptr, &room) == vehiqlabs_VCI_INVALID && is_untouched(room), "a null host record is invalid and nothing is written");
			expect(entry(&host, nullptr) == vehiqlabs_VCI_INVALID, "a null table is invalid");
			room = room_of(offsetof(vehiqlabs_vci_table, close) - 1);
			expect(entry(&host, &room) == vehiqlabs_VCI_INVALID && is_untouched(room), "a table without room for its instance is invalid");
			vehiqlabs_vci_host short_host = host;
			short_host.size = offsetof(vehiqlabs_vci_host, reserved) - 1;
			room = room_of(sizeof(vehiqlabs_vci_table));
			expect(entry(&short_host, &room) == vehiqlabs_VCI_INVALID && is_untouched(room), "a host record without its revisions is invalid");
			vehiqlabs_vci_host other = host;
			other.abi_major = vehiqlabs_VCI_ABI_MAJOR + 1;
			expect(entry(&other, &room) == vehiqlabs_VCI_UNSUPPORTED && is_untouched(room), "another ABI major version is unsupported");
			if constexpr (vehiqlabs_VCI_ABI_MAJOR == 0) {
				other = host;
				other.abi_minor = vehiqlabs_VCI_ABI_MINOR + 1;
				expect(entry(&other, &room) == vehiqlabs_VCI_UNSUPPORTED && is_untouched(room), "another minor version is unsupported before 1.0");
			}
		}

		void check_short_table(const session& tested)
		{
			constexpr std::size_t room_size = offsetof(vehiqlabs_vci_table, close) + sizeof(void*);
			constexpr unsigned char unwritten = 0xAB;
			const vehiqlabs_vci_host host = host_of(tested.chosen.config);
			std::vector<unsigned char> bytes(sizeof(vehiqlabs_vci_table), unwritten);
			vehiqlabs_vci_table short_table = room_of(room_size);
			std::memcpy(bytes.data(), &short_table, room_size);
			auto* const filled = reinterpret_cast<vehiqlabs_vci_table*>(bytes.data());
			if (!expect(tested.entry(&host, filled) == vehiqlabs_VCI_OK, "a short table is filled"))
				return;
			expect(filled->size == sizeof(vehiqlabs_vci_table), "a short table gets the size of the plug-in's table");
			expect(bytes[room_size] == unwritten, "nothing is written beyond the size of a short table");
			std::memcpy(&short_table, bytes.data(), room_size);
			expect(short_table.close(short_table.instance) == vehiqlabs_VCI_OK, "the instance of a short table closes");
		}
	}

	outcome check_entry(session& tested)
	{
		check_refusals(tested);
		check_short_table(tested);
		if (!expect(enter(tested, tested.table) == vehiqlabs_VCI_OK, "the entry opens an instance"))
			return outcome::failed;
		vehiqlabs_vci_table second{};
		const int32_t again = enter(tested, second);
		expect(again == vehiqlabs_VCI_OK || (again == vehiqlabs_VCI_IN_USE && is_untouched(second)),
			   "a second entry opens another instance, or answers in use and writes nothing");
		if (again == vehiqlabs_VCI_OK)
			expect(second.close(second.instance) == vehiqlabs_VCI_OK, "the second instance closes");
		expect(tested.table.close(tested.table.instance) == vehiqlabs_VCI_OK, "the instance closes");
		tested.table = vehiqlabs_vci_table{};
		return passed_if(expect(enter(tested, tested.table) == vehiqlabs_VCI_OK, "a new instance opens after close"));
	}

	outcome check_table(session& tested)
	{
		const vehiqlabs_vci_table& table = tested.table;
		const std::uint64_t capabilities = table.capabilities;
		expect(table.size == sizeof table && vehiqlabs_VCI_ABI_COMPATIBLE(table.abi_major, table.abi_minor),
			   "the table has the size and version of this ABI");
		expect(table.close != nullptr && table.module_types != nullptr && table.module_routes != nullptr && table.devices != nullptr &&
				   table.device_open != nullptr && table.device_close != nullptr && table.channel_close != nullptr && table.channel_wait != nullptr &&
				   table.channel_wake != nullptr,
			   "every function that is always present is there");
		const std::array functions{
			std::pair{vehiqlabs_VCI_CAP_RESET, table.device_reset != nullptr},
			std::pair{vehiqlabs_VCI_CAP_BATTERY, table.battery_voltage != nullptr},
			std::pair{vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE, table.set_programming_voltage != nullptr && table.programming_voltage != nullptr},
			std::pair{vehiqlabs_VCI_CAP_IGNITION, table.ignition_state != nullptr},
			std::pair{vehiqlabs_VCI_CAP_IDENTITY, table.device_identity != nullptr},
			std::pair{vehiqlabs_VCI_CAP_SIGN, table.device_sign != nullptr},
			std::pair{vehiqlabs_VCI_CAP_FLUSH, table.channel_flush != nullptr},
			std::pair{vehiqlabs_VCI_CAP_CAN_RUNNING, table.can_running != nullptr},
			std::pair{vehiqlabs_VCI_CAP_CAN,
					  table.can_check != nullptr && table.can_open != nullptr && table.can_transmit != nullptr && table.can_receive != nullptr},
			std::pair{vehiqlabs_VCI_CAP_CAN_FILTER, table.can_accept != nullptr},
			std::pair{vehiqlabs_VCI_CAP_CAN_RETIME, table.can_set_timing != nullptr},
			std::pair{vehiqlabs_VCI_CAP_UART,
					  table.uart_check != nullptr && table.uart_open != nullptr && table.uart_send != nullptr && table.uart_receive != nullptr},
			std::pair{vehiqlabs_VCI_CAP_UART_RETIME, table.uart_set_baud_rate != nullptr},
			std::pair{vehiqlabs_VCI_CAP_J1850,
					  table.j1850_check != nullptr && table.j1850_open != nullptr && table.j1850_transmit != nullptr && table.j1850_receive != nullptr},
			std::pair{vehiqlabs_VCI_CAP_J1850_RETIME, table.j1850_set_bit_rate != nullptr},
			std::pair{vehiqlabs_VCI_CAP_ETHERNET, table.ethernet_open != nullptr && table.ethernet_state != nullptr && table.ethernet_receive != nullptr &&
													  table.ethernet_addresses != nullptr && table.ip_open != nullptr && table.ip_send != nullptr &&
													  table.ip_receive != nullptr},
			std::pair{vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION, table.set_ethernet_activation != nullptr},
		};
		for (const auto& [bit, is_present] : functions)
			expect(has(capabilities, bit) == is_present, "a capability is declared exactly when its functions are present");
		check_capability_rules(capabilities);
		expect((capabilities & (vehiqlabs_VCI_CAP_CAN | vehiqlabs_VCI_CAP_UART | vehiqlabs_VCI_CAP_J1850 | vehiqlabs_VCI_CAP_ETHERNET)) != 0,
			   "the table declares a bus group");
		const std::array groups{
			std::pair{vehiqlabs_VCI_GROUP_CAN, vehiqlabs_VCI_CAP_CAN},
			std::pair{vehiqlabs_VCI_GROUP_UART, vehiqlabs_VCI_CAP_UART},
			std::pair{vehiqlabs_VCI_GROUP_J1850, vehiqlabs_VCI_CAP_J1850},
			std::pair{vehiqlabs_VCI_GROUP_ETHERNET, vehiqlabs_VCI_CAP_ETHERNET},
		};
		const vehiqlabs_vci_host host = host_of("");
		for (std::uint32_t group = vehiqlabs_VCI_GROUP_ETHERNET + 1; group < vehiqlabs_VCI_GROUP_CAPACITY; ++group)
			expect(table.revisions[group] == 0, "a group that is not defined has revision 0");
		for (const auto& [group, bit] : groups) {
			if (!has(capabilities, bit)) {
				expect(table.revisions[group] == 0, "a group that is not declared has revision 0");
				continue;
			}
			if (table.revisions[group] == host.revisions[group])
				tested.usable_groups |= bit;
			else
				skip("a declared group has another revision than this test, so its checks do not run");
		}
		report_unchecked(tested);
		return outcome::passed;
	}
}
