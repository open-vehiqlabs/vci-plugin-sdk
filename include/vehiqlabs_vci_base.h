#ifndef vehiqlabs_VCI_BASE_H
#define vehiqlabs_VCI_BASE_H

#include <stdint.h>

#ifdef __cplusplus
#define vehiqlabs_VCI_SIZE(type, bytes) static_assert(sizeof(type) == (bytes), #type)
#define vehiqlabs_VCI_EXTERN_C extern "C"
#else
#define vehiqlabs_VCI_SIZE(type, bytes) _Static_assert(sizeof(type) == (bytes), #type)
#define vehiqlabs_VCI_EXTERN_C
#endif

#if defined(_WIN32)
#define vehiqlabs_VCI_CALL __stdcall
#define vehiqlabs_VCI_EXPORT __declspec(dllexport)
#else
#define vehiqlabs_VCI_CALL
#define vehiqlabs_VCI_EXPORT __attribute__((visibility("default")))
#endif

#define vehiqlabs_VCI_ABI_MAJOR 0u
#define vehiqlabs_VCI_ABI_MINOR 1u
#define vehiqlabs_VCI_ABI_COMPATIBLE(major, minor)                                                                                                        \
	((major) == vehiqlabs_VCI_ABI_MAJOR && (vehiqlabs_VCI_ABI_MAJOR != 0u || (minor) == vehiqlabs_VCI_ABI_MINOR))

#define vehiqlabs_VCI_UNSTABLE 0x8000u
#define vehiqlabs_VCI_GROUP_CAN 0u
#define vehiqlabs_VCI_GROUP_UART 1u
#define vehiqlabs_VCI_GROUP_J1850 2u
#define vehiqlabs_VCI_GROUP_ETHERNET 3u
#define vehiqlabs_VCI_GROUP_CAPACITY 8u
#define vehiqlabs_VCI_REVISION_CAN (vehiqlabs_VCI_UNSTABLE | 1u)
#define vehiqlabs_VCI_REVISION_UART (vehiqlabs_VCI_UNSTABLE | 1u)
#define vehiqlabs_VCI_REVISION_J1850 (vehiqlabs_VCI_UNSTABLE | 1u)
#define vehiqlabs_VCI_REVISION_ETHERNET (vehiqlabs_VCI_UNSTABLE | 1u)

#define vehiqlabs_VCI_OK 0
#define vehiqlabs_VCI_BUSY 1
#define vehiqlabs_VCI_UNSUPPORTED 2
#define vehiqlabs_VCI_IO 3
#define vehiqlabs_VCI_LOST 4
#define vehiqlabs_VCI_IN_USE 5
#define vehiqlabs_VCI_INVALID 6
#define vehiqlabs_VCI_CONFLICT 7

#define vehiqlabs_VCI_CAP_RESET UINT64_C(0x1)
#define vehiqlabs_VCI_CAP_BATTERY UINT64_C(0x2)
#define vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE UINT64_C(0x4)
#define vehiqlabs_VCI_CAP_IGNITION UINT64_C(0x8)
#define vehiqlabs_VCI_CAP_IDENTITY UINT64_C(0x10)
#define vehiqlabs_VCI_CAP_SIGN UINT64_C(0x20)
#define vehiqlabs_VCI_CAP_FLUSH UINT64_C(0x40)
#define vehiqlabs_VCI_CAP_ROUTING UINT64_C(0x80)
#define vehiqlabs_VCI_CAP_CAN UINT64_C(0x10000)
#define vehiqlabs_VCI_CAP_CAN_FD UINT64_C(0x20000)
#define vehiqlabs_VCI_CAP_CAN_FILTER UINT64_C(0x40000)
#define vehiqlabs_VCI_CAP_CAN_RUNNING UINT64_C(0x80000)
#define vehiqlabs_VCI_CAP_CAN_RETIME UINT64_C(0x100000)
#define vehiqlabs_VCI_CAP_UART UINT64_C(0x1000000)
#define vehiqlabs_VCI_CAP_UART_FIVE_BAUD UINT64_C(0x2000000)
#define vehiqlabs_VCI_CAP_UART_AUTO_BAUD UINT64_C(0x4000000)
#define vehiqlabs_VCI_CAP_UART_RETIME UINT64_C(0x8000000)
#define vehiqlabs_VCI_CAP_J1850 UINT64_C(0x100000000)
#define vehiqlabs_VCI_CAP_J1850_RETIME UINT64_C(0x200000000)
#define vehiqlabs_VCI_CAP_ETHERNET UINT64_C(0x10000000000)
#define vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION UINT64_C(0x20000000000)

#define vehiqlabs_VCI_BUS_CAN_HIGH_SPEED 0x1u
#define vehiqlabs_VCI_BUS_CAN_FAULT_TOLERANT 0x2u
#define vehiqlabs_VCI_BUS_CAN_SINGLE_WIRE 0x4u
#define vehiqlabs_VCI_BUS_CAN_TRUCK_TRAILER 0x8u
#define vehiqlabs_VCI_BUS_K_LINE 0x10u
#define vehiqlabs_VCI_BUS_J1708 0x20u
#define vehiqlabs_VCI_BUS_SCI 0x40u
#define vehiqlabs_VCI_BUS_J1850_VPW 0x100u
#define vehiqlabs_VCI_BUS_J1850_PWM 0x200u
#define vehiqlabs_VCI_BUS_ETHERNET 0x1000u

#define vehiqlabs_VCI_CONNECTOR_VEHICLE 1u
#define vehiqlabs_VCI_CONNECTOR_DEVICE 2u
#define vehiqlabs_VCI_VEHICLE_PINS 16u
#define vehiqlabs_VCI_DEVICE_PINS 64u

#define vehiqlabs_VCI_SUPPLY_12_V 0x1u
#define vehiqlabs_VCI_SUPPLY_24_V 0x2u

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

#define vehiqlabs_VCI_TEXT_SIZE 64u
#define vehiqlabs_VCI_CONFIG_SIZE 4096u
#define vehiqlabs_VCI_ROUTE_PINS 6u
#define vehiqlabs_VCI_WAIT_FOREVER UINT64_MAX

#define vehiqlabs_VCI_DEVICE_AVAILABLE 0x1u
#define vehiqlabs_VCI_DEVICE_CABLE 0x2u

#define vehiqlabs_VCI_IGNITION_OFF 0u
#define vehiqlabs_VCI_IGNITION_ON 1u

#define vehiqlabs_VCI_PROGRAMMING_OFF 0u
#define vehiqlabs_VCI_PROGRAMMING_VOLTAGE 1u
#define vehiqlabs_VCI_PROGRAMMING_GROUND 2u

#define vehiqlabs_VCI_IDENTITY_SECURE_ELEMENT 0x1u
#define vehiqlabs_VCI_KEY_NONE 0u
#define vehiqlabs_VCI_KEY_ECDSA_P256 1u
#define vehiqlabs_VCI_SIGN_CONTEXT "vehiqlabs VCI challenge 1"

#define vehiqlabs_VCI_CHANNEL_ECHO 0x1u
#define vehiqlabs_VCI_CHANNEL_FD 0x2u

#define vehiqlabs_VCI_TIME_NONE 0u
#define vehiqlabs_VCI_TIME_DRIVER 1u
#define vehiqlabs_VCI_TIME_HARDWARE 2u

#define vehiqlabs_VCI_EVENT_TIMESTAMP 0x1u

#define vehiqlabs_VCI_EVENT_FRAME 1u
#define vehiqlabs_VCI_EVENT_ECHO 2u
#define vehiqlabs_VCI_EVENT_FAULT 3u
#define vehiqlabs_VCI_EVENT_LINE 4u
#define vehiqlabs_VCI_EVENT_BYTE 5u
#define vehiqlabs_VCI_EVENT_START 6u
#define vehiqlabs_VCI_EVENT_DONE 7u
#define vehiqlabs_VCI_EVENT_BREAK 8u
#define vehiqlabs_VCI_EVENT_BAUD 9u
#define vehiqlabs_VCI_EVENT_DATA 10u
#define vehiqlabs_VCI_EVENT_CONNECTED 11u
#define vehiqlabs_VCI_EVENT_CLOSED 12u
#define vehiqlabs_VCI_EVENT_LINK 13u
#define vehiqlabs_VCI_EVENT_ADDRESS 14u

#define vehiqlabs_VCI_FAULT_BUS 1u
#define vehiqlabs_VCI_FAULT_TRANSMISSION 2u
#define vehiqlabs_VCI_FAULT_LOST 3u

#endif
