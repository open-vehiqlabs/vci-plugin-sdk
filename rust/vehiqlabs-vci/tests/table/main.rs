mod bare;
mod channels;
mod declarations;
mod devices;
mod lines;
mod nulls;
mod opened;
mod plugin;
mod records;
mod refusals;
mod refusals_buses;

use core::mem::offset_of;
use core::ptr;
use plugin::{CLOSED, DROPPED, Full, Plain};
use vehiqlabs_vci::abi::{
	vehiqlabs_VCI_ABI_MAJOR, vehiqlabs_VCI_ABI_MINOR, vehiqlabs_VCI_CAP_FLUSH, vehiqlabs_VCI_GROUP_CAN, vehiqlabs_VCI_GROUP_ETHERNET,
	vehiqlabs_VCI_IN_USE, vehiqlabs_VCI_INVALID, vehiqlabs_VCI_IO, vehiqlabs_VCI_OK, vehiqlabs_VCI_REVISION_CAN, vehiqlabs_VCI_REVISION_ETHERNET,
	vehiqlabs_VCI_UNSUPPORTED, vehiqlabs_vci_device, vehiqlabs_vci_device_info, vehiqlabs_vci_host, vehiqlabs_vci_table,
};
use vehiqlabs_vci::{Capabilities, Error, Instance, Text};

#[must_use]
fn host_of(config: &str) -> vehiqlabs_vci_host {
	let mut host = vehiqlabs_vci_host::ZERO;
	host.size = u32::try_from(size_of::<vehiqlabs_vci_host>()).unwrap();
	host.abi_major = vehiqlabs_VCI_ABI_MAJOR;
	host.abi_minor = vehiqlabs_VCI_ABI_MINOR;
	for (target, byte) in host.config.iter_mut().zip(config.bytes()) {
		*target = core::ffi::c_char::from_ne_bytes([byte]);
	}
	host
}

#[must_use]
fn room() -> vehiqlabs_vci_table {
	vehiqlabs_vci_table {
		size: u32::try_from(size_of::<vehiqlabs_vci_table>()).unwrap(),
		..vehiqlabs_vci_table::ZERO
	}
}

#[must_use]
fn entered<I: Instance>(host: &vehiqlabs_vci_host) -> (i32, vehiqlabs_vci_table) {
	let mut table = room();
	let answer = unsafe { vehiqlabs_vci::enter::<I>(host, &raw mut table) };
	(answer, table)
}

#[must_use]
fn opened<I: Instance>() -> vehiqlabs_vci_table {
	let (answer, table) = entered::<I>(&host_of(""));
	assert_eq!(answer, vehiqlabs_VCI_OK);
	table
}

#[must_use]
fn open_device(table: &vehiqlabs_vci_table, key: u64) -> *mut vehiqlabs_vci_device {
	let mut device = ptr::null_mut();
	let mut info = vehiqlabs_vci_device_info::ZERO;
	assert_eq!(
		unsafe { table.device_open.unwrap()(table.instance, key, &raw mut device, &raw mut info) },
		vehiqlabs_VCI_OK
	);
	device
}

fn text_of(field: &[core::ffi::c_char]) -> String {
	field
		.iter()
		.map(|character| character.to_ne_bytes()[0])
		.take_while(|byte| *byte != 0)
		.map(char::from)
		.collect()
}

fn close(table: &vehiqlabs_vci_table) {
	assert_eq!(unsafe { table.close.unwrap()(table.instance) }, vehiqlabs_VCI_OK);
}

#[test]
fn the_table_has_the_version_capabilities_revisions_and_functions_declared() {
	let table = opened::<Full>();
	assert_eq!(
		(table.size as usize, table.abi_major, table.abi_minor),
		(size_of::<vehiqlabs_vci_table>(), vehiqlabs_VCI_ABI_MAJOR, vehiqlabs_VCI_ABI_MINOR)
	);
	assert_eq!(table.capabilities, Full::CAPABILITIES.bits());
	assert_eq!(table.revisions[vehiqlabs_VCI_GROUP_CAN], vehiqlabs_VCI_REVISION_CAN);
	assert_eq!(table.revisions[vehiqlabs_VCI_GROUP_ETHERNET], vehiqlabs_VCI_REVISION_ETHERNET);
	assert_eq!(table.revisions[vehiqlabs_VCI_GROUP_ETHERNET + 1], 0);
	assert!(table.device_reset.is_some() && table.channel_flush.is_some() && table.can_accept.is_some() && table.set_ethernet_activation.is_some());
	close(&table);
	let plain = opened::<Plain>();
	assert_eq!(plain.capabilities & vehiqlabs_VCI_CAP_FLUSH, 0);
	assert!(plain.device_reset.is_none() && plain.channel_flush.is_none() && plain.can_accept.is_none() && plain.ip_open.is_some());
	close(&plain);
	assert_eq!(Capabilities::<Full>::default().bits(), 0);
}

#[test]
fn the_entry_refuses_what_the_contract_refuses_and_writes_nothing() {
	let host = host_of("");
	let mut table = room();
	assert_eq!(unsafe { vehiqlabs_vci::enter::<Full>(ptr::null(), &raw mut table) }, vehiqlabs_VCI_INVALID);
	assert_eq!(unsafe { vehiqlabs_vci::enter::<Full>(&raw const host, ptr::null_mut()) }, vehiqlabs_VCI_INVALID);
	table.size = u32::try_from(offset_of!(vehiqlabs_vci_table, close)).unwrap() - 1;
	assert_eq!(unsafe { vehiqlabs_vci::enter::<Full>(&raw const host, &raw mut table) }, vehiqlabs_VCI_INVALID);
	let mut short = host;
	short.size = u32::try_from(offset_of!(vehiqlabs_vci_host, reserved)).unwrap() - 1;
	assert_eq!(entered::<Full>(&short).0, vehiqlabs_VCI_INVALID);
	let mut other = host;
	other.abi_major += 1;
	assert_eq!(entered::<Full>(&other).0, vehiqlabs_VCI_UNSUPPORTED);
	other = host;
	other.abi_minor += 1;
	assert_eq!(entered::<Full>(&other).0, vehiqlabs_VCI_UNSUPPORTED);
	let mut unended = host;
	unended.config.fill(0x41);
	assert_eq!(entered::<Full>(&unended).0, vehiqlabs_VCI_INVALID);
	let mut trailing = host;
	trailing.config[10] = 0x41;
	assert_eq!(entered::<Full>(&trailing).0, vehiqlabs_VCI_INVALID);
	let mut no_utf8 = host;
	no_utf8.config[0] = core::ffi::c_char::from_ne_bytes([0xFF]);
	assert_eq!(entered::<Full>(&no_utf8).0, vehiqlabs_VCI_INVALID);
	let (refused, untouched) = entered::<Full>(&host_of("refuse"));
	assert_eq!(
		(refused, untouched.close.is_none(), untouched.instance.is_null()),
		(vehiqlabs_VCI_IN_USE, true, true)
	);
	assert_eq!(entered::<Full>(&host_of("exploding")).0, vehiqlabs_VCI_IO);
	let (panicked, untouched) = entered::<Full>(&host_of("panic"));
	assert_eq!((panicked, untouched.close.is_none()), (vehiqlabs_VCI_IO, true));
}

#[repr(C, align(8))]
struct Room([u8; size_of::<vehiqlabs_vci_table>() + 8]);

#[test]
fn a_short_host_record_and_a_short_table_work() {
	let mut short = host_of("refuse");
	short.size = u32::try_from(offset_of!(vehiqlabs_vci_host, reserved)).unwrap();
	let (answer, table) = entered::<Full>(&short);
	assert_eq!(answer, vehiqlabs_VCI_OK);
	close(&table);
	let room_size = offset_of!(vehiqlabs_vci_table, close) + size_of::<usize>();
	let mut room = Room([0xAB; size_of::<vehiqlabs_vci_table>() + 8]);
	room.0[..4].copy_from_slice(&u32::try_from(room_size).unwrap().to_ne_bytes());
	let host = host_of("");
	assert_eq!(
		unsafe { vehiqlabs_vci::enter::<Full>(&raw const host, room.0.as_mut_ptr().cast()) },
		vehiqlabs_VCI_OK
	);
	assert_eq!(u32::from_ne_bytes(room.0[..4].try_into().unwrap()) as usize, size_of::<vehiqlabs_vci_table>());
	assert_eq!(room.0[room_size], 0xAB);
	let mut filled = vehiqlabs_vci_table::ZERO;
	unsafe { ptr::copy_nonoverlapping(room.0.as_ptr(), (&raw mut filled).cast::<u8>(), room_size) };
	assert_eq!(unsafe { filled.close.unwrap()(filled.instance) }, vehiqlabs_VCI_OK);
}

#[test]
fn close_calls_the_member_and_drops_the_instance_in_any_case() {
	let table = opened::<Full>();
	let (closed, dropped) = (CLOSED.get(), DROPPED.get());
	close(&table);
	assert_eq!((CLOSED.get(), DROPPED.get()), (closed + 1, dropped + 1));
	let (answer, failing) = entered::<Full>(&host_of("failing"));
	assert_eq!(answer, vehiqlabs_VCI_OK);
	assert_eq!(unsafe { failing.close.unwrap()(failing.instance) }, vehiqlabs_VCI_IO);
	assert_eq!(DROPPED.get(), dropped + 2);
	assert_eq!(unsafe { failing.close.unwrap()(ptr::null_mut()) }, vehiqlabs_VCI_INVALID);
}

#[test]
fn an_error_shows_the_name_of_its_result() {
	let errors = [
		Error::Busy,
		Error::Unsupported,
		Error::Io,
		Error::Lost,
		Error::InUse,
		Error::Invalid,
		Error::Conflict,
	];
	let names: Vec<String> = errors.iter().map(ToString::to_string).collect();
	assert_eq!(
		names,
		[
			"vehiqlabs_VCI_BUSY",
			"vehiqlabs_VCI_UNSUPPORTED",
			"vehiqlabs_VCI_IO",
			"vehiqlabs_VCI_LOST",
			"vehiqlabs_VCI_IN_USE",
			"vehiqlabs_VCI_INVALID",
			"vehiqlabs_VCI_CONFLICT"
		]
	);
	let source: &dyn std::error::Error = &Error::Io;
	assert!(source.source().is_none());
}

#[test]
fn a_text_holds_1_to_63_printable_characters_without_apostrophe() {
	assert!(Text::of("").is_none() && Text::of("it's").is_none() && Text::of("a\0b").is_none() && Text::of("tab\t").is_none());
	assert!(Text::of("del\u{7F}").is_none() && Text::of(&"x".repeat(64)).is_none());
	assert!(Text::of(&"x".repeat(63)).is_some());
	let mut field = [core::ffi::c_char::from_ne_bytes(*b"x"); 64];
	Text::new("ab").write(&mut field);
	assert_eq!(text_of(&field), "ab");
	assert!(field[2..].iter().all(|byte| *byte == 0));
	assert!(std::panic::catch_unwind(|| Text::new("it's")).is_err());
}
