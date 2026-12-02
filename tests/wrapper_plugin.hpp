#ifndef WRAPPER_PLUGIN_HPP
#define WRAPPER_PLUGIN_HPP

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>
#include <vehiqlabs_vci.hpp>

namespace wrapper_test {
	using vehiqlabs::vci::answer;
	using vehiqlabs::vci::opening;
	using vehiqlabs::vci::result;
	using vehiqlabs::vci::text;

	struct failure {};

#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
	inline constexpr bool can_throw = true;

	[[noreturn]] inline void fail()
	{
		throw failure{};
	}
#else
	inline constexpr bool can_throw = false;

	inline void fail()
	{
	}
#endif

	inline int& destroyed()
	{
		static int count = 0;
		return count;
	}

	inline int& wakes()
	{
		static int count = 0;
		return count;
	}

	constexpr std::uint64_t all =
		vehiqlabs_VCI_CAP_RESET | vehiqlabs_VCI_CAP_BATTERY | vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE | vehiqlabs_VCI_CAP_IGNITION |
		vehiqlabs_VCI_CAP_IDENTITY | vehiqlabs_VCI_CAP_SIGN | vehiqlabs_VCI_CAP_FLUSH | vehiqlabs_VCI_CAP_ROUTING | vehiqlabs_VCI_CAP_CAN |
		vehiqlabs_VCI_CAP_CAN_FD | vehiqlabs_VCI_CAP_CAN_FILTER | vehiqlabs_VCI_CAP_CAN_RUNNING | vehiqlabs_VCI_CAP_CAN_RETIME | vehiqlabs_VCI_CAP_UART |
		vehiqlabs_VCI_CAP_UART_FIVE_BAUD | vehiqlabs_VCI_CAP_UART_AUTO_BAUD | vehiqlabs_VCI_CAP_UART_RETIME | vehiqlabs_VCI_CAP_J1850 |
		vehiqlabs_VCI_CAP_J1850_RETIME | vehiqlabs_VCI_CAP_ETHERNET | vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION;

	class Line {
	public:
		Line() = default;
		Line(const Line&) = delete;
		Line& operator=(const Line&) = delete;

		~Line()
		{
			++destroyed();
		}

		result close()
		{
			return vehiqlabs_VCI_IO;
		}

		result wait(std::uint64_t timeout_ns)
		{
			if (timeout_ns == 1)
				fail();
			return vehiqlabs_VCI_OK;
		}

		void wake()
		{
			if (++wakes() == 1)
				fail();
		}

		result flush()
		{
			return vehiqlabs_VCI_OK;
		}

		result transmit(const vehiqlabs_vci_can_frame& frame, std::uint32_t& driver_status)
		{
			if (frame.id == 0x123)
				return vehiqlabs_VCI_INVALID;
			driver_status = 7;
			if (frame.id == 0x666)
				fail();
			return vehiqlabs_VCI_OK;
		}

		result transmit(const vehiqlabs_vci_j1850_frame&, std::uint32_t& driver_status)
		{
			driver_status = 8;
			return vehiqlabs_VCI_BUSY;
		}

		result send(const vehiqlabs_vci_uart_pattern&, std::uint32_t& driver_status)
		{
			driver_status = 9;
			return vehiqlabs_VCI_OK;
		}

		result send(const vehiqlabs_vci_ip_packet&, std::uint32_t& driver_status)
		{
			driver_status = 10;
			return vehiqlabs_VCI_OK;
		}

		template <class Event>
		answer<std::size_t> receive(std::span<Event> events)
		{
			if (events.size() == 2)
				return std::unexpected{vehiqlabs_VCI_LOST};
			if (events.size() == 3)
				return 5;
			if (!events.empty())
				events[0].kind = vehiqlabs_VCI_EVENT_FRAME;
			return events.empty() ? 0 : 1;
		}

		result accept(std::span<const vehiqlabs_vci_can_id> ids)
		{
			return ids.size() == 2 ? vehiqlabs_VCI_OK : vehiqlabs_VCI_INVALID;
		}

		result set_timing(const vehiqlabs_vci_can_timing& nominal, const vehiqlabs_vci_can_timing&)
		{
			return nominal.bit_rate == 0 ? vehiqlabs_VCI_INVALID : vehiqlabs_VCI_OK;
		}

		result set_baud_rate(std::uint32_t baud_rate)
		{
			return baud_rate == 10400 ? vehiqlabs_VCI_OK : vehiqlabs_VCI_UNSUPPORTED;
		}

		result set_bit_rate(std::uint32_t bit_rate)
		{
			return bit_rate == 10400 ? vehiqlabs_VCI_OK : vehiqlabs_VCI_UNSUPPORTED;
		}

		answer<vehiqlabs_vci_ethernet_state> state()
		{
			return vehiqlabs_vci_ethernet_state{.flags = vehiqlabs_VCI_ETHERNET_STATE_FLAG_LINK_UP, .reserved = {}};
		}

		std::vector<vehiqlabs_vci_interface_address> addresses()
		{
			return {vehiqlabs_vci_interface_address{.family = vehiqlabs_VCI_IP_FAMILY_IPV4, .prefix = 24, .reserved = {}, .bytes = {192, 168, 0, 2}}};
		}

		result set_activation(bool is_active)
		{
			return is_active ? vehiqlabs_VCI_OK : vehiqlabs_VCI_IO;
		}

		opening<Line> ip_open(const vehiqlabs_vci_ip_setup& setup, vehiqlabs_vci_channel_info& info)
		{
			if (setup.local_port == 1)
				return std::unexpected{vehiqlabs_VCI_CONFLICT};
			info.time_source = vehiqlabs_VCI_TIME_DRIVER;
			return std::make_unique<Line>();
		}
	};
}

#endif
