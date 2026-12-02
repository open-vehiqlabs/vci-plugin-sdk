#ifndef EXAMPLE_CPP_VCI_HPP
#define EXAMPLE_CPP_VCI_HPP

#include "../example_devices.h"

#include <algorithm>
#include <array>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <optional>
#include <span>
#include <string_view>
#include <vector>
#include <vehiqlabs_vci.hpp>

namespace example {
	using vehiqlabs::vci::answer;
	using vehiqlabs::vci::opening;
	using vehiqlabs::vci::result;
	using vehiqlabs::vci::text;

	constexpr std::uint64_t basic_capabilities = vehiqlabs_VCI_CAP_CAN;
	constexpr std::uint64_t full_capabilities = basic_capabilities | vehiqlabs_VCI_CAP_CAN_RETIME;

	class Can;

	class Bus {
	public:
		void unplug();

		std::mutex guard;
		std::condition_variable changed;
		std::uint64_t clock_ns = 0;
		std::optional<std::uint64_t> frames_until_unplug;
		bool is_unplugged = false;
		std::array<bool, EXAMPLE_DEVICE_COUNT> is_device_open{};
		std::array<Can*, EXAMPLE_DEVICE_COUNT> channels{};
	};

	template <class T>
	bool is_zero(const T& value) noexcept
	{
		return std::ranges::all_of(std::as_bytes(std::span{&value, 1}), [](std::byte byte) { return byte == std::byte{}; });
	}

	void describe(vehiqlabs_vci_channel_info& info, std::uint32_t flags) noexcept;

	class Can {
	public:
		Can(Bus& shared, std::size_t own_port, const vehiqlabs_vci_can_setup& opened) noexcept;
		Can(const Can&) = delete;
		Can& operator=(const Can&) = delete;
		~Can() = default;

		result close();
		result wait(std::uint64_t timeout_ns);
		void wake();
		result transmit(const vehiqlabs_vci_can_frame& frame, std::uint32_t& driver_status);
		answer<std::size_t> receive(std::span<vehiqlabs_vci_can_event> events);
		result set_timing(const vehiqlabs_vci_can_timing& nominal, const vehiqlabs_vci_can_timing& data);
		void lose();

	private:
		Can* peer() const noexcept;
		vehiqlabs_vci_can_event fault(std::uint32_t code, std::uint32_t driver_status) const noexcept;
		vehiqlabs_vci_can_event frame_event(std::uint32_t kind, std::uint32_t code, const vehiqlabs_vci_can_frame& frame) const noexcept;
		void push(const vehiqlabs_vci_can_event& event);
		std::optional<vehiqlabs_vci_can_event> pop();
		void deliver(const vehiqlabs_vci_can_frame& frame);

		Bus& bus;
		const std::size_t port;
		vehiqlabs_vci_can_setup setup;
		std::deque<vehiqlabs_vci_can_event> queue;
		bool is_woken = false;
		bool is_stopped = false;
		bool is_overrun = false;
	};

	class Device {
	public:
		Device(Bus& shared, std::size_t own_port) noexcept;
		Device(const Device&) = delete;
		Device& operator=(const Device&) = delete;
		~Device() = default;

		result close();
		std::uint64_t capabilities() const noexcept;
		result can_check(const vehiqlabs_vci_can_setup& setup) const;
		opening<Can> can_open(const vehiqlabs_vci_can_setup& setup, vehiqlabs_vci_channel_info& info);

	private:
		Bus& bus;
		const std::size_t port;
	};

	class Instance {
	public:
		static constexpr std::uint64_t capabilities = full_capabilities | basic_capabilities;

		Instance() = default;
		Instance(const Instance&) = delete;
		Instance& operator=(const Instance&) = delete;
		~Instance();

		static opening<Instance> open(const vehiqlabs_vci_host& host, std::string_view config);
		static std::array<vehiqlabs_vci_module_type, EXAMPLE_MODULE_TYPE_COUNT> module_types() noexcept;
		static answer<std::array<vehiqlabs_vci_route, 1>> module_routes(std::uint32_t type) noexcept;
		std::vector<vehiqlabs_vci_device_entry> devices();
		opening<Device> device_open(std::uint64_t key, vehiqlabs_vci_device_info& info);

	private:
		Bus bus;
	};
}

#endif
