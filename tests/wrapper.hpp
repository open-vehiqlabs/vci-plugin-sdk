#ifndef WRAPPER_HPP
#define WRAPPER_HPP

#include "wrapper_instance.hpp"

#include <cstdint>
#include <string_view>

namespace wrapper_test {
	void expect(bool is_met, const char* what);
	vehiqlabs_vci_host host_of(std::string_view config);
	vehiqlabs_vci_table entered(std::string_view config, result expected);
	vehiqlabs_vci_device* opened(const vehiqlabs_vci_table& table, std::uint64_t key);
	void check_listings(const vehiqlabs_vci_table& table);
	void check_device(const vehiqlabs_vci_table& table);
	void check_channels(const vehiqlabs_vci_table& table);
}

#endif
