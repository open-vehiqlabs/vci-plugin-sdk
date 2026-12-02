use std::cell::Cell;
use std::thread::LocalKey;
use vehiqlabs_vci::abi::{
	vehiqlabs_VCI_CAP_CAN, vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO, vehiqlabs_VCI_IGNITION_ON, vehiqlabs_vci_challenge, vehiqlabs_vci_channel_info,
	vehiqlabs_vci_device_entry, vehiqlabs_vci_device_identity, vehiqlabs_vci_device_info, vehiqlabs_vci_host, vehiqlabs_vci_module_type,
	vehiqlabs_vci_route, vehiqlabs_vci_signature,
};
use vehiqlabs_vci::{Battery, Capabilities, Device, Error, Identity, Ignition, Instance, ProgrammingVoltage, Reset, Result, Sign, Text};

use crate::bare::Exploding;
pub use crate::lines::Line;

thread_local! {
	pub static CLOSED: Cell<usize> = const { Cell::new(0) };
	pub static DROPPED: Cell<usize> = const { Cell::new(0) };
}

pub type Counter = LocalKey<Cell<usize>>;

pub(crate) fn count(counter: &'static Counter) {
	counter.set(counter.get() + 1);
}

pub const KEY_FULL: u64 = 1;
pub const KEY_CAN: u64 = 2;
pub const KEY_PANICS: u64 = 3;
pub const KEY_FAILING: u64 = 4;
pub const PIN_REFUSED: u32 = 3;
pub const NO_MODULE_TYPE: u32 = 1000;
pub const PIN_PANICS: u32 = 99;

pub struct Full {
	pub is_failing: bool,
}

impl Drop for Full {
	fn drop(&mut self) {
		count(&DROPPED);
	}
}

fn open_with(config: &str) -> Result<Full> {
	match config {
		"" => Ok(Full { is_failing: false }),
		"failing" => Ok(Full { is_failing: true }),
		"panic" => panic!("the instance panics"),
		"exploding" => std::panic::panic_any(Exploding),
		_ => Err(Error::InUse),
	}
}

fn module_types_of(full: &Full) -> Result<Vec<vehiqlabs_vci_module_type>> {
	if full.is_failing {
		return Err(Error::Io);
	}
	let mut types = vec![vehiqlabs_vci_module_type::ZERO; 3];
	Text::new("Test_Full").write(&mut types[0].name);
	Ok(types)
}

fn device_open_with(key: u64, info: &mut vehiqlabs_vci_device_info) -> Result<Gadget> {
	match key {
		KEY_FULL | KEY_CAN | KEY_PANICS | KEY_FAILING => {
			Text::new("Test hardware").write(&mut info.hardware_name);
			Ok(Gadget { key })
		}
		_ => Err(Error::Invalid),
	}
}

impl Instance for Full {
	type Device = Gadget;

	const CAPABILITIES: Capabilities<Self> = Capabilities::new()
		.reset()
		.battery()
		.programming_voltage()
		.ignition()
		.identity()
		.sign()
		.routing()
		.can()
		.can_fd()
		.can_filter()
		.can_running()
		.can_retime()
		.can_flush()
		.uart()
		.uart_five_baud()
		.uart_auto_baud()
		.uart_retime()
		.uart_flush()
		.j1850()
		.j1850_retime()
		.j1850_flush()
		.ethernet()
		.ethernet_activation()
		.ethernet_flush();

	fn open(_: &vehiqlabs_vci_host, config: &str) -> Result<Self> {
		open_with(config)
	}

	fn close(self) -> Result {
		count(&CLOSED);
		if self.is_failing { Err(Error::Io) } else { Ok(()) }
	}

	fn module_types(&self) -> Result<Vec<vehiqlabs_vci_module_type>> {
		module_types_of(self)
	}

	fn module_routes(&self, module_type: u32) -> Result<Vec<vehiqlabs_vci_route>> {
		assert!(module_type != PIN_PANICS, "the routes panic");
		if module_type >= NO_MODULE_TYPE {
			return Err(Error::Invalid);
		}
		Ok(vec![vehiqlabs_vci_route::ZERO; module_type as usize])
	}

	fn devices(&self) -> Result<Vec<vehiqlabs_vci_device_entry>> {
		if self.is_failing {
			return Err(Error::Io);
		}
		Ok(vec![vehiqlabs_vci_device_entry {
			key: KEY_FULL,
			..vehiqlabs_vci_device_entry::ZERO
		}])
	}

	fn device_open(&mut self, key: u64, info: &mut vehiqlabs_vci_device_info) -> Result<Gadget> {
		device_open_with(key, info)
	}
}

pub struct Gadget {
	pub key: u64,
}

impl Drop for Gadget {
	fn drop(&mut self) {
		count(&DROPPED);
	}
}

impl Gadget {
	fn checked(&self) {
		assert!(self.key != KEY_PANICS, "the device panics");
	}
}

impl Device for Gadget {
	fn capabilities(&self) -> u64 {
		if self.key == KEY_CAN { vehiqlabs_VCI_CAP_CAN } else { u64::MAX }
	}

	fn close(self) -> Result {
		count(&CLOSED);
		self.checked();
		Ok(())
	}
}

impl Reset for Gadget {
	fn reset(&mut self) -> Result {
		self.checked();
		Ok(())
	}
}

impl Battery for Gadget {
	fn battery_voltage(&self) -> Result<u32> {
		self.checked();
		Ok(12_000)
	}
}

impl ProgrammingVoltage for Gadget {
	fn set_programming_voltage(&mut self, pin: u32, _: u32, _: u32) -> Result {
		if pin == 12 { Ok(()) } else { Err(Error::Invalid) }
	}

	fn programming_voltage(&self) -> Result<u32> {
		Ok(18_000)
	}
}

impl Ignition for Gadget {
	fn ignition_state(&self, pin: u32) -> Result<u32> {
		if pin == 1 { Ok(vehiqlabs_VCI_IGNITION_ON) } else { Err(Error::Invalid) }
	}
}

impl Identity for Gadget {
	fn identity(&self) -> Result<vehiqlabs_vci_device_identity> {
		let mut identity = vehiqlabs_vci_device_identity::ZERO;
		Text::new("SERIAL-1").write(&mut identity.serial);
		Ok(identity)
	}
}

impl Sign for Gadget {
	fn sign(&mut self, challenge: &vehiqlabs_vci_challenge) -> Result<vehiqlabs_vci_signature> {
		let mut signature = vehiqlabs_vci_signature::ZERO;
		signature.bytes[0] = challenge.bytes[0];
		Ok(signature)
	}
}

pub(crate) fn described(info: &mut vehiqlabs_vci_channel_info, key: u64) -> Line {
	assert!(key != KEY_PANICS, "the open panics");
	info.flags = vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO;
	Line {
		is_failing: key == KEY_FAILING,
	}
}

pub struct Plain(Full);

impl Instance for Plain {
	type Device = Gadget;

	const CAPABILITIES: Capabilities<Self> = Capabilities::new().can().uart().j1850().ethernet();

	fn open(_: &vehiqlabs_vci_host, config: &str) -> Result<Self> {
		open_with(config).map(Plain)
	}

	fn module_types(&self) -> Result<Vec<vehiqlabs_vci_module_type>> {
		module_types_of(&self.0)
	}

	fn module_routes(&self, module_type: u32) -> Result<Vec<vehiqlabs_vci_route>> {
		self.0.module_routes(module_type)
	}

	fn devices(&self) -> Result<Vec<vehiqlabs_vci_device_entry>> {
		self.0.devices()
	}

	fn device_open(&mut self, key: u64, info: &mut vehiqlabs_vci_device_info) -> Result<Gadget> {
		device_open_with(key, info)
	}
}
