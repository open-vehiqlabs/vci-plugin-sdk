#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string_view>
#include <system_error>
#include <vector>
#include <vehiqlabs_vci.hpp>

namespace {
	using vehiqlabs::vci::answer;
	using vehiqlabs::vci::opening;
	using vehiqlabs::vci::result;
	using vehiqlabs::vci::text;

	constexpr std::size_t device_count = 2;
	constexpr std::uint32_t lowest_rate = 10'000;
	constexpr std::uint32_t highest_rate = 1'000'000;
	constexpr std::uint32_t can_high_pin = 6;
	constexpr std::uint32_t can_low_pin = 14;
	constexpr std::size_t queue_capacity = 256;
	constexpr std::uint64_t longest_wait_ns = 86'400'000'000'000;
	constexpr std::uint32_t time_resolution_ns = 1'000;
	constexpr std::uint32_t delivery_latency_ns = 1'000'000;
	constexpr std::uint32_t overrun_status = 1;
	constexpr std::array fd_lengths{12u, 16u, 20u, 24u, 32u, 48u, 64u};
	constexpr std::string_view unplug_option = "unplug-after=";

	struct module_type {
		text name;
		text hardware_name;
		std::uint64_t capabilities;
	};

	constexpr std::array module_types_of{
		module_type{text{"Example_Can"}, text{"Example CAN"}, vehiqlabs_VCI_CAP_CAN | vehiqlabs_VCI_CAP_CAN_RETIME},
		module_type{text{"Example_Can_Basic"}, text{"Example CAN basic"}, vehiqlabs_VCI_CAP_CAN},
	};

	struct device_facts {
		text name;
		std::size_t module_type;
	};

	constexpr std::array<device_facts, device_count> devices_of{{{text{"loop-a"}, 0}, {text{"loop-b"}, 1}}};

	constexpr std::uint64_t every_capability() noexcept
	{
		std::uint64_t capabilities = 0;
		for (const module_type& type : module_types_of)
			capabilities |= type.capabilities;
		return capabilities;
	}

	constexpr std::size_t peer_of(std::size_t port) noexcept
	{
		return (port + 1) % device_count;
	}

	template <class T>
	bool is_zero(const T& value) noexcept
	{
		return std::ranges::all_of(std::as_bytes(std::span{&value, 1}), [](std::byte byte) { return byte == std::byte{}; });
	}

	result timing_check(const vehiqlabs_vci_can_timing& timing) noexcept
	{
		const bool is_valid = timing.bit_rate != 0 && timing.sample_point != 0 && timing.sample_point < 1000 && timing.jump_width != 0 &&
							  timing.jump_width < 1000 && (timing.samples == 1 || timing.samples == 3) && is_zero(timing.reserved);
		if (!is_valid)
			return vehiqlabs_VCI_INVALID;
		return timing.bit_rate < lowest_rate || timing.bit_rate > highest_rate ? vehiqlabs_VCI_UNSUPPORTED : vehiqlabs_VCI_OK;
	}

	bool is_compensation_valid(const vehiqlabs_vci_can_setup& setup) noexcept
	{
		if (setup.delay_compensation == vehiqlabs_VCI_CAN_DELAY_COMPENSATION_OFF)
			return setup.delay_offset_ns == 0;
		return setup.delay_compensation <= vehiqlabs_VCI_CAN_DELAY_COMPENSATION_FIXED && (setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_FD) != 0 &&
			   setup.delay_offset_ns != 0;
	}

	result setup_check(const vehiqlabs_vci_can_setup& setup) noexcept
	{
		constexpr std::uint32_t known = vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY | vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR |
										vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT | vehiqlabs_VCI_CAN_SETUP_FLAG_FD;
		const bool is_fd = (setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_FD) != 0;
		const bool is_valid = (setup.flags & ~known) == 0 && is_zero(setup.reserved) && setup.bus == vehiqlabs_VCI_BUS_CAN_HIGH_SPEED &&
							  setup.connector == vehiqlabs_VCI_CONNECTOR_VEHICLE && setup.pin_high == can_high_pin && setup.pin_low == can_low_pin &&
							  setup.termination >= vehiqlabs_VCI_CAN_TERMINATION_NONE && setup.termination <= vehiqlabs_VCI_CAN_TERMINATION_120_OHM &&
							  is_compensation_valid(setup) && (is_fd || is_zero(setup.data));
		if (!is_valid)
			return vehiqlabs_VCI_INVALID;
		const result nominal = timing_check(setup.nominal);
		if (nominal == vehiqlabs_VCI_INVALID || (is_fd && timing_check(setup.data) == vehiqlabs_VCI_INVALID))
			return vehiqlabs_VCI_INVALID;
		return is_fd ? vehiqlabs_VCI_UNSUPPORTED : nominal;
	}

	result frame_check(const vehiqlabs_vci_can_frame& frame) noexcept
	{
		constexpr std::uint32_t known = vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED | vehiqlabs_VCI_CAN_FRAME_FLAG_FD | vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH;
		const bool is_fd = (frame.flags & vehiqlabs_VCI_CAN_FRAME_FLAG_FD) != 0;
		const std::uint32_t highest_id = (frame.flags & vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED) != 0 ? 0x1FFFFFFFu : 0x7FFu;
		const bool is_length = frame.length <= 8 || (is_fd && std::ranges::find(fd_lengths, frame.length) != fd_lengths.end());
		const bool is_valid = (frame.flags & ~known) == 0 && frame.reserved == 0 && frame.id <= highest_id && is_length &&
							  (is_fd || (frame.flags & vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH) == 0) &&
							  std::ranges::all_of(std::span{frame.data}.subspan(frame.length), [](std::uint8_t byte) { return byte == 0; });
		if (!is_valid)
			return vehiqlabs_VCI_INVALID;
		return is_fd ? vehiqlabs_VCI_UNSUPPORTED : vehiqlabs_VCI_OK;
	}

	answer<std::optional<std::uint64_t>> frames_until_unplug(std::string_view config) noexcept
	{
		if (config.empty())
			return std::optional<std::uint64_t>{};
		if (!config.starts_with(unplug_option))
			return std::unexpected{vehiqlabs_VCI_INVALID};
		const std::string_view digits = config.substr(unplug_option.size());
		std::uint64_t frames = 0;
		const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), frames);
		if (error != std::errc{} || end != digits.data() + digits.size() || frames == 0)
			return std::unexpected{vehiqlabs_VCI_INVALID};
		return std::optional<std::uint64_t>{frames};
	}

	class Can;

	struct Bus {
		void unplug();

		std::mutex guard;
		std::condition_variable changed;
		std::uint64_t clock_ns = 0;
		std::optional<std::uint64_t> frames_until_unplug;
		bool is_unplugged = false;
		std::array<bool, device_count> is_device_open{};
		std::array<Can*, device_count> channels{};
	};

	class Can {
	public:
		Can(Bus& shared, std::size_t own_port, const vehiqlabs_vci_can_setup& opened) noexcept : bus{shared}, port{own_port}, setup{opened}
		{
		}

		Can(const Can&) = delete;
		Can& operator=(const Can&) = delete;

		~Can()
		{
			const std::scoped_lock lock{bus.guard};
			bus.channels.at(port) = nullptr;
			bus.changed.notify_all();
		}

		result wait(std::uint64_t timeout_ns)
		{
			std::unique_lock lock{bus.guard};
			const auto is_ready = [this] { return !queue.empty() || is_overrun || is_woken; };
			if (timeout_ns > 0)
				(void)bus.changed.wait_for(lock, std::chrono::nanoseconds{static_cast<std::int64_t>(std::min(timeout_ns, longest_wait_ns))}, is_ready);
			is_woken = false;
			return vehiqlabs_VCI_OK;
		}

		void wake()
		{
			const std::scoped_lock lock{bus.guard};
			is_woken = true;
			bus.changed.notify_all();
		}

		result transmit(const vehiqlabs_vci_can_frame& frame, std::uint32_t&)
		{
			const result checked = frame_check(frame);
			if (checked != vehiqlabs_VCI_OK)
				return checked;
			const std::scoped_lock lock{bus.guard};
			if (bus.is_unplugged)
				return vehiqlabs_VCI_LOST;
			if ((setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY) != 0)
				return vehiqlabs_VCI_INVALID;
			if (is_stopped)
				return vehiqlabs_VCI_IO;
			if (queue.size() == queue_capacity)
				return vehiqlabs_VCI_BUSY;
			deliver(frame);
			return vehiqlabs_VCI_OK;
		}

		answer<std::size_t> receive(std::span<vehiqlabs_vci_can_event> events)
		{
			const std::scoped_lock lock{bus.guard};
			std::size_t count = 0;
			for (; count < events.size() && !queue.empty(); ++count) {
				events[count] = queue.front();
				queue.pop_front();
			}
			if (count < events.size() && is_overrun) {
				events[count++] = fault(vehiqlabs_VCI_FAULT_BUS, overrun_status);
				is_overrun = false;
			}
			return count;
		}

		result set_timing(const vehiqlabs_vci_can_timing& nominal, const vehiqlabs_vci_can_timing& data)
		{
			if (!is_zero(data))
				return vehiqlabs_VCI_INVALID;
			const result checked = timing_check(nominal);
			if (checked != vehiqlabs_VCI_OK)
				return checked;
			const std::scoped_lock lock{bus.guard};
			if (bus.is_unplugged)
				return vehiqlabs_VCI_LOST;
			setup.nominal = nominal;
			return vehiqlabs_VCI_OK;
		}

		void lose()
		{
			push(fault(vehiqlabs_VCI_FAULT_LOST, 0));
		}

	private:
		vehiqlabs_vci_can_event event_of(std::uint32_t kind, std::uint32_t code, const vehiqlabs_vci_can_frame& frame) const noexcept
		{
			vehiqlabs_vci_can_event event{};
			event.timestamp_ns = bus.clock_ns;
			event.kind = kind;
			event.flags = vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP;
			event.code = code;
			event.frame = frame;
			return event;
		}

		vehiqlabs_vci_can_event fault(std::uint32_t code, std::uint32_t driver_status) const noexcept
		{
			vehiqlabs_vci_can_event event{};
			event.timestamp_ns = bus.clock_ns;
			event.kind = vehiqlabs_VCI_EVENT_FAULT;
			event.flags = vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP;
			event.code = code;
			event.driver_status = driver_status;
			return event;
		}

		void push(const vehiqlabs_vci_can_event& event)
		{
			if (queue.size() == queue_capacity)
				is_overrun = true;
			else
				queue.push_back(event);
		}

		void deliver(const vehiqlabs_vci_can_frame& frame)
		{
			bus.clock_ns += (64u + 8u * std::uint64_t{frame.length}) * 1'000'000'000u / setup.nominal.bit_rate;
			Can* const other = bus.channels.at(peer_of(port));
			const bool hears = other != nullptr && other->setup.nominal.bit_rate == setup.nominal.bit_rate;
			if (hears && (other->setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY) == 0) {
				other->push(event_of(vehiqlabs_VCI_EVENT_FRAME, 0, frame));
				push(event_of(vehiqlabs_VCI_EVENT_ECHO, 0, frame));
			}
			else {
				if (hears)
					other->push(fault(vehiqlabs_VCI_FAULT_BUS, 0));
				if ((setup.flags & (vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT | vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR)) == 0)
					push(fault(vehiqlabs_VCI_FAULT_BUS, 0));
				push(event_of(vehiqlabs_VCI_EVENT_FAULT, vehiqlabs_VCI_FAULT_TRANSMISSION, frame));
				is_stopped = (setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR) != 0;
			}
			if (bus.frames_until_unplug && --*bus.frames_until_unplug == 0)
				bus.unplug();
			bus.changed.notify_all();
		}

		Bus& bus;
		const std::size_t port;
		vehiqlabs_vci_can_setup setup;
		std::deque<vehiqlabs_vci_can_event> queue;
		bool is_woken = false;
		bool is_stopped = false;
		bool is_overrun = false;
	};

	void Bus::unplug()
	{
		is_unplugged = true;
		for (Can* const channel : channels)
			if (channel != nullptr)
				channel->lose();
	}

	class Device {
	public:
		Device(Bus& shared, std::size_t own_port) noexcept : bus{shared}, port{own_port}
		{
		}

		Device(const Device&) = delete;
		Device& operator=(const Device&) = delete;

		~Device()
		{
			const std::scoped_lock lock{bus.guard};
			bus.is_device_open.at(port) = false;
		}

		std::uint64_t capabilities() const noexcept
		{
			return module_types_of.at(devices_of.at(port).module_type).capabilities;
		}

		result can_check(const vehiqlabs_vci_can_setup& setup) const
		{
			const std::scoped_lock lock{bus.guard};
			return bus.is_unplugged ? vehiqlabs_VCI_LOST : setup_check(setup);
		}

		opening<Can> can_open(const vehiqlabs_vci_can_setup& setup, vehiqlabs_vci_channel_info& info)
		{
			const std::scoped_lock lock{bus.guard};
			if (bus.is_unplugged)
				return std::unexpected{vehiqlabs_VCI_LOST};
			const result checked = setup_check(setup);
			if (checked != vehiqlabs_VCI_OK)
				return std::unexpected{checked};
			if (bus.channels.at(port) != nullptr)
				return std::unexpected{vehiqlabs_VCI_CONFLICT};
			auto channel = std::make_unique<Can>(bus, port, setup);
			bus.channels.at(port) = channel.get();
			info.flags = vehiqlabs_VCI_CHANNEL_FLAG_ECHO;
			info.time_source = vehiqlabs_VCI_TIME_HARDWARE;
			info.time_resolution_ns = time_resolution_ns;
			info.delivery_latency_ns = delivery_latency_ns;
			return channel;
		}

	private:
		Bus& bus;
		const std::size_t port;
	};

	class Instance {
	public:
		static constexpr std::uint64_t capabilities = every_capability();

		static opening<Instance> open(const vehiqlabs_vci_host&, std::string_view config)
		{
			const answer<std::optional<std::uint64_t>> unplug_after = frames_until_unplug(config);
			if (!unplug_after)
				return std::unexpected{unplug_after.error()};
			auto instance = std::make_unique<Instance>();
			instance->bus.frames_until_unplug = *unplug_after;
			return instance;
		}

		static std::array<vehiqlabs_vci_module_type, module_types_of.size()> module_types() noexcept
		{
			std::array<vehiqlabs_vci_module_type, module_types_of.size()> types{};
			for (std::size_t index = 0; index < types.size(); ++index) {
				types.at(index).capabilities = module_types_of.at(index).capabilities;
				module_types_of.at(index).name.write(types.at(index).name);
				text{"Example"}.write(types.at(index).vendor);
			}
			return types;
		}

		static answer<std::array<vehiqlabs_vci_route, 1>> module_routes(std::uint32_t type) noexcept
		{
			if (type >= module_types_of.size())
				return std::unexpected{vehiqlabs_VCI_INVALID};
			std::array<vehiqlabs_vci_route, 1> routes{};
			routes[0].bus = vehiqlabs_VCI_BUS_CAN_HIGH_SPEED;
			routes[0].connector = vehiqlabs_VCI_CONNECTOR_VEHICLE;
			routes[0].pin_count = 2;
			routes[0].lowest_rate = lowest_rate;
			routes[0].highest_rate = highest_rate;
			routes[0].pins[0] = {.role = vehiqlabs_VCI_PIN_CAN_HIGH, .pin = can_high_pin, .reserved = {}};
			routes[0].pins[1] = {.role = vehiqlabs_VCI_PIN_CAN_LOW, .pin = can_low_pin, .reserved = {}};
			return routes;
		}

		std::vector<vehiqlabs_vci_device_entry> devices()
		{
			const std::scoped_lock lock{bus.guard};
			std::vector<vehiqlabs_vci_device_entry> entries;
			if (bus.is_unplugged)
				return entries;
			for (std::size_t port = 0; port < device_count; ++port) {
				vehiqlabs_vci_device_entry& entry = entries.emplace_back();
				entry.key = port + 1;
				entry.flags = vehiqlabs_VCI_DEVICE_FLAG_AVAILABLE;
				module_types_of.at(devices_of.at(port).module_type).name.write(entry.module_type);
				devices_of.at(port).name.write(entry.name);
			}
			return entries;
		}

		opening<Device> device_open(std::uint64_t key, vehiqlabs_vci_device_info& info)
		{
			const std::scoped_lock lock{bus.guard};
			if (bus.is_unplugged || key < 1 || key > device_count)
				return std::unexpected{vehiqlabs_VCI_INVALID};
			const std::size_t port = key - 1;
			if (bus.is_device_open.at(port))
				return std::unexpected{vehiqlabs_VCI_IN_USE};
			auto device = std::make_unique<Device>(bus, port);
			bus.is_device_open.at(port) = true;
			constexpr vehiqlabs_vci_release release{.major = 1, .minor = 0, .patch = 0, .year = 2026, .month = 12, .day = 1, .reserved = {}};
			info.hardware = release;
			info.firmware = release;
			module_types_of.at(devices_of.at(port).module_type).hardware_name.write(info.hardware_name);
			text{"Example firmware"}.write(info.firmware_name);
			return device;
		}

	private:
		Bus bus;
	};
}

vehiqlabs_VCI_ENTRY(example_cpp_vci_entry)
{
	return vehiqlabs::vci::enter<Instance>(host, table);
}
