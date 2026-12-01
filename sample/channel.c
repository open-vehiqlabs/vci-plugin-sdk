#include "example_vci.h"

#include <stddef.h>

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
	const uint32_t other = channel->device == &example_instance.devices[0] ? 1u : 0u;
	return &example_instance.devices[other].channels[channel->controller];
}

int32_t example_claim(struct vehiqlabs_vci_channel* channel)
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

int example_push(struct vehiqlabs_vci_channel* channel, const example_event* event)
{
	if (channel->count == EXAMPLE_QUEUE) {
		channel->is_overrun = 1;
		return 0;
	}
	channel->events[(channel->head + channel->count) % EXAMPLE_QUEUE] = *event;
	++channel->count;
	return 1;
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

static int32_t vehiqlabs_VCI_CALL channel_flush(vehiqlabs_vci_channel* channel)
{
	(void)channel;
	return vehiqlabs_VCI_OK;
}

void example_fill_channels(vehiqlabs_vci_table* table)
{
	table->channel_close = channel_close;
	table->channel_wait = channel_wait;
	table->channel_wake = channel_wake;
	table->channel_flush = channel_flush;
}
