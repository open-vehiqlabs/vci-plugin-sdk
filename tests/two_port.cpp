#include "two_port.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>

namespace two_port {
	namespace {
		constexpr std::array<std::uint32_t, 7> fd_lengths{12, 16, 20, 24, 32, 48, 64};
		constexpr std::size_t queue_capacity = 64;
		constexpr std::size_t own_events_per_frame = 2;
		constexpr std::uint64_t ns_per_second = 1'000'000'000;
		constexpr std::uint64_t longest_wait_ns = 86'400'000'000'000;

		bool is_zero(std::span<const std::uint32_t> words)
		{
			return std::ranges::all_of(words, [](std::uint32_t word) { return word == 0; });
		}

		bool is_timing(const vehiqlabs_vci_can_timing& timing)
		{
			return timing.bit_rate != 0 && timing.sample_point >= 1 && timing.sample_point <= 999 && timing.jump_width >= 1 && timing.jump_width <= 999 &&
				   (timing.samples == 1 || timing.samples == 3) && is_zero(timing.reserved);
		}

		std::optional<std::size_t> port_of(const vehiqlabs_vci_can_setup& setup)
		{
			if (setup.bus != vehiqlabs_VCI_BUS_CAN_HIGH_SPEED || setup.connector != vehiqlabs_VCI_CONNECTOR_VEHICLE)
				return std::nullopt;
			for (std::size_t port = 0; port < port_count; ++port)
				if (setup.pin_high == pins_of.at(port)[0] && setup.pin_low == pins_of.at(port)[1])
					return port;
			return std::nullopt;
		}

		result check(const vehiqlabs_vci_can_setup& setup)
		{
			constexpr std::uint32_t known = vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY | vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR |
											vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT | vehiqlabs_VCI_CAN_SETUP_FLAG_FD;
			const bool is_fd = (setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_FD) != 0;
			const bool is_compensation =
				setup.delay_compensation == vehiqlabs_VCI_CAN_DELAY_COMPENSATION_OFF
					? setup.delay_offset_ns == 0
					: setup.delay_compensation <= vehiqlabs_VCI_CAN_DELAY_COMPENSATION_FIXED && is_fd && setup.delay_offset_ns != 0;
			const bool is_termination =
				setup.termination >= vehiqlabs_VCI_CAN_TERMINATION_NONE && setup.termination <= vehiqlabs_VCI_CAN_TERMINATION_120_OHM;
			const bool is_data = is_fd ? is_timing(setup.data)
									   : setup.data.bit_rate == 0 && setup.data.sample_point == 0 && setup.data.jump_width == 0 &&
											 setup.data.samples == 0 && is_zero(setup.data.reserved);
			if ((setup.flags & ~known) != 0 || !is_zero(setup.reserved) || !is_termination || !is_compensation || !port_of(setup) ||
				!is_timing(setup.nominal) || !is_data)
				return vehiqlabs_VCI_INVALID;
			const bool is_rate = std::ranges::find(rates, setup.nominal.bit_rate) != rates.end();
			const bool is_switched = setup.termination == vehiqlabs_VCI_CAN_TERMINATION_NONE || setup.termination == vehiqlabs_VCI_CAN_TERMINATION_120_OHM;
			return is_fd || !is_rate || !is_switched ? vehiqlabs_VCI_UNSUPPORTED : vehiqlabs_VCI_OK;
		}

		result check(const vehiqlabs_vci_can_frame& frame)
		{
			constexpr std::uint32_t known =
				vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED | vehiqlabs_VCI_CAN_FRAME_FLAG_FD | vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH;
			const bool is_fd = (frame.flags & vehiqlabs_VCI_CAN_FRAME_FLAG_FD) != 0;
			const std::uint32_t highest_id = (frame.flags & vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED) != 0 ? 0x1FFFFFFF : 0x7FF;
			const bool is_length = frame.length <= 8 || (is_fd && std::ranges::find(fd_lengths, frame.length) != fd_lengths.end());
			if ((frame.flags & ~known) != 0 || frame.reserved != 0 || frame.id > highest_id || !is_length ||
				(!is_fd && (frame.flags & vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH) != 0) ||
				!std::ranges::all_of(std::span{frame.data}.subspan(frame.length), [](std::uint8_t byte) { return byte == 0; }))
				return vehiqlabs_VCI_INVALID;
			return is_fd ? vehiqlabs_VCI_UNSUPPORTED : vehiqlabs_VCI_OK;
		}
	}

	Can::Can(Hardware& shared, std::size_t own_port, const vehiqlabs_vci_can_setup& opened) noexcept : hardware{shared}, port{own_port}, setup{opened}
	{
	}

	result Can::close()
	{
		const std::scoped_lock lock{hardware.guard};
		hardware.ports.at(port) = nullptr;
		return vehiqlabs_VCI_OK;
	}

	void Can::push(std::uint32_t kind, std::uint32_t code, const vehiqlabs_vci_can_frame* frame)
	{
		vehiqlabs_vci_can_event event{};
		event.timestamp_ns = hardware.clock_ns;
		event.kind = kind;
		event.flags = vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP;
		event.code = code;
		if (frame != nullptr)
			event.frame = *frame;
		queue.push_back(event);
	}

	void Can::deliver(const vehiqlabs_vci_can_frame& frame)
	{
		hardware.clock_ns += (64 + 8 * std::uint64_t{frame.length}) * ns_per_second / setup.nominal.bit_rate;
		Can* const other = hardware.ports.at((port + 1) % port_count);
		const bool hears = other != nullptr && other->setup.nominal.bit_rate == setup.nominal.bit_rate && other->queue.size() < queue_capacity;
		if (hears && (other->setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY) == 0) {
			other->push(vehiqlabs_VCI_EVENT_FRAME, 0, &frame);
			push(vehiqlabs_VCI_EVENT_ECHO, 0, &frame);
		}
		else {
			if ((setup.flags & (vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT | vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR)) == 0)
				push(vehiqlabs_VCI_EVENT_FAULT, vehiqlabs_VCI_FAULT_BUS, nullptr);
			push(vehiqlabs_VCI_EVENT_FAULT, vehiqlabs_VCI_FAULT_TRANSMISSION, &frame);
			is_stopped = (setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR) != 0;
		}
		hardware.changed.notify_all();
	}

	result Can::transmit(const vehiqlabs_vci_can_frame& frame, std::uint32_t&)
	{
		if ((setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY) != 0)
			return vehiqlabs_VCI_INVALID;
		const result checked = check(frame);
		if (checked != vehiqlabs_VCI_OK)
			return checked;
		const std::scoped_lock lock{hardware.guard};
		if (is_stopped)
			return vehiqlabs_VCI_IO;
		if (queue.size() + own_events_per_frame > queue_capacity)
			return vehiqlabs_VCI_BUSY;
		deliver(frame);
		return vehiqlabs_VCI_OK;
	}

	answer<std::size_t> Can::receive(std::span<vehiqlabs_vci_can_event> events)
	{
		const std::scoped_lock lock{hardware.guard};
		const std::size_t count = std::min(events.size(), queue.size());
		std::ranges::copy(queue.begin(), queue.begin() + static_cast<std::ptrdiff_t>(count), events.begin());
		queue.erase(queue.begin(), queue.begin() + static_cast<std::ptrdiff_t>(count));
		return count;
	}

	result Can::wait(std::uint64_t timeout_ns)
	{
		std::unique_lock lock{hardware.guard};
		const std::chrono::nanoseconds limit{static_cast<std::chrono::nanoseconds::rep>(std::min(timeout_ns, longest_wait_ns))};
		(void)hardware.changed.wait_for(lock, limit, [this] { return !queue.empty() || is_woken; });
		is_woken = false;
		return vehiqlabs_VCI_OK;
	}

	void Can::wake()
	{
		const std::scoped_lock lock{hardware.guard};
		is_woken = true;
		hardware.changed.notify_all();
	}

	Device::Device(Hardware& shared) noexcept : hardware{shared}
	{
	}

	result Device::close()
	{
		const std::scoped_lock lock{hardware.guard};
		hardware.is_device_open = false;
		return vehiqlabs_VCI_OK;
	}

	result Device::can_check(const vehiqlabs_vci_can_setup& setup) const
	{
		return check(setup);
	}

	opening<Can> Device::can_open(const vehiqlabs_vci_can_setup& setup, vehiqlabs_vci_channel_info& info)
	{
		const result checked = check(setup);
		if (checked != vehiqlabs_VCI_OK)
			return std::unexpected{checked};
		const std::size_t port = *port_of(setup);
		const std::scoped_lock lock{hardware.guard};
		if (hardware.ports.at(port) != nullptr)
			return std::unexpected{vehiqlabs_VCI_CONFLICT};
		auto channel = std::make_unique<Can>(hardware, port, setup);
		hardware.ports.at(port) = channel.get();
		info.flags = vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO;
		info.time_source = vehiqlabs_VCI_TIME_HARDWARE;
		info.time_resolution_ns = 1;
		return channel;
	}
}
