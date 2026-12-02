use crate::abi::{
	vehiqlabs_VCI_BUS_J1708, vehiqlabs_VCI_BUS_K_LINE, vehiqlabs_VCI_BUS_SCI, vehiqlabs_VCI_UART_PARITY_EVEN, vehiqlabs_VCI_UART_PATTERN_BREAK,
	vehiqlabs_VCI_UART_PATTERN_BYTES, vehiqlabs_VCI_UART_PATTERN_CAPACITY, vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD,
	vehiqlabs_VCI_UART_PATTERN_FLAG_AUTO_BAUD, vehiqlabs_VCI_UART_PULL_UP_24_V, vehiqlabs_VCI_UART_PULL_UP_NONE, vehiqlabs_vci_uart_pattern,
	vehiqlabs_vci_uart_setup,
};
use crate::error::{Result, valid};
use crate::rules::{is_connector, is_zero};

fn is_pull_up(bus: u32, pull_up: u32) -> bool {
	if bus == vehiqlabs_VCI_BUS_K_LINE {
		(vehiqlabs_VCI_UART_PULL_UP_NONE..=vehiqlabs_VCI_UART_PULL_UP_24_V).contains(&pull_up)
	} else {
		pull_up == vehiqlabs_VCI_UART_PULL_UP_NONE
	}
}

pub(crate) fn setup(setup: &vehiqlabs_vci_uart_setup) -> Result {
	valid(
		setup.baud_rate >= 1
			&& [vehiqlabs_VCI_BUS_K_LINE, vehiqlabs_VCI_BUS_J1708, vehiqlabs_VCI_BUS_SCI].contains(&setup.bus)
			&& setup.flags == 0
			&& (5..=9).contains(&setup.data_bits)
			&& setup.parity <= vehiqlabs_VCI_UART_PARITY_EVEN
			&& matches!(setup.stop_bits, 1 | 2)
			&& is_pull_up(setup.bus, setup.pull_up)
			&& is_connector(setup.connector)
			&& is_zero(&setup.reserved),
	)
}

pub(crate) fn pattern(pattern: &vehiqlabs_vci_uart_pattern) -> Result {
	let length = pattern.length as usize;
	valid(
		(vehiqlabs_VCI_UART_PATTERN_BYTES..=vehiqlabs_VCI_UART_PATTERN_BREAK).contains(&pattern.kind)
			&& pattern.flags & !vehiqlabs_VCI_UART_PATTERN_FLAG_AUTO_BAUD == 0
			&& is_zero(&pattern.reserved)
			&& length <= vehiqlabs_VCI_UART_PATTERN_CAPACITY
			&& is_zero(&pattern.data[length..])
			&& (pattern.kind != vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD || pattern.address <= 0xFF),
	)
}

pub(crate) const fn baud_rate(baud_rate: u32) -> Result {
	valid(baud_rate >= 1)
}
