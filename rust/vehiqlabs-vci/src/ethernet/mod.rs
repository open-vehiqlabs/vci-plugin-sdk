pub(crate) mod functions;
mod rules;

use crate::abi::{
	vehiqlabs_vci_channel_info, vehiqlabs_vci_ethernet_event, vehiqlabs_vci_ethernet_setup, vehiqlabs_vci_ethernet_state, vehiqlabs_vci_interface_address,
	vehiqlabs_vci_ip_event, vehiqlabs_vci_ip_packet, vehiqlabs_vci_ip_setup,
};
use crate::channel::Channel;
use crate::device::Device;
use crate::error::Result;
use crate::events::Events;

/// `ethernet_open`, declared by `.ethernet()`.
#[diagnostic::on_unimplemented(
	message = "vehiqlabs_VCI_CAP_ETHERNET is declared, so the device `{Self}` needs: impl EthernetDevice {{ type Channel; fn ethernet_open(&mut self, setup: \
	           &vehiqlabs_vci_ethernet_setup, info: &mut vehiqlabs_vci_channel_info) -> Result<Self::Channel> }}"
)]
pub trait EthernetDevice: Device {
	/// The channel of the port that [`EthernetDevice::ethernet_open`] opens.
	type Channel: EthernetChannel;

	/// Opens the port with `setup`, which breaks no rule that holds on every device, and fills `info`, which starts all zero.
	fn ethernet_open(&mut self, setup: &vehiqlabs_vci_ethernet_setup, info: &mut vehiqlabs_vci_channel_info) -> Result<Self::Channel>;
}

/// `ethernet_state`, `ethernet_receive`, `ethernet_addresses` and `ip_open`, declared by `.ethernet()`.
#[diagnostic::on_unimplemented(
	message = "vehiqlabs_VCI_CAP_ETHERNET is declared, so the channel `{Self}` needs: impl EthernetChannel {{ type Socket; fn state(&self) -> \
	           Result<vehiqlabs_vci_ethernet_state>; fn receive(&self, events: &mut Events<'_, vehiqlabs_vci_ethernet_event>) -> Result; fn addresses(&self) \
	           -> Result<Vec<vehiqlabs_vci_interface_address>>; fn ip_open(&self, setup: &vehiqlabs_vci_ip_setup, info: &mut vehiqlabs_vci_channel_info) -> \
	           Result<Self::Socket> }}"
)]
pub trait EthernetChannel: Channel {
	/// The socket that [`EthernetChannel::ip_open`] opens.
	type Socket: IpSocket;

	/// The state of the port.
	fn state(&self) -> Result<vehiqlabs_vci_ethernet_state>;

	/// Writes the events that are ready into `events`.
	fn receive(&self, events: &mut Events<'_, vehiqlabs_vci_ethernet_event>) -> Result;

	/// The port's own addresses.
	fn addresses(&self) -> Result<Vec<vehiqlabs_vci_interface_address>>;

	/// Opens a socket with `setup`, which breaks no rule that holds on every port, and fills `info`, which starts all zero.
	fn ip_open(&self, setup: &vehiqlabs_vci_ip_setup, info: &mut vehiqlabs_vci_channel_info) -> Result<Self::Socket>;
}

/// `set_ethernet_activation`, declared by `.ethernet_activation()`.
#[diagnostic::on_unimplemented(
	message = "vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION is declared, so the channel `{Self}` needs: impl EthernetActivation {{ fn set_activation(&self, \
	           is_active: bool) -> Result }}"
)]
pub trait EthernetActivation: EthernetChannel {
	/// Drives the activation line, or releases it; a value above 1 is `vehiqlabs_VCI_INVALID` before a call.
	fn set_activation(&self, is_active: bool) -> Result;
}

/// `ip_send` and `ip_receive`, declared by `.ethernet()`.
#[diagnostic::on_unimplemented(
	message = "vehiqlabs_VCI_CAP_ETHERNET is declared, so the socket `{Self}` needs: impl IpSocket {{ fn send(&self, packet: &vehiqlabs_vci_ip_packet, \
	           driver_status: &mut u32) -> Result; fn receive(&self, events: &mut Events<'_, vehiqlabs_vci_ip_event>) -> Result }}"
)]
pub trait IpSocket: Channel {
	/// Sends `packet`, which breaks no rule that holds on every socket; `driver_status` starts at 0.
	fn send(&self, packet: &vehiqlabs_vci_ip_packet, driver_status: &mut u32) -> Result;

	/// Writes the events that are ready into `events`.
	fn receive(&self, events: &mut Events<'_, vehiqlabs_vci_ip_event>) -> Result;
}
