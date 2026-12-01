#ifndef vehiqlabs_VCI_H
#define vehiqlabs_VCI_H

#include "vehiqlabs_vci_base.h"
#include "vehiqlabs_vci_can.h"
#include "vehiqlabs_vci_ethernet.h"
#include "vehiqlabs_vci_j1850.h"
#include "vehiqlabs_vci_uart.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct vehiqlabs_vci_instance vehiqlabs_vci_instance;
typedef struct vehiqlabs_vci_device vehiqlabs_vci_device;
typedef struct vehiqlabs_vci_channel vehiqlabs_vci_channel;

#define vehiqlabs_VCI_CONFIG_SIZE 4096u

typedef struct vehiqlabs_vci_host {
	uint32_t size;
	uint16_t abi_major;
	uint16_t abi_minor;
	uint16_t revisions[vehiqlabs_VCI_GROUP_CAPACITY];
	uint32_t reserved[2];
	char config[vehiqlabs_VCI_CONFIG_SIZE];
} vehiqlabs_vci_host;

#define vehiqlabs_VCI_PIN_CAN_HIGH 1u
#define vehiqlabs_VCI_PIN_CAN_LOW 2u
#define vehiqlabs_VCI_PIN_SINGLE_WIRE 3u
#define vehiqlabs_VCI_PIN_K 4u
#define vehiqlabs_VCI_PIN_L 5u
#define vehiqlabs_VCI_PIN_UART_A 6u
#define vehiqlabs_VCI_PIN_UART_B 7u
#define vehiqlabs_VCI_PIN_SCI_TRANSMIT 8u
#define vehiqlabs_VCI_PIN_SCI_RECEIVE 9u
#define vehiqlabs_VCI_PIN_J1850_PLUS 10u
#define vehiqlabs_VCI_PIN_J1850_MINUS 11u
#define vehiqlabs_VCI_PIN_RX_PLUS 12u
#define vehiqlabs_VCI_PIN_RX_MINUS 13u
#define vehiqlabs_VCI_PIN_TX_PLUS 14u
#define vehiqlabs_VCI_PIN_TX_MINUS 15u

typedef struct vehiqlabs_vci_route_pin {
	uint32_t role;
	uint32_t pin;
	uint32_t reserved[2];
} vehiqlabs_vci_route_pin;

#define vehiqlabs_VCI_SUPPLY_12_V 0x1u
#define vehiqlabs_VCI_SUPPLY_24_V 0x2u
#define vehiqlabs_VCI_ROUTE_PINS 6u

typedef struct vehiqlabs_vci_route {
	uint32_t bus;
	uint32_t controller;
	uint32_t connector;
	uint32_t pin_count;
	uint32_t lowest_rate;
	uint32_t highest_rate;
	uint32_t supplies;
	uint32_t reserved[5];
	vehiqlabs_vci_route_pin pins[vehiqlabs_VCI_ROUTE_PINS];
} vehiqlabs_vci_route;

#define vehiqlabs_VCI_TEXT_SIZE 64u

typedef struct vehiqlabs_vci_module_type {
	uint64_t capabilities;
	uint64_t ignition_pins;
	uint64_t programming_pins;
	uint64_t activation_pins;
	uint32_t io_connector;
	uint32_t programming_lowest_mv;
	uint32_t programming_highest_mv;
	uint32_t reserved[5];
	char name[vehiqlabs_VCI_TEXT_SIZE];
	char vendor[vehiqlabs_VCI_TEXT_SIZE];
} vehiqlabs_vci_module_type;

#define vehiqlabs_VCI_DEVICE_FLAG_AVAILABLE 0x1u
#define vehiqlabs_VCI_DEVICE_FLAG_CABLE 0x2u

typedef struct vehiqlabs_vci_device_entry {
	uint64_t key;
	uint32_t flags;
	uint32_t cable_id;
	uint32_t reserved[4];
	char module_type[vehiqlabs_VCI_TEXT_SIZE];
	char name[vehiqlabs_VCI_TEXT_SIZE];
} vehiqlabs_vci_device_entry;

typedef struct vehiqlabs_vci_release {
	uint16_t major;
	uint16_t minor;
	uint16_t patch;
	uint16_t year;
	uint8_t month;
	uint8_t day;
	uint8_t reserved[6];
} vehiqlabs_vci_release;

typedef struct vehiqlabs_vci_device_info {
	vehiqlabs_vci_release hardware;
	vehiqlabs_vci_release firmware;
	uint32_t reserved[8];
	char hardware_name[vehiqlabs_VCI_TEXT_SIZE];
	char firmware_name[vehiqlabs_VCI_TEXT_SIZE];
} vehiqlabs_vci_device_info;

#define vehiqlabs_VCI_IDENTITY_FLAG_SECURE_ELEMENT 0x1u

#define vehiqlabs_VCI_KEY_NONE 0u
#define vehiqlabs_VCI_KEY_ECDSA_P256 1u

typedef struct vehiqlabs_vci_device_identity {
	uint32_t flags;
	uint32_t key_algorithm;
	uint32_t reserved[6];
	char serial[vehiqlabs_VCI_TEXT_SIZE];
	uint8_t public_key[64];
} vehiqlabs_vci_device_identity;

#define vehiqlabs_VCI_SIGN_CONTEXT "vehiqlabs VCI challenge 1"

typedef struct vehiqlabs_vci_challenge {
	uint8_t bytes[32];
} vehiqlabs_vci_challenge;

typedef struct vehiqlabs_vci_signature {
	uint8_t bytes[64];
} vehiqlabs_vci_signature;

#define vehiqlabs_VCI_CHANNEL_FLAG_ECHO 0x1u

#define vehiqlabs_VCI_TIME_NONE 0u
#define vehiqlabs_VCI_TIME_DRIVER 1u
#define vehiqlabs_VCI_TIME_HARDWARE 2u

typedef struct vehiqlabs_vci_channel_info {
	uint32_t flags;
	uint32_t time_source;
	uint32_t time_resolution_ns;
	uint32_t delivery_latency_ns;
	uint32_t reserved[4];
} vehiqlabs_vci_channel_info;

#define vehiqlabs_VCI_IGNITION_OFF 0u
#define vehiqlabs_VCI_IGNITION_ON 1u

#define vehiqlabs_VCI_PROGRAMMING_OFF 0u
#define vehiqlabs_VCI_PROGRAMMING_VOLTAGE 1u
#define vehiqlabs_VCI_PROGRAMMING_GROUND 2u

#define vehiqlabs_VCI_WAIT_FOREVER UINT64_MAX

typedef struct vehiqlabs_vci_table {
	uint32_t size;
	uint16_t abi_major;
	uint16_t abi_minor;
	uint64_t capabilities;
	uint16_t revisions[vehiqlabs_VCI_GROUP_CAPACITY];
	vehiqlabs_vci_instance* instance;

	int32_t(vehiqlabs_VCI_CALL* close)(vehiqlabs_vci_instance* instance);
	int32_t(vehiqlabs_VCI_CALL* module_types)(vehiqlabs_vci_instance* instance, vehiqlabs_vci_module_type* types, uint32_t capacity, uint32_t* count);
	int32_t(vehiqlabs_VCI_CALL* module_routes)(vehiqlabs_vci_instance* instance, uint32_t type, vehiqlabs_vci_route* routes, uint32_t capacity,
											   uint32_t* count);
	int32_t(vehiqlabs_VCI_CALL* devices)(vehiqlabs_vci_instance* instance, vehiqlabs_vci_device_entry* entries, uint32_t capacity, uint32_t* count);
	int32_t(vehiqlabs_VCI_CALL* device_open)(vehiqlabs_vci_instance* instance, uint64_t key, vehiqlabs_vci_device** device,
											 vehiqlabs_vci_device_info* info);

	int32_t(vehiqlabs_VCI_CALL* device_close)(vehiqlabs_vci_device* device);
	int32_t(vehiqlabs_VCI_CALL* device_reset)(vehiqlabs_vci_device* device);
	int32_t(vehiqlabs_VCI_CALL* battery_voltage)(vehiqlabs_vci_device* device, uint32_t* millivolts);
	int32_t(vehiqlabs_VCI_CALL* set_programming_voltage)(vehiqlabs_vci_device* device, uint32_t pin, uint32_t mode, uint32_t millivolts);
	int32_t(vehiqlabs_VCI_CALL* programming_voltage)(vehiqlabs_vci_device* device, uint32_t* millivolts);
	int32_t(vehiqlabs_VCI_CALL* ignition_state)(vehiqlabs_vci_device* device, uint32_t pin, uint32_t* state);
	int32_t(vehiqlabs_VCI_CALL* device_identity)(vehiqlabs_vci_device* device, vehiqlabs_vci_device_identity* identity);
	int32_t(vehiqlabs_VCI_CALL* device_sign)(vehiqlabs_vci_device* device, const vehiqlabs_vci_challenge* challenge, vehiqlabs_vci_signature* signature);

	int32_t(vehiqlabs_VCI_CALL* channel_close)(vehiqlabs_vci_channel* channel);
	int32_t(vehiqlabs_VCI_CALL* channel_wait)(vehiqlabs_vci_channel* channel, uint64_t timeout_ns);
	void(vehiqlabs_VCI_CALL* channel_wake)(vehiqlabs_vci_channel* channel);
	int32_t(vehiqlabs_VCI_CALL* channel_flush)(vehiqlabs_vci_channel* channel);

	int32_t(vehiqlabs_VCI_CALL* can_running)(vehiqlabs_vci_device* device, vehiqlabs_vci_can_setup* setup);
	int32_t(vehiqlabs_VCI_CALL* can_check)(vehiqlabs_vci_device* device, const vehiqlabs_vci_can_setup* setup);
	int32_t(vehiqlabs_VCI_CALL* can_open)(vehiqlabs_vci_device* device, const vehiqlabs_vci_can_setup* setup, vehiqlabs_vci_channel** channel,
										  vehiqlabs_vci_channel_info* info);
	int32_t(vehiqlabs_VCI_CALL* can_transmit)(vehiqlabs_vci_channel* channel, const vehiqlabs_vci_can_frame* frame, uint32_t* driver_status);
	int32_t(vehiqlabs_VCI_CALL* can_receive)(vehiqlabs_vci_channel* channel, vehiqlabs_vci_can_event* events, uint32_t capacity, uint32_t* count);
	int32_t(vehiqlabs_VCI_CALL* can_accept)(vehiqlabs_vci_channel* channel, const vehiqlabs_vci_can_id* ids, uint32_t count);
	int32_t(vehiqlabs_VCI_CALL* can_set_timing)(vehiqlabs_vci_channel* channel, const vehiqlabs_vci_can_timing* nominal,
												const vehiqlabs_vci_can_timing* data);

	int32_t(vehiqlabs_VCI_CALL* uart_check)(vehiqlabs_vci_device* device, const vehiqlabs_vci_uart_setup* setup);
	int32_t(vehiqlabs_VCI_CALL* uart_open)(vehiqlabs_vci_device* device, const vehiqlabs_vci_uart_setup* setup, vehiqlabs_vci_channel** channel,
										   vehiqlabs_vci_channel_info* info);
	int32_t(vehiqlabs_VCI_CALL* uart_send)(vehiqlabs_vci_channel* channel, const vehiqlabs_vci_uart_pattern* pattern, uint32_t* driver_status);
	int32_t(vehiqlabs_VCI_CALL* uart_receive)(vehiqlabs_vci_channel* channel, vehiqlabs_vci_uart_event* events, uint32_t capacity, uint32_t* count);
	int32_t(vehiqlabs_VCI_CALL* uart_set_baud_rate)(vehiqlabs_vci_channel* channel, uint32_t baud_rate);

	int32_t(vehiqlabs_VCI_CALL* j1850_check)(vehiqlabs_vci_device* device, const vehiqlabs_vci_j1850_setup* setup);
	int32_t(vehiqlabs_VCI_CALL* j1850_open)(vehiqlabs_vci_device* device, const vehiqlabs_vci_j1850_setup* setup, vehiqlabs_vci_channel** channel,
											vehiqlabs_vci_channel_info* info);
	int32_t(vehiqlabs_VCI_CALL* j1850_transmit)(vehiqlabs_vci_channel* channel, const vehiqlabs_vci_j1850_frame* frame, uint32_t* driver_status);
	int32_t(vehiqlabs_VCI_CALL* j1850_receive)(vehiqlabs_vci_channel* channel, vehiqlabs_vci_j1850_event* events, uint32_t capacity, uint32_t* count);
	int32_t(vehiqlabs_VCI_CALL* j1850_set_bit_rate)(vehiqlabs_vci_channel* channel, uint32_t bit_rate);

	int32_t(vehiqlabs_VCI_CALL* ethernet_open)(vehiqlabs_vci_device* device, const vehiqlabs_vci_ethernet_setup* setup, vehiqlabs_vci_channel** channel,
											   vehiqlabs_vci_channel_info* info);
	int32_t(vehiqlabs_VCI_CALL* ethernet_state)(vehiqlabs_vci_channel* channel, vehiqlabs_vci_ethernet_state* state);
	int32_t(vehiqlabs_VCI_CALL* ethernet_receive)(vehiqlabs_vci_channel* channel, vehiqlabs_vci_ethernet_event* events, uint32_t capacity,
												  uint32_t* count);
	int32_t(vehiqlabs_VCI_CALL* ethernet_addresses)(vehiqlabs_vci_channel* channel, vehiqlabs_vci_interface_address* addresses, uint32_t capacity,
													uint32_t* count);
	int32_t(vehiqlabs_VCI_CALL* set_ethernet_activation)(vehiqlabs_vci_channel* channel, uint32_t is_active);

	int32_t(vehiqlabs_VCI_CALL* ip_open)(vehiqlabs_vci_channel* ethernet, const vehiqlabs_vci_ip_setup* setup, vehiqlabs_vci_channel** socket,
										 vehiqlabs_vci_channel_info* info);
	int32_t(vehiqlabs_VCI_CALL* ip_send)(vehiqlabs_vci_channel* socket, const vehiqlabs_vci_ip_packet* packet, uint32_t* driver_status);
	int32_t(vehiqlabs_VCI_CALL* ip_receive)(vehiqlabs_vci_channel* socket, vehiqlabs_vci_ip_event* events, uint32_t capacity, uint32_t* count);
} vehiqlabs_vci_table;

typedef int32_t(vehiqlabs_VCI_CALL* vehiqlabs_vci_entry_function)(const vehiqlabs_vci_host* host, vehiqlabs_vci_table* table);

#ifdef __cplusplus
}
#endif

#define vehiqlabs_VCI_STATIC_ENTRY(name) vehiqlabs_VCI_EXTERN_C int32_t vehiqlabs_VCI_CALL name(const vehiqlabs_vci_host* host, vehiqlabs_vci_table* table)

#if defined(vehiqlabs_VCI_STATIC)
#define vehiqlabs_VCI_ENTRY(name)                                                                                                                         \
	vehiqlabs_VCI_STATIC_ENTRY(name);                                                                                                                     \
	vehiqlabs_VCI_STATIC_ENTRY(name)
#else
#define vehiqlabs_VCI_ENTRY(name)                                                                                                                         \
	vehiqlabs_VCI_EXTERN_C vehiqlabs_VCI_EXPORT int32_t vehiqlabs_VCI_CALL vehiqlabs_vci_entry(const vehiqlabs_vci_host* host,                            \
																							   vehiqlabs_vci_table* table);                               \
	vehiqlabs_VCI_EXTERN_C vehiqlabs_VCI_EXPORT int32_t vehiqlabs_VCI_CALL vehiqlabs_vci_entry(const vehiqlabs_vci_host* host, vehiqlabs_vci_table* table)
#endif

vehiqlabs_VCI_SIZE(vehiqlabs_vci_host, 32 + vehiqlabs_VCI_CONFIG_SIZE);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_route_pin, 16);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_route, 48 + 16 * vehiqlabs_VCI_ROUTE_PINS);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_module_type, 64 + 2 * vehiqlabs_VCI_TEXT_SIZE);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_device_entry, 32 + 2 * vehiqlabs_VCI_TEXT_SIZE);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_release, 16);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_device_info, 64 + 2 * vehiqlabs_VCI_TEXT_SIZE);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_device_identity, 96 + vehiqlabs_VCI_TEXT_SIZE);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_challenge, 32);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_signature, 64);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_channel_info, 32);

#endif
