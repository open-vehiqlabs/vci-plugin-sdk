#include "samples.hpp"

#include <array>
#include <chrono>
#include <cstdint>
#include <thread>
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
		vehiqlabs_vci_channel* receiver = open_can(table, basic, setup);
		const vehiqlabs_vci_can_frame frame = frame_of(0x7E8, 2);
		std::uint32_t status = 0;
		expect(table.can_transmit(receiver, &frame, &status) == vehiqlabs_VCI_OK && status == 0, "the partner sends with a driver status of 0");
		expect(table.channel_wait(sender, vehiqlabs_VCI_WAIT_FOREVER) == vehiqlabs_VCI_OK, "a wait with a queued event returns at once");
		(void)receive_can(table, sender);
		(void)receive_can(table, receiver);
		std::thread waker{[&table, sender] {
			std::this_thread::sleep_for(std::chrono::milliseconds{20});
			table.channel_wake(sender);
		}};
		expect(table.channel_wait(sender, vehiqlabs_VCI_WAIT_FOREVER) == vehiqlabs_VCI_OK, "a wait without end returns when another thread wakes it");
		waker.join();
		close(table, sender);
		close(table, receiver);
	}

	void check_can_fd(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* full, vehiqlabs_vci_device* basic)
	{
		const vehiqlabs_vci_can_setup setup = can_setup(vehiqlabs_VCI_CAN_SETUP_FLAG_FD);
		vehiqlabs_vci_channel* sender = open_can(table, full, setup);
		const vehiqlabs_vci_can_frame odd = frame_of(0x7E0, 13, vehiqlabs_VCI_CAN_FRAME_FLAG_FD);
		std::uint32_t status = 0;
		expect(table.can_transmit(sender, &odd, &status) == vehiqlabs_VCI_INVALID, "a CAN FD length that does not exist is invalid on CAN FD");
		close(table, sender);

		vehiqlabs_vci_can_setup second = can_setup();
		second.pin_high = EXAMPLE_SECOND_CAN_HIGH_PIN;
		second.pin_low = EXAMPLE_SECOND_CAN_LOW_PIN;
		sender = open_can(table, full, can_setup());
		vehiqlabs_vci_channel* receiver = open_can(table, basic, second);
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
		if (full == nullptr || basic == nullptr)
			return;
		check_can_setup_changes(table, full, has_fd);
		check_can_frames(table, full, basic);
		if (has_fd)
			check_can_fd(table, full, basic);
		check_can_failures(table, full, basic);
		check_can_overrun(table, full, basic);
		check_can_retiming(table, full, basic, tested);
		expect(table.device_close(full) == vehiqlabs_VCI_OK && table.device_close(basic) == vehiqlabs_VCI_OK, "the devices close");
	}
}
