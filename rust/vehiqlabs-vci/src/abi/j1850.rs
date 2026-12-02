constants! {
	pub const vehiqlabs_VCI_J1850_LINE_PLUS: u32 = 0x1;
	pub const vehiqlabs_VCI_J1850_LINE_MINUS: u32 = 0x2;

	pub const vehiqlabs_VCI_J1850_FRAME_FLAG_IN_FRAME_RESPONSE: u32 = 0x1;
	pub const vehiqlabs_VCI_J1850_FRAME_FLAG_BREAK: u32 = 0x2;
	pub const vehiqlabs_VCI_J1850_FRAME_CAPACITY: usize = 12;
}

records! {
	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_j1850_setup {
		pub bus: u32,
		pub bit_rate: u32,
		pub flags: u32,
		pub lines: u32,
		pub node_address: u32,
		pub connector: u32,
		pub pin_plus: u32,
		pub pin_minus: u32,
		pub reserved: [u32; 2],
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_j1850_frame {
		pub flags: u32,
		pub length: u32,
		pub response_length: u32,
		pub reserved: u32,
		pub data: [u8; vehiqlabs_VCI_J1850_FRAME_CAPACITY],
		pub response: [u8; vehiqlabs_VCI_J1850_FRAME_CAPACITY],
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_j1850_event {
		pub timestamp_ns: u64,
		pub kind: u32,
		pub flags: u32,
		pub code: u32,
		pub driver_status: u32,
		pub reserved: [u32; 2],
		pub frame: vehiqlabs_vci_j1850_frame,
	}
}
