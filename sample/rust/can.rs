use crate::channel::{EventQueue, describe};
use crate::example_devices::{
	EXAMPLE_CAN_HIGH_PIN, EXAMPLE_CAN_HIGHEST_RATE, EXAMPLE_CAN_LOW_PIN, EXAMPLE_CAN_LOWEST_RATE, EXAMPLE_NS_PER_SECOND, EXAMPLE_OVERRUN_STATUS,
	EXAMPLE_OWN_EVENTS_PER_FRAME,
};
use crate::{BusState, Can, Device, Port};
use std::sync::Arc;
use vehiqlabs_vci::abi::{
	vehiqlabs_VCI_BUS_CAN_HIGH_SPEED, vehiqlabs_VCI_CAN_FRAME_FLAG_FD, vehiqlabs_VCI_CAN_FRAME_FLAG_WAKE_UP, vehiqlabs_VCI_CAN_SETUP_FLAG_FD,
	vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY, vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT, vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR,
	vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO, vehiqlabs_VCI_CONNECTOR_VEHICLE, vehiqlabs_VCI_EVENT_ECHO, vehiqlabs_VCI_EVENT_FAULT,
	vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP, vehiqlabs_VCI_EVENT_FRAME, vehiqlabs_VCI_FAULT_BUS, vehiqlabs_VCI_FAULT_TRANSMISSION, vehiqlabs_vci_can_event,
	vehiqlabs_vci_can_frame, vehiqlabs_vci_can_setup, vehiqlabs_vci_can_timing, vehiqlabs_vci_channel_info,
};
use vehiqlabs_vci::{CanChannel, CanDevice, CanRetime, Error, Events, Result};

fn is_routed(setup: &vehiqlabs_vci_can_setup) -> bool {
	setup.bus == vehiqlabs_VCI_BUS_CAN_HIGH_SPEED
		&& setup.connector == vehiqlabs_VCI_CONNECTOR_VEHICLE
		&& setup.pin_high == EXAMPLE_CAN_HIGH_PIN
		&& setup.pin_low == EXAMPLE_CAN_LOW_PIN
}

fn rate_check(nominal: &vehiqlabs_vci_can_timing) -> Result {
	if (EXAMPLE_CAN_LOWEST_RATE..=EXAMPLE_CAN_HIGHEST_RATE).contains(&nominal.bit_rate) {
		Ok(())
	} else {
		Err(Error::Unsupported)
	}
}

fn setup_check(setup: &vehiqlabs_vci_can_setup) -> Result {
	if !is_routed(setup) {
		return Err(Error::Invalid);
	}
	rate_check(&setup.nominal)?;
	if setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_FD == 0 {
		Ok(())
	} else {
		Err(Error::Unsupported)
	}
}

fn frame_check(setup: &vehiqlabs_vci_can_setup, frame: &vehiqlabs_vci_can_frame) -> Result {
	if setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY != 0 || frame.flags & vehiqlabs_VCI_CAN_FRAME_FLAG_WAKE_UP != 0 {
		return Err(Error::Invalid);
	}
	if frame.flags & vehiqlabs_VCI_CAN_FRAME_FLAG_FD == 0 {
		Ok(())
	} else {
		Err(Error::Unsupported)
	}
}

impl CanDevice for Device {
	type Channel = Can;

	fn can_check(&self, setup: &vehiqlabs_vci_can_setup) -> Result {
		if self.bus.lock().is_unplugged {
			return Err(Error::Lost);
		}
		setup_check(setup)
	}

	fn can_open(&mut self, setup: &vehiqlabs_vci_can_setup, info: &mut vehiqlabs_vci_channel_info) -> Result<Can> {
		let mut state = self.bus.lock();
		if state.is_unplugged {
			return Err(Error::Lost);
		}
		setup_check(setup)?;
		if state.ports[self.port].is_some() {
			return Err(Error::Conflict);
		}
		state.ports[self.port] = Some(Port {
			setup: *setup,
			queue: EventQueue::default(),
			is_stopped: false,
		});
		describe(info, vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO);
		Ok(Can {
			bus: Arc::clone(&self.bus),
			port: self.port,
		})
	}
}

fn frame_event(clock_ns: u64, kind: u32, code: u32, frame: &vehiqlabs_vci_can_frame) -> vehiqlabs_vci_can_event {
	vehiqlabs_vci_can_event {
		timestamp_ns: clock_ns,
		kind,
		flags: vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP,
		code,
		frame: *frame,
		..vehiqlabs_vci_can_event::ZERO
	}
}

fn deliver(state: &mut BusState, port: usize, frame: &vehiqlabs_vci_can_frame) {
	let setup = state.port(port).setup;
	let bits = 64 + 8 * u64::from(frame.length);
	state.clock_ns += bits * EXAMPLE_NS_PER_SECOND / u64::from(setup.nominal.bit_rate);
	let clock_ns = state.clock_ns;
	let bus_fault = state.fault(vehiqlabs_VCI_FAULT_BUS, 0);
	let [first, second] = &mut state.ports;
	let (sender, other) = if port == 0 { (first, second) } else { (second, first) };
	let sender = sender.as_mut().expect("a sending channel has its port");
	let listener = other.as_mut().filter(|other| other.setup.nominal.bit_rate == setup.nominal.bit_rate);
	match listener {
		Some(other) if other.setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY == 0 => {
			other.queue.push(frame_event(clock_ns, vehiqlabs_VCI_EVENT_FRAME, 0, frame));
			sender.queue.push(frame_event(clock_ns, vehiqlabs_VCI_EVENT_ECHO, 0, frame));
		}
		hearing => {
			if let Some(other) = hearing {
				other.queue.push(bus_fault);
			}
			if setup.flags & (vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT | vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR) == 0 {
				sender.queue.push(bus_fault);
			}
			sender
				.queue
				.push(frame_event(clock_ns, vehiqlabs_VCI_EVENT_FAULT, vehiqlabs_VCI_FAULT_TRANSMISSION, frame));
			sender.is_stopped = setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR != 0;
		}
	}
	if let Some(frames) = state.frames_until_unplug.as_mut() {
		*frames -= 1;
		if *frames == 0 {
			state.unplug();
		}
	}
}

impl CanChannel for Can {
	fn transmit(&self, frame: &vehiqlabs_vci_can_frame, _: &mut u32) -> Result {
		let mut state = self.bus.lock();
		let port = state.port(self.port);
		frame_check(&port.setup, frame)?;
		let (is_stopped, has_room) = (port.is_stopped, port.queue.has_room(EXAMPLE_OWN_EVENTS_PER_FRAME as usize));
		if state.is_unplugged {
			return Err(Error::Lost);
		}
		if is_stopped {
			return Err(Error::Io);
		}
		if !has_room {
			return Err(Error::Busy);
		}
		deliver(&mut state, self.port, frame);
		self.bus.changed.notify_all();
		Ok(())
	}

	fn receive(&self, events: &mut Events<'_, vehiqlabs_vci_can_event>) -> Result {
		let mut state = self.bus.lock();
		let overrun = state.fault(vehiqlabs_VCI_FAULT_BUS, EXAMPLE_OVERRUN_STATUS);
		state.port(self.port).queue.take(events, overrun);
		Ok(())
	}
}

impl CanRetime for Can {
	fn set_timing(&self, nominal: &vehiqlabs_vci_can_timing, data: &vehiqlabs_vci_can_timing) -> Result {
		if *data != vehiqlabs_vci_can_timing::ZERO {
			return Err(Error::Invalid);
		}
		rate_check(nominal)?;
		let mut state = self.bus.lock();
		if state.is_unplugged {
			return Err(Error::Lost);
		}
		state.port(self.port).setup.nominal = *nominal;
		Ok(())
	}
}
