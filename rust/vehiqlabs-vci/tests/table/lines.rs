use crate::plugin::{CLOSED, DROPPED, Gadget, PIN_REFUSED, count, described};
use vehiqlabs_vci::abi::{
	vehiqlabs_VCI_ETHERNET_STATE_FLAG_LINK_UP, vehiqlabs_VCI_EVENT_FRAME, vehiqlabs_vci_can_event, vehiqlabs_vci_can_frame, vehiqlabs_vci_can_id,
	vehiqlabs_vci_can_setup, vehiqlabs_vci_can_timing, vehiqlabs_vci_channel_info, vehiqlabs_vci_ethernet_event, vehiqlabs_vci_ethernet_setup,
	vehiqlabs_vci_ethernet_state, vehiqlabs_vci_interface_address, vehiqlabs_vci_ip_event, vehiqlabs_vci_ip_packet, vehiqlabs_vci_ip_setup,
	vehiqlabs_vci_j1850_event, vehiqlabs_vci_j1850_frame, vehiqlabs_vci_j1850_setup, vehiqlabs_vci_uart_event, vehiqlabs_vci_uart_pattern,
	vehiqlabs_vci_uart_setup,
};
use vehiqlabs_vci::{
	CanChannel, CanDevice, CanFilter, CanRetime, CanRunning, Channel, Error, EthernetActivation, EthernetChannel, EthernetDevice, Events, Flush, IpSocket,
	J1850Channel, J1850Device, J1850Retime, Result, UartChannel, UartDevice, UartRetime,
};

pub const TIMEOUT_FAILS: u64 = 1;
pub const TIMEOUT_PANICS: u64 = 2;
pub const STATUS: u32 = 7;

pub struct Line {
	pub is_failing: bool,
}

impl Drop for Line {
	fn drop(&mut self) {
		count(&DROPPED);
	}
}

fn waited(timeout_ns: u64) -> Result {
	match timeout_ns {
		TIMEOUT_FAILS => Err(Error::Io),
		TIMEOUT_PANICS => panic!("the wait panics"),
		_ => Ok(()),
	}
}

fn sent(driver_status: &mut u32) {
	*driver_status = STATUS;
}

fn fill<T: Copy>(events: &mut Events<'_, T>, event: T) {
	while events.push(event) {}
}

impl Channel for Line {
	fn wait(&self, timeout_ns: u64) -> Result {
		waited(timeout_ns)
	}

	fn wake(&self) {
		panic!("the wake panics");
	}

	fn close(self) -> Result {
		count(&CLOSED);
		Ok(())
	}
}

impl Flush for Line {
	fn flush(&self) -> Result {
		Err(Error::Busy)
	}
}

impl CanDevice for Gadget {
	type Channel = Line;

	fn can_check(&self, _: &vehiqlabs_vci_can_setup) -> Result {
		Err(Error::Unsupported)
	}

	fn can_open(&mut self, setup: &vehiqlabs_vci_can_setup, info: &mut vehiqlabs_vci_channel_info) -> Result<Line> {
		if setup.pin_high == PIN_REFUSED {
			return Err(Error::Conflict);
		}
		Ok(described(info, self.key))
	}
}

impl CanRunning for Gadget {
	fn can_running(&self, setup: &mut vehiqlabs_vci_can_setup) -> Result {
		setup.nominal.bit_rate = 500_000;
		if setup.pin_high == 6 { Ok(()) } else { Err(Error::Io) }
	}
}

impl CanChannel for Line {
	fn transmit(&self, _: &vehiqlabs_vci_can_frame, driver_status: &mut u32) -> Result {
		sent(driver_status);
		Ok(())
	}

	fn receive(&self, events: &mut Events<'_, vehiqlabs_vci_can_event>) -> Result {
		if self.is_failing {
			return Err(Error::Io);
		}
		fill(
			events,
			vehiqlabs_vci_can_event {
				kind: vehiqlabs_VCI_EVENT_FRAME,
				..vehiqlabs_vci_can_event::ZERO
			},
		);
		Ok(())
	}
}

impl CanFilter for Line {
	fn accept(&self, ids: &[vehiqlabs_vci_can_id]) -> Result {
		if ids.is_empty() { Err(Error::Conflict) } else { Ok(()) }
	}
}

impl CanRetime for Line {
	fn set_timing(&self, _: &vehiqlabs_vci_can_timing, _: &vehiqlabs_vci_can_timing) -> Result {
		Ok(())
	}
}

impl UartDevice for Gadget {
	type Channel = Line;

	fn uart_check(&self, _: &vehiqlabs_vci_uart_setup) -> Result {
		Ok(())
	}

	fn uart_open(&mut self, _: &vehiqlabs_vci_uart_setup, info: &mut vehiqlabs_vci_channel_info) -> Result<Line> {
		Ok(described(info, self.key))
	}
}

impl UartChannel for Line {
	fn send(&self, _: &vehiqlabs_vci_uart_pattern, driver_status: &mut u32) -> Result {
		sent(driver_status);
		Ok(())
	}

	fn receive(&self, events: &mut Events<'_, vehiqlabs_vci_uart_event>) -> Result {
		fill(events, vehiqlabs_vci_uart_event::ZERO);
		Ok(())
	}
}

impl UartRetime for Line {
	fn set_baud_rate(&self, _: u32) -> Result {
		Ok(())
	}
}

impl J1850Device for Gadget {
	type Channel = Line;

	fn j1850_check(&self, _: &vehiqlabs_vci_j1850_setup) -> Result {
		Err(Error::Lost)
	}

	fn j1850_open(&mut self, _: &vehiqlabs_vci_j1850_setup, info: &mut vehiqlabs_vci_channel_info) -> Result<Line> {
		Ok(described(info, self.key))
	}
}

impl J1850Channel for Line {
	fn transmit(&self, _: &vehiqlabs_vci_j1850_frame, driver_status: &mut u32) -> Result {
		sent(driver_status);
		Ok(())
	}

	fn receive(&self, events: &mut Events<'_, vehiqlabs_vci_j1850_event>) -> Result {
		fill(events, vehiqlabs_vci_j1850_event::ZERO);
		Ok(())
	}
}

impl J1850Retime for Line {
	fn set_bit_rate(&self, _: u32) -> Result {
		Ok(())
	}
}

impl EthernetDevice for Gadget {
	type Channel = Line;

	fn ethernet_open(&mut self, _: &vehiqlabs_vci_ethernet_setup, info: &mut vehiqlabs_vci_channel_info) -> Result<Line> {
		Ok(described(info, self.key))
	}
}

impl EthernetChannel for Line {
	type Socket = Socket;

	fn state(&self) -> Result<vehiqlabs_vci_ethernet_state> {
		Ok(vehiqlabs_vci_ethernet_state {
			flags: vehiqlabs_VCI_ETHERNET_STATE_FLAG_LINK_UP,
			..vehiqlabs_vci_ethernet_state::ZERO
		})
	}

	fn receive(&self, events: &mut Events<'_, vehiqlabs_vci_ethernet_event>) -> Result {
		fill(events, vehiqlabs_vci_ethernet_event::ZERO);
		Ok(())
	}

	fn addresses(&self) -> Result<Vec<vehiqlabs_vci_interface_address>> {
		if self.is_failing {
			return Err(Error::Io);
		}
		Ok(vec![vehiqlabs_vci_interface_address::ZERO; 2])
	}

	fn ip_open(&self, _: &vehiqlabs_vci_ip_setup, _: &mut vehiqlabs_vci_channel_info) -> Result<Socket> {
		Ok(Socket)
	}
}

impl EthernetActivation for Line {
	fn set_activation(&self, is_active: bool) -> Result {
		if is_active { Ok(()) } else { Err(Error::Io) }
	}
}

pub struct Socket;

impl Channel for Socket {
	fn wait(&self, timeout_ns: u64) -> Result {
		waited(timeout_ns)
	}

	fn wake(&self) {}
}

impl Flush for Socket {
	fn flush(&self) -> Result {
		Ok(())
	}
}

impl IpSocket for Socket {
	fn send(&self, _: &vehiqlabs_vci_ip_packet, driver_status: &mut u32) -> Result {
		sent(driver_status);
		Ok(())
	}

	fn receive(&self, events: &mut Events<'_, vehiqlabs_vci_ip_event>) -> Result {
		fill(events, vehiqlabs_vci_ip_event::ZERO);
		Ok(())
	}
}
