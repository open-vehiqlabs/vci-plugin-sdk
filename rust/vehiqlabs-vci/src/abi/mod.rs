//! The interface of `vehiqlabs_vci.h` under its C names: records, values, handles and the table.

#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]

#[macro_use]
mod record;

mod base;
mod can;
mod core_records;
mod ethernet;
mod j1850;
#[cfg(test)]
mod layout;
mod uart;

pub use base::*;
pub use can::*;
pub use core_records::*;
pub use ethernet::*;
pub use j1850::*;
pub use uart::*;

use core::ffi::c_char;

#[repr(C)]
pub struct vehiqlabs_vci_instance {
	opaque: [u8; 0],
}

#[repr(C)]
pub struct vehiqlabs_vci_device {
	opaque: [u8; 0],
}

#[repr(C)]
pub struct vehiqlabs_vci_channel {
	opaque: [u8; 0],
}

constants! {
	pub const vehiqlabs_VCI_CONFIG_SIZE: usize = 4096;

	pub const vehiqlabs_VCI_IGNITION_OFF: u32 = 0;
	pub const vehiqlabs_VCI_IGNITION_ON: u32 = 1;

	pub const vehiqlabs_VCI_PROGRAMMING_OFF: u32 = 0;
	pub const vehiqlabs_VCI_PROGRAMMING_VOLTAGE: u32 = 1;
	pub const vehiqlabs_VCI_PROGRAMMING_GROUND: u32 = 2;

	pub const vehiqlabs_VCI_WAIT_FOREVER: u64 = u64::MAX;
}

aliases! {
	pub type vehiqlabs_vci_entry_function = unsafe extern "system" fn(host: *const vehiqlabs_vci_host, table: *mut vehiqlabs_vci_table) -> i32;
}

records! {
	#[derive(Clone, Copy, Debug, PartialEq, Eq)]
	pub struct vehiqlabs_vci_host {
		pub size: u32,
		pub abi_major: u16,
		pub abi_minor: u16,
		pub revisions: [u16; vehiqlabs_VCI_GROUP_CAPACITY],
		pub reserved: [u32; 2],
		pub config: [c_char; vehiqlabs_VCI_CONFIG_SIZE],
	}

	#[derive(Clone, Copy, Debug)]
	pub struct vehiqlabs_vci_table {
		pub size: u32,
		pub abi_major: u16,
		pub abi_minor: u16,
		pub capabilities: u64,
		pub revisions: [u16; vehiqlabs_VCI_GROUP_CAPACITY],
		pub instance: *mut vehiqlabs_vci_instance,

		pub close: Option<unsafe extern "system" fn(instance: *mut vehiqlabs_vci_instance) -> i32>,
		pub module_types: Option<unsafe extern "system" fn(instance: *mut vehiqlabs_vci_instance, types: *mut vehiqlabs_vci_module_type, capacity: u32, count: *mut u32) -> i32>,
		pub module_routes: Option<unsafe extern "system" fn(instance: *mut vehiqlabs_vci_instance, type_index: u32, routes: *mut vehiqlabs_vci_route, capacity: u32, count: *mut u32) -> i32>,
		pub devices: Option<unsafe extern "system" fn(instance: *mut vehiqlabs_vci_instance, entries: *mut vehiqlabs_vci_device_entry, capacity: u32, count: *mut u32) -> i32>,
		pub device_open: Option<unsafe extern "system" fn(instance: *mut vehiqlabs_vci_instance, key: u64, device: *mut *mut vehiqlabs_vci_device, info: *mut vehiqlabs_vci_device_info) -> i32>,

		pub device_close: Option<unsafe extern "system" fn(device: *mut vehiqlabs_vci_device) -> i32>,
		pub device_reset: Option<unsafe extern "system" fn(device: *mut vehiqlabs_vci_device) -> i32>,
		pub battery_voltage: Option<unsafe extern "system" fn(device: *mut vehiqlabs_vci_device, millivolts: *mut u32) -> i32>,
		pub set_programming_voltage: Option<unsafe extern "system" fn(device: *mut vehiqlabs_vci_device, pin: u32, mode: u32, millivolts: u32) -> i32>,
		pub programming_voltage: Option<unsafe extern "system" fn(device: *mut vehiqlabs_vci_device, millivolts: *mut u32) -> i32>,
		pub ignition_state: Option<unsafe extern "system" fn(device: *mut vehiqlabs_vci_device, pin: u32, state: *mut u32) -> i32>,
		pub device_identity: Option<unsafe extern "system" fn(device: *mut vehiqlabs_vci_device, identity: *mut vehiqlabs_vci_device_identity) -> i32>,
		pub device_sign: Option<unsafe extern "system" fn(device: *mut vehiqlabs_vci_device, challenge: *const vehiqlabs_vci_challenge, signature: *mut vehiqlabs_vci_signature) -> i32>,

		pub channel_close: Option<unsafe extern "system" fn(channel: *mut vehiqlabs_vci_channel) -> i32>,
		pub channel_wait: Option<unsafe extern "system" fn(channel: *mut vehiqlabs_vci_channel, timeout_ns: u64) -> i32>,
		pub channel_wake: Option<unsafe extern "system" fn(channel: *mut vehiqlabs_vci_channel)>,
		pub channel_flush: Option<unsafe extern "system" fn(channel: *mut vehiqlabs_vci_channel) -> i32>,

		pub can_running: Option<unsafe extern "system" fn(device: *mut vehiqlabs_vci_device, setup: *mut vehiqlabs_vci_can_setup) -> i32>,
		pub can_check: Option<unsafe extern "system" fn(device: *mut vehiqlabs_vci_device, setup: *const vehiqlabs_vci_can_setup) -> i32>,
		pub can_open: Option<unsafe extern "system" fn(device: *mut vehiqlabs_vci_device, setup: *const vehiqlabs_vci_can_setup, channel: *mut *mut vehiqlabs_vci_channel, info: *mut vehiqlabs_vci_channel_info) -> i32>,
		pub can_transmit: Option<unsafe extern "system" fn(channel: *mut vehiqlabs_vci_channel, frame: *const vehiqlabs_vci_can_frame, driver_status: *mut u32) -> i32>,
		pub can_receive: Option<unsafe extern "system" fn(channel: *mut vehiqlabs_vci_channel, events: *mut vehiqlabs_vci_can_event, capacity: u32, count: *mut u32) -> i32>,
		pub can_accept: Option<unsafe extern "system" fn(channel: *mut vehiqlabs_vci_channel, ids: *const vehiqlabs_vci_can_id, count: u32) -> i32>,
		pub can_set_timing: Option<unsafe extern "system" fn(channel: *mut vehiqlabs_vci_channel, nominal: *const vehiqlabs_vci_can_timing, data: *const vehiqlabs_vci_can_timing) -> i32>,

		pub uart_check: Option<unsafe extern "system" fn(device: *mut vehiqlabs_vci_device, setup: *const vehiqlabs_vci_uart_setup) -> i32>,
		pub uart_open: Option<unsafe extern "system" fn(device: *mut vehiqlabs_vci_device, setup: *const vehiqlabs_vci_uart_setup, channel: *mut *mut vehiqlabs_vci_channel, info: *mut vehiqlabs_vci_channel_info) -> i32>,
		pub uart_send: Option<unsafe extern "system" fn(channel: *mut vehiqlabs_vci_channel, pattern: *const vehiqlabs_vci_uart_pattern, driver_status: *mut u32) -> i32>,
		pub uart_receive: Option<unsafe extern "system" fn(channel: *mut vehiqlabs_vci_channel, events: *mut vehiqlabs_vci_uart_event, capacity: u32, count: *mut u32) -> i32>,
		pub uart_set_baud_rate: Option<unsafe extern "system" fn(channel: *mut vehiqlabs_vci_channel, baud_rate: u32) -> i32>,

		pub j1850_check: Option<unsafe extern "system" fn(device: *mut vehiqlabs_vci_device, setup: *const vehiqlabs_vci_j1850_setup) -> i32>,
		pub j1850_open: Option<unsafe extern "system" fn(device: *mut vehiqlabs_vci_device, setup: *const vehiqlabs_vci_j1850_setup, channel: *mut *mut vehiqlabs_vci_channel, info: *mut vehiqlabs_vci_channel_info) -> i32>,
		pub j1850_transmit: Option<unsafe extern "system" fn(channel: *mut vehiqlabs_vci_channel, frame: *const vehiqlabs_vci_j1850_frame, driver_status: *mut u32) -> i32>,
		pub j1850_receive: Option<unsafe extern "system" fn(channel: *mut vehiqlabs_vci_channel, events: *mut vehiqlabs_vci_j1850_event, capacity: u32, count: *mut u32) -> i32>,
		pub j1850_set_bit_rate: Option<unsafe extern "system" fn(channel: *mut vehiqlabs_vci_channel, bit_rate: u32) -> i32>,

		pub ethernet_open: Option<unsafe extern "system" fn(device: *mut vehiqlabs_vci_device, setup: *const vehiqlabs_vci_ethernet_setup, channel: *mut *mut vehiqlabs_vci_channel, info: *mut vehiqlabs_vci_channel_info) -> i32>,
		pub ethernet_state: Option<unsafe extern "system" fn(channel: *mut vehiqlabs_vci_channel, state: *mut vehiqlabs_vci_ethernet_state) -> i32>,
		pub ethernet_receive: Option<unsafe extern "system" fn(channel: *mut vehiqlabs_vci_channel, events: *mut vehiqlabs_vci_ethernet_event, capacity: u32, count: *mut u32) -> i32>,
		pub ethernet_addresses: Option<unsafe extern "system" fn(channel: *mut vehiqlabs_vci_channel, addresses: *mut vehiqlabs_vci_interface_address, capacity: u32, count: *mut u32) -> i32>,
		pub set_ethernet_activation: Option<unsafe extern "system" fn(channel: *mut vehiqlabs_vci_channel, is_active: u32) -> i32>,

		pub ip_open: Option<unsafe extern "system" fn(ethernet: *mut vehiqlabs_vci_channel, setup: *const vehiqlabs_vci_ip_setup, socket: *mut *mut vehiqlabs_vci_channel, info: *mut vehiqlabs_vci_channel_info) -> i32>,
		pub ip_send: Option<unsafe extern "system" fn(socket: *mut vehiqlabs_vci_channel, packet: *const vehiqlabs_vci_ip_packet, driver_status: *mut u32) -> i32>,
		pub ip_receive: Option<unsafe extern "system" fn(socket: *mut vehiqlabs_vci_channel, events: *mut vehiqlabs_vci_ip_event, capacity: u32, count: *mut u32) -> i32>,
	}
}
