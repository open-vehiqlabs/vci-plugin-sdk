#include "samples.hpp"

#include <array>
#include <cstdint>

namespace samples_test {
	void check_can_setup_changes(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* device, bool has_fd)
	{
		const int32_t fd_ok = has_fd ? vehiqlabs_VCI_OK : vehiqlabs_VCI_UNSUPPORTED;
		const std::array<change<vehiqlabs_vci_can_setup>, 26> changes{{
			{"a nominal bit rate of 0 is invalid", [](vehiqlabs_vci_can_setup& setup) { setup.nominal.bit_rate = 0; }, vehiqlabs_VCI_INVALID},
			{"a sample point of 0 is invalid", [](vehiqlabs_vci_can_setup& setup) { setup.nominal.sample_point = 0; }, vehiqlabs_VCI_INVALID},
			{"a sample point of a whole bit is invalid", [](vehiqlabs_vci_can_setup& setup) { setup.nominal.sample_point = 1000; }, vehiqlabs_VCI_INVALID},
			{"a jump width of 0 is invalid", [](vehiqlabs_vci_can_setup& setup) { setup.nominal.jump_width = 0; }, vehiqlabs_VCI_INVALID},
			{"a jump width of a whole bit is invalid", [](vehiqlabs_vci_can_setup& setup) { setup.nominal.jump_width = 1000; }, vehiqlabs_VCI_INVALID},
			{"2 samples are invalid", [](vehiqlabs_vci_can_setup& setup) { setup.nominal.samples = 2; }, vehiqlabs_VCI_INVALID},
			{"3 samples are valid", [](vehiqlabs_vci_can_setup& setup) { setup.nominal.samples = 3; }, vehiqlabs_VCI_OK},
			{"a reserved field of the timing is invalid", [](vehiqlabs_vci_can_setup& setup) { setup.nominal.reserved[1] = 1; }, vehiqlabs_VCI_INVALID},
			{"a rate above the route is unsupported", [](vehiqlabs_vci_can_setup& setup) { setup.nominal.bit_rate = EXAMPLE_CAN_HIGHEST_RATE + 1; },
			 vehiqlabs_VCI_UNSUPPORTED},
			{"a single-wire termination is invalid on high-speed CAN",
			 [](vehiqlabs_vci_can_setup& setup) { setup.termination = vehiqlabs_VCI_CAN_TERMINATION_SINGLE_WIRE_LOAD; }, vehiqlabs_VCI_INVALID},
			{"a delay offset without compensation is invalid", [](vehiqlabs_vci_can_setup& setup) { setup.delay_offset_ns = 100; }, vehiqlabs_VCI_INVALID},
			{"an unknown delay compensation is invalid",
			 [](vehiqlabs_vci_can_setup& setup) {
				 setup.flags = vehiqlabs_VCI_CAN_SETUP_FLAG_FD;
				 setup.data = can_setup(vehiqlabs_VCI_CAN_SETUP_FLAG_FD).data;
				 setup.delay_compensation = vehiqlabs_VCI_CAN_DELAY_COMPENSATION_FIXED + 1;
				 setup.delay_offset_ns = 100;
			 },
			 vehiqlabs_VCI_INVALID},
			{"a delay compensation without an offset is invalid",
			 [](vehiqlabs_vci_can_setup& setup) {
				 setup = can_setup(vehiqlabs_VCI_CAN_SETUP_FLAG_FD);
				 setup.delay_compensation = vehiqlabs_VCI_CAN_DELAY_COMPENSATION_FIXED;
			 },
			 vehiqlabs_VCI_INVALID},
			{"another bus on the CAN pins is invalid", [](vehiqlabs_vci_can_setup& setup) { setup.bus = vehiqlabs_VCI_BUS_CAN_SINGLE_WIRE; },
			 vehiqlabs_VCI_INVALID},
			{"the connector of the device is invalid", [](vehiqlabs_vci_can_setup& setup) { setup.connector = vehiqlabs_VCI_CONNECTOR_DEVICE; },
			 vehiqlabs_VCI_INVALID},
			{"another CAN high pin is invalid", [](vehiqlabs_vci_can_setup& setup) { setup.pin_high = EXAMPLE_CAN_HIGH_PIN - 1; }, vehiqlabs_VCI_INVALID},
			{"another CAN low pin is invalid", [](vehiqlabs_vci_can_setup& setup) { setup.pin_low = EXAMPLE_CAN_LOW_PIN - 1; }, vehiqlabs_VCI_INVALID},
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
			{"an invalid data timing of CAN FD is invalid",
			 [](vehiqlabs_vci_can_setup& setup) {
				 setup = can_setup(vehiqlabs_VCI_CAN_SETUP_FLAG_FD);
				 setup.data.samples = 0;
			 },
			 vehiqlabs_VCI_INVALID},
			{"an unsupported nominal rate with a valid data timing is unsupported",
			 [](vehiqlabs_vci_can_setup& setup) {
				 setup = can_setup(vehiqlabs_VCI_CAN_SETUP_FLAG_FD);
				 setup.nominal.bit_rate = EXAMPLE_CAN_LOWEST_RATE - 1;
				 setup.data.bit_rate = EXAMPLE_CAN_LOWEST_RATE;
			 },
			 vehiqlabs_VCI_UNSUPPORTED},
			{"a measured compensation with CAN FD and an offset is valid",
			 [](vehiqlabs_vci_can_setup& setup) {
				 setup = can_setup(vehiqlabs_VCI_CAN_SETUP_FLAG_FD);
				 setup.delay_compensation = vehiqlabs_VCI_CAN_DELAY_COMPENSATION_MEASURED;
				 setup.delay_offset_ns = 100;
			 },
			 vehiqlabs_VCI_OK},
			{"a fixed compensation with CAN FD and an offset is valid",
			 [](vehiqlabs_vci_can_setup& setup) {
				 setup = can_setup(vehiqlabs_VCI_CAN_SETUP_FLAG_FD);
				 setup.delay_compensation = vehiqlabs_VCI_CAN_DELAY_COMPENSATION_FIXED;
				 setup.delay_offset_ns = 100;
			 },
			 vehiqlabs_VCI_OK},
			{"listen-only, one-shot and stop-at-own-error together are valid",
			 [](vehiqlabs_vci_can_setup& setup) {
				 setup.flags =
					 vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY | vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT | vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR;
			 },
			 vehiqlabs_VCI_OK},
			{"a 120 ohm termination is valid", [](vehiqlabs_vci_can_setup& setup) { setup.termination = vehiqlabs_VCI_CAN_TERMINATION_120_OHM; },
			 vehiqlabs_VCI_OK},
		}};
		for (const change<vehiqlabs_vci_can_setup>& tested : changes) {
			vehiqlabs_vci_can_setup setup = can_setup();
			tested.apply(setup);
			const bool is_fd = (setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_FD) != 0;
			const int32_t expected = is_fd && tested.expected == vehiqlabs_VCI_OK ? fd_ok : tested.expected;
			expect(table.can_check(device, &setup) == expected, tested.what);
		}
	}

	void check_can_setups(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* device, bool has_fd)
	{
		check_can_setup_changes(table, device, has_fd);
		vehiqlabs_vci_can_setup setup = can_setup();
		expect(table.can_check(device, &setup) == vehiqlabs_VCI_OK, "a classic setup is valid");
		setup.flags = 0x100;
		expect(table.can_check(device, &setup) == vehiqlabs_VCI_INVALID, "an unknown setup flag is invalid");
		setup = can_setup();
		setup.reserved[0] = 1;
		expect(table.can_check(device, &setup) == vehiqlabs_VCI_INVALID, "a reserved field is invalid");
		setup = can_setup();
		setup.termination = 0;
		expect(table.can_check(device, &setup) == vehiqlabs_VCI_INVALID, "0 is no termination");
		setup = can_setup();
		setup.delay_compensation = vehiqlabs_VCI_CAN_DELAY_COMPENSATION_MEASURED;
		setup.delay_offset_ns = 100;
		expect(table.can_check(device, &setup) == vehiqlabs_VCI_INVALID, "a delay compensation without CAN FD is invalid");
		setup = can_setup();
		setup.pin_high = EXAMPLE_K_PIN;
		setup.pin_low = 0;
		setup.bus = vehiqlabs_VCI_BUS_K_LINE;
		expect(table.can_check(device, &setup) == vehiqlabs_VCI_INVALID, "CAN on the pin of the K-line route is invalid");
		setup = can_setup();
		setup.nominal.bit_rate = 5'000;
		expect(table.can_check(device, &setup) == vehiqlabs_VCI_UNSUPPORTED, "a rate below the route is unsupported");
		setup.data.bit_rate = 1;
		expect(table.can_check(device, &setup) == vehiqlabs_VCI_INVALID, "an invalid data timing comes before an unsupported rate");
		setup = can_setup(vehiqlabs_VCI_CAN_SETUP_FLAG_FD);
		setup.delay_compensation = vehiqlabs_VCI_CAN_DELAY_COMPENSATION_MEASURED;
		setup.delay_offset_ns = 100;
		expect(table.can_check(device, &setup) == (has_fd ? vehiqlabs_VCI_OK : vehiqlabs_VCI_UNSUPPORTED),
			   "a CAN FD setup with delay compensation is valid and runs where CAN FD is declared");
	}
}
