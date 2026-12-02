use core::ffi::c_char;

constants! {
	pub const vehiqlabs_VCI_PIN_CAN_HIGH: u32 = 1;
	pub const vehiqlabs_VCI_PIN_CAN_LOW: u32 = 2;
	pub const vehiqlabs_VCI_PIN_SINGLE_WIRE: u32 = 3;
	pub const vehiqlabs_VCI_PIN_K: u32 = 4;
	pub const vehiqlabs_VCI_PIN_L: u32 = 5;
	pub const vehiqlabs_VCI_PIN_UART_A: u32 = 6;
	pub const vehiqlabs_VCI_PIN_UART_B: u32 = 7;
	pub const vehiqlabs_VCI_PIN_SCI_TRANSMIT: u32 = 8;
	pub const vehiqlabs_VCI_PIN_SCI_RECEIVE: u32 = 9;
	pub const vehiqlabs_VCI_PIN_J1850_PLUS: u32 = 10;
	pub const vehiqlabs_VCI_PIN_J1850_MINUS: u32 = 11;
	pub const vehiqlabs_VCI_PIN_RX_PLUS: u32 = 12;
	pub const vehiqlabs_VCI_PIN_RX_MINUS: u32 = 13;
	pub const vehiqlabs_VCI_PIN_TX_PLUS: u32 = 14;
	pub const vehiqlabs_VCI_PIN_TX_MINUS: u32 = 15;

	pub const vehiqlabs_VCI_SUPPLY_12_V: u32 = 0x1;
	pub const vehiqlabs_VCI_SUPPLY_24_V: u32 = 0x2;
	pub const vehiqlabs_VCI_ROUTE_PINS: usize = 6;

	pub const vehiqlabs_VCI_TEXT_SIZE: usize = 64;

	pub const vehiqlabs_VCI_DEVICE_ENTRY_FLAG_AVAILABLE: u32 = 0x1;
	pub const vehiqlabs_VCI_DEVICE_ENTRY_FLAG_CABLE: u32 = 0x2;

	pub const vehiqlabs_VCI_DEVICE_IDENTITY_FLAG_SECURE_ELEMENT: u32 = 0x1;

	pub const vehiqlabs_VCI_KEY_NONE: u32 = 0;
	pub const vehiqlabs_VCI_KEY_ECDSA_P256: u32 = 1;

	pub const vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO: u32 = 0x1;

	pub const vehiqlabs_VCI_TIME_NONE: u32 = 0;
	pub const vehiqlabs_VCI_TIME_DRIVER: u32 = 1;
	pub const vehiqlabs_VCI_TIME_HARDWARE: u32 = 2;
}

pub const vehiqlabs_VCI_SIGN_CONTEXT: &str = "vehiqlabs VCI challenge 1";

records! {
	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_route_pin {
		pub role: u32,
		pub pin: u32,
		pub reserved: [u32; 2],
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_route {
		pub bus: u32,
		pub controller: u32,
		pub connector: u32,
		pub pin_count: u32,
		pub lowest_rate: u32,
		pub highest_rate: u32,
		pub supplies: u32,
		pub reserved: [u32; 5],
		pub pins: [vehiqlabs_vci_route_pin; vehiqlabs_VCI_ROUTE_PINS],
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_module_type {
		pub capabilities: u64,
		pub ignition_pins: u64,
		pub programming_pins: u64,
		pub activation_pins: u64,
		pub io_connector: u32,
		pub programming_lowest_mv: u32,
		pub programming_highest_mv: u32,
		pub reserved: [u32; 5],
		pub name: [c_char; vehiqlabs_VCI_TEXT_SIZE],
		pub vendor: [c_char; vehiqlabs_VCI_TEXT_SIZE],
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_device_entry {
		pub key: u64,
		pub flags: u32,
		pub cable_id: u32,
		pub reserved: [u32; 4],
		pub module_type: [c_char; vehiqlabs_VCI_TEXT_SIZE],
		pub name: [c_char; vehiqlabs_VCI_TEXT_SIZE],
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_release {
		pub major: u16,
		pub minor: u16,
		pub patch: u16,
		pub year: u16,
		pub month: u8,
		pub day: u8,
		pub reserved: [u8; 6],
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_device_info {
		pub hardware: vehiqlabs_vci_release,
		pub firmware: vehiqlabs_vci_release,
		pub reserved: [u32; 8],
		pub hardware_name: [c_char; vehiqlabs_VCI_TEXT_SIZE],
		pub firmware_name: [c_char; vehiqlabs_VCI_TEXT_SIZE],
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_device_identity {
		pub flags: u32,
		pub key_algorithm: u32,
		pub reserved: [u32; 6],
		pub serial: [c_char; vehiqlabs_VCI_TEXT_SIZE],
		pub public_key: [u8; 64],
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_challenge {
		pub bytes: [u8; 32],
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_signature {
		pub bytes: [u8; 64],
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_channel_info {
		pub flags: u32,
		pub time_source: u32,
		pub time_resolution_ns: u32,
		pub delivery_latency_ns: u32,
		pub reserved: [u32; 4],
	}
}
