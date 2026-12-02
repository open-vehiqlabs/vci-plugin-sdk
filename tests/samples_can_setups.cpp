#include "samples.hpp"

#include <array>
#include <cstdint>

namespace samples_test {
	void check_can_setup_changes(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* device, bool has_fd)
	{
		const int32_t fd_ok = has_fd ? vehiqlabs_VCI_OK : vehiqlabs_VCI_UNSUPPORTED;
		const std::array<change<vehiqlabs_vci_can_setup>, 9> changes{{
			{"3 samples run", [](vehiqlabs_vci_can_setup& setup) { setup.nominal.samples = 3; }, vehiqlabs_VCI_OK},
			{"CAN on the pin of the K-line route is invalid",
			 [](vehiqlabs_vci_can_setup& setup) {
				 setup.pin_high = EXAMPLE_K_PIN;
				 setup.pin_low = 0;
				 setup.bus = vehiqlabs_VCI_BUS_K_LINE;
			 },
			 vehiqlabs_VCI_INVALID},
			{"a CAN FD setup runs where CAN FD is declared", [](vehiqlabs_vci_can_setup& setup) { setup = can_setup(vehiqlabs_VCI_CAN_SETUP_FLAG_FD); },
			 vehiqlabs_VCI_OK},
			{"a data rate below the nominal rate is unsupported",
			 [](vehiqlabs_vci_can_setup& setup) {
				 setup = can_setup(vehiqlabs_VCI_CAN_SETUP_FLAG_FD);
				 setup.data.bit_rate = setup.nominal.bit_rate - 1;
			 },
			 vehiqlabs_VCI_UNSUPPORTED},
			{"a data rate above the controller is unsupported",
			 [](vehiqlabs_vci_can_setup& setup) {
				 setup = can_setup(vehiqlabs_VCI_CAN_SETUP_FLAG_FD);
				 setup.data.bit_rate = EXAMPLE_CAN_DATA_HIGHEST_RATE + 1;
			 },
			 vehiqlabs_VCI_UNSUPPORTED},
			{"an unsupported nominal rate with a valid data timing is unsupported",
			 [](vehiqlabs_vci_can_setup& setup) {
				 setup = can_setup(vehiqlabs_VCI_CAN_SETUP_FLAG_FD);
				 setup.nominal.bit_rate = EXAMPLE_CAN_LOWEST_RATE - 1;
				 setup.data.bit_rate = EXAMPLE_CAN_LOWEST_RATE;
			 },
			 vehiqlabs_VCI_UNSUPPORTED},
			{"a measured compensation with CAN FD and an offset runs",
			 [](vehiqlabs_vci_can_setup& setup) {
				 setup = can_setup(vehiqlabs_VCI_CAN_SETUP_FLAG_FD);
				 setup.delay_compensation = vehiqlabs_VCI_CAN_DELAY_COMPENSATION_MEASURED;
				 setup.delay_offset_ns = 100;
			 },
			 vehiqlabs_VCI_OK},
			{"listen-only, one-shot and stop-at-own-error together run",
			 [](vehiqlabs_vci_can_setup& setup) {
				 setup.flags =
					 vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY | vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT | vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR;
			 },
			 vehiqlabs_VCI_OK},
			{"a 120 ohm termination runs", [](vehiqlabs_vci_can_setup& setup) { setup.termination = vehiqlabs_VCI_CAN_TERMINATION_120_OHM; },
			 vehiqlabs_VCI_OK},
		}};
		for (const change<vehiqlabs_vci_can_setup>& tested : changes) {
			vehiqlabs_vci_can_setup setup = can_setup();
			tested.apply(setup);
			const bool is_fd = (setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_FD) != 0;
			const int32_t expected = is_fd && tested.expected == vehiqlabs_VCI_OK ? fd_ok : tested.expected;
			expect(table.can_check(device, &setup) == expected, tested.what);
		}
		vehiqlabs_vci_can_setup setup = can_setup();
		setup.nominal.bit_rate = 5'000;
		setup.data.bit_rate = 1;
		expect(table.can_check(device, &setup) == vehiqlabs_VCI_INVALID, "an invalid data timing comes before an unsupported rate");
		setup = can_setup(vehiqlabs_VCI_CAN_SETUP_FLAG_FD);
		setup.delay_compensation = vehiqlabs_VCI_CAN_DELAY_COMPENSATION_FIXED;
		setup.delay_offset_ns = 100;
		expect(table.can_check(device, &setup) == fd_ok, "a fixed compensation with CAN FD and an offset runs where CAN FD is declared");
	}
}
