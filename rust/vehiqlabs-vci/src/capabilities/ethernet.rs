use super::Capabilities;
use crate::abi::{vehiqlabs_VCI_CAP_ETHERNET, vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION, vehiqlabs_VCI_GROUP_ETHERNET, vehiqlabs_VCI_REVISION_ETHERNET};
use crate::channel::Flush;
use crate::ethernet::functions::{
	EthernetOf, SocketOf, ethernet_addresses, ethernet_open, ethernet_open_flushing, ethernet_receive, ethernet_state, ip_open, ip_open_flushing,
	ip_receive, ip_send, set_ethernet_activation,
};
use crate::ethernet::{EthernetActivation, EthernetDevice};
use crate::instance::Instance;

impl<I: Instance> Capabilities<I> {
	/// `vehiqlabs_VCI_CAP_ETHERNET`: [`EthernetDevice`], [`EthernetChannel`](crate::EthernetChannel) and [`IpSocket`](crate::IpSocket).
	#[must_use]
	pub const fn ethernet(mut self) -> Self
	where
		I::Device: EthernetDevice,
	{
		self.table.revisions[vehiqlabs_VCI_GROUP_ETHERNET] = vehiqlabs_VCI_REVISION_ETHERNET;
		if self.table.ethernet_open.is_none() {
			self.table.ethernet_open = Some(ethernet_open::<I>);
			self.table.ip_open = Some(ip_open::<EthernetOf<I>>);
		}
		self.table.ethernet_state = Some(ethernet_state::<EthernetOf<I>>);
		self.table.ethernet_receive = Some(ethernet_receive::<EthernetOf<I>>);
		self.table.ethernet_addresses = Some(ethernet_addresses::<EthernetOf<I>>);
		self.table.ip_send = Some(ip_send::<SocketOf<EthernetOf<I>>>);
		self.table.ip_receive = Some(ip_receive::<SocketOf<EthernetOf<I>>>);
		self.with(vehiqlabs_VCI_CAP_ETHERNET)
	}

	/// `vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION`: [`EthernetActivation`]; needs [`Capabilities::ethernet`].
	#[must_use]
	pub const fn ethernet_activation(mut self) -> Self
	where
		I::Device: EthernetDevice,
		EthernetOf<I>: EthernetActivation,
	{
		self.table.set_ethernet_activation = Some(set_ethernet_activation::<EthernetOf<I>>);
		self.with(vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION)
	}

	/// `vehiqlabs_VCI_CAP_FLUSH` for the Ethernet channel and its socket: [`Flush`] on both; needs [`Capabilities::ethernet`].
	#[must_use]
	pub const fn ethernet_flush(mut self) -> Self
	where
		I::Device: EthernetDevice,
		EthernetOf<I>: Flush,
		SocketOf<EthernetOf<I>>: Flush,
	{
		self.table.ethernet_open = Some(ethernet_open_flushing::<I>);
		self.table.ip_open = Some(ip_open_flushing::<EthernetOf<I>>);
		self.flushing(vehiqlabs_VCI_CAP_ETHERNET)
	}
}
