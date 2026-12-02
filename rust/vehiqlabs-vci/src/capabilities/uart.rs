use super::Capabilities;
use crate::abi::{
	vehiqlabs_VCI_CAP_UART, vehiqlabs_VCI_CAP_UART_AUTO_BAUD, vehiqlabs_VCI_CAP_UART_FIVE_BAUD, vehiqlabs_VCI_CAP_UART_RETIME, vehiqlabs_VCI_GROUP_UART,
	vehiqlabs_VCI_REVISION_UART,
};
use crate::channel::Flush;
use crate::instance::Instance;
use crate::uart::functions::{UartOf, uart_check, uart_open, uart_open_flushing, uart_receive, uart_send, uart_set_baud_rate};
use crate::uart::{UartDevice, UartRetime};

impl<I: Instance> Capabilities<I> {
	/// `vehiqlabs_VCI_CAP_UART`: [`UartDevice`] and [`UartChannel`](crate::UartChannel).
	#[must_use]
	pub const fn uart(mut self) -> Self
	where
		I::Device: UartDevice,
	{
		self.table.revisions[vehiqlabs_VCI_GROUP_UART] = vehiqlabs_VCI_REVISION_UART;
		self.table.uart_check = Some(uart_check::<I>);
		if self.table.uart_open.is_none() {
			self.table.uart_open = Some(uart_open::<I>);
		}
		self.table.uart_send = Some(uart_send::<UartOf<I>>);
		self.table.uart_receive = Some(uart_receive::<UartOf<I>>);
		self.with(vehiqlabs_VCI_CAP_UART)
	}

	/// `vehiqlabs_VCI_CAP_UART_FIVE_BAUD`, which has no function; needs [`Capabilities::uart`].
	#[must_use]
	pub const fn uart_five_baud(self) -> Self {
		self.with(vehiqlabs_VCI_CAP_UART_FIVE_BAUD)
	}

	/// `vehiqlabs_VCI_CAP_UART_AUTO_BAUD`, which has no function; needs [`Capabilities::uart_five_baud`].
	#[must_use]
	pub const fn uart_auto_baud(self) -> Self {
		self.with(vehiqlabs_VCI_CAP_UART_AUTO_BAUD)
	}

	/// `vehiqlabs_VCI_CAP_UART_RETIME`: [`UartRetime`]; needs [`Capabilities::uart`].
	#[must_use]
	pub const fn uart_retime(mut self) -> Self
	where
		I::Device: UartDevice,
		UartOf<I>: UartRetime,
	{
		self.table.uart_set_baud_rate = Some(uart_set_baud_rate::<UartOf<I>>);
		self.with(vehiqlabs_VCI_CAP_UART_RETIME)
	}

	/// `vehiqlabs_VCI_CAP_FLUSH` for the UART channel: [`Flush`]; needs [`Capabilities::uart`].
	#[must_use]
	pub const fn uart_flush(mut self) -> Self
	where
		I::Device: UartDevice,
		UartOf<I>: Flush,
	{
		self.table.uart_open = Some(uart_open_flushing::<I>);
		self.flushing(vehiqlabs_VCI_CAP_UART)
	}
}
