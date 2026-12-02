#ifndef TWO_PORT_HPP
#define TWO_PORT_HPP

#include <array>
#include <can_checks.hpp>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <event_queue.hpp>
#include <mutex>
#include <span>
#include <string_view>
#include <vector>
#include <vehiqlabs_vci.hpp>

namespace two_port {
	using vehiqlabs::vci::answer;
	using vehiqlabs::vci::opening;
	using vehiqlabs::vci::result;
	using vehiqlabs::vci::text;

	constexpr std::size_t port_count = 2;
	constexpr std::uint64_t device_key = 1;
	constexpr std::array<std::array<std::uint32_t, 2>, port_count> pins_of{{{6, 14}, {3, 11}}};
	constexpr std::array<std::uint32_t, 3> rates{125'000, 250'000, 500'000};

	class Can;

	class Hardware {
	public:
		std::mutex guard;
		std::condition_variable changed;
		std::uint64_t clock_ns = 0;
		bool is_device_open = false;
		std::array<Can*, port_count> ports{};
	};

	class Can {
	public:
		Can(Hardware& shared, std::size_t own_port, const vehiqlabs_vci_can_setup& opened) noexcept;
		Can(const Can&) = delete;
		Can& operator=(const Can&) = delete;
		~Can() = default;

		result close();
		result wait(std::uint64_t timeout_ns);
		void wake();
		result transmit(const vehiqlabs_vci_can_frame& frame, std::uint32_t& driver_status);
		answer<std::size_t> receive(std::span<vehiqlabs_vci_can_event> events);

	private:
		vehiqlabs_vci_can_event event_of(std::uint32_t kind, std::uint32_t code, const vehiqlabs_vci_can_frame* frame) const;
		void deliver(const vehiqlabs_vci_can_frame& frame);

		Hardware& hardware;
		const std::size_t port;
		const vehiqlabs_vci_can_setup setup;
		example::EventQueue queue;
		bool is_stopped = false;
	};

	class Device {
	public:
		explicit Device(Hardware& shared) noexcept;
		Device(const Device&) = delete;
		Device& operator=(const Device&) = delete;
		~Device() = default;

		result close();
		result can_check(const vehiqlabs_vci_can_setup& setup) const;
		opening<Can> can_open(const vehiqlabs_vci_can_setup& setup, vehiqlabs_vci_channel_info& info);

	private:
		Hardware& hardware;
	};

	class Instance {
	public:
		static constexpr std::uint64_t capabilities = vehiqlabs_VCI_CAP_CAN;

		static opening<Instance> open(const vehiqlabs_vci_host& host, std::string_view config);
		static std::array<vehiqlabs_vci_module_type, 1> module_types() noexcept;
		static answer<std::array<vehiqlabs_vci_route, port_count>> module_routes(std::uint32_t type) noexcept;
		static std::vector<vehiqlabs_vci_device_entry> devices();
		static opening<Device> device_open(std::uint64_t key, vehiqlabs_vci_device_info& info);
	};
}

#endif
