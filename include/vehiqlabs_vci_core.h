#ifndef vehiqlabs_VCI_CORE_H
#define vehiqlabs_VCI_CORE_H

#include "vehiqlabs_vci_base.h"

#include <stdint.h>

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

#define vehiqlabs_VCI_DEVICE_ENTRY_FLAG_AVAILABLE 0x1u
#define vehiqlabs_VCI_DEVICE_ENTRY_FLAG_CABLE 0x2u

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

#define vehiqlabs_VCI_DEVICE_IDENTITY_FLAG_SECURE_ELEMENT 0x1u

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

#define vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO 0x1u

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
