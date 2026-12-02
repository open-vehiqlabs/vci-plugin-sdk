#ifndef vehiqlabs_VCI_CONCEPTS_HPP
#define vehiqlabs_VCI_CONCEPTS_HPP

#include "vehiqlabs_vci_text.hpp"

#include <concepts>
#include <cstdint>
#include <expected>
#include <ranges>
#include <string_view>
#include <type_traits>
#include <utility>

namespace vehiqlabs::vci::detail {
	template <class T>
	struct expected_of : std::false_type {};

	template <class T>
	struct expected_of<std::expected<T, result>> : std::true_type {
		using type = T;
	};

	template <class T>
	struct opened_of : std::false_type {};

	template <class T>
	struct opened_of<opening<T>> : std::true_type {
		using type = T;
	};

	template <class T>
	concept opener = opened_of<T>::value;

	template <class T>
	using opened = typename opened_of<std::remove_cvref_t<T>>::type;

	template <class T, class Value>
	concept answers = std::convertible_to<T, answer<Value>>;

	template <class T>
	concept outcome = std::convertible_to<T, result>;

	template <class R, class Record>
	concept records = std::ranges::sized_range<R> && std::same_as<std::ranges::range_value_t<R>, Record>;

	template <class T, class Record>
	concept listing = records<std::remove_cvref_t<T>, Record> ||
					  (expected_of<std::remove_cvref_t<T>>::value && records<typename expected_of<std::remove_cvref_t<T>>::type, Record>);

	template <class T>
	concept has_close = requires(T& object) {
		{ object.close() } -> outcome;
	};

	template <class I>
	concept has_capabilities = requires {
		{ I::capabilities } -> std::convertible_to<std::uint64_t>;
	};

	template <class I>
	concept has_open = requires(const vehiqlabs_vci_host& host, std::string_view config) {
		{ I::open(host, config) } -> std::same_as<opening<I>>;
	};

	template <class I>
	concept has_module_types = requires(I& instance) {
		{ instance.module_types() } -> listing<vehiqlabs_vci_module_type>;
	};

	template <class I>
	concept has_module_routes = requires(I& instance, std::uint32_t type) {
		{ instance.module_routes(type) } -> listing<vehiqlabs_vci_route>;
	};

	template <class I>
	concept has_devices = requires(I& instance) {
		{ instance.devices() } -> listing<vehiqlabs_vci_device_entry>;
	};

	template <class I>
	using device_opening = decltype(std::declval<I&>().device_open(std::uint64_t{}, std::declval<vehiqlabs_vci_device_info&>()));

	template <class I>
	concept has_device_open = opener<device_opening<I>>;

	template <class D>
	concept has_reset = requires(D& device) {
		{ device.reset() } -> outcome;
	};

	template <class D>
	concept has_battery_voltage = requires(D& device) {
		{ device.battery_voltage() } -> answers<std::uint32_t>;
	};

	template <class D>
	concept has_set_programming_voltage = requires(D& device, std::uint32_t value) {
		{ device.set_programming_voltage(value, value, value) } -> outcome;
	};

	template <class D>
	concept has_programming_voltage = requires(D& device) {
		{ device.programming_voltage() } -> answers<std::uint32_t>;
	};

	template <class D>
	concept has_ignition_state = requires(D& device, std::uint32_t pin) {
		{ device.ignition_state(pin) } -> answers<std::uint32_t>;
	};

	template <class D>
	concept has_identity = requires(D& device) {
		{ device.identity() } -> answers<vehiqlabs_vci_device_identity>;
	};

	template <class D>
	concept has_sign = requires(D& device, const vehiqlabs_vci_challenge& challenge) {
		{ device.sign(challenge) } -> answers<vehiqlabs_vci_signature>;
	};

	template <class D>
	concept has_can_running = requires(D& device, vehiqlabs_vci_can_setup& setup) {
		{ device.can_running(setup) } -> outcome;
	};

	template <class D>
	concept has_can_check = requires(D& device, const vehiqlabs_vci_can_setup& setup) {
		{ device.can_check(setup) } -> outcome;
	};

	template <class D>
	using can_opening = decltype(std::declval<D&>().can_open(std::declval<const vehiqlabs_vci_can_setup&>(), std::declval<vehiqlabs_vci_channel_info&>()));

	template <class D>
	concept has_can_open = opener<can_opening<D>>;

	template <class D>
	concept has_uart_check = requires(D& device, const vehiqlabs_vci_uart_setup& setup) {
		{ device.uart_check(setup) } -> outcome;
	};

	template <class D>
	using uart_opening =
		decltype(std::declval<D&>().uart_open(std::declval<const vehiqlabs_vci_uart_setup&>(), std::declval<vehiqlabs_vci_channel_info&>()));

	template <class D>
	concept has_uart_open = opener<uart_opening<D>>;

	template <class D>
	concept has_j1850_check = requires(D& device, const vehiqlabs_vci_j1850_setup& setup) {
		{ device.j1850_check(setup) } -> outcome;
	};

	template <class D>
	using j1850_opening =
		decltype(std::declval<D&>().j1850_open(std::declval<const vehiqlabs_vci_j1850_setup&>(), std::declval<vehiqlabs_vci_channel_info&>()));

	template <class D>
	concept has_j1850_open = opener<j1850_opening<D>>;

	template <class D>
	using ethernet_opening =
		decltype(std::declval<D&>().ethernet_open(std::declval<const vehiqlabs_vci_ethernet_setup&>(), std::declval<vehiqlabs_vci_channel_info&>()));

	template <class D>
	concept has_ethernet_open = opener<ethernet_opening<D>>;

	template <class Object, template <class> class Opening>
	struct opened_class : std::type_identity<void> {};

	template <class Object, template <class> class Opening>
		requires opener<Opening<Object>>
	struct opened_class<Object, Opening> : std::type_identity<opened<Opening<Object>>> {};

	template <class Object, template <class> class Opening>
	using opened_class_t = typename opened_class<Object, Opening>::type;

}

#endif
