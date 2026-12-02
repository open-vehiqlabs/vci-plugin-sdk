use crate::bare::Bare;
use crate::close;
use crate::lines::{STATUS, TIMEOUT_FAILS, TIMEOUT_PANICS};
use crate::opened::{Opened, opened_channel};
use crate::plugin::{CLOSED, DROPPED, Full, KEY_CAN, KEY_FULL, KEY_PANICS, Plain};
use crate::records::{can_frame, ip_packet, j1850_frame, timing, uart_pattern};
use core::ptr;
use core::sync::atomic::{AtomicPtr, Ordering};
use vehiqlabs_vci::abi::{
	vehiqlabs_VCI_BUSY, vehiqlabs_VCI_CONFLICT, vehiqlabs_VCI_ETHERNET_STATE_FLAG_LINK_UP, vehiqlabs_VCI_EVENT_FRAME, vehiqlabs_VCI_INVALID,
	vehiqlabs_VCI_IO, vehiqlabs_VCI_OK, vehiqlabs_VCI_UNSUPPORTED, vehiqlabs_vci_can_event, vehiqlabs_vci_can_id, vehiqlabs_vci_can_timing,
	vehiqlabs_vci_ethernet_event, vehiqlabs_vci_ethernet_state, vehiqlabs_vci_interface_address, vehiqlabs_vci_ip_event, vehiqlabs_vci_j1850_event,
	vehiqlabs_vci_uart_event,
};

#[test]
fn every_channel_waits_wakes_flushes_and_closes() {
	let full = Opened::of::<Full>(KEY_FULL);
	let table = full.table;
	for channel in [full.can(), full.uart(), full.j1850(), full.ethernet()].map(opened_channel) {
		assert_eq!(unsafe { table.channel_wait.unwrap()(channel, 0) }, vehiqlabs_VCI_OK);
		assert_eq!(unsafe { table.channel_wait.unwrap()(channel, TIMEOUT_FAILS) }, vehiqlabs_VCI_IO);
		assert_eq!(unsafe { table.channel_wait.unwrap()(channel, TIMEOUT_PANICS) }, vehiqlabs_VCI_IO);
		std::thread::scope(|threads| {
			let handle = AtomicPtr::new(channel);
			threads.spawn(move || unsafe { table.channel_wake.unwrap()(handle.load(Ordering::SeqCst)) });
		});
		assert_eq!(unsafe { table.channel_flush.unwrap()(channel) }, vehiqlabs_VCI_BUSY);
		let (closed, dropped) = (CLOSED.get(), DROPPED.get());
		assert_eq!(full.close_channel(channel), vehiqlabs_VCI_OK);
		assert_eq!((CLOSED.get(), DROPPED.get()), (closed + 1, dropped + 1));
	}
	unsafe { table.channel_wake.unwrap()(ptr::null_mut()) };
	assert_eq!(unsafe { table.channel_wait.unwrap()(ptr::null_mut(), 0) }, vehiqlabs_VCI_INVALID);
	assert_eq!(full.close_channel(ptr::null_mut()), vehiqlabs_VCI_INVALID);
	full.finish();
}

#[test]
fn a_channel_keeps_the_capabilities_of_its_device() {
	let can_only = Opened::of::<Full>(KEY_CAN);
	let table = can_only.table;
	assert_eq!(can_only.uart().0, vehiqlabs_VCI_UNSUPPORTED);
	assert_eq!(can_only.j1850().0, vehiqlabs_VCI_UNSUPPORTED);
	assert_eq!(can_only.ethernet().0, vehiqlabs_VCI_UNSUPPORTED);
	let channel = opened_channel(can_only.can());
	assert_eq!(unsafe { table.channel_flush.unwrap()(channel) }, vehiqlabs_VCI_UNSUPPORTED);
	assert_eq!(
		unsafe { table.can_set_timing.unwrap()(channel, ptr::null(), ptr::null()) },
		vehiqlabs_VCI_UNSUPPORTED
	);
	assert_eq!(unsafe { table.can_accept.unwrap()(channel, ptr::null(), 0) }, vehiqlabs_VCI_UNSUPPORTED);
	assert_eq!(can_only.close_channel(channel), vehiqlabs_VCI_OK);
	can_only.finish();
	let panicking = Opened::of::<Full>(KEY_PANICS);
	assert_eq!(panicking.can().0, vehiqlabs_VCI_IO);
	assert_eq!(unsafe { panicking.table.device_close.unwrap()(panicking.device) }, vehiqlabs_VCI_IO);
	close(&panicking.table);
}

#[test]
fn a_channel_without_flush_opens_without_it() {
	let plain = Opened::of::<Plain>(KEY_FULL);
	let ethernet = opened_channel(plain.ethernet());
	let channels = [plain.can(), plain.uart(), plain.j1850(), plain.socket(ethernet)].map(opened_channel);
	for channel in channels.into_iter().chain([ethernet]) {
		assert_eq!(plain.close_channel(channel), vehiqlabs_VCI_OK);
	}
	plain.finish();
	let bare = Opened::of::<Bare>(KEY_FULL);
	let channel = opened_channel(bare.can());
	assert_eq!(bare.close_channel(channel), vehiqlabs_VCI_OK);
	bare.finish();
}

#[test]
fn can_and_uart_channels_move_frames_patterns_and_events() {
	let full = Opened::of::<Full>(KEY_FULL);
	let table = full.table;
	let can = opened_channel(full.can());
	let mut status = 0;
	let mut count = 0;
	assert_eq!(unsafe { table.can_transmit.unwrap()(can, &can_frame(), &raw mut status) }, vehiqlabs_VCI_OK);
	assert_eq!(status, STATUS);
	assert_eq!(
		unsafe { table.can_transmit.unwrap()(can, &can_frame(), ptr::null_mut()) },
		vehiqlabs_VCI_INVALID
	);
	let mut events = [vehiqlabs_vci_can_event::ZERO; 3];
	assert_eq!(
		unsafe { table.can_receive.unwrap()(can, events.as_mut_ptr(), 3, &raw mut count) },
		vehiqlabs_VCI_OK
	);
	assert_eq!((count, events[2].kind), (3, vehiqlabs_VCI_EVENT_FRAME));
	assert_eq!(
		unsafe { table.can_receive.unwrap()(can, events.as_mut_ptr(), 3, ptr::null_mut()) },
		vehiqlabs_VCI_INVALID
	);
	let ids = [vehiqlabs_vci_can_id::ZERO; 2];
	assert_eq!(unsafe { table.can_accept.unwrap()(can, ids.as_ptr(), 2) }, vehiqlabs_VCI_OK);
	assert_eq!(unsafe { table.can_accept.unwrap()(can, ptr::null(), 0) }, vehiqlabs_VCI_CONFLICT);
	assert_eq!(unsafe { table.can_accept.unwrap()(can, ptr::null(), 1) }, vehiqlabs_VCI_INVALID);
	let none = vehiqlabs_vci_can_timing::ZERO;
	assert_eq!(
		unsafe { table.can_set_timing.unwrap()(can, &timing(250_000), &raw const none) },
		vehiqlabs_VCI_OK
	);
	assert_eq!(
		unsafe { table.can_set_timing.unwrap()(can, &raw const none, ptr::null()) },
		vehiqlabs_VCI_INVALID
	);
	let uart = opened_channel(full.uart());
	assert_eq!(unsafe { table.uart_send.unwrap()(uart, &uart_pattern(), &raw mut status) }, vehiqlabs_VCI_OK);
	assert_eq!(
		unsafe { table.can_transmit.unwrap()(uart, &can_frame(), &raw mut status) },
		vehiqlabs_VCI_INVALID
	);
	assert_eq!(
		unsafe { table.uart_send.unwrap()(can, &uart_pattern(), &raw mut status) },
		vehiqlabs_VCI_INVALID
	);
	let mut uart_events = [vehiqlabs_vci_uart_event::ZERO; 2];
	assert_eq!(
		unsafe { table.uart_receive.unwrap()(uart, uart_events.as_mut_ptr(), 2, &raw mut count) },
		vehiqlabs_VCI_OK
	);
	assert_eq!(count, 2);
	assert_eq!(unsafe { table.uart_set_baud_rate.unwrap()(uart, 10_400) }, vehiqlabs_VCI_OK);
	assert_eq!(unsafe { table.uart_set_baud_rate.unwrap()(uart, 0) }, vehiqlabs_VCI_INVALID);
	for channel in [can, uart] {
		assert_eq!(full.close_channel(channel), vehiqlabs_VCI_OK);
	}
	full.finish();
}

#[test]
fn j1850_and_ethernet_channels_and_sockets_move_frames_packets_and_events() {
	let full = Opened::of::<Full>(KEY_FULL);
	let table = full.table;
	let mut status = 0;
	let mut count = 0;
	let j1850 = opened_channel(full.j1850());
	assert_eq!(
		unsafe { table.j1850_transmit.unwrap()(j1850, &j1850_frame(), &raw mut status) },
		vehiqlabs_VCI_OK
	);
	let mut j1850_events = [vehiqlabs_vci_j1850_event::ZERO; 1];
	assert_eq!(
		unsafe { table.j1850_receive.unwrap()(j1850, j1850_events.as_mut_ptr(), 1, &raw mut count) },
		vehiqlabs_VCI_OK
	);
	assert_eq!(unsafe { table.j1850_set_bit_rate.unwrap()(j1850, 41_600) }, vehiqlabs_VCI_OK);
	assert_eq!(unsafe { table.j1850_set_bit_rate.unwrap()(j1850, 0) }, vehiqlabs_VCI_INVALID);
	let ethernet = opened_channel(full.ethernet());
	let mut state = vehiqlabs_vci_ethernet_state::ZERO;
	assert_eq!(unsafe { table.ethernet_state.unwrap()(ethernet, &raw mut state) }, vehiqlabs_VCI_OK);
	assert_eq!(state.flags, vehiqlabs_VCI_ETHERNET_STATE_FLAG_LINK_UP);
	let mut ethernet_events = [vehiqlabs_vci_ethernet_event::ZERO; 1];
	assert_eq!(
		unsafe { table.ethernet_receive.unwrap()(ethernet, ethernet_events.as_mut_ptr(), 1, &raw mut count) },
		vehiqlabs_VCI_OK
	);
	let mut addresses = [vehiqlabs_vci_interface_address::ZERO; 1];
	assert_eq!(
		unsafe { table.ethernet_addresses.unwrap()(ethernet, addresses.as_mut_ptr(), 1, &raw mut count) },
		vehiqlabs_VCI_OK
	);
	assert_eq!(count, 2);
	assert_eq!(unsafe { table.set_ethernet_activation.unwrap()(ethernet, 1) }, vehiqlabs_VCI_OK);
	assert_eq!(unsafe { table.set_ethernet_activation.unwrap()(ethernet, 0) }, vehiqlabs_VCI_IO);
	assert_eq!(unsafe { table.set_ethernet_activation.unwrap()(ethernet, 2) }, vehiqlabs_VCI_INVALID);
	let socket = opened_channel(full.socket(ethernet));
	assert_eq!(unsafe { table.ip_send.unwrap()(socket, &ip_packet(), &raw mut status) }, vehiqlabs_VCI_OK);
	let mut ip_events = [vehiqlabs_vci_ip_event::ZERO; 1];
	assert_eq!(
		unsafe { table.ip_receive.unwrap()(socket, ip_events.as_mut_ptr(), 1, &raw mut count) },
		vehiqlabs_VCI_OK
	);
	assert_eq!(unsafe { table.channel_flush.unwrap()(socket) }, vehiqlabs_VCI_BUSY);
	assert_eq!(
		unsafe { table.ip_send.unwrap()(ethernet, &ip_packet(), &raw mut status) },
		vehiqlabs_VCI_INVALID
	);
	assert_eq!(unsafe { table.ethernet_state.unwrap()(socket, &raw mut state) }, vehiqlabs_VCI_INVALID);
	assert_eq!(
		unsafe { table.j1850_transmit.unwrap()(ethernet, &j1850_frame(), &raw mut status) },
		vehiqlabs_VCI_INVALID
	);
	assert_eq!(
		unsafe { table.can_transmit.unwrap()(socket, &can_frame(), &raw mut status) },
		vehiqlabs_VCI_INVALID
	);
	assert_eq!(status, 0);
	assert_eq!(full.socket(socket).0, vehiqlabs_VCI_INVALID);
	for channel in [socket, ethernet, j1850] {
		assert_eq!(full.close_channel(channel), vehiqlabs_VCI_OK);
	}
	full.finish();
}
