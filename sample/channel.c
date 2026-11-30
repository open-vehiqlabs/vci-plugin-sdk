#include "sample.h"

#include <stddef.h>

int sample_is_zero(const void* bytes, uint32_t size)
{
	const uint8_t* const begin = bytes;
	for (uint32_t index = 0; index < size; ++index)
		if (begin[index] != 0)
			return 0;
	return 1;
}

struct vehiqlabs_vci_channel* sample_peer(const struct vehiqlabs_vci_channel* channel)
{
	const uint32_t other = channel->device == &sample_instance.devices[0] ? 1u : 0u;
	return &sample_instance.devices[other].channels[channel->controller];
}

int32_t sample_claim(struct vehiqlabs_vci_channel* channel)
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

int sample_push(struct vehiqlabs_vci_channel* channel, const sample_event* event)
{
	if (channel->count == SAMPLE_QUEUE) {
		channel->is_overrun = 1;
		return 0;
	}
	channel->events[(channel->head + channel->count) % SAMPLE_QUEUE] = *event;
	++channel->count;
	return 1;
}

void sample_close_channel(struct vehiqlabs_vci_channel* channel)
{
	channel->is_open = 0;
	channel->count = 0;
	channel->is_overrun = 0;
	sample_notify();
}

static int32_t vehiqlabs_VCI_CALL channel_close(vehiqlabs_vci_channel* channel)
{
	sample_lock();
	sample_close_channel(channel);
	sample_unlock();
	return vehiqlabs_VCI_OK;
}

static int32_t vehiqlabs_VCI_CALL channel_wait(vehiqlabs_vci_channel* channel, uint64_t timeout_ns)
{
	sample_lock();
	if (channel->count == 0 && !channel->is_overrun && !channel->is_woken && timeout_ns > 0)
		sample_wait(timeout_ns);
	channel->is_woken = 0;
	sample_unlock();
	return vehiqlabs_VCI_OK;
}

static void vehiqlabs_VCI_CALL channel_wake(vehiqlabs_vci_channel* channel)
{
	sample_lock();
	channel->is_woken = 1;
	sample_notify();
	sample_unlock();
}

static int32_t vehiqlabs_VCI_CALL channel_flush(vehiqlabs_vci_channel* channel)
{
	(void)channel;
	return vehiqlabs_VCI_OK;
}

void sample_fill_channels(vehiqlabs_vci_table* table)
{
	table->channel_close = channel_close;
	table->channel_wait = channel_wait;
	table->channel_wake = channel_wake;
	table->channel_flush = channel_flush;
}
