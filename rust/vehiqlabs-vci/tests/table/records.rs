use vehiqlabs_vci::abi::{
	vehiqlabs_VCI_BUS_CAN_HIGH_SPEED, vehiqlabs_VCI_BUS_J1850_VPW, vehiqlabs_VCI_BUS_K_LINE, vehiqlabs_VCI_CAN_TERMINATION_NONE,
	vehiqlabs_VCI_CONNECTOR_VEHICLE, vehiqlabs_VCI_IP_FAMILY_IPV4, vehiqlabs_VCI_IP_SOCKET_DATAGRAM, vehiqlabs_VCI_J1850_LINE_PLUS,
	vehiqlabs_VCI_UART_PATTERN_BYTES, vehiqlabs_VCI_UART_PULL_UP_12_V, vehiqlabs_vci_address, vehiqlabs_vci_can_frame, vehiqlabs_vci_can_setup,
	vehiqlabs_vci_can_timing, vehiqlabs_vci_ethernet_setup, vehiqlabs_vci_ip_packet, vehiqlabs_vci_ip_setup, vehiqlabs_vci_j1850_frame,
	vehiqlabs_vci_j1850_setup, vehiqlabs_vci_uart_pattern, vehiqlabs_vci_uart_setup,
};

pub(crate) fn timing(bit_rate: u32) -> vehiqlabs_vci_can_timing {
	vehiqlabs_vci_can_timing {
		bit_rate,
		sample_point: 800,
		jump_width: 100,
		samples: 1,
		reserved: [0; 2],
	}
}

pub(crate) fn can_setup() -> vehiqlabs_vci_can_setup {
	vehiqlabs_vci_can_setup {
		nominal: timing(500_000),
		bus: vehiqlabs_VCI_BUS_CAN_HIGH_SPEED,
		connector: vehiqlabs_VCI_CONNECTOR_VEHICLE,
		pin_high: 6,
		pin_low: 14,
		termination: vehiqlabs_VCI_CAN_TERMINATION_NONE,
		..vehiqlabs_vci_can_setup::ZERO
	}
}

pub(crate) fn can_frame() -> vehiqlabs_vci_can_frame {
	let mut frame = vehiqlabs_vci_can_frame {
		id: 0x7E0,
		length: 2,
		..vehiqlabs_vci_can_frame::ZERO
	};
	frame.data[..2].copy_from_slice(&[0x02, 0x10]);
	frame
}

pub(crate) fn uart_setup() -> vehiqlabs_vci_uart_setup {
	vehiqlabs_vci_uart_setup {
		baud_rate: 10_400,
		bus: vehiqlabs_VCI_BUS_K_LINE,
		data_bits: 8,
		stop_bits: 1,
		pull_up: vehiqlabs_VCI_UART_PULL_UP_12_V,
		connector: vehiqlabs_VCI_CONNECTOR_VEHICLE,
		pin_primary: 7,
		..vehiqlabs_vci_uart_setup::ZERO
	}
}

pub(crate) fn uart_pattern() -> vehiqlabs_vci_uart_pattern {
	let mut pattern = vehiqlabs_vci_uart_pattern {
		kind: vehiqlabs_VCI_UART_PATTERN_BYTES,
		length: 2,
		..vehiqlabs_vci_uart_pattern::ZERO
	};
	pattern.data[..2].copy_from_slice(&[0x81, 0x11]);
	pattern
}

pub(crate) fn j1850_setup() -> vehiqlabs_vci_j1850_setup {
	vehiqlabs_vci_j1850_setup {
		bus: vehiqlabs_VCI_BUS_J1850_VPW,
		bit_rate: 10_400,
		lines: vehiqlabs_VCI_J1850_LINE_PLUS,
		connector: vehiqlabs_VCI_CONNECTOR_VEHICLE,
		pin_plus: 2,
		..vehiqlabs_vci_j1850_setup::ZERO
	}
}

pub(crate) fn j1850_frame() -> vehiqlabs_vci_j1850_frame {
	vehiqlabs_vci_j1850_frame {
		length: 3,
		..vehiqlabs_vci_j1850_frame::ZERO
	}
}

pub(crate) fn ethernet_setup() -> vehiqlabs_vci_ethernet_setup {
	vehiqlabs_vci_ethernet_setup {
		connector: vehiqlabs_VCI_CONNECTOR_VEHICLE,
		pin_rx_plus: 3,
		pin_rx_minus: 11,
		pin_tx_plus: 1,
		pin_tx_minus: 9,
		..vehiqlabs_vci_ethernet_setup::ZERO
	}
}

pub(crate) fn ip_setup() -> vehiqlabs_vci_ip_setup {
	vehiqlabs_vci_ip_setup {
		kind: vehiqlabs_VCI_IP_SOCKET_DATAGRAM,
		local_port: 13_400,
		..vehiqlabs_vci_ip_setup::ZERO
	}
}

pub(crate) fn ip_packet() -> vehiqlabs_vci_ip_packet {
	vehiqlabs_vci_ip_packet {
		length: 8,
		remote: vehiqlabs_vci_address {
			family: vehiqlabs_VCI_IP_FAMILY_IPV4,
			port: 13_400,
			..vehiqlabs_vci_address::ZERO
		},
		..vehiqlabs_vci_ip_packet::ZERO
	}
}
