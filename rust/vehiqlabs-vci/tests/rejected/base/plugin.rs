#[allow(unused_imports)]
use vehiqlabs_vci::abi::{
	vehiqlabs_vci_can_event, vehiqlabs_vci_can_frame, vehiqlabs_vci_can_setup, vehiqlabs_vci_channel_info, vehiqlabs_vci_device_entry,
	vehiqlabs_vci_device_info, vehiqlabs_vci_ethernet_event, vehiqlabs_vci_ethernet_setup, vehiqlabs_vci_ethernet_state, vehiqlabs_vci_host,
	vehiqlabs_vci_interface_address, vehiqlabs_vci_ip_event, vehiqlabs_vci_ip_packet, vehiqlabs_vci_ip_setup, vehiqlabs_vci_j1850_event,
	vehiqlabs_vci_j1850_frame, vehiqlabs_vci_j1850_setup, vehiqlabs_vci_module_type, vehiqlabs_vci_route, vehiqlabs_vci_uart_event,
	vehiqlabs_vci_uart_pattern, vehiqlabs_vci_uart_setup,
};
#[allow(unused_imports)]
use vehiqlabs_vci::{
	CanChannel, CanDevice, Capabilities, Channel, Device, EthernetChannel, EthernetDevice, Events, Flush, Instance, IpSocket, J1850Channel, J1850Device,
	Result, UartChannel, UartDevice,
};

pub struct Plugin;

pub struct Gadget;

pub struct Line;

impl Device for Gadget {}

impl Channel for Line {
	fn wait(&self, _: u64) -> Result {
		Ok(())
	}

	fn wake(&self) {}
}

macro_rules! plugin {
	($capabilities:expr) => {
		impl Instance for Plugin {
			type Device = Gadget;

			const CAPABILITIES: Capabilities<Self> = $capabilities;

			fn open(_: &vehiqlabs_vci_host, _: &str) -> Result<Self> {
				Ok(Self)
			}

			fn module_types(&self) -> Result<Vec<vehiqlabs_vci_module_type>> {
				Ok(Vec::new())
			}

			fn module_routes(&self, _: u32) -> Result<Vec<vehiqlabs_vci_route>> {
				Ok(Vec::new())
			}

			fn devices(&self) -> Result<Vec<vehiqlabs_vci_device_entry>> {
				Ok(Vec::new())
			}

			fn device_open(&mut self, _: u64, _: &mut vehiqlabs_vci_device_info) -> Result<Gadget> {
				Ok(Gadget)
			}
		}

		vehiqlabs_vci::entry!(Plugin, rejected_entry);

		fn main() {}
	};
}

#[allow(unused_macros)]
macro_rules! can_group {
	() => {
		impl CanDevice for Gadget {
			type Channel = Line;

			fn can_check(&self, _: &vehiqlabs_vci_can_setup) -> Result {
				Ok(())
			}

			fn can_open(&mut self, _: &vehiqlabs_vci_can_setup, _: &mut vehiqlabs_vci_channel_info) -> Result<Line> {
				Ok(Line)
			}
		}

		impl CanChannel for Line {
			fn transmit(&self, _: &vehiqlabs_vci_can_frame, _: &mut u32) -> Result {
				Ok(())
			}

			fn receive(&self, _: &mut Events<'_, vehiqlabs_vci_can_event>) -> Result {
				Ok(())
			}
		}
	};
}

#[allow(unused_macros)]
macro_rules! uart_group {
	() => {
		impl UartDevice for Gadget {
			type Channel = Line;

			fn uart_check(&self, _: &vehiqlabs_vci_uart_setup) -> Result {
				Ok(())
			}

			fn uart_open(&mut self, _: &vehiqlabs_vci_uart_setup, _: &mut vehiqlabs_vci_channel_info) -> Result<Line> {
				Ok(Line)
			}
		}

		impl UartChannel for Line {
			fn send(&self, _: &vehiqlabs_vci_uart_pattern, _: &mut u32) -> Result {
				Ok(())
			}

			fn receive(&self, _: &mut Events<'_, vehiqlabs_vci_uart_event>) -> Result {
				Ok(())
			}
		}
	};
}

#[allow(unused_macros)]
macro_rules! j1850_group {
	() => {
		impl J1850Device for Gadget {
			type Channel = Line;

			fn j1850_check(&self, _: &vehiqlabs_vci_j1850_setup) -> Result {
				Ok(())
			}

			fn j1850_open(&mut self, _: &vehiqlabs_vci_j1850_setup, _: &mut vehiqlabs_vci_channel_info) -> Result<Line> {
				Ok(Line)
			}
		}

		impl J1850Channel for Line {
			fn transmit(&self, _: &vehiqlabs_vci_j1850_frame, _: &mut u32) -> Result {
				Ok(())
			}

			fn receive(&self, _: &mut Events<'_, vehiqlabs_vci_j1850_event>) -> Result {
				Ok(())
			}
		}
	};
}

#[allow(unused_macros)]
macro_rules! ethernet_group {
	() => {
		pub struct Socket;

		impl Channel for Socket {
			fn wait(&self, _: u64) -> Result {
				Ok(())
			}

			fn wake(&self) {}
		}

		impl IpSocket for Socket {
			fn send(&self, _: &vehiqlabs_vci_ip_packet, _: &mut u32) -> Result {
				Ok(())
			}

			fn receive(&self, _: &mut Events<'_, vehiqlabs_vci_ip_event>) -> Result {
				Ok(())
			}
		}

		impl EthernetDevice for Gadget {
			type Channel = Line;

			fn ethernet_open(&mut self, _: &vehiqlabs_vci_ethernet_setup, _: &mut vehiqlabs_vci_channel_info) -> Result<Line> {
				Ok(Line)
			}
		}

		impl EthernetChannel for Line {
			type Socket = Socket;

			fn state(&self) -> Result<vehiqlabs_vci_ethernet_state> {
				Ok(vehiqlabs_vci_ethernet_state::ZERO)
			}

			fn receive(&self, _: &mut Events<'_, vehiqlabs_vci_ethernet_event>) -> Result {
				Ok(())
			}

			fn addresses(&self) -> Result<Vec<vehiqlabs_vci_interface_address>> {
				Ok(Vec::new())
			}

			fn ip_open(&self, _: &vehiqlabs_vci_ip_setup, _: &mut vehiqlabs_vci_channel_info) -> Result<Socket> {
				Ok(Socket)
			}
		}
	};
}

#[allow(unused_macros)]
macro_rules! line_flushes {
	() => {
		impl Flush for Line {
			fn flush(&self) -> Result {
				Ok(())
			}
		}
	};
}
