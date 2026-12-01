#include <algorithm>
#include <array>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <span>
#include <string_view>
#include <vehiqlabs_vci.hpp>

namespace {
	using vehiqlabs::vci::answer;
	using vehiqlabs::vci::opening;
	using vehiqlabs::vci::result;
	using vehiqlabs::vci::text;

	constexpr std::uint32_t lowest_rate = 10'000;
	constexpr std::uint32_t highest_rate = 1'000'000;
	constexpr std::uint32_t pin_high = 6;
	constexpr std::uint32_t pin_low = 14;
	constexpr std::size_t queue_size = 256;
	constexpr std::uint64_t longest_wait_ns = 86'400'000'000'000;
	constexpr text module_type_name{"Example_Loopback"};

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

	result setup_check(const vehiqlabs_vci_can_setup& setup) noexcept
	{
		constexpr std::uint32_t known =
			vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY | vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR | vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT | vehiqlabs_VCI_CAN_SETUP_FLAG_FD;
		const bool is_fd = (setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_FD) != 0;
		const bool is_compensated = setup.delay_compensation != vehiqlabs_VCI_CAN_DELAY_COMPENSATION_OFF;
		const bool is_valid = (setup.flags & ~known) == 0 && is_zero(setup.reserved) && setup.bus == vehiqlabs_VCI_BUS_CAN_HIGH_SPEED &&
							  setup.connector == vehiqlabs_VCI_CONNECTOR_VEHICLE && setup.pin_high == pin_high && setup.pin_low == pin_low &&
							  setup.termination >= vehiqlabs_VCI_CAN_TERMINATION_NONE && setup.termination <= vehiqlabs_VCI_CAN_TERMINATION_120_OHM &&
							  setup.delay_compensation <= vehiqlabs_VCI_CAN_DELAY_COMPENSATION_FIXED &&
							  (is_compensated ? is_fd && setup.delay_offset_ns != 0 : setup.delay_offset_ns == 0);
		if (!is_valid)
			return vehiqlabs_VCI_INVALID;
		const result nominal = timing_check(setup.nominal);
		if (nominal == vehiqlabs_VCI_INVALID || (!is_fd && !is_zero(setup.data)))
			return vehiqlabs_VCI_INVALID;
		if (is_fd)
			return timing_check(setup.data) == vehiqlabs_VCI_INVALID ? vehiqlabs_VCI_INVALID : vehiqlabs_VCI_UNSUPPORTED;
		return nominal;
	}

	result frame_check(const vehiqlabs_vci_can_frame& frame) noexcept
	{
		constexpr std::uint32_t known = vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED | vehiqlabs_VCI_CAN_FRAME_FLAG_FD | vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH;
		constexpr std::array fd_lengths{0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 12u, 16u, 20u, 24u, 32u, 48u, 64u};
		const bool is_fd = (frame.flags & vehiqlabs_VCI_CAN_FRAME_FLAG_FD) != 0;
		const std::uint32_t highest_id = (frame.flags & vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED) != 0 ? 0x1FFFFFFFu : 0x7FFu;
		const bool is_length = is_fd ? std::ranges::find(fd_lengths, frame.length) != fd_lengths.end() : frame.length <= 8;
		const bool is_valid = (frame.flags & ~known) == 0 && frame.reserved == 0 && frame.id <= highest_id && is_length &&
							  (is_fd || (frame.flags & vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH) == 0) &&
							  std::ranges::all_of(std::span{frame.data}.subspan(std::min<std::size_t>(frame.length, sizeof frame.data)),
												  [](std::uint8_t byte) { return byte == 0; });
		if (!is_valid)
			return vehiqlabs_VCI_INVALID;
		return is_fd ? vehiqlabs_VCI_UNSUPPORTED : vehiqlabs_VCI_OK;
	}

	class Can;

	struct Bus {
		std::mutex guard;
		std::condition_variable changed;
		std::uint64_t clock = 0;
		std::array<bool, 2> is_device_open{};
		std::array<Can*, 2> channels{};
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
			bus.channels[port] = nullptr;
			bus.changed.notify_all();
		}

		result wait(std::uint64_t timeout_ns)
		{
			std::unique_lock lock{bus.guard};
			const auto is_ready = [this] { return !events.empty() || is_overrun || is_woken; };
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

		result transmit(const vehiqlabs_vci_can_frame& frame, std::uint32_t& driver_status)
		{
			driver_status = 0;
			const result checked = frame_check(frame);
			if (checked != vehiqlabs_VCI_OK)
				return checked;
			const std::scoped_lock lock{bus.guard};
			if ((setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY) != 0)
				return vehiqlabs_VCI_INVALID;
			if (is_stopped)
				return vehiqlabs_VCI_IO;
			if (events.size() == queue_size)
				return vehiqlabs_VCI_BUSY;
			deliver(frame);
			return vehiqlabs_VCI_OK;
		}

		answer<std::size_t> receive(std::span<vehiqlabs_vci_can_event> taken)
		{
			const std::scoped_lock lock{bus.guard};
			std::size_t count = std::min(taken.size(), events.size());
			std::ranges::copy_n(events.begin(), static_cast<std::ptrdiff_t>(count), taken.begin());
			events.erase(events.begin(), events.begin() + static_cast<std::ptrdiff_t>(count));
			if (count < taken.size() && is_overrun) {
				taken[count] = event_of(vehiqlabs_VCI_EVENT_FAULT, vehiqlabs_VCI_FAULT_BUS, nullptr);
				taken[count++].driver_status = 1;
				is_overrun = false;
			}
			return count;
		}

		result set_timing(const vehiqlabs_vci_can_timing& nominal, const vehiqlabs_vci_can_timing& data)
		{
			const result checked = timing_check(nominal);
			if (checked != vehiqlabs_VCI_OK || !is_zero(data))
				return is_zero(data) ? checked : vehiqlabs_VCI_INVALID;
			const std::scoped_lock lock{bus.guard};
			setup.nominal = nominal;
			return vehiqlabs_VCI_OK;
		}

	private:
		vehiqlabs_vci_can_event event_of(std::uint32_t kind, std::uint32_t code, const vehiqlabs_vci_can_frame* frame) const noexcept
		{
			vehiqlabs_vci_can_event event{};
			event.timestamp_ns = bus.clock;
			event.kind = kind;
			event.flags = vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP;
			event.code = code;
			if (frame != nullptr)
				event.frame = *frame;
			return event;
		}

		void push(const vehiqlabs_vci_can_event& event)
		{
			if (events.size() == queue_size)
				is_overrun = true;
			else
				events.push_back(event);
		}

		void deliver(const vehiqlabs_vci_can_frame& frame)
		{
			bus.clock += (64u + 8u * std::uint64_t{frame.length}) * 1'000'000'000u / setup.nominal.bit_rate;
			Can* const other = bus.channels.at(1 - port);
			const bool hears = other != nullptr && other->setup.nominal.bit_rate == setup.nominal.bit_rate;
			if (hears && (other->setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY) == 0) {
				other->push(event_of(vehiqlabs_VCI_EVENT_FRAME, 0, &frame));
				push(event_of(vehiqlabs_VCI_EVENT_ECHO, 0, &frame));
			}
			else {
				if (hears)
					other->push(event_of(vehiqlabs_VCI_EVENT_FAULT, vehiqlabs_VCI_FAULT_BUS, nullptr));
				if ((setup.flags & (vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT | vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR)) == 0)
					push(event_of(vehiqlabs_VCI_EVENT_FAULT, vehiqlabs_VCI_FAULT_BUS, nullptr));
				push(event_of(vehiqlabs_VCI_EVENT_FAULT, vehiqlabs_VCI_FAULT_TRANSMISSION, &frame));
				is_stopped = (setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR) != 0;
			}
			bus.changed.notify_all();
		}

		Bus& bus;
		const std::size_t port;
		vehiqlabs_vci_can_setup setup;
		std::deque<vehiqlabs_vci_can_event> events;
		bool is_woken = false;
		bool is_stopped = false;
		bool is_overrun = false;
	};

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
			bus.is_device_open[port] = false;
		}

		result can_check(const vehiqlabs_vci_can_setup& setup) const noexcept
		{
			return setup_check(setup);
		}

		opening<Can> can_open(const vehiqlabs_vci_can_setup& setup, vehiqlabs_vci_channel_info& info)
		{
			const result checked = setup_check(setup);
			if (checked != vehiqlabs_VCI_OK)
				return std::unexpected{checked};
			const std::scoped_lock lock{bus.guard};
			if (bus.channels.at(port) != nullptr)
				return std::unexpected{vehiqlabs_VCI_CONFLICT};
			auto channel = std::make_unique<Can>(bus, port, setup);
			bus.channels.at(port) = channel.get();
			info.flags = vehiqlabs_VCI_CHANNEL_FLAG_ECHO;
			info.time_source = vehiqlabs_VCI_TIME_HARDWARE;
			info.time_resolution_ns = 1000;
			return channel;
		}

	private:
		Bus& bus;
		const std::size_t port;
	};

	class Instance {
	public:
		static constexpr std::uint64_t capabilities = vehiqlabs_VCI_CAP_CAN | vehiqlabs_VCI_CAP_CAN_RETIME;

		static opening<Instance> open(const vehiqlabs_vci_host&, std::string_view)
		{
			return std::make_unique<Instance>();
		}

		static std::array<vehiqlabs_vci_module_type, 1> module_types() noexcept
		{
			std::array<vehiqlabs_vci_module_type, 1> types{};
			types[0].capabilities = capabilities;
			module_type_name.write(types[0].name);
			text{"Example"}.write(types[0].vendor);
			return types;
		}

		static answer<std::array<vehiqlabs_vci_route, 1>> module_routes(std::uint32_t type) noexcept
		{
			if (type != 0)
				return std::unexpected{vehiqlabs_VCI_INVALID};
			std::array<vehiqlabs_vci_route, 1> routes{};
			routes[0].bus = vehiqlabs_VCI_BUS_CAN_HIGH_SPEED;
			routes[0].connector = vehiqlabs_VCI_CONNECTOR_VEHICLE;
			routes[0].pin_count = 2;
			routes[0].lowest_rate = lowest_rate;
			routes[0].highest_rate = highest_rate;
			routes[0].pins[0] = {.role = vehiqlabs_VCI_PIN_CAN_HIGH, .pin = pin_high, .reserved = {}};
			routes[0].pins[1] = {.role = vehiqlabs_VCI_PIN_CAN_LOW, .pin = pin_low, .reserved = {}};
			return routes;
		}

		static std::array<vehiqlabs_vci_device_entry, 2> devices() noexcept
		{
			constexpr std::array names{text{"loop-a"}, text{"loop-b"}};
			std::array<vehiqlabs_vci_device_entry, 2> entries{};
			for (std::size_t index = 0; index < entries.size(); ++index) {
				entries.at(index).key = index + 1;
				entries.at(index).flags = vehiqlabs_VCI_DEVICE_FLAG_AVAILABLE;
				module_type_name.write(entries.at(index).module_type);
				names.at(index).write(entries.at(index).name);
			}
			return entries;
		}

		opening<Device> device_open(std::uint64_t key, vehiqlabs_vci_device_info& info)
		{
			if (key < 1 || key > 2)
				return std::unexpected{vehiqlabs_VCI_INVALID};
			const std::size_t port = key - 1;
			const std::scoped_lock lock{bus.guard};
			if (bus.is_device_open.at(port))
				return std::unexpected{vehiqlabs_VCI_IN_USE};
			auto device = std::make_unique<Device>(bus, port);
			bus.is_device_open.at(port) = true;
			constexpr vehiqlabs_vci_release release{.major = 1, .minor = 0, .patch = 0, .year = 2026, .month = 11, .day = 30, .reserved = {}};
			info.hardware = release;
			info.firmware = release;
			text{"Example loopback"}.write(info.hardware_name);
			text{"Example firmware"}.write(info.firmware_name);
			return device;
		}

	private:
		Bus bus;
	};
}

vehiqlabs_VCI_ENTRY(vehiqlabs_vci_cpp_sample_entry)
{
	return vehiqlabs::vci::enter<Instance>(host, table);
}
