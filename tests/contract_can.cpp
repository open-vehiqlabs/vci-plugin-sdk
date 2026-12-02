#include "contract.hpp"

#include <array>
#include <cstdint>
#include <cstring>
#include <optional>

namespace contract_test {
	namespace {
		struct frame_change {
			const char* what;
			void (*apply)(vehiqlabs_vci_can_frame& frame);
			int32_t expected;
		};

		const std::array<frame_change, 10> frame_changes{{
			{"an unknown frame flag is invalid", [](vehiqlabs_vci_can_frame& frame) { frame.flags = 0x100; }, vehiqlabs_VCI_INVALID},
			{"a reserved field of a frame is invalid", [](vehiqlabs_vci_can_frame& frame) { frame.reserved = 1; }, vehiqlabs_VCI_INVALID},
			{"an 11-bit identifier above 0x7FF is invalid", [](vehiqlabs_vci_can_frame& frame) { frame.id = 0x800; }, vehiqlabs_VCI_INVALID},
			{"a 29-bit identifier above 0x1FFFFFFF is invalid",
			 [](vehiqlabs_vci_can_frame& frame) {
				 frame.flags = vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED;
				 frame.id = 0x20000000;
			 },
			 vehiqlabs_VCI_INVALID},
			{"a classic frame longer than 8 bytes is invalid", [](vehiqlabs_vci_can_frame& frame) { frame.length = 9; }, vehiqlabs_VCI_INVALID},
			{"a bit rate switch without CAN FD is invalid",
			 [](vehiqlabs_vci_can_frame& frame) { frame.flags = vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH; }, vehiqlabs_VCI_INVALID},
			{"a byte after the length is invalid", [](vehiqlabs_vci_can_frame& frame) { frame.data[5] = 0xFF; }, vehiqlabs_VCI_INVALID},
			{"a CAN FD length that does not exist is invalid",
			 [](vehiqlabs_vci_can_frame& frame) {
				 frame.flags = vehiqlabs_VCI_CAN_FRAME_FLAG_FD;
				 frame.length = 13;
			 },
			 vehiqlabs_VCI_INVALID},
			{"a frame longer than 64 bytes is invalid",
			 [](vehiqlabs_vci_can_frame& frame) {
				 frame.flags = vehiqlabs_VCI_CAN_FRAME_FLAG_FD;
				 frame.length = vehiqlabs_VCI_CAN_FRAME_CAPACITY + 1;
			 },
			 vehiqlabs_VCI_INVALID},
			{"a CAN FD frame on a classic channel is unsupported",
			 [](vehiqlabs_vci_can_frame& frame) {
				 frame.flags = vehiqlabs_VCI_CAN_FRAME_FLAG_FD;
				 frame.length = 12;
			 },
			 vehiqlabs_VCI_UNSUPPORTED},
		}};

		struct rates {
			std::optional<vehiqlabs_vci_can_setup> tester;
			std::optional<vehiqlabs_vci_can_setup> partner;
		};

		rates shared_rate(const session& tested, const peers& pair)
		{
			const vehiqlabs_vci_route& own = pair.tester_route;
			const vehiqlabs_vci_route& other = pair.partner_route ? *pair.partner_route : own;
			for (const std::uint32_t rate : {own.highest_rate, own.lowest_rate, other.highest_rate, other.lowest_rate}) {
				rates found{.tester = runnable_can_setup(tested.table, tested.tester.handle, own, rate), .partner = std::nullopt};
				found.partner = pair.partner_route ? runnable_can_setup(tested.table, pair.partner_handle, other, rate) : found.tester;
				if (found.tester && found.partner)
					return found;
			}
			return {};
		}

		void check_frames(const vehiqlabs_vci_table& table, const channel& sender, std::uint32_t bus)
		{
			std::uint32_t status = 0;
			for (const frame_change& change : frame_changes) {
				vehiqlabs_vci_can_frame frame = can_frame_of(0x7E0, 3, 0);
				change.apply(frame);
				expect(table.can_transmit(sender.handle, &frame, &status) == change.expected, change.what);
			}
			if (bus != vehiqlabs_VCI_BUS_CAN_SINGLE_WIRE) {
				const vehiqlabs_vci_can_frame frame = can_frame_of(0x7E0, 3, vehiqlabs_VCI_CAN_FRAME_FLAG_WAKE_UP);
				expect(table.can_transmit(sender.handle, &frame, &status) == vehiqlabs_VCI_INVALID, "the wake-up flag is invalid off single-wire CAN");
			}
		}

		void check_listen_only(const session& tested, const vehiqlabs_vci_can_setup& setup)
		{
			vehiqlabs_vci_can_setup listening = setup;
			listening.flags = vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY;
			if (tested.table.can_check(tested.tester.handle, &listening) != vehiqlabs_VCI_OK) {
				skip("the controller cannot listen only, so a frame on a listen-only channel is not checked");
				return;
			}
			channel listener;
			if (!expect(open_can(tested.table, tested.tester.handle, listening, listener) == vehiqlabs_VCI_OK, "a listen-only channel opens"))
				return;
			const vehiqlabs_vci_can_frame frame = can_frame_of(0x7E0, 2, 0);
			std::uint32_t status = 0;
			expect(tested.table.can_transmit(listener.handle, &frame, &status) == vehiqlabs_VCI_INVALID, "a frame on a listen-only channel is invalid");
			expect(listener.close(), "a listen-only channel closes");
		}
	}

	bool is_clean_event(const vehiqlabs_vci_can_event& event)
	{
		constexpr std::uint32_t frame_flags = vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED | vehiqlabs_VCI_CAN_FRAME_FLAG_FD |
											  vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH | vehiqlabs_VCI_CAN_FRAME_FLAG_ERROR_PASSIVE |
											  vehiqlabs_VCI_CAN_FRAME_FLAG_WAKE_UP;
		return (event.flags & ~vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP) == 0 && is_zero(event.reserved, sizeof event.reserved) && event.frame.reserved == 0 &&
			   (event.frame.flags & ~frame_flags) == 0;
	}

	vehiqlabs_vci_can_frame can_frame_of(std::uint32_t identifier, std::uint32_t length, std::uint32_t flags)
	{
		vehiqlabs_vci_can_frame frame{};
		frame.id = identifier;
		frame.flags = flags;
		frame.length = length;
		for (std::uint32_t index = 0; index < length && index < vehiqlabs_VCI_CAN_FRAME_CAPACITY; ++index)
			frame.data[index] = static_cast<std::uint8_t>(index + 1);
		return frame;
	}

	int32_t open_can(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* device, const vehiqlabs_vci_can_setup& setup, channel& opened)
	{
		opened.table = &table;
		opened.rate = setup.nominal.bit_rate;
		const int32_t result = table.can_open(device, &setup, &opened.handle, &opened.info);
		if (result != vehiqlabs_VCI_OK)
			opened.handle = nullptr;
		return result;
	}

	outcome check_can(session& tested)
	{
		const std::optional<peers> pair = peers_of(tested, is_can_bus);
		if (!pair) {
			skip("every CAN route of the tested device is on the partner controller");
			return outcome::skipped;
		}
		const vehiqlabs_vci_table& table = tested.table;
		const rates chosen = shared_rate(tested, *pair);
		if (!expect(chosen.tester && chosen.partner, "the tested and partner routes run a rate both declare"))
			return outcome::failed;
		channel sender;
		if (!expect(open_can(table, tested.tester.handle, *chosen.tester, sender) == vehiqlabs_VCI_OK, "a CAN channel opens"))
			return outcome::failed;
		check_channel_info(sender.info, vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO);
		channel again;
		expect(open_can(table, tested.tester.handle, *chosen.tester, again) == vehiqlabs_VCI_CONFLICT, "a second channel on the same route conflicts");
		check_conflicts(tested, pair->tester_route);
		check_frames(table, sender, pair->tester_route.bus);
		check_waits(table, sender);
		if (!expect(sender.close(), "a CAN channel closes"))
			return outcome::failed;
		check_can_traffic(tested, *pair, *chosen.tester, *chosen.partner);
		check_listen_only(tested, *chosen.tester);
		return outcome::passed;
	}
}
