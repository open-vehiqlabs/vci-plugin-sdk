#include "contract.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <span>
#include <string>
#include <string_view>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace contract_test {
	int& failures()
	{
		static int count = 0;
		return count;
	}

	bool expect(bool is_met, const char* what)
	{
		if (!is_met) {
			std::cout << "FAIL " << what << '\n';
			++failures();
		}
		return is_met;
	}

	outcome passed_if(bool is_met)
	{
		return is_met ? outcome::passed : outcome::failed;
	}

	void skip(const char* what)
	{
		std::cout << "SKIP " << what << '\n';
	}

	bool has(std::uint64_t capabilities, std::uint64_t bit)
	{
		return (capabilities & bit) == bit;
	}

	bool is_text(std::span<const char, vehiqlabs_VCI_TEXT_SIZE> field, bool may_be_empty)
	{
		const auto end = std::ranges::find(field, '\0');
		if (end == field.end() || (end == field.begin() && !may_be_empty))
			return false;
		const bool is_printable =
			std::all_of(field.begin(), end, [](char character) { return character >= 0x20 && character <= 0x7E && character != '\''; });
		return is_printable && std::all_of(end, field.end(), [](char character) { return character == '\0'; });
	}

	std::string_view text_of(std::span<const char, vehiqlabs_VCI_TEXT_SIZE> field)
	{
		const auto end = std::ranges::find(field, '\0');
		return {field.data(), static_cast<std::size_t>(end - field.begin())};
	}

	bool is_zero(const void* bytes, std::size_t size)
	{
		const std::span<const unsigned char> checked{static_cast<const unsigned char*>(bytes), size};
		return std::ranges::all_of(checked, [](unsigned char byte) { return byte == 0; });
	}

	vehiqlabs_vci_host host_of(const std::string& config)
	{
		vehiqlabs_vci_host host{};
		host.size = sizeof host;
		host.abi_major = vehiqlabs_VCI_ABI_MAJOR;
		host.abi_minor = vehiqlabs_VCI_ABI_MINOR;
		host.revisions[vehiqlabs_VCI_GROUP_CAN] = vehiqlabs_VCI_REVISION_CAN;
		host.revisions[vehiqlabs_VCI_GROUP_UART] = vehiqlabs_VCI_REVISION_UART;
		host.revisions[vehiqlabs_VCI_GROUP_J1850] = vehiqlabs_VCI_REVISION_J1850;
		host.revisions[vehiqlabs_VCI_GROUP_ETHERNET] = vehiqlabs_VCI_REVISION_ETHERNET;
		const std::size_t length = config.size() < sizeof host.config ? config.size() : sizeof host.config - 1;
		std::memcpy(host.config, config.data(), length);
		return host;
	}

	int32_t enter(const session& tested, vehiqlabs_vci_table& table)
	{
		const vehiqlabs_vci_host host = host_of(tested.chosen.config);
		table = vehiqlabs_vci_table{};
		table.size = sizeof table;
		return tested.entry(&host, &table);
	}

	vehiqlabs_vci_entry_function entry_of(const std::string& path)
	{
#if defined(_WIN32)
		const HMODULE library = LoadLibraryA(path.c_str());
		if (library == nullptr)
			return nullptr;
		return reinterpret_cast<vehiqlabs_vci_entry_function>(reinterpret_cast<void (*)()>(GetProcAddress(library, "vehiqlabs_vci_entry")));
#else
		void* const library = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
		if (library == nullptr)
			return nullptr;
		return reinterpret_cast<vehiqlabs_vci_entry_function>(dlsym(library, "vehiqlabs_vci_entry"));
#endif
	}

	const vehiqlabs_vci_module_type& type_of(const session& tested)
	{
		return tested.types[tested.tester.type];
	}

	const std::vector<vehiqlabs_vci_route>& routes_of(const session& tested, const opened_device& device)
	{
		return tested.routes_of[device.type];
	}

	bool check_channel_info(const vehiqlabs_vci_channel_info& info, std::uint32_t allowed_flags)
	{
		constexpr std::uint32_t longest_latency_ns = 100'000'000;
		constexpr std::uint32_t coarsest_resolution_ns = 1'000'000;
		const bool is_resolution =
			info.time_source == vehiqlabs_VCI_TIME_NONE || (info.time_resolution_ns >= 1 && info.time_resolution_ns <= coarsest_resolution_ns);
		return expect((info.flags & ~allowed_flags) == 0, "the channel information has only the flags of its group") &&
			   expect(info.time_source <= vehiqlabs_VCI_TIME_HARDWARE, "the time source is one of vehiqlabs_VCI_TIME_*") &&
			   expect(is_resolution, "the time resolution is 1 ns to 1 ms") &&
			   expect(info.delivery_latency_ns <= longest_latency_ns, "the delivery latency is at most 100 ms") &&
			   expect(is_zero(info.reserved, sizeof info.reserved), "the reserved fields of the channel information are zero");
	}

	void report_unchecked(const session& tested)
	{
		const std::uint64_t capabilities = tested.table.capabilities;
		const std::array unchecked{
			std::pair{vehiqlabs_VCI_CAP_RESET, "device_reset is not checked by this test; the conformance kit checks it"},
			std::pair{vehiqlabs_VCI_CAP_BATTERY, "battery_voltage is not checked by this test; the conformance kit checks it"},
			std::pair{vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE, "programming voltage is not checked by this test; the conformance kit checks it"},
			std::pair{vehiqlabs_VCI_CAP_IGNITION, "ignition_state is not checked by this test; the conformance kit checks it"},
			std::pair{vehiqlabs_VCI_CAP_SIGN, "device_sign is not checked by this test; the conformance kit checks it"},
			std::pair{vehiqlabs_VCI_CAP_FLUSH, "channel_flush is not checked by this test; the conformance kit checks it"},
			std::pair{vehiqlabs_VCI_CAP_CAN_RUNNING, "can_running is not checked by this test; the conformance kit checks it"},
			std::pair{vehiqlabs_VCI_CAP_CAN_FILTER, "can_accept is not checked by this test; the conformance kit checks it"},
			std::pair{vehiqlabs_VCI_CAP_J1850, "the J1850 group is not checked by this test; the conformance kit checks it"},
			std::pair{vehiqlabs_VCI_CAP_ETHERNET, "the Ethernet group is not checked by this test; the conformance kit checks it"},
		};
		for (const auto& [bit, what] : unchecked)
			if (has(capabilities, bit))
				skip(what);
	}
}
