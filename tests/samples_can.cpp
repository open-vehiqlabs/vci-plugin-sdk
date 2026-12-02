#include "samples.hpp"

#include <array>
#include <cstdint>
#include <vector>

namespace samples_test {
	void check_can_frames(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* full, vehiqlabs_vci_device* basic)
	{
		vehiqlabs_vci_channel_info info{};
		vehiqlabs_vci_channel* sender = nullptr;
		const vehiqlabs_vci_can_setup setup = can_setup();
		expect(table.can_open(full, &setup, &sender, &info) == vehiqlabs_VCI_OK, "a CAN channel opens");
		expect(info.flags == vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO && info.time_source == vehiqlabs_VCI_TIME_HARDWARE &&
				   info.time_resolution_ns == EXAMPLE_TIME_RESOLUTION_NS && info.delivery_latency_ns == EXAMPLE_DELIVERY_LATENCY_NS,
			   "the channel information declares echoes, hardware time and the delivery latency of the samples");
		vehiqlabs_vci_channel* conflicting = nullptr;
		expect(table.can_open(full, &setup, &conflicting, &info) == vehiqlabs_VCI_CONFLICT, "a second channel on the CAN controller conflicts");
		vehiqlabs_vci_can_setup invalid = can_setup();
		invalid.termination = 0;
		expect(table.can_open(basic, &invalid, &conflicting, &info) == vehiqlabs_VCI_INVALID, "an invalid setup opens no channel");
		vehiqlabs_vci_channel* receiver = open_can(table, basic, setup);

		std::uint32_t status = 0;
		const vehiqlabs_vci_can_frame standard = frame_of(0x7E0, 3);
		const vehiqlabs_vci_can_frame extended = frame_of(0x18DA10F1, 8, vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED);
		expect(table.can_transmit(sender, &standard, &status) == vehiqlabs_VCI_OK && status == 0, "an 11-bit frame is sent");
		expect(table.can_transmit(sender, &extended, &status) == vehiqlabs_VCI_OK, "a 29-bit frame is sent");
		const std::vector<vehiqlabs_vci_can_event> received = receive_can(table, receiver);
		expect(received.size() == 2 && count_of(received, vehiqlabs_VCI_EVENT_FRAME) == 2 && received[0].frame.id == 0x7E0 &&
				   received[1].frame.id == 0x18DA10F1 && received[1].frame.data[7] == 8 && is_in_time_order(received) &&
				   (received[0].flags & vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP) != 0,
			   "the partner receives both frames with timestamps in order");
		const std::vector<vehiqlabs_vci_can_event> echoes = receive_can(table, sender);
		expect(echoes.size() == 2 && count_of(echoes, vehiqlabs_VCI_EVENT_ECHO) == 2 && echoes[1].frame.id == 0x18DA10F1,
			   "the sender receives an echo of each frame in order");

		const vehiqlabs_vci_can_frame answer = frame_of(0x7E8, 2);
		expect(table.can_transmit(receiver, &answer, &status) == vehiqlabs_VCI_OK, "the partner answers");
		expect(table.channel_wait(sender, vehiqlabs_VCI_WAIT_FOREVER) == vehiqlabs_VCI_OK, "a wait with a queued event returns at once");
		const std::vector<vehiqlabs_vci_can_event> answered = receive_can(table, sender);
		expect(answered.size() == 1 && answered[0].kind == vehiqlabs_VCI_EVENT_FRAME && answered[0].frame.id == 0x7E8, "frames go both ways");
		(void)receive_can(table, receiver);

		const std::array<change<vehiqlabs_vci_can_frame>, 3> changes{{
			{"an unknown frame flag is invalid", [](vehiqlabs_vci_can_frame& changed) { changed.flags = 0x100; }, vehiqlabs_VCI_INVALID},
			{"a reserved field of a frame is invalid", [](vehiqlabs_vci_can_frame& changed) { changed.reserved = 1; }, vehiqlabs_VCI_INVALID},
			{"a 29-bit identifier above 0x1FFFFFFF is invalid",
			 [](vehiqlabs_vci_can_frame& changed) {
				 changed.flags = vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED;
				 changed.id = 0x20000000;
			 },
			 vehiqlabs_VCI_INVALID},
		}};
		for (const change<vehiqlabs_vci_can_frame>& tested : changes) {
			vehiqlabs_vci_can_frame changed = frame_of(0x7E0, 1);
			tested.apply(changed);
			expect(table.can_transmit(sender, &changed, &status) == tested.expected, tested.what);
		}

		vehiqlabs_vci_can_frame frame = frame_of(0x800, 1);
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_INVALID, "an 11-bit identifier above 0x7FF is invalid");
		frame = frame_of(0x7E0, 9);
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_INVALID, "a classic frame longer than 8 bytes is invalid");
		frame = frame_of(0x7E0, 3, vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH);
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_INVALID, "a bit rate switch without CAN FD is invalid");
		frame = frame_of(0x7E0, 3);
		frame.data[5] = 0xFF;
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_INVALID, "a byte after the length is invalid");
		frame = frame_of(0x7E0, 13, vehiqlabs_VCI_CAN_FRAME_FLAG_FD);
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_INVALID, "a CAN FD length that does not exist is invalid");
		frame = frame_of(0x7E0, 12, vehiqlabs_VCI_CAN_FRAME_FLAG_FD);
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_UNSUPPORTED, "a CAN FD frame on a classic channel is unsupported");

		check_wait(table, sender);
		close(table, sender);
		close(table, receiver);
	}

	void check_can_fd(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* full, vehiqlabs_vci_device* basic)
	{
		const vehiqlabs_vci_can_setup setup = can_setup(vehiqlabs_VCI_CAN_SETUP_FLAG_FD);
		vehiqlabs_vci_channel_info info{};
		vehiqlabs_vci_channel* sender = nullptr;
		expect(table.can_open(full, &setup, &sender, &info) == vehiqlabs_VCI_OK &&
				   info.flags == (vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO | vehiqlabs_VCI_CAN_CHANNEL_INFO_FLAG_FD),
			   "a CAN FD channel declares it");
		vehiqlabs_vci_channel* receiver = open_can(table, basic, setup);
		const vehiqlabs_vci_can_frame frame = frame_of(0x7E0, 64, vehiqlabs_VCI_CAN_FRAME_FLAG_FD | vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH);
		std::uint32_t status = 0;
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_OK, "a CAN FD frame of 64 bytes is sent");
		const std::vector<vehiqlabs_vci_can_event> received = receive_can(table, receiver);
		expect(received.size() == 1 && received[0].frame.length == 64 && received[0].frame.data[63] == 64 &&
				   (received[0].frame.flags & vehiqlabs_VCI_CAN_FRAME_FLAG_FD) != 0,
			   "the partner receives the CAN FD frame");
		const vehiqlabs_vci_can_frame odd = frame_of(0x7E0, 13, vehiqlabs_VCI_CAN_FRAME_FLAG_FD);
		expect(table.can_transmit(sender, &odd, &status) == vehiqlabs_VCI_INVALID, "a CAN FD length that does not exist is invalid on CAN FD");
		close(table, sender);
		close(table, receiver);

		vehiqlabs_vci_can_setup second = can_setup();
		second.pin_high = EXAMPLE_SECOND_CAN_HIGH_PIN;
		second.pin_low = EXAMPLE_SECOND_CAN_LOW_PIN;
		sender = open_can(table, full, can_setup());
		receiver = open_can(table, basic, second);
		const vehiqlabs_vci_can_frame classic = frame_of(0x7E0, 1);
		expect(table.can_transmit(sender, &classic, &status) == vehiqlabs_VCI_OK, "a frame is sent while the partner is on the other route");
		expect(receive_can(table, receiver).empty(), "a partner on the other route does not hear the frame");
		expect(count_of(receive_can(table, sender), vehiqlabs_VCI_EVENT_FAULT, vehiqlabs_VCI_FAULT_TRANSMISSION) == 1,
			   "a frame that nobody on its route acknowledges is given up");
		close(table, sender);
		close(table, receiver);
	}

	void check_can(const vehiqlabs_vci_table& table, const sample& tested)
	{
		const bool has_fd = has(tested.full_capabilities, vehiqlabs_VCI_CAP_CAN_FD);
		vehiqlabs_vci_device* const full = open_device(table, 1);
		vehiqlabs_vci_device* const basic = open_device(table, 2);
		check_can_setups(table, full, has_fd);
		check_can_frames(table, full, basic);
		if (has_fd)
			check_can_fd(table, full, basic);
		check_can_failures(table, full, basic);
		check_can_overrun(table, full, basic);
		check_can_retiming(table, full, basic, tested);
		expect(table.device_close(full) == vehiqlabs_VCI_OK && table.device_close(basic) == vehiqlabs_VCI_OK, "the devices close");
	}
}
