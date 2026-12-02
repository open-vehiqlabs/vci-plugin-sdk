#include "samples.hpp"

#include <cstdint>
#include <vector>

namespace samples_test {
	void check_can_failures(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* full, vehiqlabs_vci_device* basic)
	{
		const vehiqlabs_vci_can_frame frame = frame_of(0x7E0, 2);
		const vehiqlabs_vci_can_frame fd_frame = frame_of(0x7E0, 12, vehiqlabs_VCI_CAN_FRAME_FLAG_FD);
		std::uint32_t status = 0;

		vehiqlabs_vci_channel* listener = open_can(table, basic, can_setup(vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY));
		expect(table.can_transmit(listener, &frame, &status) == vehiqlabs_VCI_INVALID, "a frame on a listen-only channel is invalid");
		expect(table.can_transmit(listener, &fd_frame, &status) == vehiqlabs_VCI_INVALID,
			   "a CAN FD frame on a listen-only classic channel is invalid, not unsupported");
		vehiqlabs_vci_channel* sender = open_can(table, full, can_setup());
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_OK, "a frame nobody acknowledges is accepted");
		const std::vector<vehiqlabs_vci_can_event> own = receive_can(table, sender);
		expect(own.size() == 2 && count_of(own, vehiqlabs_VCI_EVENT_FAULT, vehiqlabs_VCI_FAULT_BUS) == 1 && own[1].kind == vehiqlabs_VCI_EVENT_FAULT &&
				   own[1].code == vehiqlabs_VCI_FAULT_TRANSMISSION && own[1].frame.id == 0x7E0,
			   "a frame nobody acknowledges gives a bus fault and then comes back as given up");
		expect(count_of(receive_can(table, listener), vehiqlabs_VCI_EVENT_FAULT, vehiqlabs_VCI_FAULT_BUS) == 1,
			   "the listen-only partner hears the bus fault");
		close(table, listener);
		close(table, sender);

		sender = open_can(table, full, can_setup(vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT));
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_OK, "a one-shot frame is accepted");
		const std::vector<vehiqlabs_vci_can_event> one_shot = receive_can(table, sender);
		expect(one_shot.size() == 1 && one_shot[0].code == vehiqlabs_VCI_FAULT_TRANSMISSION, "a one-shot frame is given up at once");
		close(table, sender);

		sender = open_can(table, full, can_setup(vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR));
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_OK, "a frame that stops the channel is accepted");
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_IO, "a channel that left the bus at its own error refuses frames");
		expect(count_of(receive_can(table, sender), vehiqlabs_VCI_EVENT_FAULT, vehiqlabs_VCI_FAULT_TRANSMISSION) == 1,
			   "the frame that stopped the channel is given up");
		close(table, sender);

		sender = open_can(table, full, can_setup());
		vehiqlabs_vci_channel* receiver = open_can(table, basic, can_setup());
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_OK, "a frame is acknowledged and leaves one echo queued");
		close(table, receiver);
		std::uint32_t given_up = 0;
		int32_t result = vehiqlabs_VCI_OK;
		while (result == vehiqlabs_VCI_OK && given_up <= queue_capacity) {
			result = table.can_transmit(sender, &frame, &status);
			given_up += result == vehiqlabs_VCI_OK ? 1 : 0;
		}
		expect(result == vehiqlabs_VCI_BUSY, "a full channel answers busy");
		const std::vector<vehiqlabs_vci_can_event> completed = receive_can(table, sender);
		expect(count_of(completed, vehiqlabs_VCI_EVENT_ECHO) == 1 &&
				   count_of(completed, vehiqlabs_VCI_EVENT_FAULT, vehiqlabs_VCI_FAULT_TRANSMISSION) == given_up,
			   "every accepted frame completes, also the last one before busy");
		expect(completed.back().driver_status != EXAMPLE_OVERRUN_STATUS, "a channel that answers busy in time never overruns");
		close(table, sender);
	}

	void check_can_overrun(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* full, vehiqlabs_vci_device* basic)
	{
		vehiqlabs_vci_channel* sender = open_can(table, full, can_setup());
		vehiqlabs_vci_channel* receiver = open_can(table, basic, can_setup());
		const vehiqlabs_vci_can_frame frame = frame_of(0x7E0, 1);
		std::uint32_t status = 0;
		bool is_sending = true;
		for (std::uint32_t index = 0; index <= queue_capacity && is_sending; ++index) {
			is_sending = table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_OK;
			(void)receive_can(table, sender);
		}
		expect(is_sending, "frames are sent while the sender reads its echoes");
		std::vector<vehiqlabs_vci_can_event> queued(queue_capacity);
		std::uint32_t count = 0;
		expect(table.can_receive(receiver, queued.data(), queue_capacity, &count) == vehiqlabs_VCI_OK && count == queue_capacity,
			   "a partner that does not read gets its full queue");
		expect(table.channel_wait(receiver, vehiqlabs_VCI_WAIT_FOREVER) == vehiqlabs_VCI_OK, "a wait with only an overrun pending returns at once");
		const std::vector<vehiqlabs_vci_can_event> received = receive_can(table, receiver);
		expect(received.size() == 1 && received[0].kind == vehiqlabs_VCI_EVENT_FAULT && received[0].code == vehiqlabs_VCI_FAULT_BUS &&
				   received[0].driver_status == EXAMPLE_OVERRUN_STATUS,
			   "the full queue is followed by an overrun fault");
		close(table, sender);
		close(table, receiver);
	}

	void check_can_retiming(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* full, vehiqlabs_vci_device* basic, const sample& tested)
	{
		vehiqlabs_vci_channel* sender = open_can(table, full, can_setup());
		vehiqlabs_vci_channel* receiver = open_can(table, basic, can_setup());
		const vehiqlabs_vci_can_timing slower{.bit_rate = 250'000, .sample_point = 800, .jump_width = 100, .samples = 1, .reserved = {}};
		const vehiqlabs_vci_can_timing too_slow{.bit_rate = 5'000, .sample_point = 800, .jump_width = 100, .samples = 1, .reserved = {}};
		const vehiqlabs_vci_can_timing none{};
		expect(table.can_set_timing(sender, &too_slow, &none) == vehiqlabs_VCI_UNSUPPORTED, "a rate below the route is unsupported");
		expect(table.can_set_timing(sender, &too_slow, &slower) == vehiqlabs_VCI_INVALID,
			   "a data timing on a classic channel is invalid even when the rate is unsupported");
		expect(table.can_set_timing(sender, &slower, &none) == vehiqlabs_VCI_OK, "the full module type changes the timing");
		expect(table.can_set_timing(receiver, &slower, &none) ==
				   (has(tested.basic_capabilities, vehiqlabs_VCI_CAP_CAN_RETIME) ? vehiqlabs_VCI_OK : vehiqlabs_VCI_UNSUPPORTED),
			   "a module type without retiming cannot change the timing");
		const vehiqlabs_vci_can_frame frame = frame_of(0x7E0, 1);
		std::uint32_t status = 0;
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_OK, "a frame is sent at the new rate");
		expect(count_of(receive_can(table, sender), vehiqlabs_VCI_EVENT_FAULT, vehiqlabs_VCI_FAULT_TRANSMISSION) == 1,
			   "a partner at another rate does not acknowledge");
		close(table, sender);
		close(table, receiver);
	}
}
