#ifndef vehiqlabs_VCI_CONTRACT_HPP
#define vehiqlabs_VCI_CONTRACT_HPP

#include "vehiqlabs_vci_concepts.hpp"

#include <cstdint>

namespace vehiqlabs::vci::detail {
	template <class I>
	struct capability_contract {
		static_assert(has_capabilities<I>, "the instance class needs: static constexpr std::uint64_t capabilities");
		static_assert(has_open<I>, "the instance class needs: static opening<Instance> open(const vehiqlabs_vci_host& host, std::string_view config)");
		static_assert(has_module_types<I>,
					  "the instance class needs: module_types(), which returns a sized range of vehiqlabs_vci_module_type or an answer of one");
		static_assert(has_module_routes<I>,
					  "the instance class needs: module_routes(std::uint32_t type), which returns a sized range of vehiqlabs_vci_route or an "
					  "answer of one");
		static_assert(has_devices<I>,
					  "the instance class needs: devices(), which returns a sized range of vehiqlabs_vci_device_entry or an answer of one");
		static_assert(has_device_open<I>, "the instance class needs: opening<Device> device_open(std::uint64_t key, vehiqlabs_vci_device_info& info)");

		static consteval std::uint64_t declared_capabilities() noexcept
		{
			if constexpr (has_capabilities<I>)
				return I::capabilities;
			else
				return 0;
		}

		static constexpr std::uint64_t declared = declared_capabilities();

		static consteval bool has(std::uint64_t bit) noexcept
		{
			return (declared & bit) != 0;
		}

		static constexpr std::uint64_t groups = vehiqlabs_VCI_CAP_CAN | vehiqlabs_VCI_CAP_UART | vehiqlabs_VCI_CAP_J1850 | vehiqlabs_VCI_CAP_ETHERNET;
		static constexpr std::uint64_t known =
			vehiqlabs_VCI_CAP_RESET | vehiqlabs_VCI_CAP_BATTERY | vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE | vehiqlabs_VCI_CAP_IGNITION |
			vehiqlabs_VCI_CAP_IDENTITY | vehiqlabs_VCI_CAP_SIGN | vehiqlabs_VCI_CAP_FLUSH | vehiqlabs_VCI_CAP_ROUTING | vehiqlabs_VCI_CAP_CAN |
			vehiqlabs_VCI_CAP_CAN_FD | vehiqlabs_VCI_CAP_CAN_FILTER | vehiqlabs_VCI_CAP_CAN_RUNNING | vehiqlabs_VCI_CAP_CAN_RETIME |
			vehiqlabs_VCI_CAP_UART | vehiqlabs_VCI_CAP_UART_FIVE_BAUD | vehiqlabs_VCI_CAP_UART_AUTO_BAUD | vehiqlabs_VCI_CAP_UART_RETIME |
			vehiqlabs_VCI_CAP_J1850 | vehiqlabs_VCI_CAP_J1850_RETIME | vehiqlabs_VCI_CAP_ETHERNET | vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION;

		static_assert((declared & ~known) == 0, "the capabilities hold a bit that vehiqlabs_vci_base.h does not define: remove it");
		static_assert((declared & groups) != 0,
					  "the capabilities declare no bus group: declare vehiqlabs_VCI_CAP_CAN, vehiqlabs_VCI_CAP_UART, vehiqlabs_VCI_CAP_J1850 "
					  "or vehiqlabs_VCI_CAP_ETHERNET");
		static_assert(!has(vehiqlabs_VCI_CAP_SIGN) || has(vehiqlabs_VCI_CAP_IDENTITY),
					  "vehiqlabs_VCI_CAP_SIGN needs vehiqlabs_VCI_CAP_IDENTITY: declare it too");
		static_assert(!has(vehiqlabs_VCI_CAP_CAN_FD) || has(vehiqlabs_VCI_CAP_CAN),
					  "vehiqlabs_VCI_CAP_CAN_FD needs vehiqlabs_VCI_CAP_CAN: declare it too");
		static_assert(!has(vehiqlabs_VCI_CAP_CAN_FILTER) || has(vehiqlabs_VCI_CAP_CAN),
					  "vehiqlabs_VCI_CAP_CAN_FILTER needs vehiqlabs_VCI_CAP_CAN: declare it too");
		static_assert(!has(vehiqlabs_VCI_CAP_CAN_RUNNING) || has(vehiqlabs_VCI_CAP_CAN),
					  "vehiqlabs_VCI_CAP_CAN_RUNNING needs vehiqlabs_VCI_CAP_CAN: declare it too");
		static_assert(!has(vehiqlabs_VCI_CAP_CAN_RETIME) || has(vehiqlabs_VCI_CAP_CAN),
					  "vehiqlabs_VCI_CAP_CAN_RETIME needs vehiqlabs_VCI_CAP_CAN: declare it too");
		static_assert(!has(vehiqlabs_VCI_CAP_UART_FIVE_BAUD) || has(vehiqlabs_VCI_CAP_UART),
					  "vehiqlabs_VCI_CAP_UART_FIVE_BAUD needs vehiqlabs_VCI_CAP_UART: declare it too");
		static_assert(!has(vehiqlabs_VCI_CAP_UART_AUTO_BAUD) || has(vehiqlabs_VCI_CAP_UART_FIVE_BAUD),
					  "vehiqlabs_VCI_CAP_UART_AUTO_BAUD needs vehiqlabs_VCI_CAP_UART_FIVE_BAUD: declare it too");
		static_assert(!has(vehiqlabs_VCI_CAP_UART_RETIME) || has(vehiqlabs_VCI_CAP_UART),
					  "vehiqlabs_VCI_CAP_UART_RETIME needs vehiqlabs_VCI_CAP_UART: declare it too");
		static_assert(!has(vehiqlabs_VCI_CAP_J1850_RETIME) || has(vehiqlabs_VCI_CAP_J1850),
					  "vehiqlabs_VCI_CAP_J1850_RETIME needs vehiqlabs_VCI_CAP_J1850: declare it too");
		static_assert(!has(vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION) || has(vehiqlabs_VCI_CAP_ETHERNET),
					  "vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION needs vehiqlabs_VCI_CAP_ETHERNET: declare it too");

		using device_class = opened_class_t<I, device_opening>;

		static_assert(!has(vehiqlabs_VCI_CAP_RESET) || has_reset<device_class>,
					  "vehiqlabs_VCI_CAP_RESET is declared, so the device class needs: result reset()");
		static_assert(has(vehiqlabs_VCI_CAP_RESET) || !has_reset<device_class>,
					  "the device class has reset(), so declare vehiqlabs_VCI_CAP_RESET or remove reset()");
		static_assert(!has(vehiqlabs_VCI_CAP_BATTERY) || has_battery_voltage<device_class>,
					  "vehiqlabs_VCI_CAP_BATTERY is declared, so the device class needs: answer<std::uint32_t> battery_voltage()");
		static_assert(has(vehiqlabs_VCI_CAP_BATTERY) || !has_battery_voltage<device_class>,
					  "the device class has battery_voltage(), so declare vehiqlabs_VCI_CAP_BATTERY or remove battery_voltage()");
		static_assert(!has(vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE) || has_set_programming_voltage<device_class>,
					  "vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE is declared, so the device class needs: result "
					  "set_programming_voltage(std::uint32_t pin, std::uint32_t mode, std::uint32_t millivolts)");
		static_assert(has(vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE) || !has_set_programming_voltage<device_class>,
					  "the device class has set_programming_voltage(), so declare vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE or remove "
					  "set_programming_voltage()");
		static_assert(!has(vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE) || has_programming_voltage<device_class>,
					  "vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE is declared, so the device class needs: answer<std::uint32_t> "
					  "programming_voltage()");
		static_assert(has(vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE) || !has_programming_voltage<device_class>,
					  "the device class has programming_voltage(), so declare vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE or remove "
					  "programming_voltage()");
		static_assert(!has(vehiqlabs_VCI_CAP_IGNITION) || has_ignition_state<device_class>,
					  "vehiqlabs_VCI_CAP_IGNITION is declared, so the device class needs: answer<std::uint32_t> ignition_state(std::uint32_t "
					  "pin)");
		static_assert(has(vehiqlabs_VCI_CAP_IGNITION) || !has_ignition_state<device_class>,
					  "the device class has ignition_state(), so declare vehiqlabs_VCI_CAP_IGNITION or remove ignition_state()");
		static_assert(!has(vehiqlabs_VCI_CAP_IDENTITY) || has_identity<device_class>,
					  "vehiqlabs_VCI_CAP_IDENTITY is declared, so the device class needs: answer<vehiqlabs_vci_device_identity> identity()");
		static_assert(has(vehiqlabs_VCI_CAP_IDENTITY) || !has_identity<device_class>,
					  "the device class has identity(), so declare vehiqlabs_VCI_CAP_IDENTITY or remove identity()");
		static_assert(!has(vehiqlabs_VCI_CAP_SIGN) || has_sign<device_class>,
					  "vehiqlabs_VCI_CAP_SIGN is declared, so the device class needs: answer<vehiqlabs_vci_signature> sign(const "
					  "vehiqlabs_vci_challenge& challenge)");
		static_assert(has(vehiqlabs_VCI_CAP_SIGN) || !has_sign<device_class>,
					  "the device class has sign(), so declare vehiqlabs_VCI_CAP_SIGN or remove sign()");
		static_assert(!has(vehiqlabs_VCI_CAP_CAN_RUNNING) || has_can_running<device_class>,
					  "vehiqlabs_VCI_CAP_CAN_RUNNING is declared, so the device class needs: result can_running(vehiqlabs_vci_can_setup& setup)");
		static_assert(has(vehiqlabs_VCI_CAP_CAN_RUNNING) || !has_can_running<device_class>,
					  "the device class has can_running(), so declare vehiqlabs_VCI_CAP_CAN_RUNNING or remove can_running()");
		static_assert(!has(vehiqlabs_VCI_CAP_CAN) || has_can_check<device_class>,
					  "vehiqlabs_VCI_CAP_CAN is declared, so the device class needs: result can_check(const vehiqlabs_vci_can_setup& setup)");
		static_assert(has(vehiqlabs_VCI_CAP_CAN) || !has_can_check<device_class>,
					  "the device class has can_check(), so declare vehiqlabs_VCI_CAP_CAN or remove can_check()");
		static_assert(!has(vehiqlabs_VCI_CAP_CAN) || has_can_open<device_class>,
					  "vehiqlabs_VCI_CAP_CAN is declared, so the device class needs: opening<Can> can_open(const vehiqlabs_vci_can_setup& "
					  "setup, vehiqlabs_vci_channel_info& info)");
		static_assert(has(vehiqlabs_VCI_CAP_CAN) || !has_can_open<device_class>,
					  "the device class has can_open(), so declare vehiqlabs_VCI_CAP_CAN or remove can_open()");
		static_assert(!has(vehiqlabs_VCI_CAP_UART) || has_uart_check<device_class>,
					  "vehiqlabs_VCI_CAP_UART is declared, so the device class needs: result uart_check(const vehiqlabs_vci_uart_setup& setup)");
		static_assert(has(vehiqlabs_VCI_CAP_UART) || !has_uart_check<device_class>,
					  "the device class has uart_check(), so declare vehiqlabs_VCI_CAP_UART or remove uart_check()");
		static_assert(!has(vehiqlabs_VCI_CAP_UART) || has_uart_open<device_class>,
					  "vehiqlabs_VCI_CAP_UART is declared, so the device class needs: opening<Uart> uart_open(const vehiqlabs_vci_uart_setup& "
					  "setup, vehiqlabs_vci_channel_info& info)");
		static_assert(has(vehiqlabs_VCI_CAP_UART) || !has_uart_open<device_class>,
					  "the device class has uart_open(), so declare vehiqlabs_VCI_CAP_UART or remove uart_open()");
		static_assert(!has(vehiqlabs_VCI_CAP_J1850) || has_j1850_check<device_class>,
					  "vehiqlabs_VCI_CAP_J1850 is declared, so the device class needs: result j1850_check(const vehiqlabs_vci_j1850_setup& "
					  "setup)");
		static_assert(has(vehiqlabs_VCI_CAP_J1850) || !has_j1850_check<device_class>,
					  "the device class has j1850_check(), so declare vehiqlabs_VCI_CAP_J1850 or remove j1850_check()");
		static_assert(!has(vehiqlabs_VCI_CAP_J1850) || has_j1850_open<device_class>,
					  "vehiqlabs_VCI_CAP_J1850 is declared, so the device class needs: opening<J1850> j1850_open(const "
					  "vehiqlabs_vci_j1850_setup& setup, vehiqlabs_vci_channel_info& info)");
		static_assert(has(vehiqlabs_VCI_CAP_J1850) || !has_j1850_open<device_class>,
					  "the device class has j1850_open(), so declare vehiqlabs_VCI_CAP_J1850 or remove j1850_open()");
		static_assert(!has(vehiqlabs_VCI_CAP_ETHERNET) || has_ethernet_open<device_class>,
					  "vehiqlabs_VCI_CAP_ETHERNET is declared, so the device class needs: opening<Ethernet> ethernet_open(const "
					  "vehiqlabs_vci_ethernet_setup& setup, vehiqlabs_vci_channel_info& info)");
		static_assert(has(vehiqlabs_VCI_CAP_ETHERNET) || !has_ethernet_open<device_class>,
					  "the device class has ethernet_open(), so declare vehiqlabs_VCI_CAP_ETHERNET or remove ethernet_open()");

		static constexpr bool is_satisfied = true;
	};
}

#endif
