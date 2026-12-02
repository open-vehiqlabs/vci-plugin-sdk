#include "samples.hpp"

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

namespace samples_test {
	void check_uart_patterns(const vehiqlabs_vci_table& table, vehiqlabs_vci_channel* sender, vehiqlabs_vci_channel* receiver)
	{
		auto pattern = std::make_unique<vehiqlabs_vci_uart_pattern>();
		std::uint32_t status = 0;
		pattern->kind = vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD;
		pattern->address = 0x33;
		expect(table.uart_send(sender, pattern.get(), &status) == vehiqlabs_VCI_OK, "a 5 baud address is sent");
		std::vector<vehiqlabs_vci_uart_event> received = receive_uart(table, receiver);
		expect(received.size() == 1 && received[0].kind == vehiqlabs_VCI_UART_EVENT_BYTE && received[0].value == 0x33 &&
				   (received[0].flags & vehiqlabs_VCI_UART_EVENT_FLAG_FIVE_BAUD) != 0,
			   "the partner receives the address at 5 baud");
		std::vector<vehiqlabs_vci_uart_event> own = receive_uart(table, sender);
		expect(own.size() == 3 && own[0].kind == vehiqlabs_VCI_UART_EVENT_START && own[1].kind == vehiqlabs_VCI_EVENT_ECHO &&
				   own[2].kind == vehiqlabs_VCI_UART_EVENT_DONE && own[2].value == vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD && is_in_time_order(own),
			   "the sender receives start, echo and done in time order");
		pattern->flags = vehiqlabs_VCI_UART_PATTERN_FLAG_AUTO_BAUD;
		expect(table.uart_send(sender, pattern.get(), &status) == vehiqlabs_VCI_UNSUPPORTED, "baud rate detection is unsupported");

		*pattern = vehiqlabs_vci_uart_pattern{};
		pattern->kind = vehiqlabs_VCI_UART_PATTERN_WAKE_UP;
		pattern->low_ns = 25'000'000;
		pattern->high_ns = 25'000'000;
		pattern->length = 1;
		pattern->data[0] = 0x81;
		expect(table.uart_send(sender, pattern.get(), &status) == vehiqlabs_VCI_OK, "a wake-up pattern is sent");
		received = receive_uart(table, receiver);
		expect(received.size() == 2 && received[0].kind == vehiqlabs_VCI_EVENT_BREAK && received[0].value == 25'000'000 &&
				   received[1].kind == vehiqlabs_VCI_UART_EVENT_BYTE && received[1].value == 0x81,
			   "the partner sees the low pulse and then the character");
		own = receive_uart(table, sender);
		expect(own.size() == 3 && own[1].timestamp_ns > own[0].timestamp_ns + 50'000'000, "the echo comes after the pulses");

		*pattern = vehiqlabs_vci_uart_pattern{};
		pattern->kind = vehiqlabs_VCI_UART_PATTERN_BREAK;
		pattern->low_ns = 1'000'000;
		expect(table.uart_send(sender, pattern.get(), &status) == vehiqlabs_VCI_OK, "a break pattern is sent");
		received = receive_uart(table, receiver);
		expect(received.size() == 1 && received[0].kind == vehiqlabs_VCI_EVENT_BREAK, "the partner sees the break");
		expect(count_of(receive_uart(table, sender), vehiqlabs_VCI_UART_EVENT_DONE) == 1, "the break pattern ends");

		const std::array<change<vehiqlabs_vci_uart_pattern>, 18> changes{{
			{"a pattern kind above the last is invalid", [](vehiqlabs_vci_uart_pattern& changed) { changed.kind = vehiqlabs_VCI_UART_PATTERN_BREAK + 1; },
			 vehiqlabs_VCI_INVALID},
			{"a reserved field of a pattern is invalid", [](vehiqlabs_vci_uart_pattern& changed) { changed.reserved[1] = 1; }, vehiqlabs_VCI_INVALID},
			{"an unknown pattern flag is invalid", [](vehiqlabs_vci_uart_pattern& changed) { changed.flags = 0x4; }, vehiqlabs_VCI_INVALID},
			{"more characters than a pattern holds are invalid",
			 [](vehiqlabs_vci_uart_pattern& changed) { changed.length = vehiqlabs_VCI_UART_PATTERN_CAPACITY + 1; }, vehiqlabs_VCI_INVALID},
			{"a break with a high pulse is invalid", [](vehiqlabs_vci_uart_pattern& changed) { changed.high_ns = 1; }, vehiqlabs_VCI_INVALID},
			{"a break without a low pulse is invalid", [](vehiqlabs_vci_uart_pattern& changed) { changed.low_ns = 0; }, vehiqlabs_VCI_INVALID},
			{"a break with characters is invalid",
			 [](vehiqlabs_vci_uart_pattern& changed) {
				 changed.length = 1;
				 changed.data[0] = 1;
			 },
			 vehiqlabs_VCI_INVALID},
			{"a break with a gap is invalid", [](vehiqlabs_vci_uart_pattern& changed) { changed.gap_ns = 1; }, vehiqlabs_VCI_INVALID},
			{"a break with an address is invalid", [](vehiqlabs_vci_uart_pattern& changed) { changed.address = 1; }, vehiqlabs_VCI_INVALID},
			{"baud rate detection after a break is invalid",
			 [](vehiqlabs_vci_uart_pattern& changed) { changed.flags = vehiqlabs_VCI_UART_PATTERN_FLAG_AUTO_BAUD; }, vehiqlabs_VCI_INVALID},
			{"a byte pattern with a pulse is invalid",
			 [](vehiqlabs_vci_uart_pattern& changed) {
				 changed.kind = vehiqlabs_VCI_UART_PATTERN_BYTES;
				 changed.length = 1;
			 },
			 vehiqlabs_VCI_INVALID},
			{"a byte pattern with an address is invalid",
			 [](vehiqlabs_vci_uart_pattern& changed) {
				 changed = vehiqlabs_vci_uart_pattern{};
				 changed.kind = vehiqlabs_VCI_UART_PATTERN_BYTES;
				 changed.length = 1;
				 changed.address = 1;
			 },
			 vehiqlabs_VCI_INVALID},
			{"a byte pattern with a high pulse is invalid",
			 [](vehiqlabs_vci_uart_pattern& changed) {
				 changed = vehiqlabs_vci_uart_pattern{};
				 changed.kind = vehiqlabs_VCI_UART_PATTERN_BYTES;
				 changed.length = 1;
				 changed.high_ns = 1;
			 },
			 vehiqlabs_VCI_INVALID},
			{"a wake-up without a high pulse is invalid", [](vehiqlabs_vci_uart_pattern& changed) { changed.kind = vehiqlabs_VCI_UART_PATTERN_WAKE_UP; },
			 vehiqlabs_VCI_INVALID},
			{"a wake-up without a low pulse is invalid",
			 [](vehiqlabs_vci_uart_pattern& changed) {
				 changed.kind = vehiqlabs_VCI_UART_PATTERN_WAKE_UP;
				 changed.low_ns = 0;
				 changed.high_ns = 1;
			 },
			 vehiqlabs_VCI_INVALID},
			{"a wake-up with an address is invalid",
			 [](vehiqlabs_vci_uart_pattern& changed) {
				 changed.kind = vehiqlabs_VCI_UART_PATTERN_WAKE_UP;
				 changed.high_ns = 1;
				 changed.address = 1;
			 },
			 vehiqlabs_VCI_INVALID},
			{"a 5 baud address with characters is invalid",
			 [](vehiqlabs_vci_uart_pattern& changed) {
				 changed = vehiqlabs_vci_uart_pattern{};
				 changed.kind = vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD;
				 changed.length = 1;
			 },
			 vehiqlabs_VCI_INVALID},
			{"a 5 baud address above 0xFF is invalid",
			 [](vehiqlabs_vci_uart_pattern& changed) {
				 changed = vehiqlabs_vci_uart_pattern{};
				 changed.kind = vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD;
				 changed.address = 0x100;
			 },
			 vehiqlabs_VCI_INVALID},
		}};
		for (const change<vehiqlabs_vci_uart_pattern>& tested : changes) {
			auto changed = std::make_unique<vehiqlabs_vci_uart_pattern>(*pattern);
			tested.apply(*changed);
			expect(table.uart_send(sender, changed.get(), &status) == tested.expected, tested.what);
		}
		const std::array<change<vehiqlabs_vci_uart_pattern>, 3> five_baud_changes{{
			{"a 5 baud address with a pulse is invalid", [](vehiqlabs_vci_uart_pattern& changed) { changed.low_ns = 1; }, vehiqlabs_VCI_INVALID},
			{"a 5 baud address with a high pulse is invalid", [](vehiqlabs_vci_uart_pattern& changed) { changed.high_ns = 1; }, vehiqlabs_VCI_INVALID},
			{"a 5 baud address with a gap is invalid", [](vehiqlabs_vci_uart_pattern& changed) { changed.gap_ns = 1; }, vehiqlabs_VCI_INVALID},
		}};
		for (const change<vehiqlabs_vci_uart_pattern>& tested : five_baud_changes) {
			auto changed = std::make_unique<vehiqlabs_vci_uart_pattern>();
			changed->kind = vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD;
			tested.apply(*changed);
			expect(table.uart_send(sender, changed.get(), &status) == tested.expected, tested.what);
		}
		*pattern = vehiqlabs_vci_uart_pattern{};
		pattern->kind = vehiqlabs_VCI_UART_PATTERN_BYTES;
		expect(table.uart_send(sender, pattern.get(), &status) == vehiqlabs_VCI_INVALID, "a byte pattern without characters is invalid");
		pattern->kind = 0;
		expect(table.uart_send(sender, pattern.get(), &status) == vehiqlabs_VCI_INVALID, "an unknown pattern kind is invalid");
		pattern->kind = vehiqlabs_VCI_UART_PATTERN_BYTES;
		pattern->length = 2;
		pattern->data[0] = 0x81;
		pattern->data[1] = 0x1FF;
		expect(table.uart_send(sender, pattern.get(), &status) == vehiqlabs_VCI_INVALID, "a character wider than the data bits is invalid");
		pattern->data[1] = 0x11;
		pattern->data[2] = 0x01;
		expect(table.uart_send(sender, pattern.get(), &status) == vehiqlabs_VCI_INVALID, "a character after the length is invalid");
	}
}
