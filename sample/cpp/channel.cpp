#include "example_cpp_vci.hpp"

#include <chrono>

namespace example {
	void describe(vehiqlabs_vci_channel_info& info, std::uint32_t flags) noexcept
	{
		info = {};
		info.flags = flags;
		info.time_source = vehiqlabs_VCI_TIME_HARDWARE;
		info.time_resolution_ns = EXAMPLE_TIME_RESOLUTION_NS;
		info.delivery_latency_ns = EXAMPLE_DELIVERY_LATENCY_NS;
	}

	Can::Can(Bus& shared, std::size_t own_port, const vehiqlabs_vci_can_setup& opened) noexcept : bus{shared}, port{own_port}, setup{opened}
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

	void Can::push(const vehiqlabs_vci_can_event& event)
	{
		if (queue.size() == EXAMPLE_QUEUE_CAPACITY)
			is_overrun = true;
		else
			queue.push_back(event);
	}

	std::optional<vehiqlabs_vci_can_event> Can::pop()
	{
		if (!queue.empty()) {
			const vehiqlabs_vci_can_event event = queue.front();
			queue.pop_front();
			return event;
		}
		if (is_overrun) {
			is_overrun = false;
			return fault(vehiqlabs_VCI_FAULT_BUS, EXAMPLE_OVERRUN_STATUS);
		}
		return std::nullopt;
	}

	result Can::wait(std::uint64_t timeout_ns)
	{
		std::unique_lock lock{bus.guard};
		const auto is_ready = [this] { return !queue.empty() || is_overrun || is_woken; };
		const std::chrono::nanoseconds limit{static_cast<std::chrono::nanoseconds::rep>(std::min(timeout_ns, EXAMPLE_LONGEST_WAIT_NS))};
		if (timeout_ns > 0)
			(void)bus.changed.wait_for(lock, limit, is_ready);
		is_woken = false;
		return vehiqlabs_VCI_OK;
	}

	void Can::wake()
	{
		const std::scoped_lock lock{bus.guard};
		is_woken = true;
		bus.changed.notify_all();
	}

	void Can::lose()
	{
		push(fault(vehiqlabs_VCI_FAULT_LOST, 0));
	}

	void Bus::unplug()
	{
		is_unplugged = true;
		for (Can* const channel : channels)
			if (channel != nullptr)
				channel->lose();
	}
}
