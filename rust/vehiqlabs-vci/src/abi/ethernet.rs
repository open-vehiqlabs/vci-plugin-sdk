constants! {
	pub const vehiqlabs_VCI_ETHERNET_SETUP_FLAG_ACTIVATE: u32 = 0x1;

	pub const vehiqlabs_VCI_ETHERNET_STATE_FLAG_LINK_UP: u32 = 0x1;
	pub const vehiqlabs_VCI_ETHERNET_STATE_FLAG_ACTIVATED: u32 = 0x2;

	pub const vehiqlabs_VCI_IP_FAMILY_IPV4: u32 = 4;
	pub const vehiqlabs_VCI_IP_FAMILY_IPV6: u32 = 6;

	pub const vehiqlabs_VCI_ETHERNET_EVENT_LINK: u32 = 13;
	pub const vehiqlabs_VCI_ETHERNET_EVENT_ADDRESS: u32 = 14;

	pub const vehiqlabs_VCI_ETHERNET_LINK_UP: u32 = 1;
	pub const vehiqlabs_VCI_ETHERNET_LINK_DOWN: u32 = 2;

	pub const vehiqlabs_VCI_IP_SOCKET_DATAGRAM: u32 = 1;
	pub const vehiqlabs_VCI_IP_SOCKET_STREAM: u32 = 2;

	pub const vehiqlabs_VCI_IP_SETUP_FLAG_BROADCAST: u32 = 0x1;

	pub const vehiqlabs_VCI_IP_DATA_CAPACITY: usize = 1536;

	pub const vehiqlabs_VCI_IP_EVENT_DATA: u32 = 10;
	pub const vehiqlabs_VCI_IP_EVENT_CONNECTED: u32 = 11;
	pub const vehiqlabs_VCI_IP_EVENT_CLOSED: u32 = 12;

	pub const vehiqlabs_VCI_IP_EVENT_FLAG_TRUNCATED: u32 = 0x2;
}

records! {
	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_ethernet_setup {
		pub flags: u32,
		pub connector: u32,
		pub pin_rx_plus: u32,
		pub pin_rx_minus: u32,
		pub pin_tx_plus: u32,
		pub pin_tx_minus: u32,
		pub pin_activation: u32,
		pub reserved: u32,
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_ethernet_state {
		pub flags: u32,
		pub reserved: [u32; 3],
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_address {
		pub family: u32,
		pub port: u32,
		pub reserved: [u32; 2],
		pub bytes: [u8; 16],
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_interface_address {
		pub family: u32,
		pub prefix: u32,
		pub reserved: [u32; 2],
		pub bytes: [u8; 16],
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_ethernet_event {
		pub timestamp_ns: u64,
		pub kind: u32,
		pub flags: u32,
		pub code: u32,
		pub driver_status: u32,
		pub reserved: [u32; 2],
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_ip_setup {
		pub kind: u32,
		pub flags: u32,
		pub local_port: u32,
		pub reserved: u32,
		pub remote: vehiqlabs_vci_address,
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_ip_packet {
		pub length: u32,
		pub flags: u32,
		pub reserved: [u32; 2],
		pub remote: vehiqlabs_vci_address,
		pub data: [u8; vehiqlabs_VCI_IP_DATA_CAPACITY],
	}

	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_ip_event {
		pub timestamp_ns: u64,
		pub kind: u32,
		pub flags: u32,
		pub code: u32,
		pub length: u32,
		pub driver_status: u32,
		pub reserved: u32,
		pub source: vehiqlabs_vci_address,
		pub data: [u8; vehiqlabs_VCI_IP_DATA_CAPACITY],
	}
}
