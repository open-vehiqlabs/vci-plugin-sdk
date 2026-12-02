use crate::records::{can_setup, ethernet_setup, ip_setup, j1850_setup, uart_setup};
use crate::{close, open_device, opened};
use core::ptr;
use vehiqlabs_vci::Instance;
use vehiqlabs_vci::abi::{
	vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO, vehiqlabs_VCI_OK, vehiqlabs_vci_channel, vehiqlabs_vci_channel_info, vehiqlabs_vci_device, vehiqlabs_vci_table,
};

pub(crate) struct Opened {
	pub(crate) table: vehiqlabs_vci_table,
	pub(crate) device: *mut vehiqlabs_vci_device,
}

impl Opened {
	pub(crate) fn of<I: Instance>(key: u64) -> Self {
		let table = opened::<I>();
		let device = open_device(&table, key);
		Self { table, device }
	}

	pub(crate) fn can(&self) -> (i32, *mut vehiqlabs_vci_channel) {
		let mut channel = ptr::null_mut();
		let mut info = vehiqlabs_vci_channel_info::ZERO;
		let answer = unsafe { self.table.can_open.unwrap()(self.device, &can_setup(), &raw mut channel, &raw mut info) };
		assert!(answer != vehiqlabs_VCI_OK || info.flags == vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO);
		(answer, channel)
	}

	pub(crate) fn uart(&self) -> (i32, *mut vehiqlabs_vci_channel) {
		let mut channel = ptr::null_mut();
		let mut info = vehiqlabs_vci_channel_info::ZERO;
		(
			unsafe { self.table.uart_open.unwrap()(self.device, &uart_setup(), &raw mut channel, &raw mut info) },
			channel,
		)
	}

	pub(crate) fn j1850(&self) -> (i32, *mut vehiqlabs_vci_channel) {
		let mut channel = ptr::null_mut();
		let mut info = vehiqlabs_vci_channel_info::ZERO;
		(
			unsafe { self.table.j1850_open.unwrap()(self.device, &j1850_setup(), &raw mut channel, &raw mut info) },
			channel,
		)
	}

	pub(crate) fn ethernet(&self) -> (i32, *mut vehiqlabs_vci_channel) {
		let mut channel = ptr::null_mut();
		let mut info = vehiqlabs_vci_channel_info::ZERO;
		(
			unsafe { self.table.ethernet_open.unwrap()(self.device, &ethernet_setup(), &raw mut channel, &raw mut info) },
			channel,
		)
	}

	pub(crate) fn socket(&self, ethernet: *mut vehiqlabs_vci_channel) -> (i32, *mut vehiqlabs_vci_channel) {
		let mut socket = ptr::null_mut();
		let mut info = vehiqlabs_vci_channel_info::ZERO;
		(
			unsafe { self.table.ip_open.unwrap()(ethernet, &ip_setup(), &raw mut socket, &raw mut info) },
			socket,
		)
	}

	pub(crate) fn close_channel(&self, channel: *mut vehiqlabs_vci_channel) -> i32 {
		unsafe { self.table.channel_close.unwrap()(channel) }
	}

	pub(crate) fn finish(self) {
		assert_eq!(unsafe { self.table.device_close.unwrap()(self.device) }, vehiqlabs_VCI_OK);
		close(&self.table);
	}
}

pub(crate) fn opened_channel((answer, channel): (i32, *mut vehiqlabs_vci_channel)) -> *mut vehiqlabs_vci_channel {
	assert_eq!(answer, vehiqlabs_VCI_OK);
	channel
}
