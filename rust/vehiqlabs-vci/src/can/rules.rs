use crate::abi::{
	vehiqlabs_VCI_BUS_CAN_FAULT_TOLERANT, vehiqlabs_VCI_BUS_CAN_HIGH_SPEED, vehiqlabs_VCI_BUS_CAN_SINGLE_WIRE, vehiqlabs_VCI_BUS_CAN_TRUCK_TRAILER,
	vehiqlabs_VCI_CAN_DELAY_COMPENSATION_FIXED, vehiqlabs_VCI_CAN_DELAY_COMPENSATION_MEASURED, vehiqlabs_VCI_CAN_DELAY_COMPENSATION_OFF,
	vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH, vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED, vehiqlabs_VCI_CAN_FRAME_FLAG_FD,
	vehiqlabs_VCI_CAN_FRAME_FLAG_WAKE_UP, vehiqlabs_VCI_CAN_SETUP_FLAG_FD, vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY,
	vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT, vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR, vehiqlabs_VCI_CAN_TERMINATION_60_OHM,
	vehiqlabs_VCI_CAN_TERMINATION_120_OHM, vehiqlabs_VCI_CAN_TERMINATION_AC, vehiqlabs_VCI_CAN_TERMINATION_NONE,
	vehiqlabs_VCI_CAN_TERMINATION_SINGLE_WIRE_LOAD, vehiqlabs_vci_can_frame, vehiqlabs_vci_can_id, vehiqlabs_vci_can_setup, vehiqlabs_vci_can_timing,
};
use crate::error::{Result, valid};
use crate::rules::{is_connector, is_zero};

const SETUP_FLAGS: u32 = vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY
	| vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR
	| vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT
	| vehiqlabs_VCI_CAN_SETUP_FLAG_FD;
const FRAME_FLAGS: u32 = vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED
	| vehiqlabs_VCI_CAN_FRAME_FLAG_FD
	| vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH
	| vehiqlabs_VCI_CAN_FRAME_FLAG_WAKE_UP;
const FD_LENGTHS: [u32; 7] = [12, 16, 20, 24, 32, 48, 64];

fn is_timing(timing: &vehiqlabs_vci_can_timing) -> bool {
	timing.bit_rate >= 1
		&& (1..=999).contains(&timing.sample_point)
		&& (1..=999).contains(&timing.jump_width)
		&& matches!(timing.samples, 1 | 3)
		&& is_zero(&timing.reserved)
}

const BUSES: [u32; 4] = [
	vehiqlabs_VCI_BUS_CAN_HIGH_SPEED,
	vehiqlabs_VCI_BUS_CAN_FAULT_TOLERANT,
	vehiqlabs_VCI_BUS_CAN_SINGLE_WIRE,
	vehiqlabs_VCI_BUS_CAN_TRUCK_TRAILER,
];
const TWO_WIRE_BUSES: [u32; 2] = [vehiqlabs_VCI_BUS_CAN_HIGH_SPEED, vehiqlabs_VCI_BUS_CAN_FAULT_TOLERANT];
const TWO_WIRE_TERMINATIONS: [u32; 3] = [
	vehiqlabs_VCI_CAN_TERMINATION_AC,
	vehiqlabs_VCI_CAN_TERMINATION_60_OHM,
	vehiqlabs_VCI_CAN_TERMINATION_120_OHM,
];

fn is_termination(bus: u32, termination: u32) -> bool {
	termination == vehiqlabs_VCI_CAN_TERMINATION_NONE
		|| (TWO_WIRE_TERMINATIONS.contains(&termination) && TWO_WIRE_BUSES.contains(&bus))
		|| (termination == vehiqlabs_VCI_CAN_TERMINATION_SINGLE_WIRE_LOAD && bus == vehiqlabs_VCI_BUS_CAN_SINGLE_WIRE)
}

fn is_compensation(setup: &vehiqlabs_vci_can_setup) -> bool {
	let is_compensated = setup.delay_compensation == vehiqlabs_VCI_CAN_DELAY_COMPENSATION_MEASURED
		|| setup.delay_compensation == vehiqlabs_VCI_CAN_DELAY_COMPENSATION_FIXED;
	if setup.delay_compensation == vehiqlabs_VCI_CAN_DELAY_COMPENSATION_OFF {
		setup.delay_offset_ns == 0
	} else {
		is_compensated && setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_FD != 0 && setup.delay_offset_ns != 0
	}
}

const fn highest_id(flags: u32) -> u32 {
	if flags & vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED == 0 {
		0x7FF
	} else {
		0x1FFF_FFFF
	}
}

fn is_length(length: u32, is_fd: bool) -> bool {
	length <= 8 || (is_fd && FD_LENGTHS.contains(&length))
}

pub(crate) fn setup(setup: &vehiqlabs_vci_can_setup) -> Result {
	let is_fd = setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_FD != 0;
	valid(
		setup.flags & !SETUP_FLAGS == 0
			&& is_zero(&setup.reserved)
			&& BUSES.contains(&setup.bus)
			&& is_connector(setup.connector)
			&& is_termination(setup.bus, setup.termination)
			&& is_compensation(setup)
			&& is_timing(&setup.nominal)
			&& if is_fd {
				is_timing(&setup.data)
			} else {
				setup.data == vehiqlabs_vci_can_timing::ZERO
			},
	)
}

pub(crate) fn timings(nominal: &vehiqlabs_vci_can_timing, data: &vehiqlabs_vci_can_timing) -> Result {
	valid(is_timing(nominal) && (*data == vehiqlabs_vci_can_timing::ZERO || is_timing(data)))
}

pub(crate) fn frame(frame: &vehiqlabs_vci_can_frame) -> Result {
	let is_fd = frame.flags & vehiqlabs_VCI_CAN_FRAME_FLAG_FD != 0;
	valid(
		frame.flags & !FRAME_FLAGS == 0
			&& frame.reserved == 0
			&& frame.id <= highest_id(frame.flags)
			&& is_length(frame.length, is_fd)
			&& (is_fd || frame.flags & vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH == 0)
			&& is_zero(&frame.data[frame.length as usize..]),
	)
}

pub(crate) fn ids(ids: &[vehiqlabs_vci_can_id]) -> Result {
	valid(
		ids.iter()
			.all(|id| id.flags & !vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED == 0 && is_zero(&id.reserved) && id.id <= highest_id(id.flags)),
	)
}
