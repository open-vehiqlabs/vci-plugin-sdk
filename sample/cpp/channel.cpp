#include "example_cpp_vci.hpp"

namespace example {
	void describe(vehiqlabs_vci_channel_info& info, std::uint32_t flags) noexcept
	{
		info = {};
		info.flags = flags;
		info.time_source = vehiqlabs_VCI_TIME_HARDWARE;
		info.time_resolution_ns = EXAMPLE_TIME_RESOLUTION_NS;
		info.delivery_latency_ns = EXAMPLE_DELIVERY_LATENCY_NS;
	}

	Can::Can(Bus& shared, std::size_t own_port, const vehiqlabs_vci_can_setup& opened) noexcept
		: bus{shared}, port{own_port}, setup{opened}, queue{shared.guard, shared.changed, EXAMPLE_QUEUE_CAPACITY}
	{
	}

	result Can::close()
	{
		const std::scoped_lock lock{bus.guard};
		bus.channels.at(port) = nullptr;
		bus.changed.notify_all();
		return vehiqlabs_VCI_OK;
	}

	Can* Can::peer() const noexcept
	{
		return bus.channels[(port + 1) % EXAMPLE_DEVICE_COUNT];
	}

	vehiqlabs_vci_can_event Can::fault(std::uint32_t code, std::uint32_t driver_status) const noexcept
	{
		vehiqlabs_vci_can_event event{};
		event.timestamp_ns = bus.clock_ns;
		event.kind = vehiqlabs_VCI_EVENT_FAULT;
		event.flags = vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP;
		event.code = code;
		event.driver_status = driver_status;
		return event;
	}

	result Can::wait(std::uint64_t timeout_ns)
	{
		queue.wait(timeout_ns, EXAMPLE_LONGEST_WAIT_NS);
		return vehiqlabs_VCI_OK;
	}

	void Can::wake()
	{
		queue.wake();
	}

	void Can::lose()
	{
		queue.push(fault(vehiqlabs_VCI_FAULT_LOST, 0));
	}

	void Bus::unplug()
	{
		is_unplugged = true;
		for (Can* const channel : channels)
			if (channel != nullptr)
				channel->lose();
	}
}
