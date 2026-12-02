#ifndef CONTRACT_HPP
#define CONTRACT_HPP

#include <vehiqlabs_vci.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace contract_test {
	struct options {
		std::string plugin;
		std::string config;
		std::optional<std::uint64_t> device;
		std::optional<std::uint64_t> partner_device;
		std::optional<std::uint32_t> partner_controller;
		bool is_acknowledged = false;
	};

	enum class outcome {
		passed,
		skipped,
		failed,
	};

	struct opened_device {
		vehiqlabs_vci_device_entry entry{};
		std::size_t type = 0;
		vehiqlabs_vci_device* handle = nullptr;
	};

	struct session {
		options chosen;
		vehiqlabs_vci_entry_function entry = nullptr;
		vehiqlabs_vci_table table{};
		std::uint64_t usable_groups = 0;
		std::vector<vehiqlabs_vci_module_type> types;
		std::vector<std::vector<vehiqlabs_vci_route>> routes_of;
		std::vector<vehiqlabs_vci_device_entry> devices;
		opened_device tester;
		std::optional<opened_device> partner;
	};

	struct channel {
		const vehiqlabs_vci_table* table = nullptr;
		vehiqlabs_vci_channel* handle = nullptr;
		vehiqlabs_vci_channel_info info{};
		std::uint32_t rate = 0;

		channel() = default;
		channel(const channel&) = delete;
		channel(channel&&) = delete;
		channel& operator=(const channel&) = delete;
		channel& operator=(channel&&) = delete;
		~channel();
		bool is_open() const;
		bool close();
	};

	struct peers {
		vehiqlabs_vci_route tester_route{};
		std::optional<vehiqlabs_vci_route> partner_route;
		vehiqlabs_vci_device* partner_handle = nullptr;
	};

	template <class Event>
	using receive_function = int32_t(vehiqlabs_VCI_CALL*)(vehiqlabs_vci_channel* channel, Event* events, uint32_t capacity, uint32_t* count);

	int& failures();
	bool expect(bool is_met, const char* what);
	outcome passed_if(bool is_met);
	void skip(const char* what);
	bool has(std::uint64_t capabilities, std::uint64_t bit);
	bool is_text(std::span<const char, vehiqlabs_VCI_TEXT_SIZE> field, bool may_be_empty);
	std::string_view text_of(std::span<const char, vehiqlabs_VCI_TEXT_SIZE> field);
	bool is_zero(const void* bytes, std::size_t size);
	vehiqlabs_vci_host host_of(const std::string& config);
	int32_t enter(const session& tested, vehiqlabs_vci_table& table);
	vehiqlabs_vci_entry_function entry_of(const std::string& path);
	const vehiqlabs_vci_module_type& type_of(const session& tested);
	const std::vector<vehiqlabs_vci_route>& routes_of(const session& tested, const opened_device& device);
	std::uint32_t pin_of(const vehiqlabs_vci_route& route, std::uint32_t role);
	bool is_can_bus(std::uint32_t bus);
	bool is_uart_bus(std::uint32_t bus);
	bool shares_hardware(const vehiqlabs_vci_route& one, const vehiqlabs_vci_route& other);
	std::optional<peers> peers_of(const session& tested, bool (*is_bus)(std::uint32_t bus));
	void check_capability_rules(std::uint64_t capabilities);
	bool check_channel_info(const vehiqlabs_vci_channel_info& info, std::uint32_t allowed_flags);
	void check_waits(const vehiqlabs_vci_table& table, const channel& waited);
	vehiqlabs_vci_can_setup can_setup_of(const vehiqlabs_vci_route& route, std::uint32_t rate, std::uint32_t termination, std::uint32_t sample_point);
	std::optional<vehiqlabs_vci_can_setup> runnable_can_setup(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* device,
															  const vehiqlabs_vci_route& route, std::uint32_t rate);
	std::optional<vehiqlabs_vci_uart_setup> runnable_uart_setup(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* device,
																const vehiqlabs_vci_route& route, std::uint32_t rate);
	struct deadline {
		std::chrono::steady_clock::time_point at;

		bool has_passed() const;
		void wait_on(const vehiqlabs_vci_table& table, const channel& waited) const;
	};

	deadline deadline_of(const vehiqlabs_vci_channel_info& info, std::uint64_t transfer_ns);
	std::uint64_t can_frames_ns(std::size_t frames, std::uint32_t bit_rate);
	std::uint64_t uart_pattern_ns(const vehiqlabs_vci_uart_pattern& pattern, std::uint32_t baud_rate);
	bool is_clean_event(const vehiqlabs_vci_can_event& event);
	bool is_clean_event(const vehiqlabs_vci_uart_event& event);
	vehiqlabs_vci_can_frame can_frame_of(std::uint32_t identifier, std::uint32_t length, std::uint32_t flags);
	int32_t open_can(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* device, const vehiqlabs_vci_can_setup& setup, channel& opened);
	int32_t open_uart(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* device, const vehiqlabs_vci_uart_setup& setup, channel& opened);
	void check_conflicts(const session& tested, const vehiqlabs_vci_route& used);
	void check_can_traffic(const session& tested, const peers& pair, const vehiqlabs_vci_can_setup& tester_setup,
						   const vehiqlabs_vci_can_setup& partner_setup);

	template <class Event>
	bool receive_ready(receive_function<Event> receive, const channel& from, std::vector<Event>& received)
	{
		std::array<Event, 16> events{};
		std::uint32_t count = 0;
		if (receive(from.handle, events.data(), static_cast<std::uint32_t>(events.size()), &count) != vehiqlabs_VCI_OK || count > events.size())
			return false;
		bool is_clean = true;
		for (std::uint32_t index = 0; index < count; ++index) {
			received.push_back(events[index]);
			is_clean = is_clean && is_clean_event(events[index]);
		}
		expect(is_clean, "a received event has zero reserved fields and only defined flags");
		return count != 0;
	}

	template <class Event>
	std::vector<Event> collect(const vehiqlabs_vci_table& table, receive_function<Event> receive, const channel& from, std::size_t wanted,
							   bool (*is_counted)(const Event& event), std::uint64_t transfer_ns, std::vector<Event> received = {})
	{
		const deadline until = deadline_of(from.info, transfer_ns);
		while (static_cast<std::size_t>(std::ranges::count_if(received, is_counted)) < wanted && !until.has_passed())
			if (!receive_ready(receive, from, received))
				until.wait_on(table, from);
		return received;
	}

	template <class Item, class Event>
	int32_t send_retrying(const vehiqlabs_vci_table& table,
						  int32_t(vehiqlabs_VCI_CALL* send)(vehiqlabs_vci_channel* channel, const Item* item, uint32_t* status),
						  receive_function<Event> receive, const channel& sender, const Item& item, std::vector<Event>& own, std::uint64_t transfer_ns)
	{
		const deadline until = deadline_of(sender.info, transfer_ns);
		while (true) {
			std::uint32_t status = 0;
			const int32_t result = send(sender.handle, &item, &status);
			if (result != vehiqlabs_VCI_BUSY || until.has_passed())
				return result;
			if (!receive_ready(receive, sender, own))
				until.wait_on(table, sender);
		}
	}

	template <class Event>
	bool is_timed(const std::vector<Event>& events, std::uint32_t time_source)
	{
		std::uint64_t latest = 0;
		for (const Event& event : events) {
			const bool is_stamped = (event.flags & vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP) != 0;
			if (time_source == vehiqlabs_VCI_TIME_NONE ? is_stamped : !is_stamped && event.kind != vehiqlabs_VCI_EVENT_FAULT)
				return false;
			if (is_stamped && event.timestamp_ns < latest)
				return false;
			latest = is_stamped ? event.timestamp_ns : latest;
		}
		return true;
	}

	outcome check_entry(session& tested);
	outcome check_table(session& tested);
	outcome check_module_types(session& tested);
	outcome check_devices(session& tested);
	outcome open_devices(session& tested);
	outcome check_identity(session& tested);
	outcome check_can_setups(session& tested);
	outcome check_can(session& tested);
	outcome check_uart_setups(session& tested);
	outcome check_uart(session& tested);
	void report_unchecked(const session& tested);
	outcome close_all(session& tested);
}

#endif
