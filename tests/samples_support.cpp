#include "samples.hpp"

#include <array>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string_view>
#include <thread>
#include <vector>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace samples_test {
	int& failures()
	{
		static int count = 0;
		return count;
	}

	void expect(bool is_met, const char* what)
	{
		if (!is_met) {
			std::cerr << "FAIL " << what << '\n';
			++failures();
		}
	}

	vehiqlabs_vci_entry_function entry_of(const char* path)
	{
#if defined(_WIN32)
		const HMODULE library = LoadLibraryA(path);
		if (library == nullptr)
			return nullptr;
		return reinterpret_cast<vehiqlabs_vci_entry_function>(reinterpret_cast<void (*)()>(GetProcAddress(library, "vehiqlabs_vci_entry")));
#else
		void* const library = dlopen(path, RTLD_NOW | RTLD_LOCAL);
		if (library == nullptr)
			return nullptr;
		return reinterpret_cast<vehiqlabs_vci_entry_function>(dlsym(library, "vehiqlabs_vci_entry"));
#endif
	}

	vehiqlabs_vci_host host_of(std::string_view config)
	{
		vehiqlabs_vci_host host{};
		host.size = sizeof host;
		host.abi_major = vehiqlabs_VCI_ABI_MAJOR;
		host.abi_minor = vehiqlabs_VCI_ABI_MINOR;
		host.revisions[vehiqlabs_VCI_GROUP_CAN] = vehiqlabs_VCI_REVISION_CAN;
		host.revisions[vehiqlabs_VCI_GROUP_UART] = vehiqlabs_VCI_REVISION_UART;
		std::memcpy(host.config, config.data(), config.size());
		return host;
	}

	int32_t enter(vehiqlabs_vci_entry_function entry, std::string_view config, vehiqlabs_vci_table& table)
	{
		const vehiqlabs_vci_host host = host_of(config);
		table = vehiqlabs_vci_table{};
		table.size = sizeof table;
		return entry(&host, &table);
	}

	vehiqlabs_vci_device* open_device(const vehiqlabs_vci_table& table, std::uint64_t key)
	{
		vehiqlabs_vci_device* device = nullptr;
		vehiqlabs_vci_device_info info{};
		expect(table.device_open(table.instance, key, &device, &info) == vehiqlabs_VCI_OK, "a listed device opens");
		return device;
	}

	vehiqlabs_vci_can_setup can_setup(std::uint32_t flags)
	{
		vehiqlabs_vci_can_setup setup{};
		setup.nominal = {.bit_rate = 500'000, .sample_point = 800, .jump_width = 100, .samples = 1, .reserved = {}};
		setup.bus = vehiqlabs_VCI_BUS_CAN_HIGH_SPEED;
		setup.flags = flags;
		setup.connector = vehiqlabs_VCI_CONNECTOR_VEHICLE;
		setup.pin_high = EXAMPLE_CAN_HIGH_PIN;
		setup.pin_low = EXAMPLE_CAN_LOW_PIN;
		setup.termination = vehiqlabs_VCI_CAN_TERMINATION_NONE;
		if ((flags & vehiqlabs_VCI_CAN_SETUP_FLAG_FD) != 0)
			setup.data = {.bit_rate = 2'000'000, .sample_point = 750, .jump_width = 100, .samples = 1, .reserved = {}};
		return setup;
	}

	vehiqlabs_vci_uart_setup k_line_setup()
	{
		vehiqlabs_vci_uart_setup setup{};
		setup.baud_rate = 10'400;
		setup.bus = vehiqlabs_VCI_BUS_K_LINE;
		setup.data_bits = 8;
		setup.parity = vehiqlabs_VCI_UART_PARITY_NONE;
		setup.stop_bits = 1;
		setup.pull_up = vehiqlabs_VCI_UART_PULL_UP_12_V;
		setup.connector = vehiqlabs_VCI_CONNECTOR_VEHICLE;
		setup.pin_primary = EXAMPLE_K_PIN;
		return setup;
	}

	vehiqlabs_vci_can_frame frame_of(std::uint32_t identifier, std::uint32_t length, std::uint32_t flags)
	{
		vehiqlabs_vci_can_frame frame{};
		frame.id = identifier;
		frame.flags = flags;
		frame.length = length;
		for (std::uint32_t index = 0; index < length; ++index)
			frame.data[index] = static_cast<std::uint8_t>(index + 1);
		return frame;
	}

	vehiqlabs_vci_channel* open_can(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* device, const vehiqlabs_vci_can_setup& setup)
	{
		vehiqlabs_vci_channel* channel = nullptr;
		vehiqlabs_vci_channel_info info{};
		expect(table.can_open(device, &setup, &channel, &info) == vehiqlabs_VCI_OK, "a CAN channel opens");
		return channel;
	}

	void close(const vehiqlabs_vci_table& table, vehiqlabs_vci_channel* channel)
	{
		expect(table.channel_close(channel) == vehiqlabs_VCI_OK, "a channel closes");
	}

	std::vector<vehiqlabs_vci_can_event> receive_can(const vehiqlabs_vci_table& table, vehiqlabs_vci_channel* channel)
	{
		std::vector<vehiqlabs_vci_can_event> received;
		std::array<vehiqlabs_vci_can_event, 16> events{};
		std::uint32_t count = 0;
		while (table.can_receive(channel, events.data(), static_cast<std::uint32_t>(events.size()), &count) == vehiqlabs_VCI_OK && count != 0)
			received.insert(received.end(), events.begin(), events.begin() + count);
		return received;
	}

	std::vector<vehiqlabs_vci_uart_event> receive_uart(const vehiqlabs_vci_table& table, vehiqlabs_vci_channel* channel)
	{
		std::vector<vehiqlabs_vci_uart_event> received;
		std::array<vehiqlabs_vci_uart_event, 16> events{};
		std::uint32_t count = 0;
		while (table.uart_receive(channel, events.data(), static_cast<std::uint32_t>(events.size()), &count) == vehiqlabs_VCI_OK && count != 0)
			received.insert(received.end(), events.begin(), events.begin() + count);
		return received;
	}

	bool has(std::uint64_t capabilities, std::uint64_t bit)
	{
		return (capabilities & bit) == bit;
	}

	void check_wait(const vehiqlabs_vci_table& table, vehiqlabs_vci_channel* channel)
	{
		expect(table.channel_wait(channel, 0) == vehiqlabs_VCI_OK, "a wait without timeout returns");
		expect(table.channel_wait(channel, 1'000'000) == vehiqlabs_VCI_OK, "a wait without events returns after its timeout");
		table.channel_wake(channel);
		expect(table.channel_wait(channel, vehiqlabs_VCI_WAIT_FOREVER) == vehiqlabs_VCI_OK, "a wait after a wake returns");
		std::thread waker{[&table, channel] {
			std::this_thread::sleep_for(std::chrono::milliseconds{20});
			table.channel_wake(channel);
		}};
		expect(table.channel_wait(channel, vehiqlabs_VCI_WAIT_FOREVER) == vehiqlabs_VCI_OK, "a wait returns when another thread wakes the channel");
		waker.join();
	}
}
