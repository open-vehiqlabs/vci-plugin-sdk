pub(crate) mod functions;
mod rules;

use crate::abi::{
	vehiqlabs_vci_can_event, vehiqlabs_vci_can_frame, vehiqlabs_vci_can_id, vehiqlabs_vci_can_setup, vehiqlabs_vci_can_timing, vehiqlabs_vci_channel_info,
};
use crate::channel::Channel;
use crate::device::Device;
use crate::error::Result;
use crate::events::Events;

/// `can_check` and `can_open`, declared by `.can()`.
#[diagnostic::on_unimplemented(
	message = "vehiqlabs_VCI_CAP_CAN is declared, so the device `{Self}` needs: impl CanDevice {{ type Channel; fn can_check(&self, setup: \
	           &vehiqlabs_vci_can_setup) -> Result; fn can_open(&mut self, setup: &vehiqlabs_vci_can_setup, info: &mut vehiqlabs_vci_channel_info) -> \
	           Result<Self::Channel> }}"
)]
pub trait CanDevice: Device {
	/// The channel that [`CanDevice::can_open`] opens.
	type Channel: CanChannel;

	/// Answers whether the device runs `setup`, which breaks no rule that holds on every device.
	fn can_check(&self, setup: &vehiqlabs_vci_can_setup) -> Result;

	/// Opens a channel with `setup` and fills `info`, which starts all zero.
	fn can_open(&mut self, setup: &vehiqlabs_vci_can_setup, info: &mut vehiqlabs_vci_channel_info) -> Result<Self::Channel>;
}

/// `can_running`, declared by `.can_running()`.
#[diagnostic::on_unimplemented(
	message = "vehiqlabs_VCI_CAP_CAN_RUNNING is declared, so the device `{Self}` needs: impl CanRunning {{ fn can_running(&self, setup: &mut \
	           vehiqlabs_vci_can_setup) -> Result }}"
)]
pub trait CanRunning: CanDevice {
	/// Fills `setup`, which names a bus, connector and pins, with what runs there; the host gets it only on `Ok`.
	fn can_running(&self, setup: &mut vehiqlabs_vci_can_setup) -> Result;
}

/// `can_transmit` and `can_receive`, declared by `.can()`.
#[diagnostic::on_unimplemented(
	message = "vehiqlabs_VCI_CAP_CAN is declared, so the channel `{Self}` needs: impl CanChannel {{ fn transmit(&self, frame: &vehiqlabs_vci_can_frame, \
	           driver_status: &mut u32) -> Result; fn receive(&self, events: &mut Events<'_, vehiqlabs_vci_can_event>) -> Result }}"
)]
pub trait CanChannel: Channel {
	/// Hands `frame`, which breaks no rule that holds on every channel, to the hardware; `driver_status` starts at 0.
	fn transmit(&self, frame: &vehiqlabs_vci_can_frame, driver_status: &mut u32) -> Result;

	/// Writes the events that are ready into `events`.
	fn receive(&self, events: &mut Events<'_, vehiqlabs_vci_can_event>) -> Result;
}

/// `can_accept`, declared by `.can_filter()`.
#[diagnostic::on_unimplemented(
	message = "vehiqlabs_VCI_CAP_CAN_FILTER is declared, so the channel `{Self}` needs: impl CanFilter {{ fn accept(&self, ids: &[vehiqlabs_vci_can_id]) -> \
	           Result }}"
)]
pub trait CanFilter: CanChannel {
	/// Takes `ids`, the identifiers the host needs, as a hint.
	fn accept(&self, ids: &[vehiqlabs_vci_can_id]) -> Result;
}

/// `can_set_timing`, declared by `.can_retime()`.
#[diagnostic::on_unimplemented(
	message = "vehiqlabs_VCI_CAP_CAN_RETIME is declared, so the channel `{Self}` needs: impl CanRetime {{ fn set_timing(&self, nominal: \
	           &vehiqlabs_vci_can_timing, data: &vehiqlabs_vci_can_timing) -> Result }}"
)]
pub trait CanRetime: CanChannel {
	/// Changes the timing for the frames accepted after it; `data` is all zero or a valid timing.
	fn set_timing(&self, nominal: &vehiqlabs_vci_can_timing, data: &vehiqlabs_vci_can_timing) -> Result;
}
