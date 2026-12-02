use super::Capabilities;
use crate::abi::{vehiqlabs_VCI_CAP_J1850, vehiqlabs_VCI_CAP_J1850_RETIME, vehiqlabs_VCI_GROUP_J1850, vehiqlabs_VCI_REVISION_J1850};
use crate::channel::Flush;
use crate::instance::Instance;
use crate::j1850::functions::{J1850Of, j1850_check, j1850_open, j1850_open_flushing, j1850_receive, j1850_set_bit_rate, j1850_transmit};
use crate::j1850::{J1850Device, J1850Retime};

impl<I: Instance> Capabilities<I> {
	/// `vehiqlabs_VCI_CAP_J1850`: [`J1850Device`] and [`J1850Channel`](crate::J1850Channel).
	#[must_use]
	pub const fn j1850(mut self) -> Self
	where
		I::Device: J1850Device,
	{
		self.table.revisions[vehiqlabs_VCI_GROUP_J1850] = vehiqlabs_VCI_REVISION_J1850;
		self.table.j1850_check = Some(j1850_check::<I>);
		if self.table.j1850_open.is_none() {
			self.table.j1850_open = Some(j1850_open::<I>);
		}
		self.table.j1850_transmit = Some(j1850_transmit::<J1850Of<I>>);
		self.table.j1850_receive = Some(j1850_receive::<J1850Of<I>>);
		self.with(vehiqlabs_VCI_CAP_J1850)
	}

	/// `vehiqlabs_VCI_CAP_J1850_RETIME`: [`J1850Retime`]; needs [`Capabilities::j1850`].
	#[must_use]
	pub const fn j1850_retime(mut self) -> Self
	where
		I::Device: J1850Device,
		J1850Of<I>: J1850Retime,
	{
		self.table.j1850_set_bit_rate = Some(j1850_set_bit_rate::<J1850Of<I>>);
		self.with(vehiqlabs_VCI_CAP_J1850_RETIME)
	}

	/// `vehiqlabs_VCI_CAP_FLUSH` for the J1850 channel: [`Flush`]; needs [`Capabilities::j1850`].
	#[must_use]
	pub const fn j1850_flush(mut self) -> Self
	where
		I::Device: J1850Device,
		J1850Of<I>: Flush,
	{
		self.table.j1850_open = Some(j1850_open_flushing::<I>);
		self.flushing(vehiqlabs_VCI_CAP_J1850)
	}
}
