#ifndef EXAMPLE_VCI_H
#define EXAMPLE_VCI_H

#include "example_devices.h"

#include <stdint.h>
#include <vehiqlabs_vci.h>

#define EXAMPLE_CAN_CONTROLLER 0u
#define EXAMPLE_UART_CONTROLLER 1u
#define EXAMPLE_CONTROLLER_COUNT 2u
#define EXAMPLE_BASIC_CAPABILITIES (vehiqlabs_VCI_CAP_ROUTING | vehiqlabs_VCI_CAP_CAN | vehiqlabs_VCI_CAP_CAN_FD | vehiqlabs_VCI_CAP_UART)
#define EXAMPLE_FULL_CAPABILITIES                                                                                                                         \
	(EXAMPLE_BASIC_CAPABILITIES | vehiqlabs_VCI_CAP_IDENTITY | vehiqlabs_VCI_CAP_CAN_RETIME | vehiqlabs_VCI_CAP_UART_FIVE_BAUD |                          \
	 vehiqlabs_VCI_CAP_UART_RETIME)
#define EXAMPLE_ROUTE_COUNT 3u

typedef union example_event {
	vehiqlabs_vci_can_event can;
	vehiqlabs_vci_uart_event uart;
} example_event;

struct vehiqlabs_vci_channel {
	struct vehiqlabs_vci_device* device;
	uint32_t controller;
	uint32_t is_open;
	uint32_t is_woken;
	uint32_t is_stopped;
	uint32_t is_overrun;
	uint32_t head;
	uint32_t count;
	vehiqlabs_vci_can_setup can;
	vehiqlabs_vci_uart_setup uart;
	example_event events[EXAMPLE_QUEUE_CAPACITY];
};

struct vehiqlabs_vci_device {
	struct vehiqlabs_vci_instance* instance;
	uint64_t key;
	uint32_t module_type;
	uint32_t is_open;
	struct vehiqlabs_vci_channel channels[EXAMPLE_CONTROLLER_COUNT];
};

struct vehiqlabs_vci_instance {
	uint32_t is_live;
	uint64_t clock_ns;
	struct vehiqlabs_vci_device devices[EXAMPLE_DEVICE_COUNT];
};

void example_lock(void);
void example_unlock(void);
void example_notify(void);
void example_wait(uint64_t timeout_ns);

int example_is_zero(const void* bytes, uint32_t size);
int example_has(const struct vehiqlabs_vci_device* device, uint64_t capability);
int example_is_routed(uint32_t controller, uint32_t bus, uint32_t connector, uint32_t first_pin, uint32_t second_pin);

struct vehiqlabs_vci_channel* example_peer(const struct vehiqlabs_vci_channel* channel);
int32_t example_open_channel(struct vehiqlabs_vci_channel* channel);
void example_describe(vehiqlabs_vci_channel_info* info, uint32_t flags);
example_event example_fault(const struct vehiqlabs_vci_channel* channel, uint32_t code, uint32_t driver_status);
int example_push(struct vehiqlabs_vci_channel* channel, const example_event* event);
int example_pop(struct vehiqlabs_vci_channel* channel, example_event* event);
void example_close_channel(struct vehiqlabs_vci_channel* channel);

void example_fill_channels(vehiqlabs_vci_table* table);
void example_fill_can(vehiqlabs_vci_table* table);
void example_fill_uart(vehiqlabs_vci_table* table);

#endif
