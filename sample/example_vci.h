#ifndef EXAMPLE_VCI_H
#define EXAMPLE_VCI_H

#include <stdint.h>
#include <vehiqlabs_vci.h>

#define EXAMPLE_DEVICES 2u
#define EXAMPLE_QUEUE 256u
#define EXAMPLE_CAN 0u
#define EXAMPLE_UART 1u
#define EXAMPLE_CONTROLLERS 2u
#define EXAMPLE_K_PIN 7u
#define EXAMPLE_ROUTES 3u
#define EXAMPLE_CAN_LOWEST 10000u
#define EXAMPLE_CAN_HIGHEST 1000000u
#define EXAMPLE_CAN_DATA_HIGHEST 8000000u
#define EXAMPLE_UART_LOWEST 1200u
#define EXAMPLE_UART_HIGHEST 115200u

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
	uint64_t key;
	uint32_t is_open;
	struct vehiqlabs_vci_channel channels[EXAMPLE_CONTROLLERS];
};

struct vehiqlabs_vci_instance {
	uint32_t is_live;
	uint64_t clock;
	struct vehiqlabs_vci_device devices[EXAMPLE_DEVICES];
};

extern struct vehiqlabs_vci_instance example_instance;

void example_lock(void);
void example_unlock(void);
void example_notify(void);
void example_wait(uint64_t timeout_ns);

int example_is_zero(const void* bytes, uint32_t size);
struct vehiqlabs_vci_channel* example_peer(const struct vehiqlabs_vci_channel* channel);
int32_t example_claim(struct vehiqlabs_vci_channel* channel);
int example_push(struct vehiqlabs_vci_channel* channel, const example_event* event);
void example_close_channel(struct vehiqlabs_vci_channel* channel);
void example_module_type(vehiqlabs_vci_module_type* type);
void example_routes(vehiqlabs_vci_route* routes);
int example_is_routed(uint32_t bus, uint32_t connector, uint32_t first, uint32_t second);
void example_fill_channels(vehiqlabs_vci_table* table);
void example_fill_can(vehiqlabs_vci_table* table);
void example_fill_uart(vehiqlabs_vci_table* table);

#endif
