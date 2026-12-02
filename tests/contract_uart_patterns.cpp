#include "contract.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace contract_test {
	namespace {
		struct pattern_change {
			const char* what;
			void (*apply)(vehiqlabs_vci_uart_pattern& pattern);
			int32_t expected;
		};

		const std::array<pattern_change, 7> pattern_changes{{
			{"a pattern kind of 0 is invalid", [](vehiqlabs_vci_uart_pattern& pattern) { pattern.kind = 0; }, vehiqlabs_VCI_INVALID},
			{"a pattern kind after the last is invalid", [](vehiqlabs_vci_uart_pattern& pattern) { pattern.kind = vehiqlabs_VCI_UART_PATTERN_BREAK + 1; },
			 vehiqlabs_VCI_INVALID},
			{"an unknown pattern flag is invalid", [](vehiqlabs_vci_uart_pattern& pattern) { pattern.flags = 0x4; }, vehiqlabs_VCI_INVALID},
			{"a reserved field of a pattern is invalid", [](vehiqlabs_vci_uart_pattern& pattern) { pattern.reserved[1] = 1; }, vehiqlabs_VCI_INVALID},
			{"more characters than a pattern holds are invalid",
			 [](vehiqlabs_vci_uart_pattern& pattern) { pattern.length = vehiqlabs_VCI_UART_PATTERN_CAPACITY + 1; }, vehiqlabs_VCI_INVALID},
			{"a character wider than the data bits is invalid", [](vehiqlabs_vci_uart_pattern& pattern) { pattern.data[0] = 0x1FF; },
			 vehiqlabs_VCI_INVALID},
			{"a character after the length is invalid", [](vehiqlabs_vci_uart_pattern& pattern) { pattern.data[2] = 1; }, vehiqlabs_VCI_INVALID},
		}};

		bool is_byte(const vehiqlabs_vci_uart_event& event)
		{
			return event.kind == vehiqlabs_VCI_UART_EVENT_BYTE;
		}

		bool is_end(const vehiqlabs_vci_uart_event& event)
		{
			return event.kind == vehiqlabs_VCI_UART_EVENT_DONE ||
				   (event.kind == vehiqlabs_VCI_EVENT_FAULT && event.code == vehiqlabs_VCI_FAULT_TRANSMISSION);
		}

		std::unique_ptr<vehiqlabs_vci_uart_pattern> pattern_of(std::uint32_t kind, std::vector<std::uint16_t> characters)
		{
			auto pattern = std::make_unique<vehiqlabs_vci_uart_pattern>();
			pattern->kind = kind;
			pattern->length = static_cast<std::uint32_t>(characters.size());
			std::ranges::copy(characters, pattern->data);
			return pattern;
		}

		std::vector<std::uint32_t> values_of(const std::vector<vehiqlabs_vci_uart_event>& events, std::uint32_t kind)
		{
			std::vector<std::uint32_t> values;
			for (const vehiqlabs_vci_uart_event& event : events)
				if (event.kind == kind)
					values.push_back(event.value);
			return values;
		}

		void check_own_events(const vehiqlabs_vci_table& table, const channel& line)
		{
			const auto pattern = pattern_of(vehiqlabs_VCI_UART_PATTERN_BYTES, {0x81, 0x11});
			std::uint32_t status = 0;
			for (const pattern_change& change : pattern_changes) {
				auto changed = std::make_unique<vehiqlabs_vci_uart_pattern>(*pattern);
				change.apply(*changed);
				expect(table.uart_send(line.handle, changed.get(), &status) == change.expected, change.what);
			}
			std::vector<vehiqlabs_vci_uart_event> own;
			expect(send_retrying(table, table.uart_send, table.uart_receive, line, *pattern, own, uart_pattern_ns(*pattern, line.rate)) ==
					   vehiqlabs_VCI_OK,
				   "a byte pattern is accepted, at once or after vehiqlabs_VCI_BUSY");
			own = collect(table, table.uart_receive, line, 1, is_end, uart_pattern_ns(*pattern, line.rate), own);
			const bool has_echoes = (line.info.flags & vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO) != 0;
			const bool is_done = !own.empty() && own.back().kind == vehiqlabs_VCI_UART_EVENT_DONE;
			expect(!own.empty() && own.front().kind == vehiqlabs_VCI_UART_EVENT_START && own.front().value == vehiqlabs_VCI_UART_PATTERN_BYTES &&
					   is_end(own.back()) && own.back().value == vehiqlabs_VCI_UART_PATTERN_BYTES,
				   "a pattern starts with its kind and ends, done or given up, with its kind");
			expect(!has_echoes || !is_done || values_of(own, vehiqlabs_VCI_EVENT_ECHO) == std::vector<std::uint32_t>{0x81, 0x11},
				   "each character of a pattern that is done echoes");
			expect(is_timed(own, line.info.time_source), "own events carry timestamps as the channel declares, in order");
		}

		void check_five_baud(const session& tested, const channel& line)
		{
			const std::uint64_t capabilities = type_of(tested).capabilities;
			auto address = pattern_of(vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD, {});
			address->address = 0x100;
			std::uint32_t status = 0;
			expect(tested.table.uart_send(line.handle, address.get(), &status) == vehiqlabs_VCI_INVALID, "a 5 baud address above 0xFF is invalid");
			address->address = 0x33;
			address->flags = vehiqlabs_VCI_UART_PATTERN_FLAG_AUTO_BAUD;
			if (!has(capabilities, vehiqlabs_VCI_CAP_UART_AUTO_BAUD))
				expect(tested.table.uart_send(line.handle, address.get(), &status) == vehiqlabs_VCI_UNSUPPORTED,
					   "baud rate detection without its capability is unsupported");
			address->flags = 0;
			if (!has(capabilities, vehiqlabs_VCI_CAP_UART_FIVE_BAUD))
				expect(tested.table.uart_send(line.handle, address.get(), &status) == vehiqlabs_VCI_UNSUPPORTED,
					   "a 5 baud address without its capability is unsupported");
		}

		void exchange(const session& tested, const peers& pair, const vehiqlabs_vci_uart_setup& tester_setup,
					  const vehiqlabs_vci_uart_setup& partner_setup)
		{
			const vehiqlabs_vci_table& table = tested.table;
			channel sender;
			channel receiver;
			if (!expect(open_uart(table, tested.tester.handle, tester_setup, sender) == vehiqlabs_VCI_OK &&
							open_uart(table, pair.partner_handle, partner_setup, receiver) == vehiqlabs_VCI_OK,
						"the tested and the partner UART channel open"))
				return;
			std::vector<vehiqlabs_vci_uart_event> own;
			const auto bytes = pattern_of(vehiqlabs_VCI_UART_PATTERN_BYTES, {0x81, 0x11});
			expect(send_retrying(table, table.uart_send, table.uart_receive, sender, *bytes, own, uart_pattern_ns(*bytes, sender.rate)) ==
					   vehiqlabs_VCI_OK,
				   "a byte pattern is accepted");
			const std::vector<vehiqlabs_vci_uart_event> received =
				collect(table, table.uart_receive, receiver, 2, is_byte, uart_pattern_ns(*bytes, receiver.rate));
			expect(values_of(received, vehiqlabs_VCI_UART_EVENT_BYTE) == std::vector<std::uint32_t>{0x81, 0x11}, "the partner receives the characters");
			expect(is_timed(received, receiver.info.time_source), "received characters carry timestamps as the channel declares, in order");
			own = collect(table, table.uart_receive, sender, 1, is_end, uart_pattern_ns(*bytes, sender.rate), own);
			own.clear();
			const auto wake_up = pattern_of(vehiqlabs_VCI_UART_PATTERN_WAKE_UP, {0x81});
			wake_up->low_ns = 25'000'000;
			wake_up->high_ns = 25'000'000;
			expect(send_retrying(table, table.uart_send, table.uart_receive, sender, *wake_up, own, uart_pattern_ns(*wake_up, sender.rate)) ==
					   vehiqlabs_VCI_OK,
				   "a wake-up pattern is accepted");
			const std::vector<vehiqlabs_vci_uart_event> woken =
				collect(table, table.uart_receive, receiver, 1, is_byte, uart_pattern_ns(*wake_up, receiver.rate));
			expect(woken.size() >= 2 && woken.front().kind == vehiqlabs_VCI_EVENT_BREAK &&
					   values_of(woken, vehiqlabs_VCI_UART_EVENT_BYTE) == std::vector<std::uint32_t>{0x81},
				   "the partner sees the low pulse of a wake-up as a break and then the character");
			own = collect(table, table.uart_receive, sender, 1, is_end, uart_pattern_ns(*wake_up, sender.rate), own);
			own.clear();
			if (has(type_of(tested).capabilities, vehiqlabs_VCI_CAP_UART_FIVE_BAUD)) {
				auto address = pattern_of(vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD, {});
				address->address = 0x33;
				expect(send_retrying(table, table.uart_send, table.uart_receive, sender, *address, own, uart_pattern_ns(*address, sender.rate)) ==
						   vehiqlabs_VCI_OK,
					   "a 5 baud address is accepted");
				const std::vector<vehiqlabs_vci_uart_event> addressed =
					collect(table, table.uart_receive, receiver, 1, is_byte, uart_pattern_ns(*address, receiver.rate));
				expect(addressed.size() == 1 && addressed[0].value == 0x33 && (addressed[0].flags & vehiqlabs_VCI_UART_EVENT_FLAG_FIVE_BAUD) != 0,
					   "the partner receives a 5 baud address marked as such");
			}
			expect(receiver.close() && sender.close(), "the UART channels close");
		}

		void check_retime(const session& tested, const vehiqlabs_vci_route& route, const channel& line)
		{
			const vehiqlabs_vci_table& table = tested.table;
			if (table.uart_set_baud_rate == nullptr)
				return;
			if (!has(type_of(tested).capabilities, vehiqlabs_VCI_CAP_UART_RETIME)) {
				expect(table.uart_set_baud_rate(line.handle, route.lowest_rate) == vehiqlabs_VCI_UNSUPPORTED,
					   "a module type without retiming cannot change the baud rate");
				expect(table.uart_set_baud_rate(line.handle, 0) == vehiqlabs_VCI_UNSUPPORTED,
					   "a module type without retiming answers unsupported without judging the baud rate");
				return;
			}
			expect(table.uart_set_baud_rate(line.handle, 0) == vehiqlabs_VCI_INVALID, "a baud rate of 0 is invalid");
			if (route.highest_rate < UINT32_MAX)
				expect(table.uart_set_baud_rate(line.handle, route.highest_rate + 1) == vehiqlabs_VCI_UNSUPPORTED,
					   "a baud rate above the route is unsupported");
			if (route.lowest_rate > 1)
				expect(table.uart_set_baud_rate(line.handle, route.lowest_rate - 1) == vehiqlabs_VCI_UNSUPPORTED,
					   "a baud rate below the route is unsupported");
			expect(table.uart_set_baud_rate(line.handle, route.lowest_rate) == vehiqlabs_VCI_OK, "the baud rate changes to the route's lowest");
		}
	}

	bool is_clean_event(const vehiqlabs_vci_uart_event& event)
	{
		return (event.flags & ~(vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP | vehiqlabs_VCI_UART_EVENT_FLAG_FIVE_BAUD)) == 0 && event.reserved == 0;
	}

	outcome check_uart(session& tested)
	{
		const std::optional<peers> pair = peers_of(tested, is_uart_bus);
		if (!pair) {
			skip("every UART route of the tested device is on the partner controller");
			return outcome::skipped;
		}
		const vehiqlabs_vci_table& table = tested.table;
		const vehiqlabs_vci_route& route = pair->tester_route;
		const std::optional<vehiqlabs_vci_uart_setup> setup = runnable_uart_setup(table, tested.tester.handle, route, route.highest_rate);
		channel line;
		if (!setup || !expect(open_uart(table, tested.tester.handle, *setup, line) == vehiqlabs_VCI_OK, "a UART channel opens"))
			return outcome::failed;
		check_channel_info(line.info, vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO);
		channel again;
		expect(open_uart(table, tested.tester.handle, *setup, again) == vehiqlabs_VCI_CONFLICT, "a second channel on the same UART route conflicts");
		check_conflicts(tested, route);
		check_own_events(table, line);
		check_five_baud(tested, line);
		check_waits(table, line);
		check_retime(tested, route, line);
		if (!expect(line.close(), "a UART channel closes"))
			return outcome::failed;
		const std::optional<vehiqlabs_vci_uart_setup> partner_setup =
			pair->partner_route ? runnable_uart_setup(table, pair->partner_handle, *pair->partner_route, setup->baud_rate) : std::nullopt;
		if (partner_setup)
			exchange(tested, *pair, *setup, *partner_setup);
		else
			skip("no partner is named, or it has no UART route like the tested one: no characters are exchanged");
		return outcome::passed;
	}
}
