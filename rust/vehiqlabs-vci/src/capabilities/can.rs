use super::Capabilities;
use crate::abi::{
	vehiqlabs_VCI_CAP_CAN, vehiqlabs_VCI_CAP_CAN_FD, vehiqlabs_VCI_CAP_CAN_FILTER, vehiqlabs_VCI_CAP_CAN_RETIME, vehiqlabs_VCI_CAP_CAN_RUNNING,
	vehiqlabs_VCI_GROUP_CAN, vehiqlabs_VCI_REVISION_CAN,
};
use crate::can::functions::{CanOf, can_accept, can_check, can_open, can_open_flushing, can_receive, can_running, can_set_timing, can_transmit};
use crate::can::{CanDevice, CanFilter, CanRetime, CanRunning};
use crate::channel::Flush;
use crate::instance::Instance;

impl<I: Instance> Capabilities<I> {
	/// `vehiqlabs_VCI_CAP_CAN`: [`CanDevice`] and [`CanChannel`](crate::CanChannel).
	#[must_use]
	pub const fn can(mut self) -> Self
	where
		I::Device: CanDevice,
	{
		self.table.revisions[vehiqlabs_VCI_GROUP_CAN] = vehiqlabs_VCI_REVISION_CAN;
		self.table.can_check = Some(can_check::<I>);
		if self.table.can_open.is_none() {
			self.table.can_open = Some(can_open::<I>);
		}
		self.table.can_transmit = Some(can_transmit::<CanOf<I>>);
		self.table.can_receive = Some(can_receive::<CanOf<I>>);
		self.with(vehiqlabs_VCI_CAP_CAN)
	}

	/// `vehiqlabs_VCI_CAP_CAN_FD`, which has no function; needs [`Capabilities::can`].
	#[must_use]
	pub const fn can_fd(self) -> Self {
		self.with(vehiqlabs_VCI_CAP_CAN_FD)
	}

	/// `vehiqlabs_VCI_CAP_CAN_FILTER`: [`CanFilter`]; needs [`Capabilities::can`].
	#[must_use]
	pub const fn can_filter(mut self) -> Self
	where
		I::Device: CanDevice,
		CanOf<I>: CanFilter,
	{
		self.table.can_accept = Some(can_accept::<CanOf<I>>);
		self.with(vehiqlabs_VCI_CAP_CAN_FILTER)
	}

	/// `vehiqlabs_VCI_CAP_CAN_RUNNING`: [`CanRunning`]; needs [`Capabilities::can`].
	#[must_use]
	pub const fn can_running(mut self) -> Self
	where
		I::Device: CanRunning,
	{
		self.table.can_running = Some(can_running::<I>);
		self.with(vehiqlabs_VCI_CAP_CAN_RUNNING)
	}

	/// `vehiqlabs_VCI_CAP_CAN_RETIME`: [`CanRetime`]; needs [`Capabilities::can`].
	#[must_use]
	pub const fn can_retime(mut self) -> Self
	where
		I::Device: CanDevice,
		CanOf<I>: CanRetime,
	{
		self.table.can_set_timing = Some(can_set_timing::<CanOf<I>>);
		self.with(vehiqlabs_VCI_CAP_CAN_RETIME)
	}

	/// `vehiqlabs_VCI_CAP_FLUSH` for the CAN channel: [`Flush`]; needs [`Capabilities::can`].
	#[must_use]
	pub const fn can_flush(mut self) -> Self
	where
		I::Device: CanDevice,
		CanOf<I>: Flush,
	{
		self.table.can_open = Some(can_open_flushing::<I>);
		self.flushing(vehiqlabs_VCI_CAP_CAN)
	}
}
