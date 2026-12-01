#ifndef vehiqlabs_VCI_UART_H
#define vehiqlabs_VCI_UART_H

#include "vehiqlabs_vci_base.h"

#include <stdint.h>

#define vehiqlabs_VCI_UART_PARITY_NONE 0u
#define vehiqlabs_VCI_UART_PARITY_ODD 1u
#define vehiqlabs_VCI_UART_PARITY_EVEN 2u

#define vehiqlabs_VCI_UART_PULL_UP_NONE 1u
#define vehiqlabs_VCI_UART_PULL_UP_12_V 2u
#define vehiqlabs_VCI_UART_PULL_UP_24_V 3u

typedef struct vehiqlabs_vci_uart_setup {
	uint32_t baud_rate;
	uint32_t bus;
	uint32_t flags;
	uint32_t data_bits;
	uint32_t parity;
	uint32_t stop_bits;
	uint32_t pull_up;
	uint32_t connector;
	uint32_t pin_primary;
	uint32_t pin_secondary;
	uint32_t reserved[2];
} vehiqlabs_vci_uart_setup;

#define vehiqlabs_VCI_UART_PATTERN_BYTES 1u
#define vehiqlabs_VCI_UART_PATTERN_WAKE_UP 2u
#define vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD 3u
#define vehiqlabs_VCI_UART_PATTERN_BREAK 4u

#define vehiqlabs_VCI_UART_PATTERN_FLAG_AUTO_BAUD 0x1u

#define vehiqlabs_VCI_UART_PATTERN_CAPACITY 256u

typedef struct vehiqlabs_vci_uart_pattern {
	uint32_t kind;
	uint32_t flags;
	uint32_t idle_ns;
	uint32_t low_ns;
	uint32_t high_ns;
	uint32_t gap_ns;
	uint32_t length;
	uint32_t address;
	uint32_t reserved[2];
	uint16_t data[vehiqlabs_VCI_UART_PATTERN_CAPACITY];
} vehiqlabs_vci_uart_pattern;

#define vehiqlabs_VCI_UART_EVENT_BYTE 5u
#define vehiqlabs_VCI_UART_EVENT_START 6u
#define vehiqlabs_VCI_UART_EVENT_DONE 7u
#define vehiqlabs_VCI_UART_EVENT_BAUD 9u

#define vehiqlabs_VCI_UART_EVENT_FLAG_FIVE_BAUD 0x2u

typedef struct vehiqlabs_vci_uart_event {
	uint64_t timestamp_ns;
	uint32_t kind;
	uint32_t flags;
	uint32_t code;
	uint32_t value;
	uint32_t driver_status;
	uint32_t reserved;
} vehiqlabs_vci_uart_event;

vehiqlabs_VCI_SIZE(vehiqlabs_vci_uart_setup, 48);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_uart_pattern, 40 + 2 * vehiqlabs_VCI_UART_PATTERN_CAPACITY);
vehiqlabs_VCI_SIZE(vehiqlabs_vci_uart_event, 32);

#endif
