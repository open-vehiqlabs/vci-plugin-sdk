#include "example_cpp_vci.hpp"

namespace example {
	namespace {
		constexpr std::array fd_lengths{12u, 16u, 20u, 24u, 32u, 48u, 64u};

		bool is_frame_length(std::uint32_t length, bool is_fd) noexcept
		{
			if (length <= 8)
				return true;
			return is_fd && std::ranges::find(fd_lengths, length) != fd_lengths.end();
		}

		result timing_check(const vehiqlabs_vci_can_timing& timing, std::uint32_t lowest, std::uint32_t highest) noexcept
		{
			if (timing.bit_rate == 0 || timing.sample_point == 0 || timing.sample_point >= 1000 || timing.jump_width == 0 || timing.jump_width >= 1000 ||
				(timing.samples != 1 && timing.samples != 3) || !is_zero(timing.reserved))
				return vehiqlabs_VCI_INVALID;
			return timing.bit_rate < lowest || timing.bit_rate > highest ? vehiqlabs_VCI_UNSUPPORTED : vehiqlabs_VCI_OK;
		}

		result data_check(std::uint32_t setup_flags, const vehiqlabs_vci_can_timing& data, std::uint32_t nominal_rate) noexcept
		{
			if ((setup_flags & vehiqlabs_VCI_CAN_SETUP_FLAG_FD) != 0)
				return timing_check(data, nominal_rate, EXAMPLE_CAN_DATA_HIGHEST_RATE);
			return is_zero(data) ? vehiqlabs_VCI_OK : vehiqlabs_VCI_INVALID;
		}

		result timings_check(std::uint32_t setup_flags, const vehiqlabs_vci_can_timing& nominal, const vehiqlabs_vci_can_timing& data) noexcept
		{
			const result nominal_result = timing_check(nominal, EXAMPLE_CAN_LOWEST_RATE, EXAMPLE_CAN_HIGHEST_RATE);
			const result data_result = data_check(setup_flags, data, nominal.bit_rate);
			if (nominal_result == vehiqlabs_VCI_INVALID || data_result == vehiqlabs_VCI_INVALID)
				return vehiqlabs_VCI_INVALID;
			return nominal_result != vehiqlabs_VCI_OK ? nominal_result : data_result;
		}

		bool is_termination_valid(std::uint32_t termination) noexcept
		{
			return termination >= vehiqlabs_VCI_CAN_TERMINATION_NONE && termination <= vehiqlabs_VCI_CAN_TERMINATION_120_OHM;
		}

		bool is_compensation_valid(const vehiqlabs_vci_can_setup& setup) noexcept
		{
			if (setup.delay_compensation == vehiqlabs_VCI_CAN_DELAY_COMPENSATION_OFF)
				return setup.delay_offset_ns == 0;
			return setup.delay_compensation <= vehiqlabs_VCI_CAN_DELAY_COMPENSATION_FIXED && (setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_FD) != 0 &&
				   setup.delay_offset_ns != 0;
		}

		bool is_routed(const vehiqlabs_vci_can_setup& setup) noexcept
		{
			return setup.bus == vehiqlabs_VCI_BUS_CAN_HIGH_SPEED && setup.connector == vehiqlabs_VCI_CONNECTOR_VEHICLE &&
				   setup.pin_high == EXAMPLE_CAN_HIGH_PIN && setup.pin_low == EXAMPLE_CAN_LOW_PIN;
		}

		result setup_check(const vehiqlabs_vci_can_setup& setup) noexcept
		{
			constexpr std::uint32_t known = vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY | vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR |
											vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT | vehiqlabs_VCI_CAN_SETUP_FLAG_FD;
			if ((setup.flags & ~known) != 0 || !is_zero(setup.reserved) || !is_termination_valid(setup.termination) || !is_compensation_valid(setup) ||
				!is_routed(setup))
				return vehiqlabs_VCI_INVALID;
			const result timings = timings_check(setup.flags, setup.nominal, setup.data);
			if (timings != vehiqlabs_VCI_OK)
				return timings;
			return (setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_FD) != 0 ? vehiqlabs_VCI_UNSUPPORTED : vehiqlabs_VCI_OK;
		}

		result frame_check(const vehiqlabs_vci_can_frame& frame) noexcept
		{
			constexpr std::uint32_t known =
				vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED | vehiqlabs_VCI_CAN_FRAME_FLAG_FD | vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH;
			const bool is_fd = (frame.flags & vehiqlabs_VCI_CAN_FRAME_FLAG_FD) != 0;
			const std::uint32_t highest_id = (frame.flags & vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED) != 0 ? 0x1FFFFFFFu : 0x7FFu;
			if ((frame.flags & ~known) != 0 || frame.reserved != 0 || frame.id > highest_id || !is_frame_length(frame.length, is_fd) ||
				(!is_fd && (frame.flags & vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH) != 0) ||
				!std::ranges::all_of(std::span{frame.data}.subspan(frame.length), [](std::uint8_t byte) { return byte == 0; }))
				return vehiqlabs_VCI_INVALID;
			return is_fd ? vehiqlabs_VCI_UNSUPPORTED : vehiqlabs_VCI_OK;
		}
	}

	result Device::can_check(const vehiqlabs_vci_can_setup& setup) const
	{
		const std::scoped_lock lock{bus.guard};
		return bus.is_unplugged ? vehiqlabs_VCI_LOST : setup_check(setup);
	}

	opening<Can> Device::can_open(const vehiqlabs_vci_can_setup& setup, vehiqlabs_vci_channel_info& info)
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
		describe(info, vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO);
		return channel;
	}

	vehiqlabs_vci_can_event Can::frame_event(std::uint32_t kind, std::uint32_t code, const vehiqlabs_vci_can_frame& frame) const noexcept
	{
		vehiqlabs_vci_can_event event{};
		event.timestamp_ns = bus.clock_ns;
		event.kind = kind;
		event.flags = vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP;
		event.code = code;
		event.frame = frame;
		return event;
	}

	void Can::deliver(const vehiqlabs_vci_can_frame& frame)
	{
		const std::uint64_t bits = 64u + 8u * std::uint64_t{frame.length};
		bus.clock_ns += bits * EXAMPLE_NS_PER_SECOND / setup.nominal.bit_rate;
		Can* const other = peer();
		const bool hears = other != nullptr && other->setup.nominal.bit_rate == setup.nominal.bit_rate;
		const bool acknowledges = hears && (other->setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY) == 0;
		if (acknowledges) {
			other->push(frame_event(vehiqlabs_VCI_EVENT_FRAME, 0, frame));
			push(frame_event(vehiqlabs_VCI_EVENT_ECHO, 0, frame));
		}
		else {
			if (hears)
				other->push(fault(vehiqlabs_VCI_FAULT_BUS, 0));
			if ((setup.flags & (vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT | vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR)) == 0)
				push(fault(vehiqlabs_VCI_FAULT_BUS, 0));
			push(frame_event(vehiqlabs_VCI_EVENT_FAULT, vehiqlabs_VCI_FAULT_TRANSMISSION, frame));
			is_stopped = (setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR) != 0;
		}
		if (bus.frames_until_unplug && --*bus.frames_until_unplug == 0)
			bus.unplug();
		bus.changed.notify_all();
	}

	result Can::transmit(const vehiqlabs_vci_can_frame& frame, std::uint32_t&)
	{
		if ((setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY) != 0)
			return vehiqlabs_VCI_INVALID;
		const result checked = frame_check(frame);
		if (checked != vehiqlabs_VCI_OK)
			return checked;
		const std::scoped_lock lock{bus.guard};
		if (bus.is_unplugged)
			return vehiqlabs_VCI_LOST;
		if (is_stopped)
			return vehiqlabs_VCI_IO;
		if (queue.size() + EXAMPLE_OWN_EVENTS_PER_FRAME > EXAMPLE_QUEUE_CAPACITY)
			return vehiqlabs_VCI_BUSY;
		deliver(frame);
		return vehiqlabs_VCI_OK;
	}

	answer<std::size_t> Can::receive(std::span<vehiqlabs_vci_can_event> events)
	{
		const std::scoped_lock lock{bus.guard};
		std::size_t count = 0;
		while (count < events.size()) {
			const std::optional<vehiqlabs_vci_can_event> event = pop();
			if (!event)
				break;
			events[count++] = *event;
		}
		return count;
	}

	result Can::set_timing(const vehiqlabs_vci_can_timing& nominal, const vehiqlabs_vci_can_timing& data)
	{
		const result checked = timings_check(setup.flags, nominal, data);
		if (checked != vehiqlabs_VCI_OK)
			return checked;
		const std::scoped_lock lock{bus.guard};
		if (bus.is_unplugged)
			return vehiqlabs_VCI_LOST;
		setup.nominal = nominal;
		return vehiqlabs_VCI_OK;
	}
}
