#ifndef vehiqlabs_VCI_ETHERNET_H
#define vehiqlabs_VCI_ETHERNET_H

#include "vehiqlabs_vci_base.h"

#include <stdint.h>

#define vehiqlabs_VCI_ETHERNET_ACTIVATE 0x1u
#define vehiqlabs_VCI_ETHERNET_LINK_UP 0x1u
#define vehiqlabs_VCI_ETHERNET_ACTIVATED 0x2u

#define vehiqlabs_VCI_LINK_UP 1u
#define vehiqlabs_VCI_LINK_DOWN 2u

#define vehiqlabs_VCI_FAMILY_IPV4 4u
#define vehiqlabs_VCI_FAMILY_IPV6 6u

#define vehiqlabs_VCI_SOCKET_DATAGRAM 1u
#define vehiqlabs_VCI_SOCKET_STREAM 2u
#define vehiqlabs_VCI_SOCKET_BROADCAST 0x1u
#define vehiqlabs_VCI_DATA_TRUNCATED 0x2u

#define vehiqlabs_VCI_DATA_CAPACITY 1536u

typedef struct vehiqlabs_vci_ethernet_setup {
	uint32_t flags;
	uint32_t connector;
	uint32_t pin_rx_plus;
	uint32_t pin_rx_minus;
	uint32_t pin_tx_plus;
	uint32_t pin_tx_minus;
	uint32_t pin_activation;
	uint32_t reserved;
} vehiqlabs_vci_ethernet_setup;

typedef struct vehiqlabs_vci_address {
	uint32_t family;
	uint32_t port;
	uint32_t reserved[2];
	uint8_t bytes[16];
} vehiqlabs_vci_address;

typedef struct vehiqlabs_vci_interface_address {
	uint32_t family;
	uint32_t prefix;
	uint32_t reserved[2];
	uint8_t bytes[16];
} vehiqlabs_vci_interface_address;

typedef struct vehiqlabs_vci_ethernet_state {
	uint32_t flags;
	uint32_t reserved[3];
} vehiqlabs_vci_ethernet_state;

typedef struct vehiqlabs_vci_ethernet_event {
	uint64_t timestamp;
	uint32_t kind;
	uint32_t flags;
	uint32_t code;
	uint32_t driver_status;
	uint32_t reserved[2];
} vehiqlabs_vci_ethernet_event;

typedef struct vehiqlabs_vci_ip_setup {
	uint32_t kind;
	uint32_t flags;
	uint32_t local_port;
	uint32_t reserved;
	vehiqlabs_vci_address remote;
} vehiqlabs_vci_ip_setup;

typedef struct vehiqlabs_vci_ip_packet {
	uint32_t length;
	uint32_t flags;
	uint32_t reserved[2];
	vehiqlabs_vci_address remote;
	uint8_t data[vehiqlabs_VCI_DATA_CAPACITY];
} vehiqlabs_vci_ip_packet;

typedef struct vehiqlabs_vci_ip_event {
	uint64_t timestamp;
	uint32_t kind;
	uint32_t flags;
	uint32_t code;
	uint32_t length;
	uint32_t driver_status;
	uint32_t reserved;
	vehiqlabs_vci_address source;
	uint8_t data[vehiqlabs_VCI_DATA_CAPACITY];
} vehiqlabs_vci_ip_event;

vehiqlabs_VCI_SIZE(vehiqlabs_vci_ethernet_setup, 32);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_address, 32);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_interface_address, 32);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_ethernet_state, 16);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_ethernet_event, 32);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_ip_setup, 48);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_ip_packet, 48 + vehiqlabs_VCI_DATA_CAPACITY);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_ip_event, 64 + vehiqlabs_VCI_DATA_CAPACITY);

#endif
