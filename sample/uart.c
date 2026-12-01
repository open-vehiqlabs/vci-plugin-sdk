#include "example_vci.h"

#include <string.h>

#define EXAMPLE_FIVE_BAUD_BYTE_NS UINT64_C(2000000000)

static int32_t vehiqlabs_VCI_CALL uart_check(vehiqlabs_vci_device* device, const vehiqlabs_vci_uart_setup* setup)
{
	(void)device;
	if (!example_is_routed(setup->bus, setup->connector, setup->pin_primary, setup->pin_secondary) || setup->flags != 0 ||
		!example_is_zero(setup->reserved, sizeof setup->reserved))
		return vehiqlabs_VCI_INVALID;
	if (setup->baud_rate == 0 || setup->data_bits < 5 || setup->data_bits > 9 || setup->parity > vehiqlabs_VCI_UART_PARITY_EVEN ||
		(setup->stop_bits != 1 && setup->stop_bits != 2) || setup->pull_up < vehiqlabs_VCI_UART_PULL_UP_NONE || setup->pull_up > vehiqlabs_VCI_UART_PULL_UP_24_V)
		return vehiqlabs_VCI_INVALID;
	return setup->baud_rate < EXAMPLE_UART_LOWEST || setup->baud_rate > EXAMPLE_UART_HIGHEST ? vehiqlabs_VCI_UNSUPPORTED : vehiqlabs_VCI_OK;
}

static int32_t vehiqlabs_VCI_CALL uart_open(vehiqlabs_vci_device* device, const vehiqlabs_vci_uart_setup* setup, vehiqlabs_vci_channel** channel,
											vehiqlabs_vci_channel_info* info)
{
	const int32_t checked = uart_check(device, setup);
	if (checked != vehiqlabs_VCI_OK)
		return checked;
	example_lock();
	struct vehiqlabs_vci_channel* const own = &device->channels[EXAMPLE_UART];
	const int32_t result = example_claim(own);
	if (result == vehiqlabs_VCI_OK) {
		own->uart = *setup;
		*channel = own;
		memset(info, 0, sizeof *info);
		info->flags = vehiqlabs_VCI_CHANNEL_FLAG_ECHO;
		info->time_source = vehiqlabs_VCI_TIME_HARDWARE;
		info->time_resolution_ns = 1000;
	}
	example_unlock();
	return result;
}

static int fits(const vehiqlabs_vci_uart_pattern* pattern, uint32_t data_bits)
{
	int is_fitting = pattern->length <= vehiqlabs_VCI_UART_PATTERN_CAPACITY;
	for (uint32_t index = 0; index < vehiqlabs_VCI_UART_PATTERN_CAPACITY; ++index)
		is_fitting &= index < pattern->length ? pattern->data[index] >> data_bits == 0 : pattern->data[index] == 0;
	return is_fitting;
}

static int32_t pattern_check(const struct vehiqlabs_vci_channel* channel, const vehiqlabs_vci_uart_pattern* pattern)
{
	if (pattern->kind < vehiqlabs_VCI_UART_PATTERN_BYTES || pattern->kind > vehiqlabs_VCI_UART_PATTERN_BREAK ||
		!example_is_zero(pattern->reserved, sizeof pattern->reserved) || (pattern->flags & ~vehiqlabs_VCI_UART_PATTERN_FLAG_AUTO_BAUD) != 0 ||
		!fits(pattern, channel->uart.data_bits))
		return vehiqlabs_VCI_INVALID;
	const int has_pulse = pattern->low_ns != 0 || pattern->high_ns != 0;
	int is_valid = 0;
	if (pattern->kind == vehiqlabs_VCI_UART_PATTERN_BYTES)
		is_valid = pattern->length > 0 && !has_pulse && pattern->address == 0;
	else if (pattern->kind == vehiqlabs_VCI_UART_PATTERN_WAKE_UP)
		is_valid = pattern->low_ns != 0 && pattern->high_ns != 0 && pattern->address == 0;
	else if (pattern->kind == vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD)
		is_valid = pattern->length == 0 && !has_pulse && pattern->gap_ns == 0 && pattern->address <= 0xFF;
	else
		is_valid = pattern->length == 0 && pattern->low_ns != 0 && pattern->high_ns == 0 && pattern->gap_ns == 0 && pattern->address == 0;
	if (!is_valid || ((pattern->flags & vehiqlabs_VCI_UART_PATTERN_FLAG_AUTO_BAUD) != 0 && pattern->kind != vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD))
		return vehiqlabs_VCI_INVALID;
	return (pattern->flags & vehiqlabs_VCI_UART_PATTERN_FLAG_AUTO_BAUD) != 0 ? vehiqlabs_VCI_UNSUPPORTED : vehiqlabs_VCI_OK;
}

static void push(struct vehiqlabs_vci_channel* channel, uint32_t kind, uint32_t flags, uint32_t code, uint32_t value)
{
	example_event event;
	memset(&event, 0, sizeof event);
	event.uart = (vehiqlabs_vci_uart_event){
		.timestamp_ns = example_instance.clock, .kind = kind, .flags = vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP | flags, .code = code, .value = value};
	(void)example_push(channel, &event);
}

static void send_byte(struct vehiqlabs_vci_channel* sender, struct vehiqlabs_vci_channel* other, uint32_t value, uint32_t flags)
{
	push(sender, vehiqlabs_VCI_EVENT_ECHO, flags, 0, value);
	if (other == NULL)
		return;
	if (other->uart.baud_rate == sender->uart.baud_rate || flags != 0)
		push(other, vehiqlabs_VCI_UART_EVENT_BYTE, flags, 0, value);
	else
		push(other, vehiqlabs_VCI_EVENT_FAULT, 0, vehiqlabs_VCI_FAULT_BUS, 0);
}

static void execute(struct vehiqlabs_vci_channel* sender, const vehiqlabs_vci_uart_pattern* pattern)
{
	const vehiqlabs_vci_uart_setup* const setup = &sender->uart;
	const uint64_t bits = 1u + setup->data_bits + (setup->parity != vehiqlabs_VCI_UART_PARITY_NONE ? 1u : 0u) + setup->stop_bits;
	const uint64_t byte_ns = bits * 1000000000u / setup->baud_rate;
	struct vehiqlabs_vci_channel* const peer = example_peer(sender);
	struct vehiqlabs_vci_channel* const other = peer->is_open ? peer : NULL;
	example_instance.clock += pattern->idle_ns;
	push(sender, vehiqlabs_VCI_UART_EVENT_START, 0, 0, pattern->kind);
	example_instance.clock += pattern->low_ns;
	if (pattern->low_ns != 0 && other != NULL)
		push(other, vehiqlabs_VCI_EVENT_BREAK, 0, 0, pattern->low_ns);
	example_instance.clock += pattern->high_ns;
	if (pattern->kind == vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD) {
		example_instance.clock += EXAMPLE_FIVE_BAUD_BYTE_NS;
		send_byte(sender, other, pattern->address, vehiqlabs_VCI_UART_EVENT_FLAG_FIVE_BAUD);
	}
	for (uint32_t index = 0; index < pattern->length; ++index) {
		example_instance.clock += (index == 0 ? 0u : pattern->gap_ns) + byte_ns;
		send_byte(sender, other, pattern->data[index], 0);
	}
	push(sender, vehiqlabs_VCI_UART_EVENT_DONE, 0, 0, pattern->kind);
	example_notify();
}

static int32_t vehiqlabs_VCI_CALL uart_send(vehiqlabs_vci_channel* channel, const vehiqlabs_vci_uart_pattern* pattern, uint32_t* driver_status)
{
	*driver_status = 0;
	const int32_t checked = pattern_check(channel, pattern);
	if (checked != vehiqlabs_VCI_OK)
		return checked;
	example_lock();
	const int32_t result = channel->count + pattern->length + 3u > EXAMPLE_QUEUE ? vehiqlabs_VCI_BUSY : vehiqlabs_VCI_OK;
	if (result == vehiqlabs_VCI_OK)
		execute(channel, pattern);
	example_unlock();
	return result;
}

static int32_t vehiqlabs_VCI_CALL uart_receive(vehiqlabs_vci_channel* channel, vehiqlabs_vci_uart_event* events, uint32_t capacity, uint32_t* count)
{
	example_lock();
	uint32_t taken = 0;
	for (; taken < capacity && channel->count > 0; ++taken) {
		events[taken] = channel->events[channel->head].uart;
		channel->head = (channel->head + 1u) % EXAMPLE_QUEUE;
		--channel->count;
	}
	if (taken < capacity && channel->is_overrun) {
		events[taken++] = (vehiqlabs_vci_uart_event){.timestamp_ns = example_instance.clock,
													 .kind = vehiqlabs_VCI_EVENT_FAULT,
													 .flags = vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP,
													 .code = vehiqlabs_VCI_FAULT_BUS,
													 .driver_status = 1};
		channel->is_overrun = 0;
	}
	*count = taken;
	example_unlock();
	return vehiqlabs_VCI_OK;
}

static int32_t vehiqlabs_VCI_CALL uart_set_baud_rate(vehiqlabs_vci_channel* channel, uint32_t baud_rate)
{
	if (baud_rate == 0)
		return vehiqlabs_VCI_INVALID;
	if (baud_rate < EXAMPLE_UART_LOWEST || baud_rate > EXAMPLE_UART_HIGHEST)
		return vehiqlabs_VCI_UNSUPPORTED;
	example_lock();
	channel->uart.baud_rate = baud_rate;
	example_unlock();
	return vehiqlabs_VCI_OK;
}

void example_fill_uart(vehiqlabs_vci_table* table)
{
	table->uart_set_baud_rate = uart_set_baud_rate;
	table->uart_check = uart_check;
	table->uart_open = uart_open;
	table->uart_send = uart_send;
	table->uart_receive = uart_receive;
}
