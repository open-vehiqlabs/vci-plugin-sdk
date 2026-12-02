#ifndef SAMPLES_HPP
#define SAMPLES_HPP

#include "example_devices.h"

#include <vehiqlabs_vci.h>

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace samples_test {
	struct sample {
		std::string_view plugin;
		std::string_view full_type;
		std::string_view basic_type;
		std::uint64_t full_capabilities;
		std::uint64_t basic_capabilities;
		std::uint32_t route_count;
		bool is_single_instance;
		bool can_unplug;
	};
	constexpr std::uint32_t queue_capacity = EXAMPLE_QUEUE_CAPACITY;
	template <class Record>
	struct change {
		const char* what;
		void (*apply)(Record& record);
		int32_t expected;
	};

	template <class Event>
	std::size_t count_of(const std::vector<Event>& events, std::uint32_t kind, std::uint32_t code = 0)
	{
		std::size_t count = 0;
		for (const Event& event : events)
			if (event.kind == kind && event.code == code)
				++count;
		return count;
	}

	template <class Event>
	bool is_in_time_order(const std::vector<Event>& events)
	{
		for (std::size_t index = 1; index < events.size(); ++index)
			if (events[index].timestamp_ns < events[index - 1].timestamp_ns)
				return false;
		return true;
	}

	int& failures();
	void expect(bool is_met, const char* what);
	vehiqlabs_vci_entry_function entry_of(const char* path);
	vehiqlabs_vci_host host_of(std::string_view config);
	int32_t enter(vehiqlabs_vci_entry_function entry, std::string_view config, vehiqlabs_vci_table& table);
	vehiqlabs_vci_device* open_device(const vehiqlabs_vci_table& table, std::uint64_t key);
	vehiqlabs_vci_can_setup can_setup(std::uint32_t flags = 0);
	vehiqlabs_vci_uart_setup k_line_setup();
	vehiqlabs_vci_can_frame frame_of(std::uint32_t identifier, std::uint32_t length, std::uint32_t flags = 0);
	vehiqlabs_vci_channel* open_can(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* device, const vehiqlabs_vci_can_setup& setup);
	void close(const vehiqlabs_vci_table& table, vehiqlabs_vci_channel* channel);
	std::vector<vehiqlabs_vci_can_event> receive_can(const vehiqlabs_vci_table& table, vehiqlabs_vci_channel* channel);
	std::vector<vehiqlabs_vci_uart_event> receive_uart(const vehiqlabs_vci_table& table, vehiqlabs_vci_channel* channel);
	bool has(std::uint64_t capabilities, std::uint64_t bit);
	void check_wait(const vehiqlabs_vci_table& table, vehiqlabs_vci_channel* channel);
	void check_capabilities(const vehiqlabs_vci_table& table);
	void check_listings(const vehiqlabs_vci_table& table, const sample& tested);
	void check_devices(const vehiqlabs_vci_table& table);
	void check_identity(const vehiqlabs_vci_table& table, const sample& tested);
	void check_sample(vehiqlabs_vci_entry_function entry, const sample& tested);
	void check_entry(vehiqlabs_vci_entry_function entry, const sample& tested);
	void check_unplug(vehiqlabs_vci_entry_function entry);
	void check_configuration(vehiqlabs_vci_entry_function entry);
	void check_can_setup_changes(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* device, bool has_fd);
	void check_can_setups(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* device, bool has_fd);
	void check_can_frames(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* full, vehiqlabs_vci_device* basic);
	void check_can_fd(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* full, vehiqlabs_vci_device* basic);
	void check_can(const vehiqlabs_vci_table& table, const sample& tested);
	void check_can_failures(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* full, vehiqlabs_vci_device* basic);
	void check_can_overrun(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* full, vehiqlabs_vci_device* basic);
	void check_can_retiming(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* full, vehiqlabs_vci_device* basic, const sample& tested);
	void check_uart_setups(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* device);
	void check_uart_flow(const vehiqlabs_vci_table& table, vehiqlabs_vci_channel* sender, vehiqlabs_vci_channel* receiver, const sample& tested);
	void check_uart(const vehiqlabs_vci_table& table, const sample& tested);
	void check_uart_patterns(const vehiqlabs_vci_table& table, vehiqlabs_vci_channel* sender, vehiqlabs_vci_channel* receiver);
}

#endif
