pub(crate) mod functions;
mod rules;

use crate::abi::{vehiqlabs_vci_channel_info, vehiqlabs_vci_uart_event, vehiqlabs_vci_uart_pattern, vehiqlabs_vci_uart_setup};
use crate::channel::Channel;
use crate::device::Device;
use crate::error::Result;
use crate::events::Events;

/// `uart_check` and `uart_open`, declared by `.uart()`.
#[diagnostic::on_unimplemented(
	message = "vehiqlabs_VCI_CAP_UART is declared, so the device `{Self}` needs: impl UartDevice {{ type Channel; fn uart_check(&self, setup: \
	           &vehiqlabs_vci_uart_setup) -> Result; fn uart_open(&mut self, setup: &vehiqlabs_vci_uart_setup, info: &mut vehiqlabs_vci_channel_info) -> \
	           Result<Self::Channel> }}"
)]
pub trait UartDevice: Device {
	/// The channel that [`UartDevice::uart_open`] opens.
	type Channel: UartChannel;

	/// Answers whether the device runs `setup`, which breaks no rule that holds on every device.
	fn uart_check(&self, setup: &vehiqlabs_vci_uart_setup) -> Result;

	/// Opens a channel with `setup` and fills `info`, which starts all zero.
	fn uart_open(&mut self, setup: &vehiqlabs_vci_uart_setup, info: &mut vehiqlabs_vci_channel_info) -> Result<Self::Channel>;
}

/// `uart_send` and `uart_receive`, declared by `.uart()`.
#[diagnostic::on_unimplemented(
	message = "vehiqlabs_VCI_CAP_UART is declared, so the channel `{Self}` needs: impl UartChannel {{ fn send(&self, pattern: &vehiqlabs_vci_uart_pattern, \
	           driver_status: &mut u32) -> Result; fn receive(&self, events: &mut Events<'_, vehiqlabs_vci_uart_event>) -> Result }}"
)]
pub trait UartChannel: Channel {
	/// Executes `pattern`, which breaks no rule that holds on every channel; `driver_status` starts at 0.
	fn send(&self, pattern: &vehiqlabs_vci_uart_pattern, driver_status: &mut u32) -> Result;

	/// Writes the events that are ready into `events`.
	fn receive(&self, events: &mut Events<'_, vehiqlabs_vci_uart_event>) -> Result;
}

/// `uart_set_baud_rate`, declared by `.uart_retime()`.
#[diagnostic::on_unimplemented(
	message = "vehiqlabs_VCI_CAP_UART_RETIME is declared, so the channel `{Self}` needs: impl UartRetime {{ fn set_baud_rate(&self, baud_rate: u32) -> Result }}"
)]
pub trait UartRetime: UartChannel {
	/// Changes the baud rate, which is at least 1, for the next pattern and character.
	fn set_baud_rate(&self, baud_rate: u32) -> Result;
}
