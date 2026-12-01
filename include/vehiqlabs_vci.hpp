#ifndef vehiqlabs_VCI_HPP
#define vehiqlabs_VCI_HPP

#include "vehiqlabs_vci.h"

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <expected>
#include <memory>
#include <optional>
#include <ranges>
#include <span>
#include <string_view>
#include <type_traits>
#include <utility>

#if !defined(__cpp_lib_expected) || __cpp_lib_expected < 202202L
#error "vehiqlabs_vci.hpp needs C++23 with std::expected; Clang before 19 has it with libc++ only"
#endif

#if !defined(__cpp_exceptions) && !defined(_CPPUNWIND)
#error "vehiqlabs_vci.hpp needs C++ exceptions"
#endif

namespace vehiqlabs::vci {
	using result = std::int32_t;

	template <class T>
	using answer = std::expected<T, result>;

	template <class T>
	using opening = answer<std::unique_ptr<T>>;

	namespace detail {
		inline void invalid_text_literal() noexcept
		{
		}
	}

	class text {
	public:
		template <std::size_t size>
		consteval text(const char (&literal)[size])
		{
			if (!fill(std::string_view{literal, size - 1}))
				detail::invalid_text_literal();
		}

		static constexpr std::optional<text> of(std::string_view value) noexcept
		{
			text made;
			if (!made.fill(value))
				return std::nullopt;
			return made;
		}

		constexpr std::string_view view() const noexcept
		{
			return {bytes.data(), static_cast<std::size_t>(std::ranges::find(bytes, '\0') - bytes.begin())};
		}

		constexpr void write(char (&field)[vehiqlabs_VCI_TEXT_SIZE]) const noexcept
		{
			std::ranges::copy(bytes, field);
		}

	private:
		constexpr text() noexcept = default;

		constexpr bool fill(std::string_view value) noexcept
		{
			const bool is_text = !value.empty() && value.size() < bytes.size() &&
								 std::ranges::all_of(value, [](char character) { return character >= 0x20 && character <= 0x7E && character != '\''; });
			if (is_text)
				std::ranges::copy(value, bytes.begin());
			return is_text;
		}

		std::array<char, vehiqlabs_VCI_TEXT_SIZE> bytes{};
	};

	namespace detail {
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

		template <class T>
		concept channel = requires(T& channel, std::uint64_t timeout_ns) {
			{ channel.wait(timeout_ns) } -> outcome;
			{ channel.wake() } -> std::same_as<void>;
		};

		template <class T>
		concept has_flush = requires(T& channel) {
			{ channel.flush() } -> outcome;
		};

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
		concept has_can_open = requires(D& device, const vehiqlabs_vci_can_setup& setup, vehiqlabs_vci_channel_info& info) {
			{ device.can_open(setup, info) } -> opener;
		};

		template <class D>
		concept has_uart_check = requires(D& device, const vehiqlabs_vci_uart_setup& setup) {
			{ device.uart_check(setup) } -> outcome;
		};

		template <class D>
		concept has_uart_open = requires(D& device, const vehiqlabs_vci_uart_setup& setup, vehiqlabs_vci_channel_info& info) {
			{ device.uart_open(setup, info) } -> opener;
		};

		template <class D>
		concept has_j1850_check = requires(D& device, const vehiqlabs_vci_j1850_setup& setup) {
			{ device.j1850_check(setup) } -> outcome;
		};

		template <class D>
		concept has_j1850_open = requires(D& device, const vehiqlabs_vci_j1850_setup& setup, vehiqlabs_vci_channel_info& info) {
			{ device.j1850_open(setup, info) } -> opener;
		};

		template <class D>
		concept has_ethernet_open = requires(D& device, const vehiqlabs_vci_ethernet_setup& setup, vehiqlabs_vci_channel_info& info) {
			{ device.ethernet_open(setup, info) } -> opener;
		};

		template <class C, class Frame, class Event>
		concept transmitting = channel<C> && requires(C& channel, const Frame& frame, std::uint32_t& driver_status, std::span<Event> events) {
			{ channel.transmit(frame, driver_status) } -> outcome;
			{ channel.receive(events) } -> answers<std::size_t>;
		};

		template <class C, class Pattern, class Event>
		concept sending = channel<C> && requires(C& channel, const Pattern& pattern, std::uint32_t& driver_status, std::span<Event> events) {
			{ channel.send(pattern, driver_status) } -> outcome;
			{ channel.receive(events) } -> answers<std::size_t>;
		};

		template <class C>
		concept has_accept = requires(C& channel, std::span<const vehiqlabs_vci_can_id> ids) {
			{ channel.accept(ids) } -> outcome;
		};

		template <class C>
		concept has_set_timing = requires(C& channel, const vehiqlabs_vci_can_timing& timing) {
			{ channel.set_timing(timing, timing) } -> outcome;
		};

		template <class C>
		concept has_set_baud_rate = requires(C& channel, std::uint32_t baud_rate) {
			{ channel.set_baud_rate(baud_rate) } -> outcome;
		};

		template <class C>
		concept has_set_bit_rate = requires(C& channel, std::uint32_t bit_rate) {
			{ channel.set_bit_rate(bit_rate) } -> outcome;
		};

		template <class C>
		concept ethernet_port = channel<C> && requires(C& channel, std::span<vehiqlabs_vci_ethernet_event> events, const vehiqlabs_vci_ip_setup& setup,
													   vehiqlabs_vci_channel_info& info) {
			{ channel.state() } -> answers<vehiqlabs_vci_ethernet_state>;
			{ channel.receive(events) } -> answers<std::size_t>;
			{ channel.addresses() } -> listing<vehiqlabs_vci_interface_address>;
			{ channel.ip_open(setup, info) } -> opener;
		};

		template <class C>
		concept has_set_activation = requires(C& channel, bool is_active) {
			{ channel.set_activation(is_active) } -> outcome;
		};

		template <class I>
		concept instance = requires(const vehiqlabs_vci_host& host, std::string_view config, I& instance, std::uint64_t key,
									vehiqlabs_vci_device_info& info, std::uint32_t type) {
			{ I::capabilities } -> std::convertible_to<std::uint64_t>;
			{ I::open(host, config) } -> std::same_as<opening<I>>;
			{ instance.module_types() } -> listing<vehiqlabs_vci_module_type>;
			{ instance.module_routes(type) } -> listing<vehiqlabs_vci_route>;
			{ instance.devices() } -> listing<vehiqlabs_vci_device_entry>;
			{ instance.device_open(key, info) } -> opener;
		};

		template <class Object, class Handle>
		Object& object_of(Handle* handle) noexcept
		{
			return *reinterpret_cast<Object*>(handle);
		}

		template <class Handle, class Object>
		Handle* handle_of(Object* object) noexcept
		{
			return reinterpret_cast<Handle*>(object);
		}

		template <class F>
		result guarded(F&& call) noexcept
		{
			try {
				return std::forward<F>(call)();
			}
			catch (...) {
				return vehiqlabs_VCI_IO;
			}
		}

		template <class Record, class Listed>
		result list(Listed&& listed, Record* out, std::uint32_t capacity, std::uint32_t* count)
		{
			if constexpr (expected_of<std::remove_cvref_t<Listed>>::value) {
				if (!listed)
					return listed.error();
				return list<Record>(*listed, out, capacity, count);
			}
			else {
				const auto total = std::ranges::size(listed);
				if (total > UINT32_MAX)
					return vehiqlabs_VCI_IO;
				std::uint32_t written = 0;
				for (auto&& record : listed) {
					if (written == capacity)
						break;
					out[written++] = record;
				}
				*count = static_cast<std::uint32_t>(total);
				return vehiqlabs_VCI_OK;
			}
		}

		template <class T>
		result give(answer<T> given, T* out)
		{
			if (!given)
				return given.error();
			*out = *std::move(given);
			return vehiqlabs_VCI_OK;
		}

		inline result received(answer<std::size_t> taken, std::uint32_t capacity, std::uint32_t* count)
		{
			if (!taken)
				return taken.error();
			if (*taken > capacity)
				return vehiqlabs_VCI_IO;
			*count = static_cast<std::uint32_t>(*taken);
			return vehiqlabs_VCI_OK;
		}

		class channel_box {
		public:
			explicit channel_box(std::uint64_t granted) noexcept : capabilities{granted}
			{
			}

			channel_box(const channel_box&) = delete;
			channel_box& operator=(const channel_box&) = delete;
			virtual ~channel_box() = default;

			virtual result close() noexcept = 0;
			virtual result wait(std::uint64_t timeout_ns) noexcept = 0;
			virtual void wake() noexcept = 0;
			virtual result flush() noexcept = 0;

			const std::uint64_t capabilities;
		};

		template <class C>
		class channel_of final : public channel_box {
		public:
			channel_of(std::unique_ptr<C> opened, std::uint64_t granted) noexcept : channel_box{granted}, object{std::move(opened)}
			{
			}

			C& get() noexcept
			{
				return *object;
			}

			result close() noexcept override
			{
				if constexpr (has_close<C>)
					return guarded([this] { return object->close(); });
				else
					return vehiqlabs_VCI_OK;
			}

			result wait(std::uint64_t timeout_ns) noexcept override
			{
				return guarded([this, timeout_ns] { return object->wait(timeout_ns); });
			}

			void wake() noexcept override
			{
				try {
					object->wake();
				}
				catch (...) {
				}
			}

			result flush() noexcept override
			{
				if constexpr (has_flush<C>)
					return (capabilities & vehiqlabs_VCI_CAP_FLUSH) != 0 ? guarded([this] { return object->flush(); }) : vehiqlabs_VCI_UNSUPPORTED;
				else
					return vehiqlabs_VCI_UNSUPPORTED;
			}

		private:
			std::unique_ptr<C> object;
		};

		template <class C>
		C& channel_from(vehiqlabs_vci_channel* handle) noexcept
		{
			return static_cast<channel_of<C>&>(object_of<channel_box>(handle)).get();
		}

		inline std::uint64_t capabilities_of(vehiqlabs_vci_channel* handle) noexcept
		{
			return object_of<channel_box>(handle).capabilities;
		}

		template <class Opened>
		result open_channel(Opened opened, std::uint64_t capabilities, const vehiqlabs_vci_channel_info& filled, vehiqlabs_vci_channel** channel,
							vehiqlabs_vci_channel_info* info)
		{
			if (!opened)
				return opened.error();
			if (*opened == nullptr)
				return vehiqlabs_VCI_IO;
			using C = typename opened_of<Opened>::type;
			channel_box* const box = new channel_of<C>(std::move(*opened), capabilities);
			*info = filled;
			*channel = handle_of<vehiqlabs_vci_channel>(box);
			return vehiqlabs_VCI_OK;
		}

		template <class I>
		class plugin {
			static_assert(instance<I>, "the instance class misses a member that every plug-in has; see the documentation of vehiqlabs_vci.hpp");

			using D = opened<decltype(std::declval<I&>().device_open(std::uint64_t{}, std::declval<vehiqlabs_vci_device_info&>()))>;

			static constexpr std::uint64_t declared = I::capabilities;

			static constexpr bool has(std::uint64_t bit) noexcept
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

			static_assert((declared & ~known) == 0, "the capabilities hold a bit the interface does not define");
			static_assert((declared & groups) != 0, "the capabilities declare no bus group");
			static_assert(!has(vehiqlabs_VCI_CAP_SIGN) || has(vehiqlabs_VCI_CAP_IDENTITY), "SIGN needs IDENTITY");
			static_assert(!has(vehiqlabs_VCI_CAP_CAN_FD) || has(vehiqlabs_VCI_CAP_CAN), "CAN_FD needs CAN");
			static_assert(!has(vehiqlabs_VCI_CAP_CAN_RUNNING) || has(vehiqlabs_VCI_CAP_CAN), "CAN_RUNNING needs CAN");
			static_assert(!(has(vehiqlabs_VCI_CAP_UART_FIVE_BAUD) || has(vehiqlabs_VCI_CAP_UART_AUTO_BAUD)) || has(vehiqlabs_VCI_CAP_UART),
						  "UART_FIVE_BAUD and UART_AUTO_BAUD need UART");
			static_assert(!has(vehiqlabs_VCI_CAP_UART_AUTO_BAUD) || has(vehiqlabs_VCI_CAP_UART_FIVE_BAUD), "UART_AUTO_BAUD needs UART_FIVE_BAUD");
			static_assert(has(vehiqlabs_VCI_CAP_RESET) == has_reset<D>, "RESET is declared exactly when the device class has reset()");
			static_assert(has(vehiqlabs_VCI_CAP_BATTERY) == has_battery_voltage<D>,
						  "BATTERY is declared exactly when the device class has battery_voltage()");
			static_assert(has(vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE) == has_set_programming_voltage<D> &&
							  has(vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE) == has_programming_voltage<D>,
						  "PROGRAMMING_VOLTAGE is declared exactly when the device class has set_programming_voltage() and programming_voltage()");
			static_assert(has(vehiqlabs_VCI_CAP_IGNITION) == has_ignition_state<D>,
						  "IGNITION is declared exactly when the device class has ignition_state()");
			static_assert(has(vehiqlabs_VCI_CAP_IDENTITY) == has_identity<D>, "IDENTITY is declared exactly when the device class has identity()");
			static_assert(has(vehiqlabs_VCI_CAP_SIGN) == has_sign<D>, "SIGN is declared exactly when the device class has sign()");
			static_assert(has(vehiqlabs_VCI_CAP_CAN_RUNNING) == has_can_running<D>,
						  "CAN_RUNNING is declared exactly when the device class has can_running()");
			static_assert(has(vehiqlabs_VCI_CAP_CAN) == has_can_check<D> && has(vehiqlabs_VCI_CAP_CAN) == has_can_open<D>,
						  "CAN is declared exactly when the device class has can_check() and can_open()");
			static_assert(has(vehiqlabs_VCI_CAP_UART) == has_uart_check<D> && has(vehiqlabs_VCI_CAP_UART) == has_uart_open<D>,
						  "UART is declared exactly when the device class has uart_check() and uart_open()");
			static_assert(has(vehiqlabs_VCI_CAP_J1850) == has_j1850_check<D> && has(vehiqlabs_VCI_CAP_J1850) == has_j1850_open<D>,
						  "J1850 is declared exactly when the device class has j1850_check() and j1850_open()");
			static_assert(has(vehiqlabs_VCI_CAP_ETHERNET) == has_ethernet_open<D>,
						  "ETHERNET is declared exactly when the device class has ethernet_open()");

			static constexpr bool flushes(bool is_every) noexcept
			{
				bool is_any = false;
				bool is_all = true;
				const auto add = [&is_any, &is_all](bool is_flushing) {
					is_any = is_any || is_flushing;
					is_all = is_all && is_flushing;
				};
				if constexpr (has(vehiqlabs_VCI_CAP_CAN))
					add(has_flush<Can>);
				if constexpr (has(vehiqlabs_VCI_CAP_UART))
					add(has_flush<Uart>);
				if constexpr (has(vehiqlabs_VCI_CAP_J1850))
					add(has_flush<J1850>);
				if constexpr (has(vehiqlabs_VCI_CAP_ETHERNET)) {
					add(has_flush<Ethernet>);
					add(has_flush<Ip>);
				}
				return is_every ? is_all : is_any;
			}

			template <class C>
			struct channel_types {
				using type = C;
			};

			static auto can_type() noexcept
			{
				if constexpr (has_can_open<D>)
					return channel_types<opened<decltype(std::declval<D&>().can_open(std::declval<const vehiqlabs_vci_can_setup&>(),
																					 std::declval<vehiqlabs_vci_channel_info&>()))>>{};
				else
					return channel_types<void>{};
			}

			static auto uart_type() noexcept
			{
				if constexpr (has_uart_open<D>)
					return channel_types<opened<decltype(std::declval<D&>().uart_open(std::declval<const vehiqlabs_vci_uart_setup&>(),
																					  std::declval<vehiqlabs_vci_channel_info&>()))>>{};
				else
					return channel_types<void>{};
			}

			static auto j1850_type() noexcept
			{
				if constexpr (has_j1850_open<D>)
					return channel_types<opened<decltype(std::declval<D&>().j1850_open(std::declval<const vehiqlabs_vci_j1850_setup&>(),
																					   std::declval<vehiqlabs_vci_channel_info&>()))>>{};
				else
					return channel_types<void>{};
			}

			static auto ethernet_type() noexcept
			{
				if constexpr (has_ethernet_open<D>)
					return channel_types<opened<decltype(std::declval<D&>().ethernet_open(std::declval<const vehiqlabs_vci_ethernet_setup&>(),
																						  std::declval<vehiqlabs_vci_channel_info&>()))>>{};
				else
					return channel_types<void>{};
			}

			using Can = typename decltype(can_type())::type;
			using Uart = typename decltype(uart_type())::type;
			using J1850 = typename decltype(j1850_type())::type;
			using Ethernet = typename decltype(ethernet_type())::type;

			static auto ip_type() noexcept
			{
				if constexpr (ethernet_port<Ethernet>)
					return channel_types<opened<decltype(std::declval<Ethernet&>().ip_open(std::declval<const vehiqlabs_vci_ip_setup&>(),
																						   std::declval<vehiqlabs_vci_channel_info&>()))>>{};
				else
					return channel_types<void>{};
			}

			using Ip = typename decltype(ip_type())::type;

			static constexpr bool consistent() noexcept
			{
				if constexpr (has(vehiqlabs_VCI_CAP_CAN)) {
					static_assert(transmitting<Can, vehiqlabs_vci_can_frame, vehiqlabs_vci_can_event>,
								  "a CAN channel class has wait(), wake(), transmit() and receive()");
					static_assert(has(vehiqlabs_VCI_CAP_CAN_FILTER) == has_accept<Can>,
								  "CAN_FILTER is declared exactly when the CAN channel class has accept()");
					static_assert(has(vehiqlabs_VCI_CAP_CAN_RETIME) == has_set_timing<Can>,
								  "CAN_RETIME is declared exactly when the CAN channel class has set_timing()");
				}
				if constexpr (has(vehiqlabs_VCI_CAP_UART)) {
					static_assert(sending<Uart, vehiqlabs_vci_uart_pattern, vehiqlabs_vci_uart_event>,
								  "a UART channel class has wait(), wake(), send() and receive()");
					static_assert(has(vehiqlabs_VCI_CAP_UART_RETIME) == has_set_baud_rate<Uart>,
								  "UART_RETIME is declared exactly when the UART channel class has set_baud_rate()");
				}
				if constexpr (has(vehiqlabs_VCI_CAP_J1850)) {
					static_assert(transmitting<J1850, vehiqlabs_vci_j1850_frame, vehiqlabs_vci_j1850_event>,
								  "a J1850 channel class has wait(), wake(), transmit() and receive()");
					static_assert(has(vehiqlabs_VCI_CAP_J1850_RETIME) == has_set_bit_rate<J1850>,
								  "J1850_RETIME is declared exactly when the J1850 channel class has set_bit_rate()");
				}
				if constexpr (has(vehiqlabs_VCI_CAP_ETHERNET)) {
					static_assert(ethernet_port<Ethernet>, "an Ethernet channel class has wait(), wake(), state(), receive(), addresses() and ip_open()");
					static_assert(sending<Ip, vehiqlabs_vci_ip_packet, vehiqlabs_vci_ip_event>,
								  "an IP socket class has wait(), wake(), send() and receive()");
					static_assert(has(vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION) == has_set_activation<Ethernet>,
								  "ETHERNET_ACTIVATION is declared exactly when the Ethernet channel class has set_activation()");
				}
				else
					static_assert(!has(vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION), "ETHERNET_ACTIVATION needs ETHERNET");
				static_assert(!has(vehiqlabs_VCI_CAP_CAN_FILTER) || has(vehiqlabs_VCI_CAP_CAN), "CAN_FILTER needs CAN");
				static_assert(!has(vehiqlabs_VCI_CAP_CAN_RETIME) || has(vehiqlabs_VCI_CAP_CAN), "CAN_RETIME needs CAN");
				static_assert(!has(vehiqlabs_VCI_CAP_UART_RETIME) || has(vehiqlabs_VCI_CAP_UART), "UART_RETIME needs UART");
				static_assert(!has(vehiqlabs_VCI_CAP_J1850_RETIME) || has(vehiqlabs_VCI_CAP_J1850), "J1850_RETIME needs J1850");
				static_assert(!has(vehiqlabs_VCI_CAP_FLUSH) || flushes(true),
							  "FLUSH needs flush() in the channel class of every declared group and of IP sockets");
				static_assert(has(vehiqlabs_VCI_CAP_FLUSH) || !flushes(false), "a channel class has flush() but FLUSH is not declared");
				return true;
			}

			static std::uint64_t mask(const D& device)
			{
				if constexpr (requires {
								  { device.capabilities() } -> std::convertible_to<std::uint64_t>;
							  })
					return declared & device.capabilities();
				else
					return declared;
			}

			template <std::uint64_t bit, class F>
			static result on_device(vehiqlabs_vci_device* handle, F&& call) noexcept
			{
				return guarded([handle, &call]() -> result {
					D& device = object_of<D>(handle);
					if ((mask(device) & bit) != bit)
						return vehiqlabs_VCI_UNSUPPORTED;
					return std::forward<F>(call)(device);
				});
			}

			template <class C, std::uint64_t bit, class F>
			static result on_channel(vehiqlabs_vci_channel* handle, F&& call) noexcept
			{
				return guarded([handle, &call]() -> result {
					if ((capabilities_of(handle) & bit) != bit)
						return vehiqlabs_VCI_UNSUPPORTED;
					return std::forward<F>(call)(channel_from<C>(handle));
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
				return guarded([=] { return list<vehiqlabs_vci_module_type>(object_of<I>(instance).module_types(), types, capacity, count); });
			}

			static result vehiqlabs_VCI_CALL module_routes(vehiqlabs_vci_instance* instance, std::uint32_t type, vehiqlabs_vci_route* routes,
														   std::uint32_t capacity, std::uint32_t* count) noexcept
			{
				return guarded([=] { return list<vehiqlabs_vci_route>(object_of<I>(instance).module_routes(type), routes, capacity, count); });
			}

			static result vehiqlabs_VCI_CALL devices(vehiqlabs_vci_instance* instance, vehiqlabs_vci_device_entry* entries, std::uint32_t capacity,
													 std::uint32_t* count) noexcept
			{
				return guarded([=] { return list<vehiqlabs_vci_device_entry>(object_of<I>(instance).devices(), entries, capacity, count); });
			}

			static result vehiqlabs_VCI_CALL device_open(vehiqlabs_vci_instance* instance, std::uint64_t key, vehiqlabs_vci_device** device,
														 vehiqlabs_vci_device_info* info) noexcept
			{
				return guarded([=]() -> result {
					vehiqlabs_vci_device_info filled{};
					auto opened = object_of<I>(instance).device_open(key, filled);
					if (!opened)
						return opened.error();
					if (*opened == nullptr)
						return vehiqlabs_VCI_IO;
					*info = filled;
					*device = handle_of<vehiqlabs_vci_device>(opened->release());
					return vehiqlabs_VCI_OK;
				});
			}

			static result vehiqlabs_VCI_CALL device_close(vehiqlabs_vci_device* device) noexcept
			{
				return close_object(&object_of<D>(device));
			}

			static result vehiqlabs_VCI_CALL device_reset(vehiqlabs_vci_device* device) noexcept
			{
				return on_device<vehiqlabs_VCI_CAP_RESET>(device, [](D& own) { return own.reset(); });
			}

			static result vehiqlabs_VCI_CALL battery_voltage(vehiqlabs_vci_device* device, std::uint32_t* millivolts) noexcept
			{
				return on_device<vehiqlabs_VCI_CAP_BATTERY>(device, [=](D& own) { return give<std::uint32_t>(own.battery_voltage(), millivolts); });
			}

			static result vehiqlabs_VCI_CALL set_programming_voltage(vehiqlabs_vci_device* device, std::uint32_t pin, std::uint32_t mode,
																	 std::uint32_t millivolts) noexcept
			{
				return on_device<vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE>(device,
																		[=](D& own) { return own.set_programming_voltage(pin, mode, millivolts); });
			}

			static result vehiqlabs_VCI_CALL programming_voltage(vehiqlabs_vci_device* device, std::uint32_t* millivolts) noexcept
			{
				return on_device<vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE>(
					device, [=](D& own) { return give<std::uint32_t>(own.programming_voltage(), millivolts); });
			}

			static result vehiqlabs_VCI_CALL ignition_state(vehiqlabs_vci_device* device, std::uint32_t pin, std::uint32_t* state) noexcept
			{
				return on_device<vehiqlabs_VCI_CAP_IGNITION>(device, [=](D& own) { return give<std::uint32_t>(own.ignition_state(pin), state); });
			}

			static result vehiqlabs_VCI_CALL device_identity(vehiqlabs_vci_device* device, vehiqlabs_vci_device_identity* identity) noexcept
			{
				return on_device<vehiqlabs_VCI_CAP_IDENTITY>(device,
															 [=](D& own) { return give<vehiqlabs_vci_device_identity>(own.identity(), identity); });
			}

			static result vehiqlabs_VCI_CALL device_sign(vehiqlabs_vci_device* device, const vehiqlabs_vci_challenge* challenge,
														 vehiqlabs_vci_signature* signature) noexcept
			{
				return on_device<vehiqlabs_VCI_CAP_SIGN>(device, [=](D& own) { return give<vehiqlabs_vci_signature>(own.sign(*challenge), signature); });
			}

			static result vehiqlabs_VCI_CALL can_running(vehiqlabs_vci_device* device, vehiqlabs_vci_can_setup* setup) noexcept
			{
				return on_device<vehiqlabs_VCI_CAP_CAN | vehiqlabs_VCI_CAP_CAN_RUNNING>(device, [=](D& own) -> result {
					vehiqlabs_vci_can_setup running = *setup;
					const result read = own.can_running(running);
					if (read == vehiqlabs_VCI_OK)
						*setup = running;
					return read;
				});
			}

			static result vehiqlabs_VCI_CALL can_check(vehiqlabs_vci_device* device, const vehiqlabs_vci_can_setup* setup) noexcept
			{
				return on_device<vehiqlabs_VCI_CAP_CAN>(device, [=](D& own) { return own.can_check(*setup); });
			}

			static result vehiqlabs_VCI_CALL can_open(vehiqlabs_vci_device* device, const vehiqlabs_vci_can_setup* setup, vehiqlabs_vci_channel** channel,
													  vehiqlabs_vci_channel_info* info) noexcept
			{
				return on_device<vehiqlabs_VCI_CAP_CAN>(device, [=](D& own) {
					vehiqlabs_vci_channel_info filled{};
					return open_channel(own.can_open(*setup, filled), mask(own), filled, channel, info);
				});
			}

			static result vehiqlabs_VCI_CALL uart_check(vehiqlabs_vci_device* device, const vehiqlabs_vci_uart_setup* setup) noexcept
			{
				return on_device<vehiqlabs_VCI_CAP_UART>(device, [=](D& own) { return own.uart_check(*setup); });
			}

			static result vehiqlabs_VCI_CALL uart_open(vehiqlabs_vci_device* device, const vehiqlabs_vci_uart_setup* setup,
													   vehiqlabs_vci_channel** channel, vehiqlabs_vci_channel_info* info) noexcept
			{
				return on_device<vehiqlabs_VCI_CAP_UART>(device, [=](D& own) {
					vehiqlabs_vci_channel_info filled{};
					return open_channel(own.uart_open(*setup, filled), mask(own), filled, channel, info);
				});
			}

			static result vehiqlabs_VCI_CALL j1850_check(vehiqlabs_vci_device* device, const vehiqlabs_vci_j1850_setup* setup) noexcept
			{
				return on_device<vehiqlabs_VCI_CAP_J1850>(device, [=](D& own) { return own.j1850_check(*setup); });
			}

			static result vehiqlabs_VCI_CALL j1850_open(vehiqlabs_vci_device* device, const vehiqlabs_vci_j1850_setup* setup,
														vehiqlabs_vci_channel** channel, vehiqlabs_vci_channel_info* info) noexcept
			{
				return on_device<vehiqlabs_VCI_CAP_J1850>(device, [=](D& own) {
					vehiqlabs_vci_channel_info filled{};
					return open_channel(own.j1850_open(*setup, filled), mask(own), filled, channel, info);
				});
			}

			static result vehiqlabs_VCI_CALL ethernet_open(vehiqlabs_vci_device* device, const vehiqlabs_vci_ethernet_setup* setup,
														   vehiqlabs_vci_channel** channel, vehiqlabs_vci_channel_info* info) noexcept
			{
				return on_device<vehiqlabs_VCI_CAP_ETHERNET>(device, [=](D& own) {
					vehiqlabs_vci_channel_info filled{};
					return open_channel(own.ethernet_open(*setup, filled), mask(own), filled, channel, info);
				});
			}

			static result vehiqlabs_VCI_CALL channel_close(vehiqlabs_vci_channel* channel) noexcept
			{
				const std::unique_ptr<channel_box> owned{&object_of<channel_box>(channel)};
				return owned->close();
			}

			static result vehiqlabs_VCI_CALL channel_wait(vehiqlabs_vci_channel* channel, std::uint64_t timeout_ns) noexcept
			{
				return object_of<channel_box>(channel).wait(timeout_ns);
			}

			static void vehiqlabs_VCI_CALL channel_wake(vehiqlabs_vci_channel* channel) noexcept
			{
				object_of<channel_box>(channel).wake();
			}

			static result vehiqlabs_VCI_CALL channel_flush(vehiqlabs_vci_channel* channel) noexcept
			{
				return object_of<channel_box>(channel).flush();
			}

			template <class C, class Frame>
			static result transmit(vehiqlabs_vci_channel* channel, const Frame* frame, std::uint32_t* driver_status) noexcept
			{
				return on_channel<C, 0>(channel, [=](C& own) -> result {
					*driver_status = 0;
					return own.transmit(*frame, *driver_status);
				});
			}

			template <class C, class Pattern>
			static result send(vehiqlabs_vci_channel* channel, const Pattern* pattern, std::uint32_t* driver_status) noexcept
			{
				return on_channel<C, 0>(channel, [=](C& own) -> result {
					*driver_status = 0;
					return own.send(*pattern, *driver_status);
				});
			}

			template <class C, class Event>
			static result receive(vehiqlabs_vci_channel* channel, Event* events, std::uint32_t capacity, std::uint32_t* count) noexcept
			{
				return on_channel<C, 0>(channel, [=](C& own) { return received(own.receive(std::span<Event>{events, capacity}), capacity, count); });
			}

			static result vehiqlabs_VCI_CALL can_transmit(vehiqlabs_vci_channel* channel, const vehiqlabs_vci_can_frame* frame,
														  std::uint32_t* driver_status) noexcept
			{
				return transmit<Can>(channel, frame, driver_status);
			}

			static result vehiqlabs_VCI_CALL can_receive(vehiqlabs_vci_channel* channel, vehiqlabs_vci_can_event* events, std::uint32_t capacity,
														 std::uint32_t* count) noexcept
			{
				return receive<Can>(channel, events, capacity, count);
			}

			static result vehiqlabs_VCI_CALL can_accept(vehiqlabs_vci_channel* channel, const vehiqlabs_vci_can_id* ids, std::uint32_t count) noexcept
			{
				return on_channel<Can, vehiqlabs_VCI_CAP_CAN_FILTER>(
					channel, [=](Can& own) { return own.accept(std::span<const vehiqlabs_vci_can_id>{ids, count}); });
			}

			static result vehiqlabs_VCI_CALL can_set_timing(vehiqlabs_vci_channel* channel, const vehiqlabs_vci_can_timing* nominal,
															const vehiqlabs_vci_can_timing* data) noexcept
			{
				return on_channel<Can, vehiqlabs_VCI_CAP_CAN_RETIME>(channel, [=](Can& own) { return own.set_timing(*nominal, *data); });
			}

			static result vehiqlabs_VCI_CALL uart_send(vehiqlabs_vci_channel* channel, const vehiqlabs_vci_uart_pattern* pattern,
													   std::uint32_t* driver_status) noexcept
			{
				return send<Uart>(channel, pattern, driver_status);
			}

			static result vehiqlabs_VCI_CALL uart_receive(vehiqlabs_vci_channel* channel, vehiqlabs_vci_uart_event* events, std::uint32_t capacity,
														  std::uint32_t* count) noexcept
			{
				return receive<Uart>(channel, events, capacity, count);
			}

			static result vehiqlabs_VCI_CALL uart_set_baud_rate(vehiqlabs_vci_channel* channel, std::uint32_t baud_rate) noexcept
			{
				return on_channel<Uart, vehiqlabs_VCI_CAP_UART_RETIME>(channel, [=](Uart& own) { return own.set_baud_rate(baud_rate); });
			}

			static result vehiqlabs_VCI_CALL j1850_transmit(vehiqlabs_vci_channel* channel, const vehiqlabs_vci_j1850_frame* frame,
															std::uint32_t* driver_status) noexcept
			{
				return transmit<J1850>(channel, frame, driver_status);
			}

			static result vehiqlabs_VCI_CALL j1850_receive(vehiqlabs_vci_channel* channel, vehiqlabs_vci_j1850_event* events, std::uint32_t capacity,
														   std::uint32_t* count) noexcept
			{
				return receive<J1850>(channel, events, capacity, count);
			}

			static result vehiqlabs_VCI_CALL j1850_set_bit_rate(vehiqlabs_vci_channel* channel, std::uint32_t bit_rate) noexcept
			{
				return on_channel<J1850, vehiqlabs_VCI_CAP_J1850_RETIME>(channel, [=](J1850& own) { return own.set_bit_rate(bit_rate); });
			}

			static result vehiqlabs_VCI_CALL ethernet_state(vehiqlabs_vci_channel* channel, vehiqlabs_vci_ethernet_state* state) noexcept
			{
				return on_channel<Ethernet, 0>(channel, [=](Ethernet& own) { return give<vehiqlabs_vci_ethernet_state>(own.state(), state); });
			}

			static result vehiqlabs_VCI_CALL ethernet_receive(vehiqlabs_vci_channel* channel, vehiqlabs_vci_ethernet_event* events, std::uint32_t capacity,
															  std::uint32_t* count) noexcept
			{
				return receive<Ethernet>(channel, events, capacity, count);
			}

			static result vehiqlabs_VCI_CALL ethernet_addresses(vehiqlabs_vci_channel* channel, vehiqlabs_vci_interface_address* addresses,
																std::uint32_t capacity, std::uint32_t* count) noexcept
			{
				return on_channel<Ethernet, 0>(
					channel, [=](Ethernet& own) { return list<vehiqlabs_vci_interface_address>(own.addresses(), addresses, capacity, count); });
			}

			static result vehiqlabs_VCI_CALL set_ethernet_activation(vehiqlabs_vci_channel* channel, std::uint32_t is_active) noexcept
			{
				return on_channel<Ethernet, vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION>(channel, [=](Ethernet& own) -> result {
					if (is_active > 1)
						return vehiqlabs_VCI_INVALID;
					return own.set_activation(is_active == 1);
				});
			}

			static result vehiqlabs_VCI_CALL ip_open(vehiqlabs_vci_channel* ethernet, const vehiqlabs_vci_ip_setup* setup, vehiqlabs_vci_channel** socket,
													 vehiqlabs_vci_channel_info* info) noexcept
			{
				return on_channel<Ethernet, 0>(ethernet, [=](Ethernet& own) {
					vehiqlabs_vci_channel_info filled{};
					return open_channel(own.ip_open(*setup, filled), capabilities_of(ethernet), filled, socket, info);
				});
			}

			static result vehiqlabs_VCI_CALL ip_send(vehiqlabs_vci_channel* socket, const vehiqlabs_vci_ip_packet* packet,
													 std::uint32_t* driver_status) noexcept
			{
				return send<Ip>(socket, packet, driver_status);
			}

			static result vehiqlabs_VCI_CALL ip_receive(vehiqlabs_vci_channel* socket, vehiqlabs_vci_ip_event* events, std::uint32_t capacity,
														std::uint32_t* count) noexcept
			{
				return receive<Ip>(socket, events, capacity, count);
			}

			static vehiqlabs_vci_table table_of(I* instance) noexcept
			{
				static_assert(consistent());
				vehiqlabs_vci_table table{};
				table.size = sizeof table;
				table.abi_major = vehiqlabs_VCI_ABI_MAJOR;
				table.abi_minor = vehiqlabs_VCI_ABI_MINOR;
				table.capabilities = declared;
				table.instance = handle_of<vehiqlabs_vci_instance>(instance);
				table.close = close;
				table.module_types = module_types;
				table.module_routes = module_routes;
				table.devices = devices;
				table.device_open = device_open;
				table.device_close = device_close;
				table.channel_close = channel_close;
				table.channel_wait = channel_wait;
				table.channel_wake = channel_wake;
				if constexpr (has(vehiqlabs_VCI_CAP_RESET))
					table.device_reset = device_reset;
				if constexpr (has(vehiqlabs_VCI_CAP_BATTERY))
					table.battery_voltage = battery_voltage;
				if constexpr (has(vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE)) {
					table.set_programming_voltage = set_programming_voltage;
					table.programming_voltage = programming_voltage;
				}
				if constexpr (has(vehiqlabs_VCI_CAP_IGNITION))
					table.ignition_state = ignition_state;
				if constexpr (has(vehiqlabs_VCI_CAP_IDENTITY))
					table.device_identity = device_identity;
				if constexpr (has(vehiqlabs_VCI_CAP_SIGN))
					table.device_sign = device_sign;
				if constexpr (has(vehiqlabs_VCI_CAP_FLUSH))
					table.channel_flush = channel_flush;
				if constexpr (has(vehiqlabs_VCI_CAP_CAN)) {
					table.revisions[vehiqlabs_VCI_GROUP_CAN] = vehiqlabs_VCI_REVISION_CAN;
					table.can_check = can_check;
					table.can_open = can_open;
					table.can_transmit = can_transmit;
					table.can_receive = can_receive;
				}
				if constexpr (has(vehiqlabs_VCI_CAP_CAN_RUNNING))
					table.can_running = can_running;
				if constexpr (has(vehiqlabs_VCI_CAP_CAN_FILTER))
					table.can_accept = can_accept;
				if constexpr (has(vehiqlabs_VCI_CAP_CAN_RETIME))
					table.can_set_timing = can_set_timing;
				if constexpr (has(vehiqlabs_VCI_CAP_UART)) {
					table.revisions[vehiqlabs_VCI_GROUP_UART] = vehiqlabs_VCI_REVISION_UART;
					table.uart_check = uart_check;
					table.uart_open = uart_open;
					table.uart_send = uart_send;
					table.uart_receive = uart_receive;
				}
				if constexpr (has(vehiqlabs_VCI_CAP_UART_RETIME))
					table.uart_set_baud_rate = uart_set_baud_rate;
				if constexpr (has(vehiqlabs_VCI_CAP_J1850)) {
					table.revisions[vehiqlabs_VCI_GROUP_J1850] = vehiqlabs_VCI_REVISION_J1850;
					table.j1850_check = j1850_check;
					table.j1850_open = j1850_open;
					table.j1850_transmit = j1850_transmit;
					table.j1850_receive = j1850_receive;
				}
				if constexpr (has(vehiqlabs_VCI_CAP_J1850_RETIME))
					table.j1850_set_bit_rate = j1850_set_bit_rate;
				if constexpr (has(vehiqlabs_VCI_CAP_ETHERNET)) {
					table.revisions[vehiqlabs_VCI_GROUP_ETHERNET] = vehiqlabs_VCI_REVISION_ETHERNET;
					table.ethernet_open = ethernet_open;
					table.ethernet_state = ethernet_state;
					table.ethernet_receive = ethernet_receive;
					table.ethernet_addresses = ethernet_addresses;
					table.ip_open = ip_open;
					table.ip_send = ip_send;
					table.ip_receive = ip_receive;
				}
				if constexpr (has(vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION))
					table.set_ethernet_activation = set_ethernet_activation;
				return table;
			}

			static std::optional<std::string_view> config_of(const vehiqlabs_vci_host& host) noexcept
			{
				if (host.size < sizeof host)
					return std::string_view{};
				const std::span<const char, vehiqlabs_VCI_CONFIG_SIZE> config{host.config};
				const auto end = std::ranges::find(config, '\0');
				if (end == config.end() || !std::all_of(end, config.end(), [](char byte) { return byte == '\0'; }))
					return std::nullopt;
				return std::string_view{config.begin(), end};
			}

		public:
			static result enter(const vehiqlabs_vci_host* host, vehiqlabs_vci_table* table) noexcept
			{
				if (host == nullptr || table == nullptr || host->size < offsetof(vehiqlabs_vci_host, reserved) ||
					table->size < offsetof(vehiqlabs_vci_table, close))
					return vehiqlabs_VCI_INVALID;
				if (!vehiqlabs_VCI_ABI_COMPATIBLE(host->abi_major, host->abi_minor))
					return vehiqlabs_VCI_UNSUPPORTED;
				const std::optional<std::string_view> config = config_of(*host);
				if (!config)
					return vehiqlabs_VCI_INVALID;
				return guarded([host, table, &config]() -> result {
					opening<I> opened = I::open(*host, *config);
					if (!opened)
						return opened.error();
					if (*opened == nullptr)
						return vehiqlabs_VCI_IO;
					const vehiqlabs_vci_table own = table_of(opened->get());
					std::memcpy(table, &own, std::min<std::size_t>(table->size, sizeof own));
					table->size = sizeof own;
					(void)opened->release();
					return vehiqlabs_VCI_OK;
				});
			}
		};
	}

	template <class I>
	result enter(const vehiqlabs_vci_host* host, vehiqlabs_vci_table* table) noexcept
	{
		return detail::plugin<I>::enter(host, table);
	}
}

#endif
