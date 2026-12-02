use crate::abi::{
	vehiqlabs_VCI_BUS_J1850_PWM, vehiqlabs_VCI_BUS_J1850_VPW, vehiqlabs_VCI_J1850_FRAME_CAPACITY, vehiqlabs_VCI_J1850_FRAME_FLAG_BREAK,
	vehiqlabs_VCI_J1850_FRAME_FLAG_IN_FRAME_RESPONSE, vehiqlabs_VCI_J1850_LINE_MINUS, vehiqlabs_VCI_J1850_LINE_PLUS, vehiqlabs_vci_j1850_frame,
	vehiqlabs_vci_j1850_setup,
};
use crate::error::{Result, valid};
use crate::rules::{is_connector, is_zero};

const BOTH_LINES: u32 = vehiqlabs_VCI_J1850_LINE_PLUS | vehiqlabs_VCI_J1850_LINE_MINUS;

fn is_lines(bus: u32, lines: u32) -> bool {
	if bus == vehiqlabs_VCI_BUS_J1850_VPW {
		lines == vehiqlabs_VCI_J1850_LINE_PLUS
	} else {
		bus == vehiqlabs_VCI_BUS_J1850_PWM && lines != 0 && lines & !BOTH_LINES == 0
	}
}

pub(crate) fn setup(setup: &vehiqlabs_vci_j1850_setup) -> Result {
	valid(is_lines(setup.bus, setup.lines) && setup.bit_rate >= 1 && setup.flags == 0 && is_connector(setup.connector) && is_zero(&setup.reserved))
}

pub(crate) fn frame(frame: &vehiqlabs_vci_j1850_frame) -> Result {
	let known = vehiqlabs_VCI_J1850_FRAME_FLAG_IN_FRAME_RESPONSE | vehiqlabs_VCI_J1850_FRAME_FLAG_BREAK;
	valid(frame.flags & !known == 0 && frame.reserved == 0 && (1..=vehiqlabs_VCI_J1850_FRAME_CAPACITY).contains(&(frame.length as usize)))
}

pub(crate) const fn bit_rate(bit_rate: u32) -> Result {
	valid(bit_rate >= 1)
}
