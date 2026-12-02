#include "example_vci.h"

#include <string.h>

int example_is_zero(const void* bytes, uint32_t size)
{
	const uint8_t* const begin = bytes;
	for (uint32_t index = 0; index < size; ++index)
		if (begin[index] != 0)
			return 0;
	return 1;
}

struct vehiqlabs_vci_channel* example_peer(const struct vehiqlabs_vci_channel* channel)
{
	struct vehiqlabs_vci_instance* const instance = channel->device->instance;
	struct vehiqlabs_vci_device* const other = channel->device == &instance->devices[0] ? &instance->devices[1] : &instance->devices[0];
	return &other->channels[channel->controller];
}

int32_t example_open_channel(struct vehiqlabs_vci_channel* channel)
{
	if (channel->is_open)
		return vehiqlabs_VCI_CONFLICT;
	channel->is_open = 1;
	channel->is_woken = 0;
	channel->is_stopped = 0;
	channel->is_overrun = 0;
	channel->head = 0;
	channel->count = 0;
	return vehiqlabs_VCI_OK;
}

void example_describe(vehiqlabs_vci_channel_info* info, uint32_t flags)
{
	memset(info, 0, sizeof *info);
	info->flags = flags;
	info->time_source = vehiqlabs_VCI_TIME_HARDWARE;
	info->time_resolution_ns = EXAMPLE_TIME_RESOLUTION_NS;
	info->delivery_latency_ns = EXAMPLE_DELIVERY_LATENCY_NS;
}

example_event example_fault(const struct vehiqlabs_vci_channel* channel, uint32_t code, uint32_t driver_status)
{
	const uint64_t timestamp_ns = channel->device->instance->clock_ns;
	example_event event;
	memset(&event, 0, sizeof event);
	if (channel->controller == EXAMPLE_CAN_CONTROLLER) {
		event.can.timestamp_ns = timestamp_ns;
		event.can.kind = vehiqlabs_VCI_EVENT_FAULT;
		event.can.flags = vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP;
		event.can.code = code;
		event.can.driver_status = driver_status;
	}
	else {
		event.uart.timestamp_ns = timestamp_ns;
		event.uart.kind = vehiqlabs_VCI_EVENT_FAULT;
		event.uart.flags = vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP;
		event.uart.code = code;
		event.uart.driver_status = driver_status;
	}
	return event;
}

int example_push(struct vehiqlabs_vci_channel* channel, const example_event* event)
{
	if (channel->count == EXAMPLE_QUEUE_CAPACITY) {
		channel->is_overrun = 1;
		return 0;
	}
	channel->events[(channel->head + channel->count) % EXAMPLE_QUEUE_CAPACITY] = *event;
	++channel->count;
	return 1;
}

int example_pop(struct vehiqlabs_vci_channel* channel, example_event* event)
{
	if (channel->count > 0) {
		*event = channel->events[channel->head];
		channel->head = (channel->head + 1u) % EXAMPLE_QUEUE_CAPACITY;
		--channel->count;
		return 1;
	}
	if (channel->is_overrun) {
		*event = example_fault(channel, vehiqlabs_VCI_FAULT_BUS, EXAMPLE_OVERRUN_STATUS);
		channel->is_overrun = 0;
		return 1;
	}
	return 0;
}

void example_close_channel(struct vehiqlabs_vci_channel* channel)
{
	channel->is_open = 0;
	channel->count = 0;
	channel->is_overrun = 0;
	example_notify();
}

static int32_t vehiqlabs_VCI_CALL channel_close(vehiqlabs_vci_channel* channel)
{
	example_lock();
	example_close_channel(channel);
	example_unlock();
	return vehiqlabs_VCI_OK;
}

static int32_t vehiqlabs_VCI_CALL channel_wait(vehiqlabs_vci_channel* channel, uint64_t timeout_ns)
{
	example_lock();
	if (channel->count == 0 && !channel->is_overrun && !channel->is_woken && timeout_ns > 0)
		example_wait(timeout_ns);
	channel->is_woken = 0;
	example_unlock();
	return vehiqlabs_VCI_OK;
}

static void vehiqlabs_VCI_CALL channel_wake(vehiqlabs_vci_channel* channel)
{
	example_lock();
	channel->is_woken = 1;
	example_notify();
	example_unlock();
}

void example_fill_channels(vehiqlabs_vci_table* table)
{
	table->channel_close = channel_close;
	table->channel_wait = channel_wait;
	table->channel_wake = channel_wake;
}
