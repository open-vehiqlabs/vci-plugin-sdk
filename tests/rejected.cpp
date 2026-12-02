#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <vehiqlabs_vci.hpp>

namespace rejected {
#if defined(REJECTED_REMOVED_BITS)
	constexpr std::uint64_t removed_bits = REJECTED_REMOVED_BITS;
#else
	constexpr std::uint64_t removed_bits = 0;
#endif

#if defined(REJECTED_ADDED_BITS)
	constexpr std::uint64_t added_bits = REJECTED_ADDED_BITS;
#else
	constexpr std::uint64_t added_bits = 0;
#endif

	using vehiqlabs::vci::answer;
	using vehiqlabs::vci::opening;
	using vehiqlabs::vci::result;

	constexpr std::uint64_t every_capability =
		vehiqlabs_VCI_CAP_RESET | vehiqlabs_VCI_CAP_BATTERY | vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE | vehiqlabs_VCI_CAP_IGNITION |
		vehiqlabs_VCI_CAP_IDENTITY | vehiqlabs_VCI_CAP_SIGN | vehiqlabs_VCI_CAP_FLUSH | vehiqlabs_VCI_CAP_ROUTING | vehiqlabs_VCI_CAP_CAN |
		vehiqlabs_VCI_CAP_CAN_FD | vehiqlabs_VCI_CAP_CAN_FILTER | vehiqlabs_VCI_CAP_CAN_RUNNING | vehiqlabs_VCI_CAP_CAN_RETIME | vehiqlabs_VCI_CAP_UART |
		vehiqlabs_VCI_CAP_UART_FIVE_BAUD | vehiqlabs_VCI_CAP_UART_AUTO_BAUD | vehiqlabs_VCI_CAP_UART_RETIME | vehiqlabs_VCI_CAP_J1850 |
		vehiqlabs_VCI_CAP_J1850_RETIME | vehiqlabs_VCI_CAP_ETHERNET | vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION;

	class Can {
	public:
#if !defined(REJECTED_NO_WAIT)
		result wait(std::uint64_t);
#endif
#if !defined(REJECTED_NO_WAKE)
		void wake();
#endif
#if !defined(REJECTED_NO_FLUSH)
		result flush();
#endif
#if !defined(REJECTED_NO_CAN_TRANSMIT)
		result transmit(const vehiqlabs_vci_can_frame&, std::uint32_t&);
#endif
#if !defined(REJECTED_NO_CAN_RECEIVE)
		answer<std::size_t> receive(std::span<vehiqlabs_vci_can_event>);
#endif
#if !defined(REJECTED_NO_ACCEPT)
		result accept(std::span<const vehiqlabs_vci_can_id>);
#endif
#if !defined(REJECTED_NO_SET_TIMING)
		result set_timing(const vehiqlabs_vci_can_timing&, const vehiqlabs_vci_can_timing&);
#endif
	};

	class Uart {
	public:
		result wait(std::uint64_t);
		void wake();
		result flush();
#if !defined(REJECTED_NO_UART_SEND)
		result send(const vehiqlabs_vci_uart_pattern&, std::uint32_t&);
#endif
#if !defined(REJECTED_NO_UART_RECEIVE)
		answer<std::size_t> receive(std::span<vehiqlabs_vci_uart_event>);
#endif
#if !defined(REJECTED_NO_SET_BAUD_RATE)
		result set_baud_rate(std::uint32_t);
#endif
	};

	class J1850 {
	public:
		result wait(std::uint64_t);
		void wake();
		result flush();
#if !defined(REJECTED_NO_J1850_TRANSMIT)
		result transmit(const vehiqlabs_vci_j1850_frame&, std::uint32_t&);
#endif
#if !defined(REJECTED_NO_J1850_RECEIVE)
		answer<std::size_t> receive(std::span<vehiqlabs_vci_j1850_event>);
#endif
#if !defined(REJECTED_NO_SET_BIT_RATE)
		result set_bit_rate(std::uint32_t);
#endif
	};

	class Socket {
	public:
		result wait(std::uint64_t);
		void wake();
		result flush();
#if !defined(REJECTED_NO_IP_SEND)
		result send(const vehiqlabs_vci_ip_packet&, std::uint32_t&);
#endif
#if !defined(REJECTED_NO_IP_RECEIVE)
		answer<std::size_t> receive(std::span<vehiqlabs_vci_ip_event>);
#endif
	};

	class Ethernet {
	public:
		result wait(std::uint64_t);
		void wake();
		result flush();
#if !defined(REJECTED_NO_ETHERNET_STATE)
		answer<vehiqlabs_vci_ethernet_state> state();
#endif
#if !defined(REJECTED_NO_ETHERNET_RECEIVE)
		answer<std::size_t> receive(std::span<vehiqlabs_vci_ethernet_event>);
#endif
#if !defined(REJECTED_NO_ETHERNET_ADDRESSES)
		std::array<vehiqlabs_vci_interface_address, 1> addresses();
#endif
#if !defined(REJECTED_NO_IP_OPEN)
		opening<Socket> ip_open(const vehiqlabs_vci_ip_setup&, vehiqlabs_vci_channel_info&);
#endif
#if !defined(REJECTED_NO_SET_ACTIVATION)
		result set_activation(bool);
#endif
	};

	class Device {
	public:
#if !defined(REJECTED_NO_RESET)
		result reset();
#endif
#if !defined(REJECTED_NO_BATTERY_VOLTAGE)
		answer<std::uint32_t> battery_voltage();
#endif
#if !defined(REJECTED_NO_SET_PROGRAMMING_VOLTAGE)
		result set_programming_voltage(std::uint32_t, std::uint32_t, std::uint32_t);
#endif
#if !defined(REJECTED_NO_PROGRAMMING_VOLTAGE)
		answer<std::uint32_t> programming_voltage();
#endif
#if !defined(REJECTED_NO_IGNITION_STATE)
		answer<std::uint32_t> ignition_state(std::uint32_t);
#endif
#if !defined(REJECTED_NO_IDENTITY)
		answer<vehiqlabs_vci_device_identity> identity();
#endif
#if !defined(REJECTED_NO_SIGN)
		answer<vehiqlabs_vci_signature> sign(const vehiqlabs_vci_challenge&);
#endif
#if !defined(REJECTED_NO_CAN_RUNNING)
		result can_running(vehiqlabs_vci_can_setup&);
#endif
#if !defined(REJECTED_NO_CAN_CHECK)
		result can_check(const vehiqlabs_vci_can_setup&);
#endif
#if !defined(REJECTED_NO_CAN_OPEN)
		opening<Can> can_open(const vehiqlabs_vci_can_setup&, vehiqlabs_vci_channel_info&);
#endif
#if !defined(REJECTED_NO_UART_CHECK)
		result uart_check(const vehiqlabs_vci_uart_setup&);
#endif
#if !defined(REJECTED_NO_UART_OPEN)
		opening<Uart> uart_open(const vehiqlabs_vci_uart_setup&, vehiqlabs_vci_channel_info&);
#endif
#if !defined(REJECTED_NO_J1850_CHECK)
		result j1850_check(const vehiqlabs_vci_j1850_setup&);
#endif
#if !defined(REJECTED_NO_J1850_OPEN)
		opening<J1850> j1850_open(const vehiqlabs_vci_j1850_setup&, vehiqlabs_vci_channel_info&);
#endif
#if !defined(REJECTED_NO_ETHERNET_OPEN)
		opening<Ethernet> ethernet_open(const vehiqlabs_vci_ethernet_setup&, vehiqlabs_vci_channel_info&);
#endif
	};

	class Instance {
	public:
#if !defined(REJECTED_NO_CAPABILITIES)
		static constexpr std::uint64_t capabilities = (every_capability | added_bits) & ~removed_bits;
#endif
#if !defined(REJECTED_NO_OPEN)
		static opening<Instance> open(const vehiqlabs_vci_host&, std::string_view);
#endif
#if !defined(REJECTED_NO_MODULE_TYPES)
		std::array<vehiqlabs_vci_module_type, 1> module_types()
		{
#if defined(REJECTED_TEXT)
			constexpr vehiqlabs::vci::text name{"it's"};
#else
			constexpr vehiqlabs::vci::text name{"Example_Model"};
#endif
			std::array<vehiqlabs_vci_module_type, 1> types{};
			name.write(types[0].name);
			return types;
		}
#endif
#if !defined(REJECTED_NO_MODULE_ROUTES)
		std::array<vehiqlabs_vci_route, 1> module_routes(std::uint32_t);
#endif
#if !defined(REJECTED_NO_DEVICES)
		std::array<vehiqlabs_vci_device_entry, 1> devices();
#endif
#if !defined(REJECTED_NO_DEVICE_OPEN)
		opening<Device> device_open(std::uint64_t, vehiqlabs_vci_device_info&);
#endif
	};
}

vehiqlabs::vci::result rejected_entry(const vehiqlabs_vci_host* host, vehiqlabs_vci_table* table);

vehiqlabs::vci::result rejected_entry(const vehiqlabs_vci_host* host, vehiqlabs_vci_table* table)
{
	return vehiqlabs::vci::enter<rejected::Instance>(host, table);
}
