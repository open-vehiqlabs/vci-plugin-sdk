#include "contract.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <optional>
#include <set>
#include <string_view>
#include <vector>

namespace contract_test {
	namespace {
		constexpr unsigned char unwritten = 0xAB;

		std::optional<opened_device> device_of(const session& tested, std::uint64_t key)
		{
			const auto listed = std::ranges::find(tested.devices, key, &vehiqlabs_vci_device_entry::key);
			if (listed == tested.devices.end())
				return std::nullopt;
			const auto type = std::ranges::find_if(
				tested.types, [&listed](const vehiqlabs_vci_module_type& candidate) { return text_of(candidate.name) == text_of(listed->module_type); });
			if (type == tested.types.end())
				return std::nullopt;
			return opened_device{.entry = *listed, .type = static_cast<std::size_t>(type - tested.types.begin()), .handle = nullptr};
		}

		std::optional<std::uint64_t> first_available(const session& tested)
		{
			const auto found = std::ranges::find_if(
				tested.devices, [](const vehiqlabs_vci_device_entry& entry) { return (entry.flags & vehiqlabs_VCI_DEVICE_ENTRY_FLAG_AVAILABLE) != 0; });
			return found == tested.devices.end() ? std::nullopt : std::optional{found->key};
		}

		void check_entry_record(const session& tested, const vehiqlabs_vci_device_entry& entry)
		{
			const std::string_view type = text_of(entry.module_type);
			expect(is_text(entry.module_type, false) &&
					   std::ranges::any_of(tested.types, [type](const vehiqlabs_vci_module_type& listed) { return text_of(listed.name) == type; }),
				   "a device names one of the listed module types");
			expect(is_text(entry.name, false), "a device has a name as text");
			expect((entry.flags & ~(vehiqlabs_VCI_DEVICE_ENTRY_FLAG_AVAILABLE | vehiqlabs_VCI_DEVICE_ENTRY_FLAG_CABLE)) == 0,
				   "a device entry has only defined flags");
			expect(is_zero(entry.reserved, sizeof entry.reserved), "the reserved fields of a device entry are zero");
		}

		bool open_one(const session& tested, opened_device& device)
		{
			vehiqlabs_vci_device_info info{};
			if (!expect(tested.table.device_open(tested.table.instance, device.entry.key, &device.handle, &info) == vehiqlabs_VCI_OK &&
							device.handle != nullptr,
						"a listed device opens"))
				return false;
			expect(is_text(info.hardware_name, false) && is_text(info.firmware_name, true), "the device information has its names as text");
			expect(is_zero(info.reserved, sizeof info.reserved) && is_zero(info.hardware.reserved, sizeof info.hardware.reserved) &&
					   is_zero(info.firmware.reserved, sizeof info.firmware.reserved),
				   "the reserved fields of the device information are zero");
			return true;
		}

		void check_other_instance(const session& tested)
		{
			vehiqlabs_vci_table other{};
			const int32_t entered = enter(tested, other);
			if (entered != vehiqlabs_VCI_OK) {
				expect(entered == vehiqlabs_VCI_IN_USE, "a second entry answers in use while the plug-in allows one instance");
				return;
			}
			vehiqlabs_vci_device* device = nullptr;
			vehiqlabs_vci_device_info info{};
			const int32_t opened = other.device_open(other.instance, tested.tester.entry.key, &device, &info);
			expect(opened == vehiqlabs_VCI_IN_USE, "a device that one instance has open is in use in another instance");
			if (opened == vehiqlabs_VCI_OK)
				(void)other.device_close(device);
			expect(other.close(other.instance) == vehiqlabs_VCI_OK, "the other instance closes");
		}
	}

	outcome check_devices(session& tested)
	{
		const vehiqlabs_vci_table& table = tested.table;
		std::uint32_t count = 0;
		if (!expect(table.devices(table.instance, nullptr, 0, &count) == vehiqlabs_VCI_OK && count >= 1,
					"the devices are counted; attach a device to test"))
			return outcome::failed;
		tested.devices.assign(count + 1, vehiqlabs_vci_device_entry{});
		std::memset(tested.devices.data(), unwritten, tested.devices.size() * sizeof(vehiqlabs_vci_device_entry));
		std::uint32_t listed = 0;
		if (count > 1)
			expect(table.devices(table.instance, tested.devices.data(), 1, &listed) == vehiqlabs_VCI_OK && listed == count &&
					   reinterpret_cast<const unsigned char*>(&tested.devices[1])[0] == unwritten,
				   "a short listing of devices reports the total and writes only what fits");
		if (!expect(table.devices(table.instance, tested.devices.data(), count, &listed) == vehiqlabs_VCI_OK && listed == count, "the devices are listed"))
			return outcome::failed;
		tested.devices.resize(count);
		std::set<std::uint64_t> keys;
		for (const vehiqlabs_vci_device_entry& entry : tested.devices) {
			check_entry_record(tested, entry);
			expect(keys.insert(entry.key).second, "every device has its own key");
		}
		const std::optional<std::uint64_t> key = tested.chosen.device ? tested.chosen.device : first_available(tested);
		const std::optional<opened_device> tester = key ? device_of(tested, *key) : std::nullopt;
		if (!expect(tester.has_value(), "the device to test is listed with a listed module type"))
			return outcome::failed;
		tested.tester = *tester;
		if (tested.chosen.partner_device) {
			tested.partner = device_of(tested, *tested.chosen.partner_device);
			return passed_if(expect(tested.partner && tested.partner->entry.key != tested.tester.entry.key, "the partner is another listed device"));
		}
		if (tested.chosen.partner_controller) {
			const std::uint32_t controller = *tested.chosen.partner_controller;
			const std::vector<vehiqlabs_vci_route>& routes = routes_of(tested, tested.tester);
			const bool is_wired = std::ranges::any_of(routes, [&routes, controller](const vehiqlabs_vci_route& partner) {
				return partner.controller == controller && std::ranges::any_of(routes, [&partner](const vehiqlabs_vci_route& tested_route) {
						   return tested_route.controller != partner.controller && tested_route.bus == partner.bus &&
								  tested_route.connector == partner.connector;
					   });
			});
			return passed_if(
				expect(is_wired, "the partner controller has a route on a bus and connector that another controller of the tested device also has"));
		}
		return outcome::passed;
	}

	outcome open_devices(session& tested)
	{
		const vehiqlabs_vci_table& table = tested.table;
		const std::uint64_t unknown = std::ranges::max(tested.devices, {}, &vehiqlabs_vci_device_entry::key).key + 1;
		vehiqlabs_vci_device* refused = nullptr;
		vehiqlabs_vci_device_info info{};
		if (unknown != 0)
			expect(table.device_open(table.instance, unknown, &refused, &info) == vehiqlabs_VCI_INVALID, "a key that is not listed is invalid");
		if (std::ranges::find(tested.devices, 0u, &vehiqlabs_vci_device_entry::key) == tested.devices.end())
			expect(table.device_open(table.instance, 0, &refused, &info) == vehiqlabs_VCI_INVALID, "the key 0, when no device has it, is invalid");
		if (!open_one(tested, tested.tester))
			return outcome::failed;
		expect(table.device_open(table.instance, tested.tester.entry.key, &refused, &info) == vehiqlabs_VCI_IN_USE, "an open device is in use");
		check_other_instance(tested);
		return passed_if(!tested.partner || open_one(tested, *tested.partner));
	}

	outcome check_identity(session& tested)
	{
		const vehiqlabs_vci_table& table = tested.table;
		vehiqlabs_vci_device_identity identity{};
		const int32_t result = table.device_identity(tested.tester.handle, &identity);
		if (!has(type_of(tested).capabilities, vehiqlabs_VCI_CAP_IDENTITY))
			return passed_if(expect(result == vehiqlabs_VCI_UNSUPPORTED, "a module type without identity gives none"));
		if (!expect(result == vehiqlabs_VCI_OK, "the identity is given"))
			return outcome::failed;
		const bool has_key = (identity.flags & vehiqlabs_VCI_DEVICE_IDENTITY_FLAG_SECURE_ELEMENT) != 0;
		expect(is_text(identity.serial, false), "the serial number is text");
		expect((identity.flags & ~vehiqlabs_VCI_DEVICE_IDENTITY_FLAG_SECURE_ELEMENT) == 0, "the identity has only defined flags");
		expect(identity.key_algorithm == (has_key ? vehiqlabs_VCI_KEY_ECDSA_P256 : vehiqlabs_VCI_KEY_NONE), "a key comes with the secure element only");
		expect(is_zero(identity.reserved, sizeof identity.reserved), "the reserved fields of the identity are zero");
		vehiqlabs_vci_device_identity again{};
		return passed_if(
			expect(table.device_identity(tested.tester.handle, &again) == vehiqlabs_VCI_OK && std::memcmp(&again, &identity, sizeof identity) == 0,
				   "the identity is stable"));
	}
}
