#include "wrapper.hpp"

#include <array>
#include <cstdint>
#include <memory>

namespace wrapper_test {
	void check_channels(const vehiqlabs_vci_table& table)
	{
		vehiqlabs_vci_device* const first = opened(table, 1);
		vehiqlabs_vci_device* const second = opened(table, 2);
		vehiqlabs_vci_channel* can = nullptr;
		vehiqlabs_vci_channel_info info{};
		vehiqlabs_vci_can_setup setup{};
		setup.nominal.bit_rate = 500000;
		expect(table.can_open(first, &setup, &can, &info) == vehiqlabs_VCI_OK && can != nullptr && info.flags == vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO,
			   "a CAN channel opens");
		vehiqlabs_vci_can_frame frame{};
		std::uint32_t status = 0;
		expect(table.can_transmit(can, &frame, &status) == vehiqlabs_VCI_OK && status == 7, "a frame is sent with its driver status");
		frame.id = 0x123;
		status = 99;
		expect(table.can_transmit(can, &frame, &status) == vehiqlabs_VCI_INVALID && status == 0,
			   "the driver status is written also when the member leaves it");
		frame.id = 0x666;
		expect(table.can_transmit(can, &frame, &status) == (can_throw ? vehiqlabs_VCI_IO : vehiqlabs_VCI_OK), "an exception while sending is IO");
		std::array<vehiqlabs_vci_can_event, 3> events{};
		std::uint32_t count = 9;
		expect(table.can_receive(can, events.data(), 1, &count) == vehiqlabs_VCI_OK && count == 1 && events[0].kind == vehiqlabs_VCI_EVENT_FRAME,
			   "events are received");
		expect(table.can_receive(can, nullptr, 0, &count) == vehiqlabs_VCI_OK && count == 0, "receiving into no room");
		expect(table.can_receive(can, events.data(), 3, &count) == vehiqlabs_VCI_IO, "more events than room is IO");
		expect(table.can_receive(can, events.data(), 2, &count) == vehiqlabs_VCI_LOST, "a failed receive gives its result");
		const std::array<vehiqlabs_vci_can_id, 2> ids{};
		expect(table.can_accept(can, ids.data(), 2) == vehiqlabs_VCI_OK, "a filter is passed as a span");
		const vehiqlabs_vci_can_timing timing{};
		expect(table.can_set_timing(can, &timing, &timing) == vehiqlabs_VCI_INVALID, "a timing is passed on");
		expect(table.channel_flush(can) == vehiqlabs_VCI_OK, "flush");
		expect(table.channel_wait(can, 0) == vehiqlabs_VCI_OK, "wait");
		expect(table.channel_wait(can, 1) == (can_throw ? vehiqlabs_VCI_IO : vehiqlabs_VCI_OK), "an exception in wait is IO");
		table.channel_wake(can);
		expect(wakes() == 1, "an exception in wake stays inside");

		vehiqlabs_vci_channel* limited = nullptr;
		expect(table.can_open(second, &setup, &limited, &info) == vehiqlabs_VCI_OK, "a CAN channel of the second device opens");
		expect(table.can_accept(limited, ids.data(), 2) == vehiqlabs_VCI_UNSUPPORTED, "a filter without the capability is unsupported");
		expect(table.can_set_timing(limited, &timing, &timing) == vehiqlabs_VCI_UNSUPPORTED, "a timing without the capability is unsupported");
		expect(table.channel_flush(limited) == vehiqlabs_VCI_UNSUPPORTED, "flush without the capability is unsupported");
		const int before = destroyed();
		expect(table.channel_close(limited) == vehiqlabs_VCI_IO && destroyed() == before + 1, "a close reports its error and still releases the channel");

		vehiqlabs_vci_uart_setup uart{};
		vehiqlabs_vci_channel* line = nullptr;
		expect(table.uart_open(first, &uart, &line, &info) == vehiqlabs_VCI_IO && line == nullptr, "a null channel is IO");
		uart.baud_rate = 10400;
		expect(table.uart_open(first, &uart, &line, &info) == vehiqlabs_VCI_OK && line != nullptr, "a UART channel opens");
		const vehiqlabs_vci_uart_pattern pattern{};
		expect(table.uart_send(line, &pattern, &status) == vehiqlabs_VCI_OK && status == 9, "a pattern is sent");
		std::array<vehiqlabs_vci_uart_event, 1> uart_events{};
		expect(table.uart_receive(line, uart_events.data(), 1, &count) == vehiqlabs_VCI_OK && count == 1, "UART events are received");
		expect(table.uart_set_baud_rate(line, 10400) == vehiqlabs_VCI_OK, "the baud rate changes");
		expect(table.uart_set_baud_rate(line, 9600) == vehiqlabs_VCI_UNSUPPORTED, "a baud rate is passed on");
		(void)table.channel_close(line);
		vehiqlabs_vci_channel* j1850 = nullptr;
		const vehiqlabs_vci_j1850_setup j1850_setup{};
		expect(table.j1850_check(first, &j1850_setup) == vehiqlabs_VCI_UNSUPPORTED, "a J1850 check is passed on");
		expect(table.j1850_open(first, &j1850_setup, &j1850, &info) == vehiqlabs_VCI_OK, "a J1850 channel opens");
		const vehiqlabs_vci_j1850_frame j1850_frame{};
		expect(table.j1850_transmit(j1850, &j1850_frame, &status) == vehiqlabs_VCI_BUSY && status == 8, "a J1850 frame is sent");
		std::array<vehiqlabs_vci_j1850_event, 1> j1850_events{};
		expect(table.j1850_receive(j1850, j1850_events.data(), 1, &count) == vehiqlabs_VCI_OK && count == 1, "J1850 events are received");
		expect(table.j1850_set_bit_rate(j1850, 10400) == vehiqlabs_VCI_OK, "the J1850 bit rate changes");
		(void)table.channel_close(j1850);

		vehiqlabs_vci_channel* ethernet = nullptr;
		const vehiqlabs_vci_ethernet_setup ethernet_setup{};
		expect(table.ethernet_open(first, &ethernet_setup, &ethernet, &info) == vehiqlabs_VCI_OK, "an Ethernet channel opens");
		vehiqlabs_vci_ethernet_state state{};
		expect(table.ethernet_state(ethernet, &state) == vehiqlabs_VCI_OK && state.flags == vehiqlabs_VCI_ETHERNET_STATE_FLAG_LINK_UP,
			   "the Ethernet state");
		std::array<vehiqlabs_vci_interface_address, 1> addresses{};
		expect(table.ethernet_addresses(ethernet, addresses.data(), 1, &count) == vehiqlabs_VCI_OK && count == 1 && addresses[0].prefix == 24,
			   "the addresses are listed");
		expect(table.set_ethernet_activation(ethernet, 2) == vehiqlabs_VCI_INVALID, "an unknown activation value is invalid");
		expect(table.set_ethernet_activation(ethernet, 0) == vehiqlabs_VCI_IO, "the activation is passed as false");
		expect(table.set_ethernet_activation(ethernet, 1) == vehiqlabs_VCI_OK, "the activation is passed as true");
		vehiqlabs_vci_ip_setup ip_setup{};
		vehiqlabs_vci_channel* socket = nullptr;
		ip_setup.local_port = 1;
		expect(table.ip_open(ethernet, &ip_setup, &socket, &info) == vehiqlabs_VCI_CONFLICT && socket == nullptr, "a refused socket");
		ip_setup.local_port = 0;
		info = {};
		expect(table.ip_open(ethernet, &ip_setup, &socket, &info) == vehiqlabs_VCI_OK && info.time_source == vehiqlabs_VCI_TIME_DRIVER, "a socket opens");
		const auto packet = std::make_unique<vehiqlabs_vci_ip_packet>();
		expect(table.ip_send(socket, packet.get(), &status) == vehiqlabs_VCI_OK && status == 10, "a datagram is sent");
		const auto ip_event = std::make_unique<vehiqlabs_vci_ip_event>();
		expect(table.ip_receive(socket, ip_event.get(), 1, &count) == vehiqlabs_VCI_OK && count == 1, "socket events are received");
		expect(table.channel_flush(socket) == vehiqlabs_VCI_OK, "a socket keeps the capabilities of its port");
		(void)table.channel_close(socket);
		std::array<vehiqlabs_vci_ethernet_event, 1> ethernet_events{};
		expect(table.ethernet_receive(ethernet, ethernet_events.data(), 1, &count) == vehiqlabs_VCI_OK && count == 1, "Ethernet events are received");
		(void)table.channel_close(ethernet);

		(void)table.channel_close(can);
		(void)table.device_close(second);
		(void)table.device_close(first);
	}
}
