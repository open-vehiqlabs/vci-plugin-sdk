#ifndef vehiqlabs_VCI_DEVICE_FUNCTIONS_HPP
#define vehiqlabs_VCI_DEVICE_FUNCTIONS_HPP

#include "vehiqlabs_vci_boundary.hpp"
#include "vehiqlabs_vci_contract.hpp"

#include <cstdint>
#include <memory>
#include <utility>

namespace vehiqlabs::vci::detail {
	template <class I>
	struct device_functions {
		using contract = capability_contract<I>;
		using device_class = typename contract::device_class;

		static std::uint64_t mask(const device_class& device)
		{
			if constexpr (requires {
							  { device.capabilities() } -> std::convertible_to<std::uint64_t>;
						  })
				return contract::declared & device.capabilities();
			else
				return contract::declared;
		}

		template <std::uint64_t Bit, class F>
		static result on_device(vehiqlabs_vci_device* handle, F&& call) noexcept
		{
			return guarded([handle, &call]() -> result {
				device_class& device = object_of<device_class>(handle);
				if ((mask(device) & Bit) != Bit)
					return vehiqlabs_VCI_UNSUPPORTED;
				return std::forward<F>(call)(device);
			});
		}

		template <class T>
		static result close_object(T* object) noexcept
		{
			const std::unique_ptr<T> owned{object};
			if constexpr (has_close<T>)
				return guarded([&owned] { return owned->close(); });
			else
				return vehiqlabs_VCI_OK;
		}

		static result vehiqlabs_VCI_CALL close(vehiqlabs_vci_instance* instance) noexcept
		{
			return close_object(&object_of<I>(instance));
		}

		static result vehiqlabs_VCI_CALL module_types(vehiqlabs_vci_instance* instance, vehiqlabs_vci_module_type* types, std::uint32_t capacity,
													  std::uint32_t* count) noexcept
		{
			return guarded([instance, types, capacity, count] {
				return list<vehiqlabs_vci_module_type>(object_of<I>(instance).module_types(), types, capacity, count);
			});
		}

		static result vehiqlabs_VCI_CALL module_routes(vehiqlabs_vci_instance* instance, std::uint32_t type, vehiqlabs_vci_route* routes,
													   std::uint32_t capacity, std::uint32_t* count) noexcept
		{
			return guarded([instance, type, routes, capacity, count] {
				return list<vehiqlabs_vci_route>(object_of<I>(instance).module_routes(type), routes, capacity, count);
			});
		}

		static result vehiqlabs_VCI_CALL devices(vehiqlabs_vci_instance* instance, vehiqlabs_vci_device_entry* entries, std::uint32_t capacity,
												 std::uint32_t* count) noexcept
		{
			return guarded([instance, entries, capacity, count] {
				return list<vehiqlabs_vci_device_entry>(object_of<I>(instance).devices(), entries, capacity, count);
			});
		}

		static result vehiqlabs_VCI_CALL device_open(vehiqlabs_vci_instance* instance, std::uint64_t key, vehiqlabs_vci_device** device,
													 vehiqlabs_vci_device_info* info) noexcept
		{
			return guarded([instance, key, device, info]() -> result {
				vehiqlabs_vci_device_info filled{};
				auto opened = object_of<I>(instance).device_open(key, filled);
				if (!opened)
					return failure_of(opened.error());
				if (*opened == nullptr)
					return vehiqlabs_VCI_IO;
				*info = filled;
				*device = handle_of<vehiqlabs_vci_device>(opened->release());
				return vehiqlabs_VCI_OK;
			});
		}

		static result vehiqlabs_VCI_CALL device_close(vehiqlabs_vci_device* device) noexcept
		{
			return close_object(&object_of<device_class>(device));
		}

		static result vehiqlabs_VCI_CALL device_reset(vehiqlabs_vci_device* device) noexcept
		{
			return on_device<vehiqlabs_VCI_CAP_RESET>(device, [](device_class& own) { return own.reset(); });
		}

		static result vehiqlabs_VCI_CALL battery_voltage(vehiqlabs_vci_device* device, std::uint32_t* millivolts) noexcept
		{
			return on_device<vehiqlabs_VCI_CAP_BATTERY>(
				device, [millivolts](device_class& own) { return give<std::uint32_t>(own.battery_voltage(), millivolts); });
		}

		static result vehiqlabs_VCI_CALL set_programming_voltage(vehiqlabs_vci_device* device, std::uint32_t pin, std::uint32_t mode,
																 std::uint32_t millivolts) noexcept
		{
			return on_device<vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE>(
				device, [pin, mode, millivolts](device_class& own) { return own.set_programming_voltage(pin, mode, millivolts); });
		}

		static result vehiqlabs_VCI_CALL programming_voltage(vehiqlabs_vci_device* device, std::uint32_t* millivolts) noexcept
		{
			return on_device<vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE>(
				device, [millivolts](device_class& own) { return give<std::uint32_t>(own.programming_voltage(), millivolts); });
		}

		static result vehiqlabs_VCI_CALL ignition_state(vehiqlabs_vci_device* device, std::uint32_t pin, std::uint32_t* state) noexcept
		{
			return on_device<vehiqlabs_VCI_CAP_IGNITION>(device,
														 [pin, state](device_class& own) { return give<std::uint32_t>(own.ignition_state(pin), state); });
		}

		static result vehiqlabs_VCI_CALL device_identity(vehiqlabs_vci_device* device, vehiqlabs_vci_device_identity* identity) noexcept
		{
			return on_device<vehiqlabs_VCI_CAP_IDENTITY>(
				device, [identity](device_class& own) { return give<vehiqlabs_vci_device_identity>(own.identity(), identity); });
		}

		static result vehiqlabs_VCI_CALL device_sign(vehiqlabs_vci_device* device, const vehiqlabs_vci_challenge* challenge,
													 vehiqlabs_vci_signature* signature) noexcept
		{
			return on_device<vehiqlabs_VCI_CAP_SIGN>(
				device, [challenge, signature](device_class& own) { return give<vehiqlabs_vci_signature>(own.sign(*challenge), signature); });
		}

		static result vehiqlabs_VCI_CALL can_running(vehiqlabs_vci_device* device, vehiqlabs_vci_can_setup* setup) noexcept
		{
			return on_device<vehiqlabs_VCI_CAP_CAN | vehiqlabs_VCI_CAP_CAN_RUNNING>(device, [setup](device_class& own) -> result {
				vehiqlabs_vci_can_setup running = *setup;
				const result read = own.can_running(running);
				if (read == vehiqlabs_VCI_OK)
					*setup = running;
				return read;
			});
		}

		static result vehiqlabs_VCI_CALL can_check(vehiqlabs_vci_device* device, const vehiqlabs_vci_can_setup* setup) noexcept
		{
			return on_device<vehiqlabs_VCI_CAP_CAN>(device, [setup](device_class& own) { return own.can_check(*setup); });
		}

		static result vehiqlabs_VCI_CALL can_open(vehiqlabs_vci_device* device, const vehiqlabs_vci_can_setup* setup, vehiqlabs_vci_channel** channel,
												  vehiqlabs_vci_channel_info* info) noexcept
		{
			return on_device<vehiqlabs_VCI_CAP_CAN>(device, [setup, channel, info](device_class& own) {
				vehiqlabs_vci_channel_info filled{};
				return open_channel(own.can_open(*setup, filled), mask(own), filled, channel, info);
			});
		}

		static result vehiqlabs_VCI_CALL uart_check(vehiqlabs_vci_device* device, const vehiqlabs_vci_uart_setup* setup) noexcept
		{
			return on_device<vehiqlabs_VCI_CAP_UART>(device, [setup](device_class& own) { return own.uart_check(*setup); });
		}

		static result vehiqlabs_VCI_CALL uart_open(vehiqlabs_vci_device* device, const vehiqlabs_vci_uart_setup* setup, vehiqlabs_vci_channel** channel,
												   vehiqlabs_vci_channel_info* info) noexcept
		{
			return on_device<vehiqlabs_VCI_CAP_UART>(device, [setup, channel, info](device_class& own) {
				vehiqlabs_vci_channel_info filled{};
				return open_channel(own.uart_open(*setup, filled), mask(own), filled, channel, info);
			});
		}

		static result vehiqlabs_VCI_CALL j1850_check(vehiqlabs_vci_device* device, const vehiqlabs_vci_j1850_setup* setup) noexcept
		{
			return on_device<vehiqlabs_VCI_CAP_J1850>(device, [setup](device_class& own) { return own.j1850_check(*setup); });
		}

		static result vehiqlabs_VCI_CALL j1850_open(vehiqlabs_vci_device* device, const vehiqlabs_vci_j1850_setup* setup, vehiqlabs_vci_channel** channel,
													vehiqlabs_vci_channel_info* info) noexcept
		{
			return on_device<vehiqlabs_VCI_CAP_J1850>(device, [setup, channel, info](device_class& own) {
				vehiqlabs_vci_channel_info filled{};
				return open_channel(own.j1850_open(*setup, filled), mask(own), filled, channel, info);
			});
		}

		static result vehiqlabs_VCI_CALL ethernet_open(vehiqlabs_vci_device* device, const vehiqlabs_vci_ethernet_setup* setup,
													   vehiqlabs_vci_channel** channel, vehiqlabs_vci_channel_info* info) noexcept
		{
			return on_device<vehiqlabs_VCI_CAP_ETHERNET>(device, [setup, channel, info](device_class& own) {
				vehiqlabs_vci_channel_info filled{};
				return open_channel(own.ethernet_open(*setup, filled), mask(own), filled, channel, info);
			});
		}
	};
}

#endif
