#include "example_vci.h"

#include <stddef.h>
#include <string.h>

#define EXAMPLE_OWN_EVENTS_PER_FRAME 2u

static const uint32_t fd_lengths[] = {12, 16, 20, 24, 32, 48, 64};

static int is_frame_length(uint32_t length, int is_fd)
{
	if (length <= 8)
		return 1;
	if (!is_fd)
		return 0;
	for (size_t index = 0; index < sizeof fd_lengths / sizeof fd_lengths[0]; ++index)
		if (length == fd_lengths[index])
			return 1;
	return 0;
}

static int32_t timing_check(const vehiqlabs_vci_can_timing* timing, uint32_t lowest, uint32_t highest)
{
	if (timing->bit_rate == 0 || timing->sample_point == 0 || timing->sample_point >= 1000 || timing->jump_width == 0 || timing->jump_width >= 1000 ||
		(timing->samples != 1 && timing->samples != 3) || !example_is_zero(timing->reserved, sizeof timing->reserved))
		return vehiqlabs_VCI_INVALID;
	return timing->bit_rate < lowest || timing->bit_rate > highest ? vehiqlabs_VCI_UNSUPPORTED : vehiqlabs_VCI_OK;
}

static int32_t data_check(uint32_t setup_flags, const vehiqlabs_vci_can_timing* data, uint32_t nominal_rate)
{
	if ((setup_flags & vehiqlabs_VCI_CAN_SETUP_FLAG_FD) != 0)
		return timing_check(data, nominal_rate, EXAMPLE_CAN_DATA_HIGHEST_RATE);
	return example_is_zero(data, sizeof *data) ? vehiqlabs_VCI_OK : vehiqlabs_VCI_INVALID;
}

static int32_t timings_check(uint32_t setup_flags, const vehiqlabs_vci_can_timing* nominal, const vehiqlabs_vci_can_timing* data)
{
	const int32_t nominal_result = timing_check(nominal, EXAMPLE_CAN_LOWEST_RATE, EXAMPLE_CAN_HIGHEST_RATE);
	const int32_t data_result = data_check(setup_flags, data, nominal->bit_rate);
	if (nominal_result == vehiqlabs_VCI_INVALID || data_result == vehiqlabs_VCI_INVALID)
		return vehiqlabs_VCI_INVALID;
	return nominal_result != vehiqlabs_VCI_OK ? nominal_result : data_result;
}

static int is_termination_valid(uint32_t termination)
{
	return termination >= vehiqlabs_VCI_CAN_TERMINATION_NONE && termination <= vehiqlabs_VCI_CAN_TERMINATION_120_OHM;
}

static int is_compensation_valid(const vehiqlabs_vci_can_setup* setup)
{
	if (setup->delay_compensation == vehiqlabs_VCI_CAN_DELAY_COMPENSATION_OFF)
		return setup->delay_offset_ns == 0;
	return setup->delay_compensation <= vehiqlabs_VCI_CAN_DELAY_COMPENSATION_FIXED && (setup->flags & vehiqlabs_VCI_CAN_SETUP_FLAG_FD) != 0 &&
		   setup->delay_offset_ns != 0;
}

static int32_t vehiqlabs_VCI_CALL can_check(vehiqlabs_vci_device* device, const vehiqlabs_vci_can_setup* setup)
{
	(void)device;
	const uint32_t known = vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY | vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR |
						   vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT | vehiqlabs_VCI_CAN_SETUP_FLAG_FD;
	if ((setup->flags & ~known) != 0 || !example_is_zero(setup->reserved, sizeof setup->reserved) || !is_termination_valid(setup->termination) ||
		!is_compensation_valid(setup) || !example_is_routed(EXAMPLE_CAN_CONTROLLER, setup->bus, setup->connector, setup->pin_high, setup->pin_low))
		return vehiqlabs_VCI_INVALID;
	return timings_check(setup->flags, &setup->nominal, &setup->data);
}

static int32_t vehiqlabs_VCI_CALL can_open(vehiqlabs_vci_device* device, const vehiqlabs_vci_can_setup* setup, vehiqlabs_vci_channel** channel,
										   vehiqlabs_vci_channel_info* info)
{
	const int32_t checked = can_check(device, setup);
	if (checked != vehiqlabs_VCI_OK)
		return checked;
	example_lock();
	struct vehiqlabs_vci_channel* const own = &device->channels[EXAMPLE_CAN_CONTROLLER];
	const int32_t result = example_open_channel(own);
	if (result == vehiqlabs_VCI_OK) {
		own->can = *setup;
		*channel = own;
		const int is_fd = (setup->flags & vehiqlabs_VCI_CAN_SETUP_FLAG_FD) != 0;
		example_describe(info, vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO | (is_fd ? vehiqlabs_VCI_CAN_CHANNEL_INFO_FLAG_FD : 0u));
	}
	example_unlock();
	return result;
}

static int32_t frame_check(const struct vehiqlabs_vci_channel* channel, const vehiqlabs_vci_can_frame* frame)
{
	const uint32_t known = vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED | vehiqlabs_VCI_CAN_FRAME_FLAG_FD | vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH;
	const int is_fd = (frame->flags & vehiqlabs_VCI_CAN_FRAME_FLAG_FD) != 0;
	const uint32_t highest_id = (frame->flags & vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED) != 0 ? 0x1FFFFFFFu : 0x7FFu;
	if ((frame->flags & ~known) != 0 || frame->reserved != 0 || frame->id > highest_id || !is_frame_length(frame->length, is_fd) ||
		(!is_fd && (frame->flags & vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH) != 0) ||
		!example_is_zero(frame->data + frame->length, vehiqlabs_VCI_CAN_FRAME_CAPACITY - frame->length))
		return vehiqlabs_VCI_INVALID;
	return is_fd && (channel->can.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_FD) == 0 ? vehiqlabs_VCI_UNSUPPORTED : vehiqlabs_VCI_OK;
}

static example_event frame_event(const struct vehiqlabs_vci_channel* channel, uint32_t kind, uint32_t code, const vehiqlabs_vci_can_frame* frame)
{
	example_event event;
	memset(&event, 0, sizeof event);
	event.can.timestamp_ns = channel->device->instance->clock_ns;
	event.can.kind = kind;
	event.can.flags = vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP;
	event.can.code = code;
	event.can.frame = *frame;
	return event;
}

static void deliver(struct vehiqlabs_vci_channel* sender, const vehiqlabs_vci_can_frame* frame)
{
	const uint64_t bits = 64u + 8u * frame->length;
	sender->device->instance->clock_ns += bits * EXAMPLE_NS_PER_SECOND / sender->can.nominal.bit_rate;
	struct vehiqlabs_vci_channel* const other = example_peer(sender);
	const int hears = other->is_open && other->can.pin_high == sender->can.pin_high && other->can.nominal.bit_rate == sender->can.nominal.bit_rate;
	const int acknowledges = hears && (other->can.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY) == 0;
	if (acknowledges) {
		const example_event received = frame_event(other, vehiqlabs_VCI_EVENT_FRAME, 0, frame);
		const example_event echo = frame_event(sender, vehiqlabs_VCI_EVENT_ECHO, 0, frame);
		(void)example_push(other, &received);
		(void)example_push(sender, &echo);
	}
	else {
		const example_event heard_error = example_fault(other, vehiqlabs_VCI_FAULT_BUS, 0);
		const example_event own_error = example_fault(sender, vehiqlabs_VCI_FAULT_BUS, 0);
		const example_event given_up = frame_event(sender, vehiqlabs_VCI_EVENT_FAULT, vehiqlabs_VCI_FAULT_TRANSMISSION, frame);
		if (hears)
			(void)example_push(other, &heard_error);
		if ((sender->can.flags & (vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT | vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR)) == 0)
			(void)example_push(sender, &own_error);
		(void)example_push(sender, &given_up);
		sender->is_stopped = (sender->can.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR) != 0;
	}
	example_notify();
}

static int32_t vehiqlabs_VCI_CALL can_transmit(vehiqlabs_vci_channel* channel, const vehiqlabs_vci_can_frame* frame, uint32_t* driver_status)
{
	*driver_status = 0;
	if ((channel->can.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY) != 0)
		return vehiqlabs_VCI_INVALID;
	const int32_t checked = frame_check(channel, frame);
	if (checked != vehiqlabs_VCI_OK)
		return checked;
	example_lock();
	int32_t result = vehiqlabs_VCI_OK;
	if (channel->is_stopped)
		result = vehiqlabs_VCI_IO;
	else if (channel->count + EXAMPLE_OWN_EVENTS_PER_FRAME > EXAMPLE_QUEUE_CAPACITY)
		result = vehiqlabs_VCI_BUSY;
	else
		deliver(channel, frame);
	example_unlock();
	return result;
}

static int32_t vehiqlabs_VCI_CALL can_receive(vehiqlabs_vci_channel* channel, vehiqlabs_vci_can_event* events, uint32_t capacity, uint32_t* count)
{
	example_lock();
	example_event event;
	uint32_t taken = 0;
	while (taken < capacity && example_pop(channel, &event))
		events[taken++] = event.can;
	*count = taken;
	example_unlock();
	return vehiqlabs_VCI_OK;
}

static int32_t vehiqlabs_VCI_CALL can_set_timing(vehiqlabs_vci_channel* channel, const vehiqlabs_vci_can_timing* nominal,
												 const vehiqlabs_vci_can_timing* data)
{
	if (!example_has(channel->device, vehiqlabs_VCI_CAP_CAN_RETIME))
		return vehiqlabs_VCI_UNSUPPORTED;
	const int32_t checked = timings_check(channel->can.flags, nominal, data);
	if (checked != vehiqlabs_VCI_OK)
		return checked;
	example_lock();
	channel->can.nominal = *nominal;
	channel->can.data = *data;
	example_unlock();
	return vehiqlabs_VCI_OK;
}

void example_fill_can(vehiqlabs_vci_table* table)
{
	table->can_check = can_check;
	table->can_open = can_open;
	table->can_transmit = can_transmit;
	table->can_receive = can_receive;
	table->can_set_timing = can_set_timing;
}
