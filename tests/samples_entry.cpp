#include "samples.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace samples_test {
	void check_entry(vehiqlabs_vci_entry_function entry, const sample& tested)
	{
		const vehiqlabs_vci_host host = host_of("");
		vehiqlabs_vci_table room{};
		room.size = sizeof room;
		expect(entry(nullptr, &room) == vehiqlabs_VCI_INVALID, "a null host record is invalid");
		expect(entry(&host, nullptr) == vehiqlabs_VCI_INVALID, "a null table is invalid");
		room.size = offsetof(vehiqlabs_vci_table, close) - 1;
		expect(entry(&host, &room) == vehiqlabs_VCI_INVALID, "a table without room for its instance is invalid");
		vehiqlabs_vci_host other_major = host_of("");
		other_major.abi_major = vehiqlabs_VCI_ABI_MAJOR + 1;
		room.size = sizeof room;
		expect(entry(&other_major, &room) == vehiqlabs_VCI_UNSUPPORTED, "another ABI major version is unsupported");

		std::vector<unsigned char> bytes(sizeof(vehiqlabs_vci_table) + 16, 0xAB);
		auto* const short_table = reinterpret_cast<vehiqlabs_vci_table*>(bytes.data());
		short_table->size = offsetof(vehiqlabs_vci_table, close) + sizeof(void*);
		expect(entry(&host, short_table) == vehiqlabs_VCI_OK && short_table->size == sizeof(vehiqlabs_vci_table) &&
				   bytes[offsetof(vehiqlabs_vci_table, close) + sizeof(void*)] == 0xAB,
			   "a short table is filled up to its size and gets the full size");
		vehiqlabs_vci_table full_table{};
		std::memcpy(&full_table, bytes.data(), offsetof(vehiqlabs_vci_table, close) + sizeof(void*));
		expect(full_table.close(full_table.instance) == vehiqlabs_VCI_OK, "the instance of a short table closes");

		vehiqlabs_vci_host short_host = host_of("");
		short_host.size = 4;
		vehiqlabs_vci_table table{};
		table.size = sizeof table;
		expect(entry(&short_host, &table) == vehiqlabs_VCI_INVALID, "a host record without its version is invalid");
		vehiqlabs_vci_host other_version = host_of("");
		other_version.abi_minor = vehiqlabs_VCI_ABI_MINOR + 1;
		expect(entry(&other_version, &table) == vehiqlabs_VCI_UNSUPPORTED, "another ABI version is unsupported");
		expect(enter(entry, "", table) == vehiqlabs_VCI_OK, "the entry opens an instance");
		vehiqlabs_vci_table second{};
		expect(enter(entry, "", second) == (tested.is_single_instance ? vehiqlabs_VCI_IN_USE : vehiqlabs_VCI_OK),
			   "a second instance is in use exactly when the sample has one instance only");
		if (!tested.is_single_instance)
			expect(second.close(second.instance) == vehiqlabs_VCI_OK, "the second instance closes");
		expect(table.close(table.instance) == vehiqlabs_VCI_OK, "the instance closes");
		expect(enter(entry, "", second) == vehiqlabs_VCI_OK && second.close(second.instance) == vehiqlabs_VCI_OK, "a new instance opens after close");
	}

	void check_unplug(vehiqlabs_vci_entry_function entry)
	{
		vehiqlabs_vci_table table{};
		expect(enter(entry, "unplug-after=2", table) == vehiqlabs_VCI_OK, "the entry accepts unplug-after");
		vehiqlabs_vci_device* const full = open_device(table, 1);
		vehiqlabs_vci_device* const basic = open_device(table, 2);
		vehiqlabs_vci_channel* sender = open_can(table, full, can_setup());
		vehiqlabs_vci_channel* receiver = open_can(table, basic, can_setup());
		const vehiqlabs_vci_can_frame frame = frame_of(0x7E0, 1);
		std::uint32_t status = 0;
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_OK, "the first frame is sent");
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_OK, "the second frame is sent");
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_LOST, "a frame after the unplug is lost");
		const vehiqlabs_vci_can_timing slower{.bit_rate = 250'000, .sample_point = 800, .jump_width = 100, .samples = 1, .reserved = {}};
		const vehiqlabs_vci_can_timing none{};
		expect(table.can_set_timing(sender, &slower, &none) == vehiqlabs_VCI_LOST, "a lost channel cannot change its timing");
		const std::vector<vehiqlabs_vci_can_event> received = receive_can(table, receiver);
		expect(received.size() == 3 && received[2].kind == vehiqlabs_VCI_EVENT_FAULT && received[2].code == vehiqlabs_VCI_FAULT_LOST,
			   "the partner reports the lost device after its two frames");
		expect(count_of(receive_can(table, sender), vehiqlabs_VCI_EVENT_FAULT, vehiqlabs_VCI_FAULT_LOST) == 1, "the sender reports the lost device");
		const vehiqlabs_vci_can_setup setup = can_setup();
		expect(table.can_check(full, &setup) == vehiqlabs_VCI_LOST, "a lost device checks no setup");
		std::uint32_t count = 0;
		expect(table.devices(table.instance, nullptr, 0, &count) == vehiqlabs_VCI_OK && count == 0, "an unplugged device leaves the listing");
		vehiqlabs_vci_device* gone = nullptr;
		vehiqlabs_vci_device_info info{};
		expect(table.device_open(table.instance, 1, &gone, &info) == vehiqlabs_VCI_INVALID, "an unplugged device does not open");
		close(table, sender);
		close(table, receiver);
		vehiqlabs_vci_channel* late = nullptr;
		vehiqlabs_vci_channel_info channel_info{};
		expect(table.can_open(full, &setup, &late, &channel_info) == vehiqlabs_VCI_LOST, "a lost device opens no channel");
		expect(table.device_close(full) == vehiqlabs_VCI_OK && table.device_close(basic) == vehiqlabs_VCI_OK, "closing a lost device answers");
		expect(table.close(table.instance) == vehiqlabs_VCI_OK, "the instance closes");

		expect(enter(entry, "unplug-after=1", table) == vehiqlabs_VCI_OK, "the entry accepts unplug-after=1");
		vehiqlabs_vci_device* const alone = open_device(table, 1);
		sender = open_can(table, alone, can_setup());
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_OK, "a frame without a partner is sent");
		expect(count_of(receive_can(table, sender), vehiqlabs_VCI_EVENT_FAULT, vehiqlabs_VCI_FAULT_LOST) == 1,
			   "a device unplugged while its partner is closed reports the loss");
		close(table, sender);
		expect(table.device_close(alone) == vehiqlabs_VCI_OK && table.close(table.instance) == vehiqlabs_VCI_OK, "the device and instance close");
	}

	void check_configuration(vehiqlabs_vci_entry_function entry)
	{
		vehiqlabs_vci_table table{};
		expect(enter(entry, "unplug-after=x", table) == vehiqlabs_VCI_INVALID, "an unplug count that is no number is invalid");
		expect(enter(entry, "unplug-after=0", table) == vehiqlabs_VCI_INVALID, "an unplug count of 0 is invalid");
		expect(enter(entry, "unplug-after=2x", table) == vehiqlabs_VCI_INVALID, "an unplug count followed by other text is invalid");
		expect(enter(entry, "other", table) == vehiqlabs_VCI_INVALID, "an unknown configuration is invalid");
	}
}
