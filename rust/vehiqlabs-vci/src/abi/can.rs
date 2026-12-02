constants! {
	pub const vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY: u32 = 0x1;
	pub const vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR: u32 = 0x2;
	pub const vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT: u32 = 0x4;
	pub const vehiqlabs_VCI_CAN_SETUP_FLAG_FD: u32 = 0x8;

	pub const vehiqlabs_VCI_CAN_TERMINATION_NONE: u32 = 1;
	pub const vehiqlabs_VCI_CAN_TERMINATION_AC: u32 = 2;
	pub const vehiqlabs_VCI_CAN_TERMINATION_60_OHM: u32 = 3;
	pub const vehiqlabs_VCI_CAN_TERMINATION_120_OHM: u32 = 4;
	pub const vehiqlabs_VCI_CAN_TERMINATION_SINGLE_WIRE_LOAD: u32 = 5;

	pub const vehiqlabs_VCI_CAN_DELAY_COMPENSATION_OFF: u32 = 0;
	pub const vehiqlabs_VCI_CAN_DELAY_COMPENSATION_MEASURED: u32 = 1;
	pub const vehiqlabs_VCI_CAN_DELAY_COMPENSATION_FIXED: u32 = 2;

	pub const vehiqlabs_VCI_CAN_CHANNEL_INFO_FLAG_FD: u32 = 0x2;

	pub const vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED: u32 = 0x1;
	pub const vehiqlabs_VCI_CAN_FRAME_FLAG_FD: u32 = 0x2;
	pub const vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH: u32 = 0x4;
	pub const vehiqlabs_VCI_CAN_FRAME_FLAG_ERROR_PASSIVE: u32 = 0x8;
	pub const vehiqlabs_VCI_CAN_FRAME_FLAG_WAKE_UP: u32 = 0x10;
	pub const vehiqlabs_VCI_CAN_FRAME_CAPACITY: usize = 64;

	pub const vehiqlabs_VCI_CAN_EVENT_LINE: u32 = 4;

	pub const vehiqlabs_VCI_CAN_LINE_NORMAL: u32 = 1;
	pub const vehiqlabs_VCI_CAN_LINE_ONE_WIRE: u32 = 2;
}

records! {
	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_can_timing {
		pub bit_rate: u32,
		pub sample_point: u32,
		pub jump_width: u32,
		pub samples: u32,
		pub reserved: [u32; 2],
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_can_setup {
		pub nominal: vehiqlabs_vci_can_timing,
		pub data: vehiqlabs_vci_can_timing,
		pub bus: u32,
		pub flags: u32,
		pub connector: u32,
		pub pin_high: u32,
		pub pin_low: u32,
		pub termination: u32,
		pub delay_compensation: u32,
		pub delay_offset_ns: u32,
		pub reserved: [u32; 2],
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_can_id {
		pub id: u32,
		pub flags: u32,
		pub reserved: [u32; 2],
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_can_frame {
		pub id: u32,
		pub flags: u32,
		pub length: u32,
		pub reserved: u32,
		pub data: [u8; vehiqlabs_VCI_CAN_FRAME_CAPACITY],
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_can_event {
		pub timestamp_ns: u64,
		pub kind: u32,
		pub flags: u32,
		pub code: u32,
		pub driver_status: u32,
		pub reserved: [u32; 2],
		pub frame: vehiqlabs_vci_can_frame,
	}
}
