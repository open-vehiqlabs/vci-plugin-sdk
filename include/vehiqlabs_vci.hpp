#ifndef vehiqlabs_VCI_HPP
#define vehiqlabs_VCI_HPP

#include "vehiqlabs_vci_plugin.hpp"
#include "vehiqlabs_vci_text.hpp"

namespace vehiqlabs::vci {
	template <class I>
	result enter(const vehiqlabs_vci_host* host, vehiqlabs_vci_table* table) noexcept
	{
		return detail::plugin<I>::enter(host, table);
	}
}

#endif
