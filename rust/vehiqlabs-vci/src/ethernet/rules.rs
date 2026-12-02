use crate::abi::{
	vehiqlabs_VCI_ETHERNET_SETUP_FLAG_ACTIVATE, vehiqlabs_VCI_IP_DATA_CAPACITY, vehiqlabs_VCI_IP_FAMILY_IPV4, vehiqlabs_VCI_IP_FAMILY_IPV6,
	vehiqlabs_VCI_IP_SETUP_FLAG_BROADCAST, vehiqlabs_VCI_IP_SOCKET_DATAGRAM, vehiqlabs_VCI_IP_SOCKET_STREAM, vehiqlabs_vci_ethernet_setup,
	vehiqlabs_vci_ip_packet, vehiqlabs_vci_ip_setup,
};
use crate::error::{Error, Result, valid};
use crate::rules::{is_connector, is_zero};

pub(crate) fn setup(setup: &vehiqlabs_vci_ethernet_setup) -> Result {
	valid(setup.flags & !vehiqlabs_VCI_ETHERNET_SETUP_FLAG_ACTIVATE == 0 && is_connector(setup.connector) && setup.reserved == 0)
}

pub(crate) const fn activation(is_active: u32) -> Result<bool> {
	match is_active {
		0 => Ok(false),
		1 => Ok(true),
		_ => Err(Error::Invalid),
	}
}

const fn is_family(family: u32, has_remote: bool) -> bool {
	family == vehiqlabs_VCI_IP_FAMILY_IPV4 || family == vehiqlabs_VCI_IP_FAMILY_IPV6 || (!has_remote && family == 0)
}

pub(crate) fn ip_setup(setup: &vehiqlabs_vci_ip_setup) -> Result {
	valid(
		is_family(setup.remote.family, setup.kind == vehiqlabs_VCI_IP_SOCKET_STREAM)
			&& (setup.kind == vehiqlabs_VCI_IP_SOCKET_DATAGRAM || setup.kind == vehiqlabs_VCI_IP_SOCKET_STREAM)
			&& setup.flags & !vehiqlabs_VCI_IP_SETUP_FLAG_BROADCAST == 0
			&& setup.reserved == 0
			&& is_zero(&setup.remote.reserved),
	)
}

pub(crate) fn packet(packet: &vehiqlabs_vci_ip_packet, is_datagram: bool) -> Result {
	let length = packet.length as usize;
	valid(
		is_family(packet.remote.family, is_datagram)
			&& length <= vehiqlabs_VCI_IP_DATA_CAPACITY
			&& packet.flags == 0
			&& is_zero(&packet.reserved)
			&& is_zero(&packet.remote.reserved)
			&& is_zero(&packet.data[length..]),
	)
}
