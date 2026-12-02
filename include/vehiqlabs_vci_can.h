#ifndef vehiqlabs_VCI_CAN_H
#define vehiqlabs_VCI_CAN_H

#include "vehiqlabs_vci_base.h"

#include <stdint.h>

#define vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY 0x1u
#define vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR 0x2u
#define vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT 0x4u
#define vehiqlabs_VCI_CAN_SETUP_FLAG_FD 0x8u

#define vehiqlabs_VCI_CAN_TERMINATION_NONE 1u
#define vehiqlabs_VCI_CAN_TERMINATION_AC 2u
#define vehiqlabs_VCI_CAN_TERMINATION_60_OHM 3u
#define vehiqlabs_VCI_CAN_TERMINATION_120_OHM 4u
#define vehiqlabs_VCI_CAN_TERMINATION_SINGLE_WIRE_LOAD 5u

#define vehiqlabs_VCI_CAN_DELAY_COMPENSATION_OFF 0u
#define vehiqlabs_VCI_CAN_DELAY_COMPENSATION_MEASURED 1u
#define vehiqlabs_VCI_CAN_DELAY_COMPENSATION_FIXED 2u

typedef struct vehiqlabs_vci_can_timing {
	uint32_t bit_rate;
	uint32_t sample_point;
	uint32_t jump_width;
	uint32_t samples;
	uint32_t reserved[2];
} vehiqlabs_vci_can_timing;

typedef struct vehiqlabs_vci_can_setup {
	vehiqlabs_vci_can_timing nominal;
	vehiqlabs_vci_can_timing data;
	uint32_t bus;
	uint32_t flags;
	uint32_t connector;
	uint32_t pin_high;
	uint32_t pin_low;
	uint32_t termination;
	uint32_t delay_compensation;
	uint32_t delay_offset_ns;
	uint32_t reserved[2];
} vehiqlabs_vci_can_setup;

#define vehiqlabs_VCI_CAN_CHANNEL_INFO_FLAG_FD 0x2u

typedef struct vehiqlabs_vci_can_id {
	uint32_t id;
	uint32_t flags;
	uint32_t reserved[2];
} vehiqlabs_vci_can_id;

#define vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED 0x1u
#define vehiqlabs_VCI_CAN_FRAME_FLAG_FD 0x2u
#define vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH 0x4u
#define vehiqlabs_VCI_CAN_FRAME_FLAG_ERROR_PASSIVE 0x8u
#define vehiqlabs_VCI_CAN_FRAME_FLAG_WAKE_UP 0x10u
#define vehiqlabs_VCI_CAN_FRAME_CAPACITY 64u

typedef struct vehiqlabs_vci_can_frame {
	uint32_t id;
	uint32_t flags;
	uint32_t length;
	uint32_t reserved;
	uint8_t data[vehiqlabs_VCI_CAN_FRAME_CAPACITY];
} vehiqlabs_vci_can_frame;

#define vehiqlabs_VCI_CAN_EVENT_LINE 4u

#define vehiqlabs_VCI_CAN_LINE_NORMAL 1u
#define vehiqlabs_VCI_CAN_LINE_ONE_WIRE 2u

typedef struct vehiqlabs_vci_can_event {
	uint64_t timestamp_ns;
	uint32_t kind;
	uint32_t flags;
	uint32_t code;
	uint32_t driver_status;
	uint32_t reserved[2];
	vehiqlabs_vci_can_frame frame;
} vehiqlabs_vci_can_event;

vehiqlabs_VCI_SIZE(vehiqlabs_vci_can_timing, 24);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_can_setup, 88);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_can_id, 16);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_can_frame, 16 + vehiqlabs_VCI_CAN_FRAME_CAPACITY);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_can_event, 112);

#endif
