use crate::example_devices::{EXAMPLE_DELIVERY_LATENCY_NS, EXAMPLE_LONGEST_WAIT_NS, EXAMPLE_QUEUE_CAPACITY, EXAMPLE_TIME_RESOLUTION_NS};
use crate::{Bus, BusState, Can, Port};
use std::collections::VecDeque;
use std::sync::MutexGuard;
use std::time::Duration;
use vehiqlabs_vci::abi::{
	vehiqlabs_VCI_EVENT_FAULT, vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP, vehiqlabs_VCI_FAULT_LOST, vehiqlabs_VCI_TIME_HARDWARE, vehiqlabs_vci_can_event,
	vehiqlabs_vci_channel_info,
};
use vehiqlabs_vci::{Channel, Events, Result};

#[derive(Default)]
pub(crate) struct EventQueue {
	events: VecDeque<vehiqlabs_vci_can_event>,
	is_overrun: bool,
	is_woken: bool,
}

impl EventQueue {
	pub(crate) fn has_room(&self, count: usize) -> bool {
		self.events.len() + count <= EXAMPLE_QUEUE_CAPACITY as usize
	}

	pub(crate) fn push(&mut self, event: vehiqlabs_vci_can_event) {
		if self.has_room(1) {
			self.events.push_back(event);
		} else {
			self.is_overrun = true;
		}
	}

	pub(crate) fn take(&mut self, taken: &mut Events<'_, vehiqlabs_vci_can_event>, overrun: vehiqlabs_vci_can_event) {
		while let Some(event) = self.events.front() {
			if !taken.push(*event) {
				return;
			}
			self.events.pop_front();
		}
		if self.is_overrun && taken.push(overrun) {
			self.is_overrun = false;
		}
	}

	fn is_ready(&self) -> bool {
		!self.events.is_empty() || self.is_overrun || self.is_woken
	}
}

pub(crate) fn describe(info: &mut vehiqlabs_vci_channel_info, flags: u32) {
	info.flags = flags;
	info.time_source = vehiqlabs_VCI_TIME_HARDWARE;
	info.time_resolution_ns = EXAMPLE_TIME_RESOLUTION_NS;
	info.delivery_latency_ns = EXAMPLE_DELIVERY_LATENCY_NS;
}

impl Bus {
	pub(crate) fn lock(&self) -> MutexGuard<'_, BusState> {
		self.state.lock().unwrap()
	}
}

impl BusState {
	pub(crate) fn port(&mut self, port: usize) -> &mut Port {
		self.ports[port].as_mut().expect("an open channel has its port")
	}

	pub(crate) fn fault(&self, code: u32, driver_status: u32) -> vehiqlabs_vci_can_event {
		vehiqlabs_vci_can_event {
			timestamp_ns: self.clock_ns,
			kind: vehiqlabs_VCI_EVENT_FAULT,
			flags: vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP,
			code,
			driver_status,
			..vehiqlabs_vci_can_event::ZERO
		}
	}

	pub(crate) fn unplug(&mut self) {
		self.is_unplugged = true;
		let lost = self.fault(vehiqlabs_VCI_FAULT_LOST, 0);
		for port in self.ports.iter_mut().flatten() {
			port.queue.push(lost);
		}
	}
}

impl Channel for Can {
	fn wait(&self, timeout_ns: u64) -> Result {
		let state = self.bus.lock();
		let limit = Duration::from_nanos(timeout_ns.min(EXAMPLE_LONGEST_WAIT_NS));
		let is_waiting = |state: &mut BusState| !state.port(self.port).queue.is_ready();
		let mut state = if timeout_ns > 0 {
			self.bus.changed.wait_timeout_while(state, limit, is_waiting).unwrap().0
		} else {
			state
		};
		state.port(self.port).queue.is_woken = false;
		Ok(())
	}

	fn wake(&self) {
		self.bus.lock().port(self.port).queue.is_woken = true;
		self.bus.changed.notify_all();
	}

	fn close(self) -> Result {
		self.bus.lock().ports[self.port] = None;
		self.bus.changed.notify_all();
		Ok(())
	}
}
