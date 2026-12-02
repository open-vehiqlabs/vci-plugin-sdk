use crate::plugin::{Full, KEY_FULL};
use crate::records::{can_frame, can_setup, timing};
use crate::{close, open_device, opened};
use core::ptr;
use vehiqlabs_vci::abi::{
	vehiqlabs_VCI_BUS_CAN_SINGLE_WIRE, vehiqlabs_VCI_BUS_CAN_TRUCK_TRAILER, vehiqlabs_VCI_BUS_K_LINE, vehiqlabs_VCI_CAN_DELAY_COMPENSATION_FIXED,
	vehiqlabs_VCI_CAN_DELAY_COMPENSATION_MEASURED, vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH, vehiqlabs_VCI_CAN_FRAME_FLAG_ERROR_PASSIVE,
	vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED, vehiqlabs_VCI_CAN_FRAME_FLAG_FD, vehiqlabs_VCI_CAN_SETUP_FLAG_FD, vehiqlabs_VCI_CAN_TERMINATION_120_OHM,
	vehiqlabs_VCI_CAN_TERMINATION_SINGLE_WIRE_LOAD, vehiqlabs_VCI_CONNECTOR_DEVICE, vehiqlabs_VCI_INVALID, vehiqlabs_VCI_OK, vehiqlabs_VCI_UNSUPPORTED,
	vehiqlabs_vci_can_frame, vehiqlabs_vci_can_id, vehiqlabs_vci_can_setup, vehiqlabs_vci_can_timing, vehiqlabs_vci_channel, vehiqlabs_vci_channel_info,
};

pub(crate) type Change<T> = (&'static str, fn(&mut T), i32);

pub(crate) fn judged<T: Copy>(valid: T, expected: i32, changes: &[Change<T>], mut answer: impl FnMut(&T) -> i32) {
	assert_eq!(answer(&valid), expected, "the valid record reaches the member");
	for (what, change, expected) in changes {
		let mut record = valid;
		change(&mut record);
		assert_eq!(answer(&record), *expected, "{what}");
	}
}

#[test]
fn a_can_setup_that_breaks_a_rule_of_every_device_is_invalid_before_the_member() {
	let table = opened::<Full>();
	let device = open_device(&table, KEY_FULL);
	let changes: [Change<vehiqlabs_vci_can_setup>; 16] = [
		("unknown flag", |setup| setup.flags = 0x100, vehiqlabs_VCI_INVALID),
		("reserved", |setup| setup.reserved[1] = 1, vehiqlabs_VCI_INVALID),
		("unknown bus", |setup| setup.bus = vehiqlabs_VCI_BUS_K_LINE, vehiqlabs_VCI_INVALID),
		("unknown connector", |setup| setup.connector = 3, vehiqlabs_VCI_INVALID),
		(
			"device connector",
			|setup| setup.connector = vehiqlabs_VCI_CONNECTOR_DEVICE,
			vehiqlabs_VCI_UNSUPPORTED,
		),
		("no termination", |setup| setup.termination = 0, vehiqlabs_VCI_INVALID),
		(
			"load off single wire",
			|setup| setup.termination = vehiqlabs_VCI_CAN_TERMINATION_SINGLE_WIRE_LOAD,
			vehiqlabs_VCI_INVALID,
		),
		(
			"120 ohm on single wire",
			|setup| {
				setup.bus = vehiqlabs_VCI_BUS_CAN_SINGLE_WIRE;
				setup.termination = vehiqlabs_VCI_CAN_TERMINATION_120_OHM;
			},
			vehiqlabs_VCI_INVALID,
		),
		(
			"load on single wire",
			|setup| {
				setup.bus = vehiqlabs_VCI_BUS_CAN_SINGLE_WIRE;
				setup.termination = vehiqlabs_VCI_CAN_TERMINATION_SINGLE_WIRE_LOAD;
			},
			vehiqlabs_VCI_UNSUPPORTED,
		),
		(
			"120 ohm on truck and trailer",
			|setup| {
				setup.bus = vehiqlabs_VCI_BUS_CAN_TRUCK_TRAILER;
				setup.termination = vehiqlabs_VCI_CAN_TERMINATION_120_OHM;
			},
			vehiqlabs_VCI_INVALID,
		),
		("offset without compensation", |setup| setup.delay_offset_ns = 100, vehiqlabs_VCI_INVALID),
		(
			"compensation without CAN FD",
			|setup| {
				setup.delay_compensation = vehiqlabs_VCI_CAN_DELAY_COMPENSATION_MEASURED;
				setup.delay_offset_ns = 100;
			},
			vehiqlabs_VCI_INVALID,
		),
		(
			"unknown compensation",
			|setup| setup.delay_compensation = vehiqlabs_VCI_CAN_DELAY_COMPENSATION_FIXED + 1,
			vehiqlabs_VCI_INVALID,
		),
		("data timing on classic", |setup| setup.data = timing(2_000_000), vehiqlabs_VCI_INVALID),
		(
			"CAN FD without data timing",
			|setup| setup.flags = vehiqlabs_VCI_CAN_SETUP_FLAG_FD,
			vehiqlabs_VCI_INVALID,
		),
		(
			"CAN FD with compensation",
			|setup| {
				setup.flags = vehiqlabs_VCI_CAN_SETUP_FLAG_FD;
				setup.data = timing(2_000_000);
				setup.delay_compensation = vehiqlabs_VCI_CAN_DELAY_COMPENSATION_FIXED;
				setup.delay_offset_ns = 50;
			},
			vehiqlabs_VCI_UNSUPPORTED,
		),
	];
	judged(can_setup(), vehiqlabs_VCI_UNSUPPORTED, &changes, |setup| unsafe {
		table.can_check.unwrap()(device, setup)
	});
	let timings: [Change<vehiqlabs_vci_can_setup>; 6] = [
		("bit rate 0", |setup| setup.nominal.bit_rate = 0, vehiqlabs_VCI_INVALID),
		("sample point 1000", |setup| setup.nominal.sample_point = 1000, vehiqlabs_VCI_INVALID),
		("jump width 0", |setup| setup.nominal.jump_width = 0, vehiqlabs_VCI_INVALID),
		("2 samples", |setup| setup.nominal.samples = 2, vehiqlabs_VCI_INVALID),
		("3 samples", |setup| setup.nominal.samples = 3, vehiqlabs_VCI_UNSUPPORTED),
		("timing reserved", |setup| setup.nominal.reserved[0] = 1, vehiqlabs_VCI_INVALID),
	];
	judged(can_setup(), vehiqlabs_VCI_UNSUPPORTED, &timings, |setup| unsafe {
		table.can_check.unwrap()(device, setup)
	});
	let mut channel: *mut vehiqlabs_vci_channel = ptr::null_mut();
	let mut info = vehiqlabs_vci_channel_info::ZERO;
	let invalid = vehiqlabs_vci_can_setup { termination: 0, ..can_setup() };
	assert_eq!(
		unsafe { table.can_open.unwrap()(device, &raw const invalid, &raw mut channel, &raw mut info) },
		vehiqlabs_VCI_INVALID
	);
	assert_eq!(unsafe { table.can_check.unwrap()(device, ptr::null()) }, vehiqlabs_VCI_INVALID);
	assert_eq!(unsafe { table.device_close.unwrap()(device) }, vehiqlabs_VCI_OK);
	close(&table);
}

#[test]
fn can_frames_ids_and_timings_that_break_a_rule_of_every_channel_are_invalid() {
	let table = opened::<Full>();
	let device = open_device(&table, KEY_FULL);
	let mut channel = ptr::null_mut();
	let mut info = vehiqlabs_vci_channel_info::ZERO;
	assert_eq!(
		unsafe { table.can_open.unwrap()(device, &can_setup(), &raw mut channel, &raw mut info) },
		vehiqlabs_VCI_OK
	);
	let changes: [Change<vehiqlabs_vci_can_frame>; 10] = [
		("unknown flag", |frame| frame.flags = 0x100, vehiqlabs_VCI_INVALID),
		(
			"error passive",
			|frame| frame.flags = vehiqlabs_VCI_CAN_FRAME_FLAG_ERROR_PASSIVE,
			vehiqlabs_VCI_INVALID,
		),
		("reserved", |frame| frame.reserved = 1, vehiqlabs_VCI_INVALID),
		("11-bit above 0x7FF", |frame| frame.id = 0x800, vehiqlabs_VCI_INVALID),
		(
			"29-bit",
			|frame| {
				frame.id = 0x1FFF_FFFF;
				frame.flags = vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED;
			},
			vehiqlabs_VCI_OK,
		),
		(
			"29-bit above",
			|frame| {
				frame.id = 0x2000_0000;
				frame.flags = vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED;
			},
			vehiqlabs_VCI_INVALID,
		),
		("classic of 9 bytes", |frame| frame.length = 9, vehiqlabs_VCI_INVALID),
		(
			"bit rate switch without CAN FD",
			|frame| frame.flags = vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH,
			vehiqlabs_VCI_INVALID,
		),
		("byte after the length", |frame| frame.data[5] = 1, vehiqlabs_VCI_INVALID),
		(
			"CAN FD of 13 bytes",
			|frame| {
				frame.flags = vehiqlabs_VCI_CAN_FRAME_FLAG_FD;
				frame.length = 13;
			},
			vehiqlabs_VCI_INVALID,
		),
	];
	let mut status = 0;
	judged(can_frame(), vehiqlabs_VCI_OK, &changes, |frame| unsafe {
		table.can_transmit.unwrap()(channel, frame, &raw mut status)
	});
	let fd = vehiqlabs_vci_can_frame {
		flags: vehiqlabs_VCI_CAN_FRAME_FLAG_FD | vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH,
		length: 12,
		..vehiqlabs_vci_can_frame::ZERO
	};
	assert_eq!(
		unsafe { table.can_transmit.unwrap()(channel, &raw const fd, &raw mut status) },
		vehiqlabs_VCI_OK
	);
	let ids = [
		vehiqlabs_vci_can_id {
			id: 0x7FF,
			..vehiqlabs_vci_can_id::ZERO
		},
		vehiqlabs_vci_can_id {
			id: 0x800,
			..vehiqlabs_vci_can_id::ZERO
		},
	];
	assert_eq!(unsafe { table.can_accept.unwrap()(channel, ids.as_ptr(), 2) }, vehiqlabs_VCI_INVALID);
	let wide = [vehiqlabs_vci_can_id {
		id: 0x800,
		flags: vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED,
		reserved: [0; 2],
	}];
	assert_eq!(unsafe { table.can_accept.unwrap()(channel, wide.as_ptr(), 1) }, vehiqlabs_VCI_OK);
	for id in [
		vehiqlabs_vci_can_id { flags: 0x2, ..wide[0] },
		vehiqlabs_vci_can_id { reserved: [0, 1], ..wide[0] },
	] {
		assert_eq!(unsafe { table.can_accept.unwrap()(channel, &raw const id, 1) }, vehiqlabs_VCI_INVALID);
	}
	let set_timing = table.can_set_timing.unwrap();
	assert_eq!(unsafe { set_timing(channel, &timing(250_000), &timing(2_000_000)) }, vehiqlabs_VCI_OK);
	assert_eq!(unsafe { set_timing(channel, &timing(250_000), &timing(0)) }, vehiqlabs_VCI_INVALID);
	assert_eq!(
		unsafe { set_timing(channel, &timing(0), &vehiqlabs_vci_can_timing::ZERO) },
		vehiqlabs_VCI_INVALID
	);
	assert_eq!(unsafe { table.channel_close.unwrap()(channel) }, vehiqlabs_VCI_OK);
	assert_eq!(unsafe { table.device_close.unwrap()(device) }, vehiqlabs_VCI_OK);
	close(&table);
}
