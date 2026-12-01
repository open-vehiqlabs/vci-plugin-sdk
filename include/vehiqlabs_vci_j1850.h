#ifndef vehiqlabs_VCI_J1850_H
#define vehiqlabs_VCI_J1850_H

#include "vehiqlabs_vci_base.h"

#include <stdint.h>

#define vehiqlabs_VCI_J1850_LINE_PLUS 0x1u
#define vehiqlabs_VCI_J1850_LINE_MINUS 0x2u

typedef struct vehiqlabs_vci_j1850_setup {
	uint32_t bus;
	uint32_t bit_rate;
	uint32_t flags;
	uint32_t lines;
	uint32_t node_address;
	uint32_t connector;
	uint32_t pin_plus;
	uint32_t pin_minus;
	uint32_t reserved[2];
} vehiqlabs_vci_j1850_setup;

#define vehiqlabs_VCI_J1850_FRAME_FLAG_IN_FRAME_RESPONSE 0x1u
#define vehiqlabs_VCI_J1850_FRAME_FLAG_BREAK 0x2u
#define vehiqlabs_VCI_J1850_FRAME_CAPACITY 12u

typedef struct vehiqlabs_vci_j1850_frame {
	uint32_t flags;
	uint32_t length;
	uint32_t response_length;
	uint32_t reserved;
	uint8_t data[vehiqlabs_VCI_J1850_FRAME_CAPACITY];
	uint8_t response[vehiqlabs_VCI_J1850_FRAME_CAPACITY];
} vehiqlabs_vci_j1850_frame;

typedef struct vehiqlabs_vci_j1850_event {
	uint64_t timestamp_ns;
	uint32_t kind;
	uint32_t flags;
	uint32_t code;
	uint32_t driver_status;
	uint32_t reserved[2];
	vehiqlabs_vci_j1850_frame frame;
} vehiqlabs_vci_j1850_event;

vehiqlabs_VCI_SIZE(vehiqlabs_vci_j1850_setup, 40);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_j1850_frame, 16 + 2 * vehiqlabs_VCI_J1850_FRAME_CAPACITY);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_j1850_event, 72);

#endif
