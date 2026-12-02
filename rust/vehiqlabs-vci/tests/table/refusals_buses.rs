use crate::plugin::{Full, KEY_FULL};
use crate::records::{ethernet_setup, ip_packet, ip_setup, j1850_frame, j1850_setup, uart_pattern, uart_setup};
use crate::refusals::{Change, judged};
use crate::{close, open_device, opened};
use core::ptr;
use vehiqlabs_vci::abi::{
	vehiqlabs_VCI_BUS_CAN_HIGH_SPEED, vehiqlabs_VCI_BUS_J1708, vehiqlabs_VCI_BUS_J1850_PWM, vehiqlabs_VCI_BUS_K_LINE, vehiqlabs_VCI_INVALID,
	vehiqlabs_VCI_IP_FAMILY_IPV4, vehiqlabs_VCI_IP_FAMILY_IPV6, vehiqlabs_VCI_IP_SOCKET_STREAM, vehiqlabs_VCI_J1850_LINE_MINUS,
	vehiqlabs_VCI_J1850_LINE_PLUS, vehiqlabs_VCI_LOST, vehiqlabs_VCI_OK, vehiqlabs_VCI_UART_PARITY_EVEN, vehiqlabs_VCI_UART_PATTERN_BREAK,
	vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD, vehiqlabs_VCI_UART_PULL_UP_24_V, vehiqlabs_VCI_UART_PULL_UP_NONE, vehiqlabs_vci_address,
	vehiqlabs_vci_channel_info, vehiqlabs_vci_ethernet_setup, vehiqlabs_vci_ip_packet, vehiqlabs_vci_ip_setup, vehiqlabs_vci_j1850_frame,
	vehiqlabs_vci_j1850_setup, vehiqlabs_vci_uart_pattern, vehiqlabs_vci_uart_setup,
};

#[test]
fn uart_j1850_ethernet_and_ip_records_that_break_a_rule_of_every_device_are_invalid() {
	let table = opened::<Full>();
	let device = open_device(&table, KEY_FULL);
	let uart: [Change<vehiqlabs_vci_uart_setup>; 11] = [
		("baud rate 0", |setup| setup.baud_rate = 0, vehiqlabs_VCI_INVALID),
		("unknown bus", |setup| setup.bus = vehiqlabs_VCI_BUS_CAN_HIGH_SPEED, vehiqlabs_VCI_INVALID),
		("flag", |setup| setup.flags = 1, vehiqlabs_VCI_INVALID),
		("4 data bits", |setup| setup.data_bits = 4, vehiqlabs_VCI_INVALID),
		(
			"unknown parity",
			|setup| setup.parity = vehiqlabs_VCI_UART_PARITY_EVEN + 1,
			vehiqlabs_VCI_INVALID,
		),
		("3 stop bits", |setup| setup.stop_bits = 3, vehiqlabs_VCI_INVALID),
		("no pull-up", |setup| setup.pull_up = 0, vehiqlabs_VCI_INVALID),
		("24 V", |setup| setup.pull_up = vehiqlabs_VCI_UART_PULL_UP_24_V, vehiqlabs_VCI_OK),
		("pull-up on J1708", |setup| setup.bus = vehiqlabs_VCI_BUS_J1708, vehiqlabs_VCI_INVALID),
		(
			"J1708",
			|setup| {
				setup.bus = vehiqlabs_VCI_BUS_J1708;
				setup.pull_up = vehiqlabs_VCI_UART_PULL_UP_NONE;
			},
			vehiqlabs_VCI_OK,
		),
		("reserved", |setup| setup.reserved[0] = 1, vehiqlabs_VCI_INVALID),
	];
	judged(uart_setup(), vehiqlabs_VCI_OK, &uart, |setup| unsafe {
		table.uart_check.unwrap()(device, setup)
	});
	let j1850: [Change<vehiqlabs_vci_j1850_setup>; 6] = [
		("VPW on minus", |setup| setup.lines = vehiqlabs_VCI_J1850_LINE_MINUS, vehiqlabs_VCI_INVALID),
		(
			"PWM on both",
			|setup| {
				setup.bus = vehiqlabs_VCI_BUS_J1850_PWM;
				setup.lines = vehiqlabs_VCI_J1850_LINE_PLUS | vehiqlabs_VCI_J1850_LINE_MINUS;
			},
			vehiqlabs_VCI_LOST,
		),
		(
			"PWM on no line",
			|setup| {
				setup.bus = vehiqlabs_VCI_BUS_J1850_PWM;
				setup.lines = 0;
			},
			vehiqlabs_VCI_INVALID,
		),
		("unknown bus", |setup| setup.bus = vehiqlabs_VCI_BUS_K_LINE, vehiqlabs_VCI_INVALID),
		("bit rate 0", |setup| setup.bit_rate = 0, vehiqlabs_VCI_INVALID),
		("flag", |setup| setup.flags = 1, vehiqlabs_VCI_INVALID),
	];
	judged(j1850_setup(), vehiqlabs_VCI_LOST, &j1850, |setup| unsafe {
		table.j1850_check.unwrap()(device, setup)
	});
	let mut channel = ptr::null_mut();
	let mut info = vehiqlabs_vci_channel_info::ZERO;
	let ethernet = vehiqlabs_vci_ethernet_setup { flags: 2, ..ethernet_setup() };
	assert_eq!(
		unsafe { table.ethernet_open.unwrap()(device, &raw const ethernet, &raw mut channel, &raw mut info) },
		vehiqlabs_VCI_INVALID
	);
	assert_eq!(
		unsafe { table.ethernet_open.unwrap()(device, &ethernet_setup(), &raw mut channel, &raw mut info) },
		vehiqlabs_VCI_OK
	);
	let ip: [Change<vehiqlabs_vci_ip_setup>; 7] = [
		(
			"stream",
			|setup| {
				setup.kind = vehiqlabs_VCI_IP_SOCKET_STREAM;
				setup.remote.family = vehiqlabs_VCI_IP_FAMILY_IPV6;
			},
			vehiqlabs_VCI_OK,
		),
		(
			"stream without a remote family",
			|setup| setup.kind = vehiqlabs_VCI_IP_SOCKET_STREAM,
			vehiqlabs_VCI_INVALID,
		),
		("datagram to IPv4", |setup| setup.remote.family = vehiqlabs_VCI_IP_FAMILY_IPV4, vehiqlabs_VCI_OK),
		("unknown family", |setup| setup.remote.family = 5, vehiqlabs_VCI_INVALID),
		("unknown kind", |setup| setup.kind = 3, vehiqlabs_VCI_INVALID),
		("unknown flag", |setup| setup.flags = 2, vehiqlabs_VCI_INVALID),
		("address reserved", |setup| setup.remote.reserved[1] = 1, vehiqlabs_VCI_INVALID),
	];
	let mut sockets = Vec::new();
	judged(ip_setup(), vehiqlabs_VCI_OK, &ip, |setup| {
		let mut socket = ptr::null_mut();
		let answer = unsafe { table.ip_open.unwrap()(channel, setup, &raw mut socket, &raw mut info) };
		sockets.push(socket);
		answer
	});
	assert_eq!(sockets.iter().filter(|socket| !socket.is_null()).count(), 3);
	for socket in sockets.into_iter().filter(|socket| !socket.is_null()) {
		assert_eq!(unsafe { table.channel_close.unwrap()(socket) }, vehiqlabs_VCI_OK);
	}
	assert_eq!(unsafe { table.channel_close.unwrap()(channel) }, vehiqlabs_VCI_OK);
	assert_eq!(unsafe { table.device_close.unwrap()(device) }, vehiqlabs_VCI_OK);
	close(&table);
}

#[test]
fn patterns_frames_and_packets_that_break_a_rule_of_every_channel_are_invalid() {
	let table = opened::<Full>();
	let device = open_device(&table, KEY_FULL);
	let mut status = 0;
	let mut info = vehiqlabs_vci_channel_info::ZERO;
	let mut uart = ptr::null_mut();
	assert_eq!(
		unsafe { table.uart_open.unwrap()(device, &uart_setup(), &raw mut uart, &raw mut info) },
		vehiqlabs_VCI_OK
	);
	let patterns: [Change<vehiqlabs_vci_uart_pattern>; 8] = [
		(
			"unknown kind",
			|pattern| pattern.kind = vehiqlabs_VCI_UART_PATTERN_BREAK + 1,
			vehiqlabs_VCI_INVALID,
		),
		("unknown flag", |pattern| pattern.flags = 2, vehiqlabs_VCI_INVALID),
		("reserved", |pattern| pattern.reserved[0] = 1, vehiqlabs_VCI_INVALID),
		("257 characters", |pattern| pattern.length = 257, vehiqlabs_VCI_INVALID),
		("character after the length", |pattern| pattern.data[2] = 1, vehiqlabs_VCI_INVALID),
		(
			"5 baud address 0xFF",
			|pattern| {
				pattern.kind = vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD;
				pattern.length = 0;
				pattern.data = [0; 256];
				pattern.address = 0xFF;
			},
			vehiqlabs_VCI_OK,
		),
		(
			"5 baud address 0x100",
			|pattern| {
				pattern.kind = vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD;
				pattern.length = 0;
				pattern.data = [0; 256];
				pattern.address = 0x100;
			},
			vehiqlabs_VCI_INVALID,
		),
		("address of bytes", |pattern| pattern.address = 0x100, vehiqlabs_VCI_OK),
	];
	judged(uart_pattern(), vehiqlabs_VCI_OK, &patterns, |pattern| unsafe {
		table.uart_send.unwrap()(uart, pattern, &raw mut status)
	});
	let mut j1850 = ptr::null_mut();
	assert_eq!(
		unsafe { table.j1850_open.unwrap()(device, &j1850_setup(), &raw mut j1850, &raw mut info) },
		vehiqlabs_VCI_OK
	);
	let frames: [Change<vehiqlabs_vci_j1850_frame>; 4] = [
		("unknown flag", |frame| frame.flags = 4, vehiqlabs_VCI_INVALID),
		("reserved", |frame| frame.reserved = 1, vehiqlabs_VCI_INVALID),
		("empty", |frame| frame.length = 0, vehiqlabs_VCI_INVALID),
		("13 bytes", |frame| frame.length = 13, vehiqlabs_VCI_INVALID),
	];
	judged(j1850_frame(), vehiqlabs_VCI_OK, &frames, |frame| unsafe {
		table.j1850_transmit.unwrap()(j1850, frame, &raw mut status)
	});
	for channel in [uart, j1850] {
		assert_eq!(unsafe { table.channel_close.unwrap()(channel) }, vehiqlabs_VCI_OK);
	}
	assert_eq!(unsafe { table.device_close.unwrap()(device) }, vehiqlabs_VCI_OK);
	close(&table);
}

#[test]
fn packets_that_break_a_rule_of_every_socket_are_invalid() {
	let table = opened::<Full>();
	let device = open_device(&table, KEY_FULL);
	let mut status = 0;
	let mut info = vehiqlabs_vci_channel_info::ZERO;
	let mut ethernet = ptr::null_mut();
	let mut socket = ptr::null_mut();
	assert_eq!(
		unsafe { table.ethernet_open.unwrap()(device, &ethernet_setup(), &raw mut ethernet, &raw mut info) },
		vehiqlabs_VCI_OK
	);
	assert_eq!(
		unsafe { table.ip_open.unwrap()(ethernet, &ip_setup(), &raw mut socket, &raw mut info) },
		vehiqlabs_VCI_OK
	);
	let packets: [Change<vehiqlabs_vci_ip_packet>; 8] = [
		("datagram without a remote family", |packet| packet.remote.family = 0, vehiqlabs_VCI_INVALID),
		("unknown family", |packet| packet.remote.family = 5, vehiqlabs_VCI_INVALID),
		("IPv6", |packet| packet.remote.family = vehiqlabs_VCI_IP_FAMILY_IPV6, vehiqlabs_VCI_OK),
		("1537 bytes", |packet| packet.length = 1537, vehiqlabs_VCI_INVALID),
		("flag", |packet| packet.flags = 1, vehiqlabs_VCI_INVALID),
		("reserved", |packet| packet.reserved[0] = 1, vehiqlabs_VCI_INVALID),
		("address reserved", |packet| packet.remote.reserved[0] = 1, vehiqlabs_VCI_INVALID),
		("byte after the length", |packet| packet.data[8] = 1, vehiqlabs_VCI_INVALID),
	];
	judged(ip_packet(), vehiqlabs_VCI_OK, &packets, |packet| unsafe {
		table.ip_send.unwrap()(socket, packet, &raw mut status)
	});
	let stream_setup = vehiqlabs_vci_ip_setup {
		kind: vehiqlabs_VCI_IP_SOCKET_STREAM,
		remote: ip_packet().remote,
		..ip_setup()
	};
	let mut stream = ptr::null_mut();
	assert_eq!(
		unsafe { table.ip_open.unwrap()(ethernet, &raw const stream_setup, &raw mut stream, &raw mut info) },
		vehiqlabs_VCI_OK
	);
	let unaddressed = vehiqlabs_vci_ip_packet {
		remote: vehiqlabs_vci_address::ZERO,
		..ip_packet()
	};
	assert_eq!(
		unsafe { table.ip_send.unwrap()(stream, &raw const unaddressed, &raw mut status) },
		vehiqlabs_VCI_OK
	);
	let unknown = vehiqlabs_vci_ip_packet {
		remote: vehiqlabs_vci_address {
			family: 5,
			..vehiqlabs_vci_address::ZERO
		},
		..ip_packet()
	};
	assert_eq!(
		unsafe { table.ip_send.unwrap()(stream, &raw const unknown, &raw mut status) },
		vehiqlabs_VCI_INVALID
	);
	for channel in [socket, stream, ethernet] {
		assert_eq!(unsafe { table.channel_close.unwrap()(channel) }, vehiqlabs_VCI_OK);
	}
	assert_eq!(unsafe { table.device_close.unwrap()(device) }, vehiqlabs_VCI_OK);
	close(&table);
}
