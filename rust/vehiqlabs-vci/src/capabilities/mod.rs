mod can;
mod ethernet;
mod j1850;
mod uart;

use crate::abi::{
	vehiqlabs_VCI_CAP_BATTERY, vehiqlabs_VCI_CAP_CAN, vehiqlabs_VCI_CAP_CAN_FD, vehiqlabs_VCI_CAP_CAN_FILTER, vehiqlabs_VCI_CAP_CAN_RETIME,
	vehiqlabs_VCI_CAP_CAN_RUNNING, vehiqlabs_VCI_CAP_ETHERNET, vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION, vehiqlabs_VCI_CAP_FLUSH, vehiqlabs_VCI_CAP_IDENTITY,
	vehiqlabs_VCI_CAP_IGNITION, vehiqlabs_VCI_CAP_J1850, vehiqlabs_VCI_CAP_J1850_RETIME, vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE, vehiqlabs_VCI_CAP_RESET,
	vehiqlabs_VCI_CAP_ROUTING, vehiqlabs_VCI_CAP_SIGN, vehiqlabs_VCI_CAP_UART, vehiqlabs_VCI_CAP_UART_AUTO_BAUD, vehiqlabs_VCI_CAP_UART_FIVE_BAUD,
	vehiqlabs_VCI_CAP_UART_RETIME, vehiqlabs_vci_table,
};
use crate::channel::channel_flush;
use crate::device::{
	Battery, Identity, Ignition, ProgrammingVoltage, Reset, Sign, battery_voltage, device_identity, device_reset, device_sign, ignition_state,
	programming_voltage, set_programming_voltage,
};
use crate::instance::Instance;
use core::marker::PhantomData;

const GROUPS: u64 = vehiqlabs_VCI_CAP_CAN | vehiqlabs_VCI_CAP_UART | vehiqlabs_VCI_CAP_J1850 | vehiqlabs_VCI_CAP_ETHERNET;

/// The capabilities of a plug-in, declared one by one; each declaration puts the functions of its bit into the table and needs their members.
///
/// `Capabilities::new().can().can_retime()` declares `vehiqlabs_VCI_CAP_CAN` and `vehiqlabs_VCI_CAP_CAN_RETIME`. A bit declared without the trait
/// of its members, a feature without its group and a plug-in without a bus group do not compile.
pub struct Capabilities<I: Instance> {
	bits: u64,
	flushing: u64,
	table: vehiqlabs_vci_table,
	instance: PhantomData<fn() -> I>,
}

const fn lacks(bits: u64, feature: u64, needed: u64) -> bool {
	bits & feature != 0 && bits & needed == 0
}

impl<I: Instance> Capabilities<I> {
	/// No capability yet.
	#[must_use]
	pub const fn new() -> Self {
		Self {
			bits: 0,
			flushing: 0,
			table: vehiqlabs_vci_table::ZERO,
			instance: PhantomData,
		}
	}

	/// The declared bits, the `capabilities` of the table.
	#[must_use]
	pub const fn bits(&self) -> u64 {
		self.bits
	}

	const fn with(mut self, bit: u64) -> Self {
		self.bits |= bit;
		self
	}

	const fn flushing(mut self, group: u64) -> Self {
		self.flushing |= group;
		self.table.channel_flush = Some(channel_flush);
		self.with(vehiqlabs_VCI_CAP_FLUSH)
	}

	/// `vehiqlabs_VCI_CAP_RESET`: [`Reset`].
	#[must_use]
	pub const fn reset(mut self) -> Self
	where
		I::Device: Reset,
	{
		self.table.device_reset = Some(device_reset::<I>);
		self.with(vehiqlabs_VCI_CAP_RESET)
	}

	/// `vehiqlabs_VCI_CAP_BATTERY`: [`Battery`].
	#[must_use]
	pub const fn battery(mut self) -> Self
	where
		I::Device: Battery,
	{
		self.table.battery_voltage = Some(battery_voltage::<I>);
		self.with(vehiqlabs_VCI_CAP_BATTERY)
	}

	/// `vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE`: [`ProgrammingVoltage`].
	#[must_use]
	pub const fn programming_voltage(mut self) -> Self
	where
		I::Device: ProgrammingVoltage,
	{
		self.table.set_programming_voltage = Some(set_programming_voltage::<I>);
		self.table.programming_voltage = Some(programming_voltage::<I>);
		self.with(vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE)
	}

	/// `vehiqlabs_VCI_CAP_IGNITION`: [`Ignition`].
	#[must_use]
	pub const fn ignition(mut self) -> Self
	where
		I::Device: Ignition,
	{
		self.table.ignition_state = Some(ignition_state::<I>);
		self.with(vehiqlabs_VCI_CAP_IGNITION)
	}

	/// `vehiqlabs_VCI_CAP_IDENTITY`: [`Identity`].
	#[must_use]
	pub const fn identity(mut self) -> Self
	where
		I::Device: Identity,
	{
		self.table.device_identity = Some(device_identity::<I>);
		self.with(vehiqlabs_VCI_CAP_IDENTITY)
	}

	/// `vehiqlabs_VCI_CAP_SIGN`: [`Sign`]; needs [`Capabilities::identity`].
	#[must_use]
	pub const fn sign(mut self) -> Self
	where
		I::Device: Sign,
	{
		self.table.device_sign = Some(device_sign::<I>);
		self.with(vehiqlabs_VCI_CAP_SIGN)
	}

	/// `vehiqlabs_VCI_CAP_ROUTING`, which has no function.
	#[must_use]
	pub const fn routing(self) -> Self {
		self.with(vehiqlabs_VCI_CAP_ROUTING)
	}

	#[doc(hidden)]
	#[must_use]
	pub const fn checked(self) -> Self {
		let bits = self.bits;
		assert!(
			!lacks(bits, vehiqlabs_VCI_CAP_SIGN, vehiqlabs_VCI_CAP_IDENTITY),
			"vehiqlabs_VCI_CAP_SIGN needs vehiqlabs_VCI_CAP_IDENTITY: add .identity()"
		);
		assert!(
			!lacks(bits, vehiqlabs_VCI_CAP_CAN_FD, vehiqlabs_VCI_CAP_CAN),
			"vehiqlabs_VCI_CAP_CAN_FD needs vehiqlabs_VCI_CAP_CAN: add .can()"
		);
		assert!(
			!lacks(bits, vehiqlabs_VCI_CAP_CAN_FILTER, vehiqlabs_VCI_CAP_CAN),
			"vehiqlabs_VCI_CAP_CAN_FILTER needs vehiqlabs_VCI_CAP_CAN: add .can()"
		);
		assert!(
			!lacks(bits, vehiqlabs_VCI_CAP_CAN_RUNNING, vehiqlabs_VCI_CAP_CAN),
			"vehiqlabs_VCI_CAP_CAN_RUNNING needs vehiqlabs_VCI_CAP_CAN: add .can()"
		);
		assert!(
			!lacks(bits, vehiqlabs_VCI_CAP_CAN_RETIME, vehiqlabs_VCI_CAP_CAN),
			"vehiqlabs_VCI_CAP_CAN_RETIME needs vehiqlabs_VCI_CAP_CAN: add .can()"
		);
		assert!(
			!lacks(bits, vehiqlabs_VCI_CAP_UART_FIVE_BAUD, vehiqlabs_VCI_CAP_UART),
			"vehiqlabs_VCI_CAP_UART_FIVE_BAUD needs vehiqlabs_VCI_CAP_UART: add .uart()"
		);
		assert!(
			!lacks(bits, vehiqlabs_VCI_CAP_UART_AUTO_BAUD, vehiqlabs_VCI_CAP_UART_FIVE_BAUD),
			"vehiqlabs_VCI_CAP_UART_AUTO_BAUD needs vehiqlabs_VCI_CAP_UART_FIVE_BAUD: add .uart_five_baud()"
		);
		assert!(
			!lacks(bits, vehiqlabs_VCI_CAP_UART_RETIME, vehiqlabs_VCI_CAP_UART),
			"vehiqlabs_VCI_CAP_UART_RETIME needs vehiqlabs_VCI_CAP_UART: add .uart()"
		);
		assert!(
			!lacks(bits, vehiqlabs_VCI_CAP_J1850_RETIME, vehiqlabs_VCI_CAP_J1850),
			"vehiqlabs_VCI_CAP_J1850_RETIME needs vehiqlabs_VCI_CAP_J1850: add .j1850()"
		);
		assert!(
			!lacks(bits, vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION, vehiqlabs_VCI_CAP_ETHERNET),
			"vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION needs vehiqlabs_VCI_CAP_ETHERNET: add .ethernet()"
		);
		assert!(
			self.flushing & !bits == 0,
			"a channel flushes in a group that is not declared: add .can() for .can_flush(), and so on"
		);
		let unflushed = if bits & vehiqlabs_VCI_CAP_FLUSH == 0 {
			0
		} else {
			bits & GROUPS & !self.flushing
		};
		assert!(
			unflushed & vehiqlabs_VCI_CAP_CAN == 0,
			"vehiqlabs_VCI_CAP_FLUSH is declared, so the CAN channel flushes too: add .can_flush()"
		);
		assert!(
			unflushed & vehiqlabs_VCI_CAP_UART == 0,
			"vehiqlabs_VCI_CAP_FLUSH is declared, so the UART channel flushes too: add .uart_flush()"
		);
		assert!(
			unflushed & vehiqlabs_VCI_CAP_J1850 == 0,
			"vehiqlabs_VCI_CAP_FLUSH is declared, so the J1850 channel flushes too: add .j1850_flush()"
		);
		assert!(
			unflushed & vehiqlabs_VCI_CAP_ETHERNET == 0,
			"vehiqlabs_VCI_CAP_FLUSH is declared, so the Ethernet channel and its socket flush too: add .ethernet_flush()"
		);
		assert!(
			bits & GROUPS != 0,
			"the capabilities declare no bus group: add .can(), .uart(), .j1850() or .ethernet()"
		);
		self
	}

	pub(crate) const fn table(&self) -> vehiqlabs_vci_table {
		self.table
	}
}

impl<I: Instance> Default for Capabilities<I> {
	fn default() -> Self {
		Self::new()
	}
}
