#include "samples.hpp"

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

namespace samples_test {
	void check_uart_setups(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* device)
	{
		const std::array<change<vehiqlabs_vci_uart_setup>, 4> changes{{
			{"9 data bits run", [](vehiqlabs_vci_uart_setup& setup) { setup.data_bits = 9; }, vehiqlabs_VCI_OK},
			{"2 stop bits run", [](vehiqlabs_vci_uart_setup& setup) { setup.stop_bits = 2; }, vehiqlabs_VCI_OK},
			{"another bus on the K pin is invalid", [](vehiqlabs_vci_uart_setup& setup) { setup.bus = vehiqlabs_VCI_BUS_J1708; }, vehiqlabs_VCI_INVALID},
			{"a K-line on a CAN pin is invalid", [](vehiqlabs_vci_uart_setup& setup) { setup.pin_primary = EXAMPLE_CAN_HIGH_PIN; }, vehiqlabs_VCI_INVALID},
		}};
		for (const change<vehiqlabs_vci_uart_setup>& tested : changes) {
			vehiqlabs_vci_uart_setup setup = k_line_setup();
			tested.apply(setup);
			expect(table.uart_check(device, &setup) == tested.expected, tested.what);
		}
	}

	void check_uart_flow(const vehiqlabs_vci_table& table, vehiqlabs_vci_channel* sender, vehiqlabs_vci_channel* receiver, const sample& tested)
	{
		auto pattern = std::make_unique<vehiqlabs_vci_uart_pattern>();
		pattern->kind = vehiqlabs_VCI_UART_PATTERN_BYTES;
		pattern->length = 2;
		pattern->data[0] = 0x81;
		pattern->data[1] = 0x11;
		pattern->gap_ns = 5'000'000;
		std::uint32_t status = 0;

		int32_t result = vehiqlabs_VCI_OK;
		std::uint32_t accepted = 0;
		while (result == vehiqlabs_VCI_OK && accepted <= queue_capacity) {
			result = table.uart_send(sender, pattern.get(), &status);
			accepted += result == vehiqlabs_VCI_OK ? 1 : 0;
		}
		expect(result == vehiqlabs_VCI_BUSY, "a sender that does not read its own events gets busy");
		expect(count_of(receive_uart(table, sender), vehiqlabs_VCI_UART_EVENT_DONE) == accepted, "every accepted pattern ends");

		bool is_sending = true;
		for (std::uint32_t index = 0; index < queue_capacity && is_sending; ++index) {
			is_sending = table.uart_send(sender, pattern.get(), &status) == vehiqlabs_VCI_OK;
			(void)receive_uart(table, sender);
		}
		expect(is_sending, "patterns are sent while the sender reads its own events");
		const std::vector<vehiqlabs_vci_uart_event> received = receive_uart(table, receiver);
		expect(received.size() == queue_capacity + 1 && received.back().kind == vehiqlabs_VCI_EVENT_FAULT &&
				   received.back().driver_status == EXAMPLE_OVERRUN_STATUS,
			   "a partner that does not read gets its full queue and then an overrun fault");

		expect(table.uart_set_baud_rate(sender, 9'600) == vehiqlabs_VCI_OK, "the full module type changes the baud rate");
		expect(table.uart_set_baud_rate(receiver, 9'600) ==
				   (has(tested.basic_capabilities, vehiqlabs_VCI_CAP_UART_RETIME) ? vehiqlabs_VCI_OK : vehiqlabs_VCI_UNSUPPORTED),
			   "a module type without retiming cannot change the baud rate");
		expect(table.uart_send(sender, pattern.get(), &status) == vehiqlabs_VCI_OK, "characters are sent at the new baud rate");
		expect(count_of(receive_uart(table, receiver), vehiqlabs_VCI_EVENT_FAULT, vehiqlabs_VCI_FAULT_BUS) == 2,
			   "a partner at another baud rate gets a framing fault per character");
		(void)receive_uart(table, sender);
		auto address = std::make_unique<vehiqlabs_vci_uart_pattern>();
		address->kind = vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD;
		address->address = 0x33;
		expect(table.uart_send(sender, address.get(), &status) == vehiqlabs_VCI_OK, "a 5 baud address is sent at another baud rate");
		expect(count_of(receive_uart(table, receiver), vehiqlabs_VCI_UART_EVENT_BYTE) == 1, "a 5 baud address reaches a partner at any baud rate");
		(void)receive_uart(table, sender);
	}

	void check_uart(const vehiqlabs_vci_table& table, const sample& tested)
	{
		vehiqlabs_vci_device* const full = open_device(table, 1);
		vehiqlabs_vci_device* const basic = open_device(table, 2);
		if (full == nullptr || basic == nullptr)
			return;
		check_uart_setups(table, full);
		const vehiqlabs_vci_uart_setup setup = k_line_setup();
		vehiqlabs_vci_channel* sender = nullptr;
		vehiqlabs_vci_channel* receiver = nullptr;
		vehiqlabs_vci_channel_info info{};
		expect(table.uart_open(full, &setup, &sender, &info) == vehiqlabs_VCI_OK && info.delivery_latency_ns == EXAMPLE_DELIVERY_LATENCY_NS &&
				   info.flags == vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO,
			   "a K-line channel opens with echoes and the delivery latency of the samples");
		auto pattern = std::make_unique<vehiqlabs_vci_uart_pattern>();
		pattern->length = 1;
		std::uint32_t status = 0;
		pattern->kind = vehiqlabs_VCI_UART_PATTERN_WAKE_UP;
		pattern->low_ns = 25'000'000;
		pattern->high_ns = 25'000'000;
		expect(table.uart_send(sender, pattern.get(), &status) == vehiqlabs_VCI_OK &&
				   count_of(receive_uart(table, sender), vehiqlabs_VCI_UART_EVENT_DONE) == 1,
			   "a wake-up without a partner still ends");
		expect(table.uart_open(basic, &setup, &receiver, &info) == vehiqlabs_VCI_OK, "the partner opens a K-line channel");
		check_uart_patterns(table, sender, receiver);
		check_uart_flow(table, sender, receiver, tested);
		close(table, sender);
		close(table, receiver);

		vehiqlabs_vci_uart_setup with_parity = k_line_setup();
		with_parity.parity = vehiqlabs_VCI_UART_PARITY_EVEN;
		expect(table.uart_open(full, &with_parity, &sender, &info) == vehiqlabs_VCI_OK, "a K-line channel with parity opens");
		pattern->kind = vehiqlabs_VCI_UART_PATTERN_BYTES;
		pattern->low_ns = 0;
		pattern->high_ns = 0;
		pattern->length = 2;
		pattern->gap_ns = 0;
		expect(table.uart_send(sender, pattern.get(), &status) == vehiqlabs_VCI_OK, "characters with a parity bit are sent");
		const std::vector<vehiqlabs_vci_uart_event> own = receive_uart(table, sender);
		const std::uint64_t character_ns = (1 + 8 + 1 + 1) * EXAMPLE_NS_PER_SECOND / with_parity.baud_rate;
		expect(own.size() == 4 && own[2].timestamp_ns - own[1].timestamp_ns == character_ns, "a parity bit lengthens each character");
		close(table, sender);
		expect(table.device_close(full) == vehiqlabs_VCI_OK && table.device_close(basic) == vehiqlabs_VCI_OK, "the devices close");
	}
}
