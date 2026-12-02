constants! {
	pub const vehiqlabs_VCI_ABI_MAJOR: u16 = 0;
	pub const vehiqlabs_VCI_ABI_MINOR: u16 = 1;

	pub const vehiqlabs_VCI_UNSTABLE: u16 = 0x8000;
	pub const vehiqlabs_VCI_GROUP_CAN: usize = 0;
	pub const vehiqlabs_VCI_GROUP_UART: usize = 1;
	pub const vehiqlabs_VCI_GROUP_J1850: usize = 2;
	pub const vehiqlabs_VCI_GROUP_ETHERNET: usize = 3;
	pub const vehiqlabs_VCI_GROUP_CAPACITY: usize = 8;
	pub const vehiqlabs_VCI_REVISION_CAN: u16 = vehiqlabs_VCI_UNSTABLE | 1;
	pub const vehiqlabs_VCI_REVISION_UART: u16 = vehiqlabs_VCI_UNSTABLE | 1;
	pub const vehiqlabs_VCI_REVISION_J1850: u16 = vehiqlabs_VCI_UNSTABLE | 1;
	pub const vehiqlabs_VCI_REVISION_ETHERNET: u16 = vehiqlabs_VCI_UNSTABLE | 1;

	pub const vehiqlabs_VCI_OK: i32 = 0;
	pub const vehiqlabs_VCI_BUSY: i32 = 1;
	pub const vehiqlabs_VCI_UNSUPPORTED: i32 = 2;
	pub const vehiqlabs_VCI_IO: i32 = 3;
	pub const vehiqlabs_VCI_LOST: i32 = 4;
	pub const vehiqlabs_VCI_IN_USE: i32 = 5;
	pub const vehiqlabs_VCI_INVALID: i32 = 6;
	pub const vehiqlabs_VCI_CONFLICT: i32 = 7;

	pub const vehiqlabs_VCI_CAP_RESET: u64 = 0x1;
	pub const vehiqlabs_VCI_CAP_BATTERY: u64 = 0x2;
	pub const vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE: u64 = 0x4;
	pub const vehiqlabs_VCI_CAP_IGNITION: u64 = 0x8;
	pub const vehiqlabs_VCI_CAP_IDENTITY: u64 = 0x10;
	pub const vehiqlabs_VCI_CAP_SIGN: u64 = 0x20;
	pub const vehiqlabs_VCI_CAP_FLUSH: u64 = 0x40;
	pub const vehiqlabs_VCI_CAP_ROUTING: u64 = 0x80;
	pub const vehiqlabs_VCI_CAP_CAN: u64 = 0x0001_0000;
	pub const vehiqlabs_VCI_CAP_CAN_FD: u64 = 0x0002_0000;
	pub const vehiqlabs_VCI_CAP_CAN_FILTER: u64 = 0x0004_0000;
	pub const vehiqlabs_VCI_CAP_CAN_RUNNING: u64 = 0x0008_0000;
	pub const vehiqlabs_VCI_CAP_CAN_RETIME: u64 = 0x0010_0000;
	pub const vehiqlabs_VCI_CAP_UART: u64 = 0x0100_0000;
	pub const vehiqlabs_VCI_CAP_UART_FIVE_BAUD: u64 = 0x0200_0000;
	pub const vehiqlabs_VCI_CAP_UART_AUTO_BAUD: u64 = 0x0400_0000;
	pub const vehiqlabs_VCI_CAP_UART_RETIME: u64 = 0x0800_0000;
	pub const vehiqlabs_VCI_CAP_J1850: u64 = 0x0001_0000_0000;
	pub const vehiqlabs_VCI_CAP_J1850_RETIME: u64 = 0x0002_0000_0000;
	pub const vehiqlabs_VCI_CAP_ETHERNET: u64 = 0x0100_0000_0000;
	pub const vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION: u64 = 0x0200_0000_0000;

	pub const vehiqlabs_VCI_BUS_CAN_HIGH_SPEED: u32 = 0x1;
	pub const vehiqlabs_VCI_BUS_CAN_FAULT_TOLERANT: u32 = 0x2;
	pub const vehiqlabs_VCI_BUS_CAN_SINGLE_WIRE: u32 = 0x4;
	pub const vehiqlabs_VCI_BUS_CAN_TRUCK_TRAILER: u32 = 0x8;
	pub const vehiqlabs_VCI_BUS_K_LINE: u32 = 0x10;
	pub const vehiqlabs_VCI_BUS_J1708: u32 = 0x20;
	pub const vehiqlabs_VCI_BUS_SCI: u32 = 0x40;
	pub const vehiqlabs_VCI_BUS_J1850_VPW: u32 = 0x100;
	pub const vehiqlabs_VCI_BUS_J1850_PWM: u32 = 0x200;
	pub const vehiqlabs_VCI_BUS_ETHERNET: u32 = 0x1000;

	pub const vehiqlabs_VCI_CONNECTOR_VEHICLE: u32 = 1;
	pub const vehiqlabs_VCI_CONNECTOR_DEVICE: u32 = 2;
	pub const vehiqlabs_VCI_VEHICLE_PINS: u32 = 16;
	pub const vehiqlabs_VCI_DEVICE_PINS: u32 = 64;

	pub const vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP: u32 = 0x1;

	pub const vehiqlabs_VCI_EVENT_FRAME: u32 = 1;
	pub const vehiqlabs_VCI_EVENT_ECHO: u32 = 2;
	pub const vehiqlabs_VCI_EVENT_FAULT: u32 = 3;
	pub const vehiqlabs_VCI_EVENT_BREAK: u32 = 8;

	pub const vehiqlabs_VCI_FAULT_BUS: u32 = 1;
	pub const vehiqlabs_VCI_FAULT_TRANSMISSION: u32 = 2;
	pub const vehiqlabs_VCI_FAULT_LOST: u32 = 3;
}

#[must_use]
pub const fn vehiqlabs_VCI_ABI_COMPATIBLE(major: u16, minor: u16) -> bool {
	major == vehiqlabs_VCI_ABI_MAJOR && (vehiqlabs_VCI_ABI_MAJOR != 0 || minor == vehiqlabs_VCI_ABI_MINOR)
}
