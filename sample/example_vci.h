#ifndef EXAMPLE_VCI_H
#define EXAMPLE_VCI_H

#include <stdint.h>
#include <vehiqlabs_vci.h>

#define EXAMPLE_DEVICES 2u
#define EXAMPLE_MODULE_TYPES 2u
#define EXAMPLE_LOOPBACK 0u
#define EXAMPLE_LOOPBACK_BASIC 1u

#define EXAMPLE_CAN_CONTROLLER 0u
#define EXAMPLE_UART_CONTROLLER 1u
#define EXAMPLE_CONTROLLERS 2u

#define EXAMPLE_ROUTES 3u
#define EXAMPLE_CAN_HIGH_PIN 6u
#define EXAMPLE_CAN_LOW_PIN 14u
#define EXAMPLE_SECOND_CAN_HIGH_PIN 3u
#define EXAMPLE_SECOND_CAN_LOW_PIN 11u
#define EXAMPLE_K_PIN 7u

#define EXAMPLE_CAN_LOWEST 10000u
#define EXAMPLE_CAN_HIGHEST 1000000u
#define EXAMPLE_CAN_DATA_HIGHEST 8000000u
#define EXAMPLE_UART_LOWEST 1200u
#define EXAMPLE_UART_HIGHEST 115200u

#define EXAMPLE_QUEUE 256u
#define EXAMPLE_TIME_RESOLUTION_NS 1000u
#define EXAMPLE_DELIVERY_LATENCY_NS 1000000u
#define EXAMPLE_STATUS_OVERRUN 1u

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
	example_event events[EXAMPLE_QUEUE];
};

struct vehiqlabs_vci_device {
	struct vehiqlabs_vci_instance* instance;
	uint64_t key;
	uint32_t module_type;
	uint32_t is_open;
	struct vehiqlabs_vci_channel channels[EXAMPLE_CONTROLLERS];
};

struct vehiqlabs_vci_instance {
	uint32_t is_live;
	uint64_t clock_ns;
	struct vehiqlabs_vci_device devices[EXAMPLE_DEVICES];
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
