use crate::abi::{
	vehiqlabs_VCI_ABI_COMPATIBLE, vehiqlabs_VCI_ABI_MAJOR, vehiqlabs_VCI_ABI_MINOR, vehiqlabs_VCI_INVALID, vehiqlabs_VCI_UNSUPPORTED, vehiqlabs_vci_host,
	vehiqlabs_vci_instance, vehiqlabs_vci_table,
};
use crate::boundary::{guarded, handle_of};
use crate::channel::{channel_close, channel_wait, channel_wake};
use crate::error::{Error, Result};
use crate::instance::{Instance, close, device_close, device_open, devices, module_routes, module_types};
use core::mem::offset_of;
use core::ptr;

#[expect(clippy::cast_possible_truncation)]
const TABLE_SIZE: u32 = size_of::<vehiqlabs_vci_table>() as u32;

unsafe fn declared_size<T>(record: *const T) -> Option<usize> {
	unsafe { record.cast::<u32>().as_ref() }.map(|size| *size as usize)
}

unsafe fn host_of(host: *const vehiqlabs_vci_host, size: usize) -> vehiqlabs_vci_host {
	let mut copy = vehiqlabs_vci_host::ZERO;
	let known = size.min(size_of::<vehiqlabs_vci_host>());
	unsafe { ptr::copy_nonoverlapping(host.cast::<u8>(), ptr::from_mut(&mut copy).cast::<u8>(), known) };
	copy
}

unsafe fn give_table(table: *mut vehiqlabs_vci_table, own: &vehiqlabs_vci_table, room: usize) {
	let written = room.min(size_of::<vehiqlabs_vci_table>());
	unsafe { ptr::copy_nonoverlapping(ptr::from_ref(own).cast::<u8>(), table.cast::<u8>(), written) };
	unsafe { table.cast::<u32>().write(own.size) };
}

fn config_of(bytes: &[u8]) -> Result<&str> {
	let end = bytes.iter().position(|byte| *byte == 0).ok_or(Error::Invalid)?;
	if bytes[end..].iter().any(|byte| *byte != 0) {
		return Err(Error::Invalid);
	}
	core::str::from_utf8(&bytes[..end]).or(Err(Error::Invalid))
}

fn table_of<I: Instance>(declared: &vehiqlabs_vci_table, capabilities: u64, instance: I) -> vehiqlabs_vci_table {
	vehiqlabs_vci_table {
		size: TABLE_SIZE,
		abi_major: vehiqlabs_VCI_ABI_MAJOR,
		abi_minor: vehiqlabs_VCI_ABI_MINOR,
		capabilities,
		instance: handle_of::<vehiqlabs_vci_instance, I>(instance),
		close: Some(close::<I>),
		module_types: Some(module_types::<I>),
		module_routes: Some(module_routes::<I>),
		devices: Some(devices::<I>),
		device_open: Some(device_open::<I>),
		device_close: Some(device_close::<I>),
		channel_close: Some(channel_close),
		channel_wait: Some(channel_wait),
		channel_wake: Some(channel_wake),
		..*declared
	}
}

/// The entry of a plug-in with the instance `I`, which [`entry!`](crate::entry) exports.
///
/// # Safety
///
/// `host` and `table` are null or point to the host record and the table of a host that keeps the contract of the interface.
#[doc(hidden)]
pub unsafe fn enter<I: Instance>(host: *const vehiqlabs_vci_host, table: *mut vehiqlabs_vci_table) -> i32 {
	let declared = const { I::CAPABILITIES.checked() };
	let (Some(host_size), Some(room)) = (unsafe { declared_size(host) }, unsafe { declared_size(table) }) else {
		return vehiqlabs_VCI_INVALID;
	};
	if host_size < offset_of!(vehiqlabs_vci_host, reserved) || room < offset_of!(vehiqlabs_vci_table, close) {
		return vehiqlabs_VCI_INVALID;
	}
	let host = unsafe { host_of(host, host_size) };
	if !vehiqlabs_VCI_ABI_COMPATIBLE(host.abi_major, host.abi_minor) {
		return vehiqlabs_VCI_UNSUPPORTED;
	}
	let config = host.config.map(|character| character.to_ne_bytes()[0]);
	guarded(|| {
		let instance = I::open(&host, config_of(&config)?)?;
		let own = table_of(&declared.table(), declared.bits(), instance);
		unsafe { give_table(table, &own, room) };
		Ok(())
	})
}

/// Exports the entry of the plug-in whose instance is `$instance`: `vehiqlabs_vci_entry`, or with the feature `static` the name `$static_name`.
#[cfg(not(feature = "static"))]
#[macro_export]
macro_rules! entry {
	($instance:ty, $static_name:ident) => {
		const _: $crate::Capabilities<$instance> = <$instance as $crate::Instance>::CAPABILITIES.checked();

		#[allow(unsafe_code)]
		#[unsafe(no_mangle)]
		pub unsafe extern "system" fn vehiqlabs_vci_entry(
			host: *const $crate::abi::vehiqlabs_vci_host,
			table: *mut $crate::abi::vehiqlabs_vci_table,
		) -> i32 {
			unsafe { $crate::enter::<$instance>(host, table) }
		}
	};
}

/// Exports the entry of the plug-in whose instance is `$instance`: `vehiqlabs_vci_entry`, or with the feature `static` the name `$static_name`.
#[cfg(feature = "static")]
#[macro_export]
macro_rules! entry {
	($instance:ty, $static_name:ident) => {
		const _: $crate::Capabilities<$instance> = <$instance as $crate::Instance>::CAPABILITIES.checked();

		#[allow(unsafe_code)]
		#[unsafe(no_mangle)]
		pub unsafe extern "system" fn $static_name(host: *const $crate::abi::vehiqlabs_vci_host, table: *mut $crate::abi::vehiqlabs_vci_table) -> i32 {
			unsafe { $crate::enter::<$instance>(host, table) }
		}
	};
}
