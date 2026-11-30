#ifndef vehiqlabs_VCI_SAMPLE_H
#define vehiqlabs_VCI_SAMPLE_H

#include <stdint.h>
#include <vehiqlabs_vci.h>

#define SAMPLE_DEVICES 2u
#define SAMPLE_QUEUE 256u
#define SAMPLE_CAN 0u
#define SAMPLE_UART 1u
#define SAMPLE_CONTROLLERS 2u
#define SAMPLE_K_PIN 7u
#define SAMPLE_ROUTES 3u
#define SAMPLE_CAN_LOWEST 10000u
#define SAMPLE_CAN_HIGHEST 1000000u
#define SAMPLE_CAN_DATA_HIGHEST 8000000u
#define SAMPLE_UART_LOWEST 1200u
#define SAMPLE_UART_HIGHEST 115200u

typedef union sample_event {
	vehiqlabs_vci_can_event can;
	vehiqlabs_vci_uart_event uart;
} sample_event;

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
	sample_event events[SAMPLE_QUEUE];
};

struct vehiqlabs_vci_device {
	uint64_t key;
	uint32_t is_open;
	struct vehiqlabs_vci_channel channels[SAMPLE_CONTROLLERS];
};

struct vehiqlabs_vci_instance {
	uint32_t is_live;
	uint64_t clock;
	struct vehiqlabs_vci_device devices[SAMPLE_DEVICES];
};

extern struct vehiqlabs_vci_instance sample_instance;

void sample_lock(void);
void sample_unlock(void);
void sample_notify(void);
void sample_wait(uint64_t timeout_ns);

int sample_is_zero(const void* bytes, uint32_t size);
struct vehiqlabs_vci_channel* sample_peer(const struct vehiqlabs_vci_channel* channel);
int32_t sample_claim(struct vehiqlabs_vci_channel* channel);
int sample_push(struct vehiqlabs_vci_channel* channel, const sample_event* event);
void sample_close_channel(struct vehiqlabs_vci_channel* channel);
void sample_module_type(vehiqlabs_vci_module_type* type);
void sample_routes(vehiqlabs_vci_route* routes);
int sample_is_routed(uint32_t bus, uint32_t connector, uint32_t first, uint32_t second);
void sample_fill_channels(vehiqlabs_vci_table* table);
void sample_fill_can(vehiqlabs_vci_table* table);
void sample_fill_uart(vehiqlabs_vci_table* table);

#endif
