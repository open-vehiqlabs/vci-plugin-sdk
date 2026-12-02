#include "example_cpp_vci.hpp"

namespace example {
	namespace {
		constexpr can_rates rates{.lowest = EXAMPLE_CAN_LOWEST_RATE, .highest = EXAMPLE_CAN_HIGHEST_RATE, .data_highest = EXAMPLE_CAN_DATA_HIGHEST_RATE};

		bool is_routed(const vehiqlabs_vci_can_setup& setup) noexcept
		{
			return setup.bus == vehiqlabs_VCI_BUS_CAN_HIGH_SPEED && setup.connector == vehiqlabs_VCI_CONNECTOR_VEHICLE &&
				   setup.pin_high == EXAMPLE_CAN_HIGH_PIN && setup.pin_low == EXAMPLE_CAN_LOW_PIN;
		}

		result setup_check(const vehiqlabs_vci_can_setup& setup) noexcept
		{
			if (!has_valid_fields(setup) || !is_routed(setup))
				return vehiqlabs_VCI_INVALID;
			const result timings = timings_check(setup.flags, setup.nominal, setup.data, rates);
			if (timings != vehiqlabs_VCI_OK)
				return timings;
			return (setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_FD) != 0 ? vehiqlabs_VCI_UNSUPPORTED : vehiqlabs_VCI_OK;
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
			other->queue.push(frame_event(vehiqlabs_VCI_EVENT_FRAME, 0, frame));
			queue.push(frame_event(vehiqlabs_VCI_EVENT_ECHO, 0, frame));
		}
		else {
			if (hears)
				other->queue.push(fault(vehiqlabs_VCI_FAULT_BUS, 0));
			if ((setup.flags & (vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT | vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR)) == 0)
				queue.push(fault(vehiqlabs_VCI_FAULT_BUS, 0));
			queue.push(frame_event(vehiqlabs_VCI_EVENT_FAULT, vehiqlabs_VCI_FAULT_TRANSMISSION, frame));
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
		if (!queue.has_room(EXAMPLE_OWN_EVENTS_PER_FRAME))
			return vehiqlabs_VCI_BUSY;
		deliver(frame);
		return vehiqlabs_VCI_OK;
	}

	answer<std::size_t> Can::receive(std::span<vehiqlabs_vci_can_event> events)
	{
		const std::scoped_lock lock{bus.guard};
		return queue.take(events, fault(vehiqlabs_VCI_FAULT_BUS, EXAMPLE_OVERRUN_STATUS));
	}

	result Can::set_timing(const vehiqlabs_vci_can_timing& nominal, const vehiqlabs_vci_can_timing& data)
	{
		const result checked = timings_check(setup.flags, nominal, data, rates);
		if (checked != vehiqlabs_VCI_OK)
			return checked;
		const std::scoped_lock lock{bus.guard};
		if (bus.is_unplugged)
			return vehiqlabs_VCI_LOST;
		setup.nominal = nominal;
		return vehiqlabs_VCI_OK;
	}
}
