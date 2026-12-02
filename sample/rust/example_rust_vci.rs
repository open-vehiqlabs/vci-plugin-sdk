mod can;
mod channel;

#[allow(clippy::unreadable_literal)]
pub mod example_devices {
	include!(concat!(env!("OUT_DIR"), "/example_devices.rs"));
}

use channel::EventQueue;
use example_devices::{
	EXAMPLE_BASIC_TYPE, EXAMPLE_CAN_HIGH_PIN, EXAMPLE_CAN_HIGHEST_RATE, EXAMPLE_CAN_LOW_PIN, EXAMPLE_CAN_LOWEST_RATE, EXAMPLE_DEVICE_COUNT,
	EXAMPLE_FIRMWARE_NAME, EXAMPLE_FIRST_DEVICE_NAME, EXAMPLE_FULL_TYPE, EXAMPLE_MODULE_TYPE_COUNT, EXAMPLE_RELEASE_DAY, EXAMPLE_RELEASE_MAJOR,
	EXAMPLE_RELEASE_MINOR, EXAMPLE_RELEASE_MONTH, EXAMPLE_RELEASE_PATCH, EXAMPLE_RELEASE_YEAR, EXAMPLE_SECOND_DEVICE_NAME, EXAMPLE_VENDOR,
};
use std::sync::{Arc, Condvar, Mutex};
use vehiqlabs_vci::abi::{
	vehiqlabs_VCI_BUS_CAN_HIGH_SPEED, vehiqlabs_VCI_CAP_CAN, vehiqlabs_VCI_CONNECTOR_VEHICLE, vehiqlabs_VCI_DEVICE_ENTRY_FLAG_AVAILABLE,
	vehiqlabs_VCI_PIN_CAN_HIGH, vehiqlabs_VCI_PIN_CAN_LOW, vehiqlabs_vci_can_setup, vehiqlabs_vci_device_entry, vehiqlabs_vci_device_info,
	vehiqlabs_vci_host, vehiqlabs_vci_module_type, vehiqlabs_vci_release, vehiqlabs_vci_route, vehiqlabs_vci_route_pin,
};
use vehiqlabs_vci::{Capabilities, Error, Result, Text};

const DEVICE_COUNT: usize = EXAMPLE_DEVICE_COUNT as usize;
const BASIC_CAPABILITIES: u64 = vehiqlabs_VCI_CAP_CAN;
const FULL_CAPABILITIES: u64 = <Instance as vehiqlabs_vci::Instance>::CAPABILITIES.bits();
const UNPLUG_OPTION: &str = "unplug-after=";

struct ModuleType {
	name: Text,
	hardware_name: Text,
	capabilities: u64,
}

struct ExampleDevice {
	name: Text,
	module_type: u32,
}

const MODULE_TYPES: [ModuleType; EXAMPLE_MODULE_TYPE_COUNT as usize] = [
	ModuleType {
		name: Text::new("Example_Can"),
		hardware_name: Text::new("Example CAN"),
		capabilities: FULL_CAPABILITIES,
	},
	ModuleType {
		name: Text::new("Example_Can_Basic"),
		hardware_name: Text::new("Example CAN basic"),
		capabilities: BASIC_CAPABILITIES,
	},
];

const DEVICES: [ExampleDevice; DEVICE_COUNT] = [
	ExampleDevice {
		name: Text::new(EXAMPLE_FIRST_DEVICE_NAME),
		module_type: EXAMPLE_FULL_TYPE,
	},
	ExampleDevice {
		name: Text::new(EXAMPLE_SECOND_DEVICE_NAME),
		module_type: EXAMPLE_BASIC_TYPE,
	},
];

static IS_INSTANCE_OPEN: Mutex<bool> = Mutex::new(false);

pub(crate) struct Port {
	setup: vehiqlabs_vci_can_setup,
	queue: EventQueue,
	is_stopped: bool,
}

#[derive(Default)]
pub(crate) struct BusState {
	clock_ns: u64,
	frames_until_unplug: Option<u64>,
	is_unplugged: bool,
	is_device_open: [bool; DEVICE_COUNT],
	ports: [Option<Port>; DEVICE_COUNT],
}

#[derive(Default)]
pub(crate) struct Bus {
	state: Mutex<BusState>,
	changed: Condvar,
}

pub(crate) struct Device {
	bus: Arc<Bus>,
	port: usize,
}

pub(crate) struct Instance {
	bus: Arc<Bus>,
}

pub(crate) struct Can {
	bus: Arc<Bus>,
	port: usize,
}

fn frames_until_unplug(config: &str) -> Result<Option<u64>> {
	if config.is_empty() {
		return Ok(None);
	}
	let digits = config
		.strip_prefix(UNPLUG_OPTION)
		.filter(|digits| digits.bytes().all(|digit| digit.is_ascii_digit()))
		.ok_or(Error::Invalid)?;
	digits.parse::<u64>().ok().filter(|frames| *frames > 0).map(Some).ok_or(Error::Invalid)
}

fn list_routes() -> Vec<vehiqlabs_vci_route> {
	let mut route = vehiqlabs_vci_route {
		bus: vehiqlabs_VCI_BUS_CAN_HIGH_SPEED,
		connector: vehiqlabs_VCI_CONNECTOR_VEHICLE,
		pin_count: 2,
		lowest_rate: EXAMPLE_CAN_LOWEST_RATE,
		highest_rate: EXAMPLE_CAN_HIGHEST_RATE,
		..vehiqlabs_vci_route::ZERO
	};
	route.pins[0] = vehiqlabs_vci_route_pin {
		role: vehiqlabs_VCI_PIN_CAN_HIGH,
		pin: EXAMPLE_CAN_HIGH_PIN,
		..vehiqlabs_vci_route_pin::ZERO
	};
	route.pins[1] = vehiqlabs_vci_route_pin {
		role: vehiqlabs_VCI_PIN_CAN_LOW,
		pin: EXAMPLE_CAN_LOW_PIN,
		..vehiqlabs_vci_route_pin::ZERO
	};
	vec![route]
}

fn release_of() -> vehiqlabs_vci_release {
	vehiqlabs_vci_release {
		major: u16::try_from(EXAMPLE_RELEASE_MAJOR).unwrap(),
		minor: u16::try_from(EXAMPLE_RELEASE_MINOR).unwrap(),
		patch: u16::try_from(EXAMPLE_RELEASE_PATCH).unwrap(),
		year: u16::try_from(EXAMPLE_RELEASE_YEAR).unwrap(),
		month: u8::try_from(EXAMPLE_RELEASE_MONTH).unwrap(),
		day: u8::try_from(EXAMPLE_RELEASE_DAY).unwrap(),
		reserved: [0; 6],
	}
}

impl vehiqlabs_vci::Device for Device {
	fn capabilities(&self) -> u64 {
		MODULE_TYPES[DEVICES[self.port].module_type as usize].capabilities
	}

	fn close(self) -> Result {
		self.bus.lock().is_device_open[self.port] = false;
		Ok(())
	}
}

impl vehiqlabs_vci::Instance for Instance {
	type Device = Device;

	const CAPABILITIES: Capabilities<Self> = Capabilities::new().can().can_retime();

	fn open(_: &vehiqlabs_vci_host, config: &str) -> Result<Self> {
		let unplug_after = frames_until_unplug(config)?;
		let mut is_open = IS_INSTANCE_OPEN.lock().unwrap();
		if *is_open {
			return Err(Error::InUse);
		}
		*is_open = true;
		let bus = Arc::new(Bus::default());
		bus.lock().frames_until_unplug = unplug_after;
		Ok(Self { bus })
	}

	fn module_types(&self) -> Result<Vec<vehiqlabs_vci_module_type>> {
		let vendor = Text::new(EXAMPLE_VENDOR);
		let mut types = vec![vehiqlabs_vci_module_type::ZERO; MODULE_TYPES.len()];
		for (listed, module_type) in types.iter_mut().zip(&MODULE_TYPES) {
			listed.capabilities = module_type.capabilities;
			module_type.name.write(&mut listed.name);
			vendor.write(&mut listed.vendor);
		}
		Ok(types)
	}

	fn module_routes(&self, module_type: u32) -> Result<Vec<vehiqlabs_vci_route>> {
		if module_type >= EXAMPLE_MODULE_TYPE_COUNT {
			return Err(Error::Invalid);
		}
		Ok(list_routes())
	}

	fn devices(&self) -> Result<Vec<vehiqlabs_vci_device_entry>> {
		if self.bus.lock().is_unplugged {
			return Ok(Vec::new());
		}
		let mut entries = vec![vehiqlabs_vci_device_entry::ZERO; DEVICE_COUNT];
		for ((key, entry), device) in (1..).zip(&mut entries).zip(&DEVICES) {
			entry.key = key;
			entry.flags = vehiqlabs_VCI_DEVICE_ENTRY_FLAG_AVAILABLE;
			MODULE_TYPES[device.module_type as usize].name.write(&mut entry.module_type);
			device.name.write(&mut entry.name);
		}
		Ok(entries)
	}

	fn device_open(&mut self, key: u64, info: &mut vehiqlabs_vci_device_info) -> Result<Device> {
		let mut state = self.bus.lock();
		let port = key
			.checked_sub(1)
			.and_then(|port| usize::try_from(port).ok())
			.filter(|port| *port < DEVICE_COUNT && !state.is_unplugged);
		let port = port.ok_or(Error::Invalid)?;
		if state.is_device_open[port] {
			return Err(Error::InUse);
		}
		state.is_device_open[port] = true;
		info.hardware = release_of();
		info.firmware = release_of();
		MODULE_TYPES[DEVICES[port].module_type as usize].hardware_name.write(&mut info.hardware_name);
		Text::new(EXAMPLE_FIRMWARE_NAME).write(&mut info.firmware_name);
		Ok(Device {
			bus: Arc::clone(&self.bus),
			port,
		})
	}
}

impl Drop for Instance {
	fn drop(&mut self) {
		*IS_INSTANCE_OPEN.lock().unwrap() = false;
	}
}

vehiqlabs_vci::entry!(Instance, example_rust_vci_entry);
