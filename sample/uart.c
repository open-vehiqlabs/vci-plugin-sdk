#include "example_vci.h"

#include <string.h>

#define EXAMPLE_FIVE_BAUD_BYTE_NS UINT64_C(2000000000)

static int32_t vehiqlabs_VCI_CALL uart_check(vehiqlabs_vci_device* device, const vehiqlabs_vci_uart_setup* setup)
{
	(void)device;
	if (!example_is_routed(EXAMPLE_UART_CONTROLLER, setup->bus, setup->connector, setup->pin_primary, setup->pin_secondary) || setup->flags != 0 ||
		!example_is_zero(setup->reserved, sizeof setup->reserved))
		return vehiqlabs_VCI_INVALID;
	if (setup->baud_rate == 0 || setup->data_bits < 5 || setup->data_bits > 9 || setup->parity > vehiqlabs_VCI_UART_PARITY_EVEN ||
		(setup->stop_bits != 1 && setup->stop_bits != 2) || setup->pull_up < vehiqlabs_VCI_UART_PULL_UP_NONE ||
		setup->pull_up > vehiqlabs_VCI_UART_PULL_UP_24_V)
		return vehiqlabs_VCI_INVALID;
	return setup->baud_rate < EXAMPLE_UART_LOWEST_RATE || setup->baud_rate > EXAMPLE_UART_HIGHEST_RATE ? vehiqlabs_VCI_UNSUPPORTED : vehiqlabs_VCI_OK;
}

static int32_t vehiqlabs_VCI_CALL uart_open(vehiqlabs_vci_device* device, const vehiqlabs_vci_uart_setup* setup, vehiqlabs_vci_channel** channel,
											vehiqlabs_vci_channel_info* info)
{
	const int32_t checked = uart_check(device, setup);
	if (checked != vehiqlabs_VCI_OK)
		return checked;
	example_lock();
	struct vehiqlabs_vci_channel* const own = &device->channels[EXAMPLE_UART_CONTROLLER];
	const int32_t result = example_open_channel(own);
	if (result == vehiqlabs_VCI_OK) {
		own->uart = *setup;
		*channel = own;
		example_describe(info, vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO);
	}
	example_unlock();
	return result;
}

static int has_valid_characters(const vehiqlabs_vci_uart_pattern* pattern, uint32_t data_bits)
{
	if (pattern->length > vehiqlabs_VCI_UART_PATTERN_CAPACITY)
		return 0;
	const uint32_t highest_character = (1u << data_bits) - 1u;
	for (uint32_t index = 0; index < vehiqlabs_VCI_UART_PATTERN_CAPACITY; ++index) {
		const uint32_t highest = index < pattern->length ? highest_character : 0u;
		if (pattern->data[index] > highest)
			return 0;
	}
	return 1;
}

static int32_t pattern_check(const struct vehiqlabs_vci_channel* channel, const vehiqlabs_vci_uart_pattern* pattern)
{
	if (pattern->kind < vehiqlabs_VCI_UART_PATTERN_BYTES || pattern->kind > vehiqlabs_VCI_UART_PATTERN_BREAK ||
		!example_is_zero(pattern->reserved, sizeof pattern->reserved) || (pattern->flags & ~vehiqlabs_VCI_UART_PATTERN_FLAG_AUTO_BAUD) != 0 ||
		!has_valid_characters(pattern, channel->uart.data_bits))
		return vehiqlabs_VCI_INVALID;
	const int has_pulse = pattern->low_ns != 0 || pattern->high_ns != 0;
	const int is_auto_baud = (pattern->flags & vehiqlabs_VCI_UART_PATTERN_FLAG_AUTO_BAUD) != 0;
	int is_valid = 0;
	if (pattern->kind == vehiqlabs_VCI_UART_PATTERN_BYTES)
		is_valid = pattern->length > 0 && !has_pulse && pattern->address == 0;
	else if (pattern->kind == vehiqlabs_VCI_UART_PATTERN_WAKE_UP)
		is_valid = pattern->low_ns != 0 && pattern->high_ns != 0 && pattern->address == 0;
	else if (pattern->kind == vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD)
		is_valid = pattern->length == 0 && !has_pulse && pattern->gap_ns == 0 && pattern->address <= 0xFF;
	else
		is_valid = pattern->length == 0 && pattern->low_ns != 0 && pattern->high_ns == 0 && pattern->gap_ns == 0 && pattern->address == 0;
	if (!is_valid || (is_auto_baud && pattern->kind != vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD))
		return vehiqlabs_VCI_INVALID;
	const int is_five_baud = pattern->kind == vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD;
	return is_auto_baud || (is_five_baud && !example_has(channel->device, vehiqlabs_VCI_CAP_UART_FIVE_BAUD)) ? vehiqlabs_VCI_UNSUPPORTED
																											 : vehiqlabs_VCI_OK;
}

static uint32_t own_events_of(const vehiqlabs_vci_uart_pattern* pattern)
{
	const uint32_t start_and_done = 2u;
	const uint32_t address = pattern->kind == vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD ? 1u : 0u;
	return start_and_done + address + pattern->length;
}

static void push(struct vehiqlabs_vci_channel* channel, uint32_t kind, uint32_t flags, uint32_t value)
{
	example_event event;
	memset(&event, 0, sizeof event);
	event.uart.timestamp_ns = channel->device->instance->clock_ns;
	event.uart.kind = kind;
	event.uart.flags = vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP | flags;
	event.uart.value = value;
	(void)example_push(channel, &event);
}

static void send_byte(struct vehiqlabs_vci_channel* sender, struct vehiqlabs_vci_channel* other, uint32_t value, uint32_t flags)
{
	push(sender, vehiqlabs_VCI_EVENT_ECHO, flags, value);
	if (other == NULL)
		return;
	if (other->uart.baud_rate == sender->uart.baud_rate || flags != 0) {
		push(other, vehiqlabs_VCI_UART_EVENT_BYTE, flags, value);
		return;
	}
	const example_event framing_error = example_fault(other, vehiqlabs_VCI_FAULT_BUS, 0);
	(void)example_push(other, &framing_error);
}

static void execute(struct vehiqlabs_vci_channel* sender, const vehiqlabs_vci_uart_pattern* pattern)
{
	const vehiqlabs_vci_uart_setup* const setup = &sender->uart;
	const uint64_t bits = 1u + setup->data_bits + (setup->parity != vehiqlabs_VCI_UART_PARITY_NONE ? 1u : 0u) + setup->stop_bits;
	const uint64_t byte_ns = bits * EXAMPLE_NS_PER_SECOND / setup->baud_rate;
	uint64_t* const clock_ns = &sender->device->instance->clock_ns;
	struct vehiqlabs_vci_channel* const peer = example_peer(sender);
	struct vehiqlabs_vci_channel* const other = peer->is_open ? peer : NULL;
	*clock_ns += pattern->idle_ns;
	push(sender, vehiqlabs_VCI_UART_EVENT_START, 0, pattern->kind);
	*clock_ns += pattern->low_ns;
	if (pattern->low_ns != 0 && other != NULL)
		push(other, vehiqlabs_VCI_EVENT_BREAK, 0, pattern->low_ns);
	*clock_ns += pattern->high_ns;
	if (pattern->kind == vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD) {
		*clock_ns += EXAMPLE_FIVE_BAUD_BYTE_NS;
		send_byte(sender, other, pattern->address, vehiqlabs_VCI_UART_EVENT_FLAG_FIVE_BAUD);
	}
	for (uint32_t index = 0; index < pattern->length; ++index) {
		*clock_ns += (index == 0 ? 0u : pattern->gap_ns) + byte_ns;
		send_byte(sender, other, pattern->data[index], 0);
	}
	push(sender, vehiqlabs_VCI_UART_EVENT_DONE, 0, pattern->kind);
	example_notify();
}

static int32_t vehiqlabs_VCI_CALL uart_send(vehiqlabs_vci_channel* channel, const vehiqlabs_vci_uart_pattern* pattern, uint32_t* driver_status)
{
	*driver_status = 0;
	const int32_t checked = pattern_check(channel, pattern);
	if (checked != vehiqlabs_VCI_OK)
		return checked;
	example_lock();
	const int32_t result = channel->count + own_events_of(pattern) > EXAMPLE_QUEUE_CAPACITY ? vehiqlabs_VCI_BUSY : vehiqlabs_VCI_OK;
	if (result == vehiqlabs_VCI_OK)
		execute(channel, pattern);
	example_unlock();
	return result;
}

static int32_t vehiqlabs_VCI_CALL uart_receive(vehiqlabs_vci_channel* channel, vehiqlabs_vci_uart_event* events, uint32_t capacity, uint32_t* count)
{
	example_lock();
	example_event event;
	uint32_t taken = 0;
	while (taken < capacity && example_pop(channel, &event))
		events[taken++] = event.uart;
	*count = taken;
	example_unlock();
	return vehiqlabs_VCI_OK;
}

static int32_t vehiqlabs_VCI_CALL uart_set_baud_rate(vehiqlabs_vci_channel* channel, uint32_t baud_rate)
{
	if (!example_has(channel->device, vehiqlabs_VCI_CAP_UART_RETIME))
		return vehiqlabs_VCI_UNSUPPORTED;
	if (baud_rate == 0)
		return vehiqlabs_VCI_INVALID;
	if (baud_rate < EXAMPLE_UART_LOWEST_RATE || baud_rate > EXAMPLE_UART_HIGHEST_RATE)
		return vehiqlabs_VCI_UNSUPPORTED;
	example_lock();
	channel->uart.baud_rate = baud_rate;
	example_unlock();
	return vehiqlabs_VCI_OK;
}

void example_fill_uart(vehiqlabs_vci_table* table)
{
	table->uart_check = uart_check;
	table->uart_open = uart_open;
	table->uart_send = uart_send;
	table->uart_receive = uart_receive;
	table->uart_set_baud_rate = uart_set_baud_rate;
}
