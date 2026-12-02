constants! {
	pub const vehiqlabs_VCI_UART_PARITY_NONE: u32 = 0;
	pub const vehiqlabs_VCI_UART_PARITY_ODD: u32 = 1;
	pub const vehiqlabs_VCI_UART_PARITY_EVEN: u32 = 2;

	pub const vehiqlabs_VCI_UART_PULL_UP_NONE: u32 = 1;
	pub const vehiqlabs_VCI_UART_PULL_UP_12_V: u32 = 2;
	pub const vehiqlabs_VCI_UART_PULL_UP_24_V: u32 = 3;

	pub const vehiqlabs_VCI_UART_PATTERN_BYTES: u32 = 1;
	pub const vehiqlabs_VCI_UART_PATTERN_WAKE_UP: u32 = 2;
	pub const vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD: u32 = 3;
	pub const vehiqlabs_VCI_UART_PATTERN_BREAK: u32 = 4;

	pub const vehiqlabs_VCI_UART_PATTERN_FLAG_AUTO_BAUD: u32 = 0x1;

	pub const vehiqlabs_VCI_UART_PATTERN_CAPACITY: usize = 256;

	pub const vehiqlabs_VCI_UART_EVENT_BYTE: u32 = 5;
	pub const vehiqlabs_VCI_UART_EVENT_START: u32 = 6;
	pub const vehiqlabs_VCI_UART_EVENT_DONE: u32 = 7;
	pub const vehiqlabs_VCI_UART_EVENT_BAUD: u32 = 9;

	pub const vehiqlabs_VCI_UART_EVENT_FLAG_FIVE_BAUD: u32 = 0x2;
}

records! {
	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_uart_setup {
		pub baud_rate: u32,
		pub bus: u32,
		pub flags: u32,
		pub data_bits: u32,
		pub parity: u32,
		pub stop_bits: u32,
		pub pull_up: u32,
		pub connector: u32,
		pub pin_primary: u32,
		pub pin_secondary: u32,
		pub reserved: [u32; 2],
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_uart_pattern {
		pub kind: u32,
		pub flags: u32,
		pub idle_ns: u32,
		pub low_ns: u32,
		pub high_ns: u32,
		pub gap_ns: u32,
		pub length: u32,
		pub address: u32,
		pub reserved: [u32; 2],
		pub data: [u16; vehiqlabs_VCI_UART_PATTERN_CAPACITY],
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_uart_event {
		pub timestamp_ns: u64,
		pub kind: u32,
		pub flags: u32,
		pub code: u32,
		pub value: u32,
		pub driver_status: u32,
		pub reserved: u32,
	}
}
