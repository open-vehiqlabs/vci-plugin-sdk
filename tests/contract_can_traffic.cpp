#include "contract.hpp"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace contract_test {
	namespace {
		constexpr std::uint32_t sent_flags =
			vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED | vehiqlabs_VCI_CAN_FRAME_FLAG_FD | vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH;

		bool is_frame(const vehiqlabs_vci_can_event& event)
		{
			return event.kind == vehiqlabs_VCI_EVENT_FRAME;
		}

		bool is_completion(const vehiqlabs_vci_can_event& event)
		{
			return event.kind == vehiqlabs_VCI_EVENT_ECHO || (event.kind == vehiqlabs_VCI_EVENT_FAULT && event.code == vehiqlabs_VCI_FAULT_TRANSMISSION);
		}

		bool is_same(const vehiqlabs_vci_can_frame& one, const vehiqlabs_vci_can_frame& other)
		{
			return one.id == other.id && (one.flags & sent_flags) == (other.flags & sent_flags) && one.length == other.length &&
				   std::ranges::equal(std::span{one.data}.first(one.length), std::span{other.data}.first(other.length));
		}

		bool carries(const std::vector<vehiqlabs_vci_can_event>& events, bool (*is_kind)(const vehiqlabs_vci_can_event& event),
					 const std::vector<vehiqlabs_vci_can_frame>& frames)
		{
			std::vector<vehiqlabs_vci_can_frame> carried;
			for (const vehiqlabs_vci_can_event& event : events)
				if (is_kind(event))
					carried.push_back(event.frame);
			return std::ranges::equal(carried, frames, is_same);
		}

		void exchange(const session& tested, const peers& pair, const vehiqlabs_vci_can_setup& tester_setup, const vehiqlabs_vci_can_setup& partner_setup,
					  const std::vector<vehiqlabs_vci_can_frame>& frames)
		{
			const vehiqlabs_vci_table& table = tested.table;
			channel sender;
			channel receiver;
			if (!expect(open_can(table, tested.tester.handle, tester_setup, sender) == vehiqlabs_VCI_OK &&
							open_can(table, pair.partner_handle, partner_setup, receiver) == vehiqlabs_VCI_OK,
						"the tested and the partner channel open"))
				return;
			std::vector<vehiqlabs_vci_can_event> own;
			for (const vehiqlabs_vci_can_frame& frame : frames)
				expect(send_retrying(table, table.can_transmit, table.can_receive, sender, frame, own, can_frames_ns(1, sender.rate)) == vehiqlabs_VCI_OK,
					   "a valid frame is accepted, at once or after vehiqlabs_VCI_BUSY");
			const std::vector<vehiqlabs_vci_can_event> received =
				collect(table, table.can_receive, receiver, frames.size(), is_frame, can_frames_ns(frames.size(), receiver.rate));
			expect(carries(received, is_frame, frames), "the partner receives every frame in the order it was sent");
			expect(is_timed(received, receiver.info.time_source), "received events carry timestamps as the channel declares, in order");
			if ((sender.info.flags & vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO) != 0) {
				own = collect(table, table.can_receive, sender, frames.size(), is_completion, can_frames_ns(frames.size(), sender.rate), own);
				expect(carries(own, is_completion, frames) && std::ranges::none_of(own,
																				   [](const vehiqlabs_vci_can_event& event) {
																					   return event.kind == vehiqlabs_VCI_EVENT_FAULT &&
																							  event.code == vehiqlabs_VCI_FAULT_TRANSMISSION;
																				   }),
					   "a frame the partner received comes back as an echo that carries it, in the order the frames were accepted");
				expect(is_timed(own, sender.info.time_source), "own events carry timestamps as the channel declares, in order");
			}
			const std::vector<vehiqlabs_vci_can_frame> answer{can_frame_of(0x7E8, 2, 0)};
			std::vector<vehiqlabs_vci_can_event> partner_own;
			expect(send_retrying(table, table.can_transmit, table.can_receive, receiver, answer.front(), partner_own, can_frames_ns(1, receiver.rate)) ==
					   vehiqlabs_VCI_OK,
				   "the partner answers");
			expect(carries(collect(table, table.can_receive, sender, 1, is_frame, can_frames_ns(1, sender.rate)), is_frame, answer),
				   "frames go both ways");
			expect(receiver.close() && sender.close(), "the channels close");
		}

		void check_given_up(const session& tested, const vehiqlabs_vci_can_setup& setup)
		{
			if (tested.chosen.is_acknowledged) {
				skip("another node acknowledges every frame, so a frame that nobody acknowledges is not checked");
				return;
			}
			vehiqlabs_vci_can_setup once = setup;
			once.flags = vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT;
			channel line;
			if (tested.table.can_check(tested.tester.handle, &once) != vehiqlabs_VCI_OK ||
				open_can(tested.table, tested.tester.handle, once, line) != vehiqlabs_VCI_OK) {
				skip("the controller cannot send without repetition, so a given-up frame is not checked");
				return;
			}
			const std::vector<vehiqlabs_vci_can_frame> frame{can_frame_of(0x2A5, 2, 0)};
			std::vector<vehiqlabs_vci_can_event> events;
			expect(send_retrying(tested.table, tested.table.can_transmit, tested.table.can_receive, line, frame.front(), events,
								 can_frames_ns(1, line.rate)) == vehiqlabs_VCI_OK,
				   "a one-shot frame is accepted");
			events = collect(tested.table, tested.table.can_receive, line, 1, is_completion, can_frames_ns(1, line.rate), events);
			expect(carries(events, is_completion, frame) && !events.empty() &&
					   std::ranges::any_of(events,
										   [](const vehiqlabs_vci_can_event& event) {
											   return event.kind == vehiqlabs_VCI_EVENT_FAULT && event.code == vehiqlabs_VCI_FAULT_TRANSMISSION;
										   }),
				   "a one-shot frame that nobody acknowledges is given up, and the fault carries it");
		}

		std::optional<vehiqlabs_vci_can_setup> fd_setup_of(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* device,
														   const vehiqlabs_vci_can_setup& classic)
		{
			for (const std::uint32_t rate : {2'000'000u, 1'000'000u, 4'000'000u, 5'000'000u, 8'000'000u, classic.nominal.bit_rate}) {
				vehiqlabs_vci_can_setup setup = classic;
				setup.flags = vehiqlabs_VCI_CAN_SETUP_FLAG_FD;
				setup.data = classic.nominal;
				setup.data.bit_rate = rate;
				if (table.can_check(device, &setup) == vehiqlabs_VCI_OK)
					return setup;
			}
			return std::nullopt;
		}

		void check_fd(const session& tested, const peers& pair, const vehiqlabs_vci_can_setup& tester_setup, const vehiqlabs_vci_can_setup& partner_setup)
		{
			const std::optional<vehiqlabs_vci_can_setup> flexible = fd_setup_of(tested.table, tested.tester.handle, tester_setup);
			if (!expect(flexible.has_value(), "a module type with CAN FD runs a CAN FD setup"))
				return;
			channel line;
			if (expect(open_can(tested.table, tested.tester.handle, *flexible, line) == vehiqlabs_VCI_OK, "a CAN FD channel opens"))
				expect((line.info.flags & vehiqlabs_VCI_CAN_CHANNEL_INFO_FLAG_FD) != 0 &&
						   check_channel_info(line.info, vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO | vehiqlabs_VCI_CAN_CHANNEL_INFO_FLAG_FD),
					   "a CAN FD channel declares CAN FD");
			expect(line.close(), "a CAN FD channel closes");
			vehiqlabs_vci_can_setup partner_fd = partner_setup;
			partner_fd.flags = flexible->flags;
			partner_fd.data = flexible->data;
			if (pair.partner_route && tested.table.can_check(pair.partner_handle, &partner_fd) == vehiqlabs_VCI_OK)
				exchange(tested, pair, *flexible, partner_fd,
						 {can_frame_of(0x120, 64, vehiqlabs_VCI_CAN_FRAME_FLAG_FD | vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH),
						  can_frame_of(0x121, 12, vehiqlabs_VCI_CAN_FRAME_FLAG_FD)});
		}

		void check_retime(const session& tested, const vehiqlabs_vci_route& route, const vehiqlabs_vci_can_setup& setup)
		{
			const vehiqlabs_vci_table& table = tested.table;
			channel line;
			if (table.can_set_timing == nullptr ||
				!expect(open_can(table, tested.tester.handle, setup, line) == vehiqlabs_VCI_OK, "a CAN channel opens to change its timing"))
				return;
			const vehiqlabs_vci_can_timing none{};
			vehiqlabs_vci_can_timing other = setup.nominal;
			other.bit_rate = setup.nominal.bit_rate == route.highest_rate ? route.lowest_rate : route.highest_rate;
			if (!has(type_of(tested).capabilities, vehiqlabs_VCI_CAP_CAN_RETIME)) {
				expect(table.can_set_timing(line.handle, &other, &none) == vehiqlabs_VCI_UNSUPPORTED,
					   "a module type without retiming cannot change the timing");
				vehiqlabs_vci_can_timing invalid = other;
				invalid.sample_point = 0;
				expect(table.can_set_timing(line.handle, &invalid, &other) == vehiqlabs_VCI_UNSUPPORTED,
					   "a module type without retiming answers unsupported without judging the timing");
				return;
			}
			expect(table.can_set_timing(line.handle, &other, &other) == vehiqlabs_VCI_INVALID, "a data timing on a classic channel is invalid");
			vehiqlabs_vci_can_timing invalid = other;
			invalid.sample_point = 0;
			expect(table.can_set_timing(line.handle, &invalid, &none) == vehiqlabs_VCI_INVALID, "an invalid timing is invalid");
			if (route.highest_rate < UINT32_MAX) {
				vehiqlabs_vci_can_timing too_fast = other;
				too_fast.bit_rate = route.highest_rate + 1;
				expect(table.can_set_timing(line.handle, &too_fast, &none) == vehiqlabs_VCI_UNSUPPORTED, "a rate above the route is unsupported");
			}
			if (route.lowest_rate > 1) {
				vehiqlabs_vci_can_timing too_slow = other;
				too_slow.bit_rate = route.lowest_rate - 1;
				expect(table.can_set_timing(line.handle, &too_slow, &none) == vehiqlabs_VCI_UNSUPPORTED, "a rate below the route is unsupported");
			}
			expect(table.can_set_timing(line.handle, &other, &none) == vehiqlabs_VCI_OK, "the timing changes to the route's other end");
		}
	}

	void check_can_traffic(const session& tested, const peers& pair, const vehiqlabs_vci_can_setup& tester_setup,
						   const vehiqlabs_vci_can_setup& partner_setup)
	{
		if (pair.partner_route)
			exchange(tested, pair, tester_setup, partner_setup,
					 {can_frame_of(0x7E0, 3, 0), can_frame_of(0x18DA10F1, 8, vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED), can_frame_of(0x000, 0, 0)});
		else
			skip("no partner is named, or it has no route like the tested one: no frames are exchanged");
		check_given_up(tested, tester_setup);
		if (has(type_of(tested).capabilities, vehiqlabs_VCI_CAP_CAN_FD))
			check_fd(tested, pair, tester_setup, partner_setup);
		check_retime(tested, pair.tester_route, tester_setup);
	}
}
