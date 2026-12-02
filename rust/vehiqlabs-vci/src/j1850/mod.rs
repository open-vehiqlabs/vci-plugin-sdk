pub(crate) mod functions;
mod rules;

use crate::abi::{vehiqlabs_vci_channel_info, vehiqlabs_vci_j1850_event, vehiqlabs_vci_j1850_frame, vehiqlabs_vci_j1850_setup};
use crate::channel::Channel;
use crate::device::Device;
use crate::error::Result;
use crate::events::Events;

/// `j1850_check` and `j1850_open`, declared by `.j1850()`.
#[diagnostic::on_unimplemented(
	message = "vehiqlabs_VCI_CAP_J1850 is declared, so the device `{Self}` needs: impl J1850Device {{ type Channel; fn j1850_check(&self, setup: \
	           &vehiqlabs_vci_j1850_setup) -> Result; fn j1850_open(&mut self, setup: &vehiqlabs_vci_j1850_setup, info: &mut vehiqlabs_vci_channel_info) -> \
	           Result<Self::Channel> }}"
)]
pub trait J1850Device: Device {
	/// The channel that [`J1850Device::j1850_open`] opens.
	type Channel: J1850Channel;

	/// Answers whether the device runs `setup`, which breaks no rule that holds on every device.
	fn j1850_check(&self, setup: &vehiqlabs_vci_j1850_setup) -> Result;

	/// Opens a channel with `setup` and fills `info`, which starts all zero.
	fn j1850_open(&mut self, setup: &vehiqlabs_vci_j1850_setup, info: &mut vehiqlabs_vci_channel_info) -> Result<Self::Channel>;
}

/// `j1850_transmit` and `j1850_receive`, declared by `.j1850()`.
#[diagnostic::on_unimplemented(
	message = "vehiqlabs_VCI_CAP_J1850 is declared, so the channel `{Self}` needs: impl J1850Channel {{ fn transmit(&self, frame: \
	           &vehiqlabs_vci_j1850_frame, driver_status: &mut u32) -> Result; fn receive(&self, events: &mut Events<'_, vehiqlabs_vci_j1850_event>) -> \
	           Result }}"
)]
pub trait J1850Channel: Channel {
	/// Hands `frame`, which breaks no rule that holds on every channel, to the hardware; `driver_status` starts at 0.
	fn transmit(&self, frame: &vehiqlabs_vci_j1850_frame, driver_status: &mut u32) -> Result;

	/// Writes the events that are ready into `events`.
	fn receive(&self, events: &mut Events<'_, vehiqlabs_vci_j1850_event>) -> Result;
}

/// `j1850_set_bit_rate`, declared by `.j1850_retime()`.
#[diagnostic::on_unimplemented(
	message = "vehiqlabs_VCI_CAP_J1850_RETIME is declared, so the channel `{Self}` needs: impl J1850Retime {{ fn set_bit_rate(&self, bit_rate: u32) -> Result }}"
)]
pub trait J1850Retime: J1850Channel {
	/// Changes the bit rate, which is at least 1.
	fn set_bit_rate(&self, bit_rate: u32) -> Result;
}
