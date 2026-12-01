#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
#include <vehiqlabs_vci.hpp>

namespace {
	using vehiqlabs::vci::answer;
	using vehiqlabs::vci::opening;
	using vehiqlabs::vci::result;
	using vehiqlabs::vci::text;

	int failures = 0;
	int destroyed = 0;
	int wakes = 0;

	void expect(bool is_met, const char* what)
	{
		if (!is_met) {
			std::fprintf(stderr, "FAIL %s\n", what);
			++failures;
		}
	}

	constexpr std::uint64_t all =
		vehiqlabs_VCI_CAP_RESET | vehiqlabs_VCI_CAP_BATTERY | vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE | vehiqlabs_VCI_CAP_IGNITION |
		vehiqlabs_VCI_CAP_IDENTITY | vehiqlabs_VCI_CAP_SIGN | vehiqlabs_VCI_CAP_FLUSH | vehiqlabs_VCI_CAP_ROUTING | vehiqlabs_VCI_CAP_CAN |
		vehiqlabs_VCI_CAP_CAN_FD | vehiqlabs_VCI_CAP_CAN_FILTER | vehiqlabs_VCI_CAP_CAN_RUNNING | vehiqlabs_VCI_CAP_CAN_RETIME | vehiqlabs_VCI_CAP_UART |
		vehiqlabs_VCI_CAP_UART_FIVE_BAUD | vehiqlabs_VCI_CAP_UART_AUTO_BAUD | vehiqlabs_VCI_CAP_UART_RETIME | vehiqlabs_VCI_CAP_J1850 |
		vehiqlabs_VCI_CAP_J1850_RETIME | vehiqlabs_VCI_CAP_ETHERNET | vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION;

	class Line {
	public:
		Line() = default;
		Line(const Line&) = delete;
		Line& operator=(const Line&) = delete;

		~Line()
		{
			++destroyed;
		}

		result close()
		{
			return vehiqlabs_VCI_IO;
		}

		result wait(std::uint64_t timeout_ns)
		{
			if (timeout_ns == 1)
				throw std::runtime_error{"wait"};
			return vehiqlabs_VCI_OK;
		}

		void wake()
		{
			++wakes;
			throw std::logic_error{"wake"};
		}

		result flush()
		{
			return vehiqlabs_VCI_OK;
		}

		result transmit(const vehiqlabs_vci_can_frame& frame, std::uint32_t& driver_status)
		{
			if (frame.id == 0x123)
				return vehiqlabs_VCI_INVALID;
			driver_status = 7;
			if (frame.id == 0x666)
				throw std::runtime_error{"transmit"};
			return vehiqlabs_VCI_OK;
		}

		result transmit(const vehiqlabs_vci_j1850_frame&, std::uint32_t& driver_status)
		{
			driver_status = 8;
			return vehiqlabs_VCI_BUSY;
		}

		result send(const vehiqlabs_vci_uart_pattern&, std::uint32_t& driver_status)
		{
			driver_status = 9;
			return vehiqlabs_VCI_OK;
		}

		result send(const vehiqlabs_vci_ip_packet&, std::uint32_t& driver_status)
		{
			driver_status = 10;
			return vehiqlabs_VCI_OK;
		}

		template <class Event>
		answer<std::size_t> receive(std::span<Event> events)
		{
			if (events.size() == 3)
				return 5;
			if (!events.empty())
				events[0].kind = vehiqlabs_VCI_EVENT_FRAME;
			return events.empty() ? 0 : 1;
		}

		result accept(std::span<const vehiqlabs_vci_can_id> ids)
		{
			return ids.size() == 2 ? vehiqlabs_VCI_OK : vehiqlabs_VCI_INVALID;
		}

		result set_timing(const vehiqlabs_vci_can_timing& nominal, const vehiqlabs_vci_can_timing&)
		{
			return nominal.bit_rate == 0 ? vehiqlabs_VCI_INVALID : vehiqlabs_VCI_OK;
		}

		result set_baud_rate(std::uint32_t baud_rate)
		{
			return baud_rate == 10400 ? vehiqlabs_VCI_OK : vehiqlabs_VCI_UNSUPPORTED;
		}

		result set_bit_rate(std::uint32_t bit_rate)
		{
			return bit_rate == 10400 ? vehiqlabs_VCI_OK : vehiqlabs_VCI_UNSUPPORTED;
		}

		answer<vehiqlabs_vci_ethernet_state> state()
		{
			return vehiqlabs_vci_ethernet_state{.flags = vehiqlabs_VCI_ETHERNET_STATE_FLAG_LINK_UP, .reserved = {}};
		}

		std::vector<vehiqlabs_vci_interface_address> addresses()
		{
			return {vehiqlabs_vci_interface_address{.family = vehiqlabs_VCI_IP_FAMILY_IPV4, .prefix = 24, .reserved = {}, .bytes = {192, 168, 0, 2}}};
		}

		result set_activation(bool is_active)
		{
			return is_active ? vehiqlabs_VCI_OK : vehiqlabs_VCI_IO;
		}

		opening<Line> ip_open(const vehiqlabs_vci_ip_setup& setup, vehiqlabs_vci_channel_info& info)
		{
			if (setup.local_port == 1)
				return std::unexpected{vehiqlabs_VCI_CONFLICT};
			info.time_source = vehiqlabs_VCI_TIME_DRIVER;
			return std::make_unique<Line>();
		}
	};

	class Device {
	public:
		explicit Device(std::uint64_t opened_key) noexcept : key{opened_key}
		{
		}

		Device(const Device&) = delete;
		Device& operator=(const Device&) = delete;

		~Device()
		{
			++destroyed;
		}

		std::uint64_t capabilities() const noexcept
		{
			return key == 1 ? all : vehiqlabs_VCI_CAP_CAN;
		}

		result reset()
		{
			return vehiqlabs_VCI_OK;
		}

		answer<std::uint32_t> battery_voltage()
		{
			return 12000;
		}

		result set_programming_voltage(std::uint32_t pin, std::uint32_t, std::uint32_t)
		{
			return pin == 12 ? vehiqlabs_VCI_OK : vehiqlabs_VCI_INVALID;
		}

		answer<std::uint32_t> programming_voltage()
		{
			throw std::bad_alloc{};
		}

		answer<std::uint32_t> ignition_state(std::uint32_t pin)
		{
			if (pin != 1)
				return std::unexpected{vehiqlabs_VCI_INVALID};
			return vehiqlabs_VCI_IGNITION_ON;
		}

		answer<vehiqlabs_vci_device_identity> identity()
		{
			vehiqlabs_vci_device_identity record{};
			text{"SERIAL-1"}.write(record.serial);
			return record;
		}

		answer<vehiqlabs_vci_signature> sign(const vehiqlabs_vci_challenge& challenge)
		{
			vehiqlabs_vci_signature signature{};
			signature.bytes[0] = challenge.bytes[0];
			return signature;
		}

		result can_running(vehiqlabs_vci_can_setup& setup)
		{
			setup.nominal.bit_rate = 500000;
			return setup.pin_high == 6 ? vehiqlabs_VCI_OK : vehiqlabs_VCI_IO;
		}

		result can_check(const vehiqlabs_vci_can_setup& setup)
		{
			return setup.nominal.bit_rate == 0 ? vehiqlabs_VCI_INVALID : vehiqlabs_VCI_OK;
		}

		opening<Line> can_open(const vehiqlabs_vci_can_setup&, vehiqlabs_vci_channel_info& info)
		{
			info.flags = vehiqlabs_VCI_CHANNEL_FLAG_ECHO;
			return std::make_unique<Line>();
		}

		result uart_check(const vehiqlabs_vci_uart_setup&)
		{
			return vehiqlabs_VCI_OK;
		}

		opening<Line> uart_open(const vehiqlabs_vci_uart_setup& setup, vehiqlabs_vci_channel_info&)
		{
			if (setup.baud_rate == 0)
				return nullptr;
			return std::make_unique<Line>();
		}

		result j1850_check(const vehiqlabs_vci_j1850_setup&)
		{
			return vehiqlabs_VCI_UNSUPPORTED;
		}

		opening<Line> j1850_open(const vehiqlabs_vci_j1850_setup&, vehiqlabs_vci_channel_info&)
		{
			return std::make_unique<Line>();
		}

		opening<Line> ethernet_open(const vehiqlabs_vci_ethernet_setup&, vehiqlabs_vci_channel_info&)
		{
			return std::make_unique<Line>();
		}

	private:
		std::uint64_t key;
	};

	class Instance {
	public:
		static constexpr std::uint64_t capabilities = all;

		static opening<Instance> open(const vehiqlabs_vci_host&, std::string_view config)
		{
			if (config == "refuse")
				return std::unexpected{vehiqlabs_VCI_IN_USE};
			if (config == "throw")
				throw std::runtime_error{"open"};
			auto made = std::make_unique<Instance>();
			made->config = std::string{config};
			return made;
		}

		Instance() = default;
		Instance(const Instance&) = delete;
		Instance& operator=(const Instance&) = delete;

		~Instance()
		{
			++destroyed;
		}

		std::span<const vehiqlabs_vci_module_type> module_types() const noexcept
		{
			return types;
		}

		answer<std::vector<vehiqlabs_vci_route>> module_routes(std::uint32_t type) const
		{
			if (type != 0)
				return std::unexpected{vehiqlabs_VCI_INVALID};
			return std::vector<vehiqlabs_vci_route>(3);
		}

		answer<std::vector<vehiqlabs_vci_device_entry>> devices() const
		{
			if (config == "no devices")
				return std::unexpected{vehiqlabs_VCI_LOST};
			std::vector<vehiqlabs_vci_device_entry> entries(2);
			entries[0].key = 1;
			entries[1].key = 2;
			return entries;
		}

		opening<Device> device_open(std::uint64_t key, vehiqlabs_vci_device_info& info)
		{
			if (key == 3)
				throw std::runtime_error{"device"};
			if (key == 4)
				return nullptr;
			if (key != 1 && key != 2)
				return std::unexpected{vehiqlabs_VCI_INVALID};
			text{"Hardware"}.write(info.hardware_name);
			return std::make_unique<Device>(key);
		}

	private:
		std::array<vehiqlabs_vci_module_type, 1> types{};
		std::string config;
	};

	vehiqlabs_vci_host host_of(std::string_view config)
	{
		vehiqlabs_vci_host host{};
		host.size = sizeof host;
		host.abi_major = vehiqlabs_VCI_ABI_MAJOR;
		host.abi_minor = vehiqlabs_VCI_ABI_MINOR;
		std::memcpy(host.config, config.data(), config.size());
		return host;
	}

	vehiqlabs_vci_table entered(std::string_view config, result expected)
	{
		const vehiqlabs_vci_host host = host_of(config);
		vehiqlabs_vci_table table{};
		table.size = sizeof table;
		expect(vehiqlabs::vci::enter<Instance>(&host, &table) == expected, "the entry gives the expected result");
		return table;
	}

	void check_text()
	{
		constexpr text literal{"Example_Name"};
		static_assert(literal.view() == "Example_Name");
		expect(!text::of("").has_value(), "an empty text is refused");
		expect(!text::of("it's").has_value(), "an apostrophe is refused");
		expect(!text::of(std::string_view{"a\0b", 3}).has_value(), "a NUL inside is refused");
		expect(!text::of("tab\t").has_value(), "a control character is refused");
		expect(!text::of(std::string(64, 'x')).has_value(), "64 characters are refused");
		const std::optional<text> longest = text::of(std::string(63, 'x'));
		expect(longest.has_value(), "63 characters are a text");
		char field[vehiqlabs_VCI_TEXT_SIZE];
		std::memset(field, 0xFF, sizeof field);
		text{"ab"}.write(field);
		expect(field[0] == 'a' && field[1] == 'b' && std::all_of(field + 2, field + sizeof field, [](char byte) { return byte == 0; }),
			   "a written text ends with a NUL and zeros");
	}

	void check_entry()
	{
		vehiqlabs_vci_host host = host_of("");
		vehiqlabs_vci_table table{};
		table.size = sizeof table;
		expect(vehiqlabs::vci::enter<Instance>(nullptr, &table) == vehiqlabs_VCI_INVALID, "a null host is invalid");
		expect(vehiqlabs::vci::enter<Instance>(&host, nullptr) == vehiqlabs_VCI_INVALID, "a null table is invalid");
		host.abi_major = vehiqlabs_VCI_ABI_MAJOR + 1;
		expect(vehiqlabs::vci::enter<Instance>(&host, &table) == vehiqlabs_VCI_UNSUPPORTED, "another major version is unsupported");
		host = host_of("");
		std::memset(host.config, 'x', sizeof host.config);
		expect(vehiqlabs::vci::enter<Instance>(&host, &table) == vehiqlabs_VCI_INVALID, "a configuration without NUL is invalid");
		host = host_of("");
		host.config[10] = 'x';
		expect(vehiqlabs::vci::enter<Instance>(&host, &table) == vehiqlabs_VCI_INVALID, "a byte after the NUL is invalid");
		const vehiqlabs_vci_table refused = entered("refuse", vehiqlabs_VCI_IN_USE);
		expect(refused.instance == nullptr && refused.close == nullptr && refused.size == sizeof refused, "a refused entry writes no table");
		const vehiqlabs_vci_table thrown = entered("throw", vehiqlabs_VCI_IO);
		expect(thrown.instance == nullptr && thrown.close == nullptr && thrown.size == sizeof thrown, "an entry that throws writes no table");

		host = host_of("");
		std::vector<unsigned char> room(sizeof(vehiqlabs_vci_table) + 16, 0xAB);
		auto* const small = reinterpret_cast<vehiqlabs_vci_table*>(room.data());
		small->size = offsetof(vehiqlabs_vci_table, close) + sizeof(void*);
		expect(vehiqlabs::vci::enter<Instance>(&host, small) == vehiqlabs_VCI_OK, "a short table is filled");
		expect(small->size == sizeof(vehiqlabs_vci_table), "the table size is the full size");
		expect(room[offsetof(vehiqlabs_vci_table, close) + sizeof(void*)] == 0xAB, "nothing is written beyond the room");
		const vehiqlabs_vci_table full = entered("", vehiqlabs_VCI_OK);
		const int before = destroyed;
		expect(full.close(small->instance) == vehiqlabs_VCI_OK, "the short instance closes");
		expect(destroyed == before + 1, "closing destroys the instance");
		expect(full.close(full.instance) == vehiqlabs_VCI_OK, "the full instance closes");
	}

	void check_table(const vehiqlabs_vci_table& table)
	{
		expect(table.size == sizeof table && table.abi_major == vehiqlabs_VCI_ABI_MAJOR && table.abi_minor == vehiqlabs_VCI_ABI_MINOR,
			   "the table version");
		expect(table.capabilities == all, "the capabilities are those declared");
		expect(table.revisions[vehiqlabs_VCI_GROUP_CAN] == vehiqlabs_VCI_REVISION_CAN &&
				   table.revisions[vehiqlabs_VCI_GROUP_UART] == vehiqlabs_VCI_REVISION_UART &&
				   table.revisions[vehiqlabs_VCI_GROUP_J1850] == vehiqlabs_VCI_REVISION_J1850 &&
				   table.revisions[vehiqlabs_VCI_GROUP_ETHERNET] == vehiqlabs_VCI_REVISION_ETHERNET && table.revisions[4] == 0,
			   "every declared group has its revision");
		const std::span functions{reinterpret_cast<const unsigned char*>(&table.close), sizeof table - offsetof(vehiqlabs_vci_table, close)};
		bool is_complete = true;
		for (std::size_t offset = 0; offset < functions.size(); offset += sizeof(void*)) {
			void* pointer = nullptr;
			std::memcpy(&pointer, functions.data() + offset, sizeof pointer);
			is_complete = is_complete && pointer != nullptr;
		}
		expect(is_complete, "every function of a declared capability is present");
	}

	void check_listings(const vehiqlabs_vci_table& table)
	{
		std::uint32_t count = 0;
		expect(table.module_types(table.instance, nullptr, 0, &count) == vehiqlabs_VCI_OK && count == 1, "the module types are counted");
		std::array<vehiqlabs_vci_route, 2> routes{};
		expect(table.module_routes(table.instance, 0, routes.data(), 2, &count) == vehiqlabs_VCI_OK && count == 3, "a short listing reports the total");
		expect(table.module_routes(table.instance, 1, routes.data(), 2, &count) == vehiqlabs_VCI_INVALID, "an unknown module type is invalid");
		std::array<vehiqlabs_vci_device_entry, 2> entries{};
		expect(table.devices(table.instance, entries.data(), 2, &count) == vehiqlabs_VCI_OK && count == 2 && entries[1].key == 2,
			   "the devices are listed");
		const vehiqlabs_vci_table failing = entered("no devices", vehiqlabs_VCI_OK);
		expect(failing.devices(failing.instance, entries.data(), 2, &count) == vehiqlabs_VCI_LOST, "a failed listing gives its result");
		expect(failing.close(failing.instance) == vehiqlabs_VCI_OK, "the instance without devices closes");
	}

	vehiqlabs_vci_device* opened(const vehiqlabs_vci_table& table, std::uint64_t key)
	{
		vehiqlabs_vci_device* device = nullptr;
		vehiqlabs_vci_device_info info{};
		expect(table.device_open(table.instance, key, &device, &info) == vehiqlabs_VCI_OK && device != nullptr, "the device opens");
		expect(std::string_view{info.hardware_name} == "Hardware", "the device information is passed on");
		return device;
	}

	void check_device(const vehiqlabs_vci_table& table)
	{
		vehiqlabs_vci_device* device = nullptr;
		vehiqlabs_vci_device_info info{};
		expect(table.device_open(table.instance, 3, &device, &info) == vehiqlabs_VCI_IO, "an exception in device_open is IO");
		expect(table.device_open(table.instance, 4, &device, &info) == vehiqlabs_VCI_IO, "a null device is IO");
		expect(table.device_open(table.instance, 9, &device, &info) == vehiqlabs_VCI_INVALID && device == nullptr, "an unknown key is invalid");
		vehiqlabs_vci_device* const first = opened(table, 1);
		vehiqlabs_vci_device* const second = opened(table, 2);
		std::uint32_t value = 0;
		expect(table.device_reset(first) == vehiqlabs_VCI_OK, "reset");
		expect(table.device_reset(second) == vehiqlabs_VCI_UNSUPPORTED, "reset without the capability of the module type is unsupported");
		expect(table.battery_voltage(first, &value) == vehiqlabs_VCI_OK && value == 12000, "battery voltage");
		expect(table.battery_voltage(second, &value) == vehiqlabs_VCI_UNSUPPORTED, "battery voltage without the capability is unsupported");
		expect(table.set_programming_voltage(first, 12, vehiqlabs_VCI_PROGRAMMING_VOLTAGE, 5000) == vehiqlabs_VCI_OK, "programming voltage");
		expect(table.programming_voltage(first, &value) == vehiqlabs_VCI_IO, "an allocation failure is IO");
		expect(table.ignition_state(first, 1, &value) == vehiqlabs_VCI_OK && value == vehiqlabs_VCI_IGNITION_ON, "ignition");
		value = 77;
		expect(table.ignition_state(first, 2, &value) == vehiqlabs_VCI_INVALID && value == 77, "a refused value writes nothing");
		vehiqlabs_vci_device_identity identity{};
		expect(table.device_identity(first, &identity) == vehiqlabs_VCI_OK && std::string_view{identity.serial} == "SERIAL-1", "identity");
		vehiqlabs_vci_challenge challenge{};
		challenge.bytes[0] = 0x5A;
		vehiqlabs_vci_signature signature{};
		expect(table.device_sign(first, &challenge, &signature) == vehiqlabs_VCI_OK && signature.bytes[0] == 0x5A, "sign");
		expect(table.device_sign(second, &challenge, &signature) == vehiqlabs_VCI_UNSUPPORTED, "sign without the capability is unsupported");
		vehiqlabs_vci_can_setup setup{};
		setup.pin_high = 6;
		expect(table.can_running(first, &setup) == vehiqlabs_VCI_OK && setup.nominal.bit_rate == 500000, "the running setup is read");
		setup = {};
		expect(table.can_running(first, &setup) == vehiqlabs_VCI_IO && setup.nominal.bit_rate == 0, "a failed read leaves the setup");
		expect(table.can_running(second, &setup) == vehiqlabs_VCI_UNSUPPORTED, "the running setup without the capability is unsupported");
		expect(table.can_check(second, &setup) == vehiqlabs_VCI_INVALID, "a check passes on the result of the device");
		const vehiqlabs_vci_uart_setup uart{};
		expect(table.uart_check(second, &uart) == vehiqlabs_VCI_UNSUPPORTED, "a group the module type lacks is unsupported");
		const int before = destroyed;
		expect(table.device_close(second) == vehiqlabs_VCI_OK && destroyed == before + 1, "the device closes and is destroyed");
		expect(table.device_close(first) == vehiqlabs_VCI_OK, "the first device closes");
	}

	void check_channels(const vehiqlabs_vci_table& table)
	{
		vehiqlabs_vci_device* const first = opened(table, 1);
		vehiqlabs_vci_device* const second = opened(table, 2);
		vehiqlabs_vci_channel* can = nullptr;
		vehiqlabs_vci_channel_info info{};
		vehiqlabs_vci_can_setup setup{};
		setup.nominal.bit_rate = 500000;
		expect(table.can_open(first, &setup, &can, &info) == vehiqlabs_VCI_OK && can != nullptr && info.flags == vehiqlabs_VCI_CHANNEL_FLAG_ECHO,
			   "a CAN channel opens");
		vehiqlabs_vci_can_frame frame{};
		std::uint32_t status = 0;
		expect(table.can_transmit(can, &frame, &status) == vehiqlabs_VCI_OK && status == 7, "a frame is sent with its driver status");
		frame.id = 0x123;
		status = 99;
		expect(table.can_transmit(can, &frame, &status) == vehiqlabs_VCI_INVALID && status == 0,
			   "the driver status is written also when the member leaves it");
		frame.id = 0x666;
		expect(table.can_transmit(can, &frame, &status) == vehiqlabs_VCI_IO, "an exception while sending is IO");
		std::array<vehiqlabs_vci_can_event, 3> events{};
		std::uint32_t count = 9;
		expect(table.can_receive(can, events.data(), 1, &count) == vehiqlabs_VCI_OK && count == 1 && events[0].kind == vehiqlabs_VCI_EVENT_FRAME,
			   "events are received");
		expect(table.can_receive(can, nullptr, 0, &count) == vehiqlabs_VCI_OK && count == 0, "receiving into no room");
		expect(table.can_receive(can, events.data(), 3, &count) == vehiqlabs_VCI_IO, "more events than room is IO");
		const std::array<vehiqlabs_vci_can_id, 2> ids{};
		expect(table.can_accept(can, ids.data(), 2) == vehiqlabs_VCI_OK, "a filter is passed as a span");
		const vehiqlabs_vci_can_timing timing{};
		expect(table.can_set_timing(can, &timing, &timing) == vehiqlabs_VCI_INVALID, "a timing is passed on");
		expect(table.channel_flush(can) == vehiqlabs_VCI_OK, "flush");
		expect(table.channel_wait(can, 0) == vehiqlabs_VCI_OK, "wait");
		expect(table.channel_wait(can, 1) == vehiqlabs_VCI_IO, "an exception in wait is IO");
		table.channel_wake(can);
		expect(wakes == 1, "an exception in wake stays inside");

		vehiqlabs_vci_channel* limited = nullptr;
		expect(table.can_open(second, &setup, &limited, &info) == vehiqlabs_VCI_OK, "a CAN channel of the second device opens");
		expect(table.can_accept(limited, ids.data(), 2) == vehiqlabs_VCI_UNSUPPORTED, "a filter without the capability is unsupported");
		expect(table.can_set_timing(limited, &timing, &timing) == vehiqlabs_VCI_UNSUPPORTED, "a timing without the capability is unsupported");
		expect(table.channel_flush(limited) == vehiqlabs_VCI_UNSUPPORTED, "flush without the capability is unsupported");
		const int before = destroyed;
		expect(table.channel_close(limited) == vehiqlabs_VCI_IO && destroyed == before + 1, "a close reports its error and still releases the channel");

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
		expect(table.ethernet_state(ethernet, &state) == vehiqlabs_VCI_OK && state.flags == vehiqlabs_VCI_ETHERNET_STATE_FLAG_LINK_UP, "the Ethernet state");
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

int main()
{
	check_text();
	check_entry();
	const vehiqlabs_vci_table table = entered("", vehiqlabs_VCI_OK);
	check_table(table);
	check_listings(table);
	check_device(table);
	check_channels(table);
	expect(table.close(table.instance) == vehiqlabs_VCI_OK, "the instance closes");
	if (failures != 0)
		return 1;
	std::puts("every check of the C++ wrapper passed");
	return 0;
}
