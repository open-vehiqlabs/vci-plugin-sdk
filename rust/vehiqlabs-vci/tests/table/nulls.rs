use crate::opened::{Opened, opened_channel};
use crate::plugin::{Full, KEY_FAILING, KEY_FULL, NO_MODULE_TYPE, PIN_REFUSED};
use crate::records::{can_frame, can_setup, ethernet_setup, ip_packet, ip_setup, j1850_frame, j1850_setup, timing, uart_pattern, uart_setup};
use crate::{entered, host_of};
use core::ptr::{null, null_mut};
use vehiqlabs_vci::abi::{
	vehiqlabs_VCI_CONFLICT, vehiqlabs_VCI_INVALID, vehiqlabs_VCI_IO, vehiqlabs_VCI_OK, vehiqlabs_VCI_PROGRAMMING_OFF, vehiqlabs_vci_can_event,
	vehiqlabs_vci_can_id, vehiqlabs_vci_can_setup, vehiqlabs_vci_challenge, vehiqlabs_vci_channel_info, vehiqlabs_vci_ethernet_state,
	vehiqlabs_vci_interface_address, vehiqlabs_vci_j1850_setup, vehiqlabs_vci_route, vehiqlabs_vci_uart_setup,
};

#[test]
fn every_device_function_refuses_a_null_handle_or_record_as_invalid() {
	let full = Opened::of::<Full>(KEY_FULL);
	let table = full.table;
	let device = full.device;
	let mut value = 0;
	let mut info = vehiqlabs_vci_channel_info::ZERO;
	let mut channel = null_mut();
	let challenge = vehiqlabs_vci_challenge::ZERO;
	let no_line = vehiqlabs_vci_j1850_setup { lines: 0, ..j1850_setup() };
	let no_data_bits = vehiqlabs_vci_uart_setup { data_bits: 0, ..uart_setup() };
	let answers = unsafe {
		[
			table.module_types.unwrap()(null_mut(), null_mut(), 0, &raw mut value),
			table.module_routes.unwrap()(null_mut(), 0, null_mut(), 0, &raw mut value),
			table.devices.unwrap()(null_mut(), null_mut(), 0, &raw mut value),
			table.device_open.unwrap()(null_mut(), KEY_FULL, null_mut(), null_mut()),
			table.set_programming_voltage.unwrap()(null_mut(), 12, vehiqlabs_VCI_PROGRAMMING_OFF, 0),
			table.programming_voltage.unwrap()(device, null_mut()),
			table.programming_voltage.unwrap()(null_mut(), &raw mut value),
			table.ignition_state.unwrap()(device, 1, null_mut()),
			table.device_identity.unwrap()(device, null_mut()),
			table.device_identity.unwrap()(null_mut(), null_mut()),
			table.device_sign.unwrap()(device, &raw const challenge, null_mut()),
			table.can_check.unwrap()(null_mut(), &can_setup()),
			table.can_check.unwrap()(device, null()),
			table.can_open.unwrap()(null_mut(), &can_setup(), &raw mut channel, &raw mut info),
			table.can_open.unwrap()(device, null(), &raw mut channel, &raw mut info),
			table.can_open.unwrap()(device, &can_setup(), null_mut(), &raw mut info),
			table.can_open.unwrap()(device, &can_setup(), &raw mut channel, null_mut()),
			table.uart_check.unwrap()(null_mut(), &uart_setup()),
			table.uart_check.unwrap()(device, null()),
			table.uart_open.unwrap()(null_mut(), &uart_setup(), &raw mut channel, &raw mut info),
			table.uart_open.unwrap()(device, null(), &raw mut channel, &raw mut info),
			table.uart_open.unwrap()(device, &raw const no_data_bits, &raw mut channel, &raw mut info),
			table.j1850_check.unwrap()(null_mut(), &j1850_setup()),
			table.j1850_check.unwrap()(device, null()),
			table.j1850_open.unwrap()(null_mut(), &j1850_setup(), &raw mut channel, &raw mut info),
			table.j1850_open.unwrap()(device, null(), &raw mut channel, &raw mut info),
			table.j1850_open.unwrap()(device, &raw const no_line, &raw mut channel, &raw mut info),
			table.ethernet_open.unwrap()(null_mut(), &ethernet_setup(), &raw mut channel, &raw mut info),
			table.ethernet_open.unwrap()(device, null(), &raw mut channel, &raw mut info),
		]
	};
	for (index, answer) in answers.into_iter().enumerate() {
		assert_eq!(answer, vehiqlabs_VCI_INVALID, "call {index}");
	}
	let refused = vehiqlabs_vci_can_setup {
		pin_high: PIN_REFUSED,
		..can_setup()
	};
	assert_eq!(
		unsafe { table.can_open.unwrap()(device, &raw const refused, &raw mut channel, &raw mut info) },
		vehiqlabs_VCI_CONFLICT
	);
	full.finish();
}

#[test]
fn every_channel_function_refuses_a_null_handle_a_handle_of_another_group_and_a_null_record() {
	let full = Opened::of::<Full>(KEY_FULL);
	let table = full.table;
	let can = opened_channel(full.can());
	let uart = opened_channel(full.uart());
	let j1850 = opened_channel(full.j1850());
	let ethernet = opened_channel(full.ethernet());
	let socket = opened_channel(full.socket(ethernet));
	let mut value = 0;
	let mut state = vehiqlabs_vci_ethernet_state::ZERO;
	let mut info = vehiqlabs_vci_channel_info::ZERO;
	let mut opened = null_mut();
	let ids = [vehiqlabs_vci_can_id::ZERO];
	let answers = unsafe {
		[
			table.channel_flush.unwrap()(null_mut()),
			table.can_receive.unwrap()(null_mut(), null_mut(), 0, &raw mut value),
			table.can_receive.unwrap()(can, null_mut(), 1, &raw mut value),
			table.can_accept.unwrap()(null_mut(), ids.as_ptr(), 1),
			table.can_set_timing.unwrap()(null_mut(), &timing(250_000), &timing(250_000)),
			table.uart_send.unwrap()(null_mut(), &uart_pattern(), &raw mut value),
			table.uart_receive.unwrap()(null_mut(), null_mut(), 0, &raw mut value),
			table.uart_set_baud_rate.unwrap()(null_mut(), 10_400),
			table.j1850_transmit.unwrap()(null_mut(), &j1850_frame(), &raw mut value),
			table.j1850_receive.unwrap()(null_mut(), null_mut(), 0, &raw mut value),
			table.j1850_set_bit_rate.unwrap()(null_mut(), 10_400),
			table.ethernet_state.unwrap()(null_mut(), &raw mut state),
			table.ethernet_receive.unwrap()(null_mut(), null_mut(), 0, &raw mut value),
			table.ethernet_addresses.unwrap()(null_mut(), null_mut(), 0, &raw mut value),
			table.set_ethernet_activation.unwrap()(null_mut(), 1),
			table.ip_send.unwrap()(null_mut(), &ip_packet(), &raw mut value),
			table.ip_receive.unwrap()(null_mut(), null_mut(), 0, &raw mut value),
			table.can_transmit.unwrap()(null_mut(), &can_frame(), &raw mut value),
			table.can_transmit.unwrap()(can, null(), &raw mut value),
			table.can_receive.unwrap()(socket, null_mut(), 0, &raw mut value),
			table.can_accept.unwrap()(socket, ids.as_ptr(), 1),
			table.can_set_timing.unwrap()(socket, &timing(250_000), &timing(250_000)),
			table.can_set_timing.unwrap()(can, null(), &timing(250_000)),
			table.uart_send.unwrap()(socket, &uart_pattern(), &raw mut value),
			table.uart_send.unwrap()(uart, null(), &raw mut value),
			table.uart_receive.unwrap()(socket, null_mut(), 0, &raw mut value),
			table.uart_set_baud_rate.unwrap()(socket, 10_400),
			table.j1850_transmit.unwrap()(socket, &j1850_frame(), &raw mut value),
			table.j1850_transmit.unwrap()(j1850, null(), &raw mut value),
			table.j1850_receive.unwrap()(socket, null_mut(), 0, &raw mut value),
			table.j1850_set_bit_rate.unwrap()(socket, 10_400),
			table.ethernet_state.unwrap()(socket, &raw mut state),
			table.ethernet_receive.unwrap()(socket, null_mut(), 0, &raw mut value),
			table.ethernet_addresses.unwrap()(socket, null_mut(), 0, &raw mut value),
			table.set_ethernet_activation.unwrap()(socket, 1),
			table.ip_open.unwrap()(null_mut(), &ip_setup(), &raw mut opened, &raw mut info),
			table.ip_open.unwrap()(ethernet, null(), &raw mut opened, &raw mut info),
			table.ip_send.unwrap()(can, &ip_packet(), &raw mut value),
			table.ip_send.unwrap()(socket, null(), &raw mut value),
			table.ip_receive.unwrap()(can, null_mut(), 0, &raw mut value),
		]
	};
	for (index, answer) in answers.into_iter().enumerate() {
		assert_eq!(answer, vehiqlabs_VCI_INVALID, "call {index}");
	}
	for channel in [socket, ethernet, can, uart, j1850] {
		assert_eq!(full.close_channel(channel), vehiqlabs_VCI_OK);
	}
	full.finish();
}

#[test]
fn a_member_that_fails_gives_its_error() {
	let (_, failing) = entered::<Full>(&host_of("failing"));
	let mut count = 0;
	let mut routes = [vehiqlabs_vci_route::ZERO; 1];
	assert_eq!(
		unsafe { failing.devices.unwrap()(failing.instance, null_mut(), 0, &raw mut count) },
		vehiqlabs_VCI_IO
	);
	let module_routes = failing.module_routes.unwrap();
	assert_eq!(
		unsafe { module_routes(failing.instance, NO_MODULE_TYPE, routes.as_mut_ptr(), 1, &raw mut count) },
		vehiqlabs_VCI_INVALID
	);
	assert_eq!(unsafe { failing.close.unwrap()(failing.instance) }, vehiqlabs_VCI_IO);
	let opened = Opened::of::<Full>(KEY_FAILING);
	let table = opened.table;
	let can = opened_channel(opened.can());
	let ethernet = opened_channel(opened.ethernet());
	let mut events = [vehiqlabs_vci_can_event::ZERO; 1];
	let mut addresses = [vehiqlabs_vci_interface_address::ZERO; 1];
	assert_eq!(
		unsafe { table.can_receive.unwrap()(can, events.as_mut_ptr(), 1, &raw mut count) },
		vehiqlabs_VCI_IO
	);
	assert_eq!(
		unsafe { table.ethernet_addresses.unwrap()(ethernet, addresses.as_mut_ptr(), 1, &raw mut count) },
		vehiqlabs_VCI_IO
	);
	for channel in [can, ethernet] {
		assert_eq!(opened.close_channel(channel), vehiqlabs_VCI_OK);
	}
	opened.finish();
}
