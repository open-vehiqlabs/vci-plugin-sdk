#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <vehiqlabs_vci.hpp>

#define REJECTED_NONE 0
#define REJECTED_FLUSH_MISSING 1
#define REJECTED_FLUSH_UNDECLARED 2
#define REJECTED_RUNNING_WITHOUT_CAN 3
#define REJECTED_BIT_WITHOUT_MEMBER 4
#define REJECTED_MEMBER_WITHOUT_BIT 5
#define REJECTED_TEXT 6

#define DECLARES_FLUSH                                                                                                                                    \
	(REJECTED == REJECTED_NONE || REJECTED == REJECTED_FLUSH_MISSING || REJECTED == REJECTED_RUNNING_WITHOUT_CAN ||                                       \
	 REJECTED == REJECTED_BIT_WITHOUT_MEMBER)

namespace {
	using vehiqlabs::vci::answer;
	using vehiqlabs::vci::opening;
	using vehiqlabs::vci::result;

	class Can {
	public:
		result wait(std::uint64_t)
		{
			return vehiqlabs_VCI_OK;
		}

		void wake()
		{
		}

		result transmit(const vehiqlabs_vci_can_frame&, std::uint32_t&)
		{
			return vehiqlabs_VCI_OK;
		}

		answer<std::size_t> receive(std::span<vehiqlabs_vci_can_event>)
		{
			return 0;
		}

#if (DECLARES_FLUSH && REJECTED != REJECTED_FLUSH_MISSING) || REJECTED == REJECTED_FLUSH_UNDECLARED
		result flush()
		{
			return vehiqlabs_VCI_OK;
		}
#endif
	};

	class Uart {
	public:
		result wait(std::uint64_t)
		{
			return vehiqlabs_VCI_OK;
		}

		void wake()
		{
		}

		result send(const vehiqlabs_vci_uart_pattern&, std::uint32_t&)
		{
			return vehiqlabs_VCI_OK;
		}

		answer<std::size_t> receive(std::span<vehiqlabs_vci_uart_event>)
		{
			return 0;
		}

#if DECLARES_FLUSH
		result flush()
		{
			return vehiqlabs_VCI_OK;
		}
#endif
	};

	class Device {
	public:
#if REJECTED != REJECTED_RUNNING_WITHOUT_CAN
		result can_check(const vehiqlabs_vci_can_setup&)
		{
			return vehiqlabs_VCI_OK;
		}

		opening<Can> can_open(const vehiqlabs_vci_can_setup&, vehiqlabs_vci_channel_info&)
		{
			return nullptr;
		}
#else
		result can_running(vehiqlabs_vci_can_setup&)
		{
			return vehiqlabs_VCI_OK;
		}
#endif

		result uart_check(const vehiqlabs_vci_uart_setup&)
		{
			return vehiqlabs_VCI_OK;
		}

		opening<Uart> uart_open(const vehiqlabs_vci_uart_setup&, vehiqlabs_vci_channel_info&)
		{
			return nullptr;
		}

#if REJECTED == REJECTED_MEMBER_WITHOUT_BIT
		result reset()
		{
			return vehiqlabs_VCI_OK;
		}
#endif
	};

	class Instance {
	public:
#if REJECTED == REJECTED_FLUSH_MISSING || REJECTED == REJECTED_NONE
		static constexpr std::uint64_t capabilities = vehiqlabs_VCI_CAP_CAN | vehiqlabs_VCI_CAP_UART | vehiqlabs_VCI_CAP_FLUSH;
#elif REJECTED == REJECTED_RUNNING_WITHOUT_CAN
		static constexpr std::uint64_t capabilities = vehiqlabs_VCI_CAP_UART | vehiqlabs_VCI_CAP_CAN_RUNNING | vehiqlabs_VCI_CAP_FLUSH;
#elif REJECTED == REJECTED_BIT_WITHOUT_MEMBER
		static constexpr std::uint64_t capabilities = vehiqlabs_VCI_CAP_CAN | vehiqlabs_VCI_CAP_UART | vehiqlabs_VCI_CAP_FLUSH | vehiqlabs_VCI_CAP_RESET;
#else
		static constexpr std::uint64_t capabilities = vehiqlabs_VCI_CAP_CAN | vehiqlabs_VCI_CAP_UART;
#endif

		static opening<Instance> open(const vehiqlabs_vci_host&, std::string_view)
		{
			return nullptr;
		}

		std::array<vehiqlabs_vci_module_type, 1> module_types()
		{
#if REJECTED == REJECTED_TEXT
			constexpr vehiqlabs::vci::text name{"it's"};
#else
			constexpr vehiqlabs::vci::text name{"Example_Loopback"};
#endif
			std::array<vehiqlabs_vci_module_type, 1> types{};
			name.write(types[0].name);
			return types;
		}

		std::array<vehiqlabs_vci_route, 1> module_routes(std::uint32_t)
		{
			return {};
		}

		std::array<vehiqlabs_vci_device_entry, 1> devices()
		{
			return {};
		}

		opening<Device> device_open(std::uint64_t, vehiqlabs_vci_device_info&)
		{
			return nullptr;
		}
	};
}

vehiqlabs::vci::result rejected_entry(const vehiqlabs_vci_host* host, vehiqlabs_vci_table* table);

vehiqlabs::vci::result rejected_entry(const vehiqlabs_vci_host* host, vehiqlabs_vci_table* table)
{
	return vehiqlabs::vci::enter<Instance>(host, table);
}
