use crate::plugin::{CLOSED, DROPPED, Full, KEY_CAN, KEY_FULL, KEY_PANICS, PIN_PANICS};
use crate::{close, entered, host_of, open_device, opened, text_of};
use core::ptr;
use vehiqlabs_vci::abi::{
	vehiqlabs_VCI_IGNITION_ON, vehiqlabs_VCI_INVALID, vehiqlabs_VCI_IO, vehiqlabs_VCI_OK, vehiqlabs_VCI_PROGRAMMING_GROUND, vehiqlabs_VCI_PROGRAMMING_OFF,
	vehiqlabs_VCI_PROGRAMMING_VOLTAGE, vehiqlabs_VCI_UNSUPPORTED, vehiqlabs_vci_can_setup, vehiqlabs_vci_challenge, vehiqlabs_vci_device_entry,
	vehiqlabs_vci_device_identity, vehiqlabs_vci_device_info, vehiqlabs_vci_module_type, vehiqlabs_vci_route, vehiqlabs_vci_signature,
	vehiqlabs_vci_table,
};

fn module_types(table: &vehiqlabs_vci_table, types: &mut [vehiqlabs_vci_module_type], count: *mut u32) -> i32 {
	let capacity = u32::try_from(types.len()).unwrap();
	unsafe { table.module_types.unwrap()(table.instance, types.as_mut_ptr(), capacity, count) }
}

#[test]
fn a_listing_writes_at_most_its_capacity_and_counts_every_record() {
	let table = opened::<Full>();
	let mut count = 0;
	let mut types = [vehiqlabs_vci_module_type::ZERO; 2];
	assert_eq!(module_types(&table, &mut types, &raw mut count), vehiqlabs_VCI_OK);
	assert_eq!((count, text_of(&types[0].name)), (3, String::from("Test_Full")));
	assert_eq!(
		unsafe { table.module_types.unwrap()(table.instance, ptr::null_mut(), 0, &raw mut count) },
		vehiqlabs_VCI_OK
	);
	assert_eq!(count, 3);
	assert_eq!(
		unsafe { table.module_types.unwrap()(table.instance, ptr::null_mut(), 1, &raw mut count) },
		vehiqlabs_VCI_INVALID
	);
	assert_eq!(module_types(&table, &mut types, ptr::null_mut()), vehiqlabs_VCI_INVALID);
	assert_eq!(
		unsafe { table.module_types.unwrap()(ptr::null_mut(), types.as_mut_ptr(), 2, &raw mut count) },
		vehiqlabs_VCI_INVALID
	);
	let mut routes = [vehiqlabs_vci_route::ZERO; 4];
	assert_eq!(
		unsafe { table.module_routes.unwrap()(table.instance, 1, routes.as_mut_ptr(), 4, &raw mut count) },
		vehiqlabs_VCI_OK
	);
	assert_eq!(count, 1);
	assert_eq!(
		unsafe { table.module_routes.unwrap()(table.instance, PIN_PANICS, routes.as_mut_ptr(), 4, &raw mut count) },
		vehiqlabs_VCI_IO
	);
	let mut entries = [vehiqlabs_vci_device_entry::ZERO; 1];
	assert_eq!(
		unsafe { table.devices.unwrap()(table.instance, entries.as_mut_ptr(), 1, &raw mut count) },
		vehiqlabs_VCI_OK
	);
	assert_eq!((count, entries[0].key), (1, KEY_FULL));
	close(&table);
	let (_, failing) = entered::<Full>(&host_of("failing"));
	assert_eq!(module_types(&failing, &mut types, &raw mut count), vehiqlabs_VCI_IO);
	assert_eq!(unsafe { failing.close.unwrap()(failing.instance) }, vehiqlabs_VCI_IO);
}

#[test]
fn a_device_opens_closes_and_is_dropped_in_any_case() {
	let table = opened::<Full>();
	let mut device = ptr::null_mut();
	let mut info = vehiqlabs_vci_device_info::ZERO;
	assert_eq!(
		unsafe { table.device_open.unwrap()(table.instance, 9, &raw mut device, &raw mut info) },
		vehiqlabs_VCI_INVALID
	);
	assert_eq!(
		unsafe { table.device_open.unwrap()(table.instance, KEY_FULL, ptr::null_mut(), &raw mut info) },
		vehiqlabs_VCI_INVALID
	);
	assert_eq!(
		unsafe { table.device_open.unwrap()(table.instance, KEY_FULL, &raw mut device, ptr::null_mut()) },
		vehiqlabs_VCI_INVALID
	);
	assert_eq!(
		unsafe { table.device_open.unwrap()(table.instance, KEY_FULL, &raw mut device, &raw mut info) },
		vehiqlabs_VCI_OK
	);
	assert_eq!(text_of(&info.hardware_name), "Test hardware");
	let full = device;
	let (closed, dropped) = (CLOSED.get(), DROPPED.get());
	assert_eq!(unsafe { table.device_close.unwrap()(full) }, vehiqlabs_VCI_OK);
	assert_eq!((CLOSED.get(), DROPPED.get()), (closed + 1, dropped + 1));
	let panicking = open_device(&table, KEY_PANICS);
	assert_eq!(unsafe { table.device_close.unwrap()(panicking) }, vehiqlabs_VCI_IO);
	assert_eq!(DROPPED.get(), dropped + 2);
	assert_eq!(unsafe { table.device_close.unwrap()(ptr::null_mut()) }, vehiqlabs_VCI_INVALID);
	close(&table);
}

#[test]
fn the_device_values_answer_through_their_members() {
	let table = opened::<Full>();
	let device = open_device(&table, KEY_FULL);
	let mut value = 0;
	assert_eq!(unsafe { table.device_reset.unwrap()(device) }, vehiqlabs_VCI_OK);
	assert_eq!(unsafe { table.battery_voltage.unwrap()(device, &raw mut value) }, vehiqlabs_VCI_OK);
	assert_eq!(value, 12_000);
	assert_eq!(unsafe { table.battery_voltage.unwrap()(device, ptr::null_mut()) }, vehiqlabs_VCI_INVALID);
	assert_eq!(unsafe { table.programming_voltage.unwrap()(device, &raw mut value) }, vehiqlabs_VCI_OK);
	assert_eq!(value, 18_000);
	let set = table.set_programming_voltage.unwrap();
	assert_eq!(unsafe { set(device, 12, vehiqlabs_VCI_PROGRAMMING_VOLTAGE, 18_000) }, vehiqlabs_VCI_OK);
	assert_eq!(unsafe { set(device, 12, vehiqlabs_VCI_PROGRAMMING_GROUND, 0) }, vehiqlabs_VCI_OK);
	assert_eq!(unsafe { set(device, 11, vehiqlabs_VCI_PROGRAMMING_OFF, 0) }, vehiqlabs_VCI_INVALID);
	assert_eq!(unsafe { set(device, 12, vehiqlabs_VCI_PROGRAMMING_VOLTAGE, 0) }, vehiqlabs_VCI_INVALID);
	assert_eq!(unsafe { set(device, 12, vehiqlabs_VCI_PROGRAMMING_OFF, 1) }, vehiqlabs_VCI_INVALID);
	assert_eq!(unsafe { set(device, 12, vehiqlabs_VCI_PROGRAMMING_GROUND + 1, 0) }, vehiqlabs_VCI_INVALID);
	assert_eq!(unsafe { table.ignition_state.unwrap()(device, 1, &raw mut value) }, vehiqlabs_VCI_OK);
	assert_eq!(value, vehiqlabs_VCI_IGNITION_ON);
	assert_eq!(unsafe { table.ignition_state.unwrap()(device, 2, &raw mut value) }, vehiqlabs_VCI_INVALID);
	let mut identity = vehiqlabs_vci_device_identity::ZERO;
	assert_eq!(unsafe { table.device_identity.unwrap()(device, &raw mut identity) }, vehiqlabs_VCI_OK);
	assert_eq!(text_of(&identity.serial), "SERIAL-1");
	let challenge = vehiqlabs_vci_challenge { bytes: [5; 32] };
	let mut signature = vehiqlabs_vci_signature::ZERO;
	assert_eq!(
		unsafe { table.device_sign.unwrap()(device, &raw const challenge, &raw mut signature) },
		vehiqlabs_VCI_OK
	);
	assert_eq!(signature.bytes[0], 5);
	assert_eq!(
		unsafe { table.device_sign.unwrap()(device, ptr::null(), &raw mut signature) },
		vehiqlabs_VCI_INVALID
	);
	let mut setup = vehiqlabs_vci_can_setup {
		pin_high: 6,
		..vehiqlabs_vci_can_setup::ZERO
	};
	assert_eq!(unsafe { table.can_running.unwrap()(device, &raw mut setup) }, vehiqlabs_VCI_OK);
	assert_eq!((setup.nominal.bit_rate, setup.pin_high), (500_000, 6));
	let mut elsewhere = vehiqlabs_vci_can_setup {
		pin_high: 3,
		..vehiqlabs_vci_can_setup::ZERO
	};
	assert_eq!(unsafe { table.can_running.unwrap()(device, &raw mut elsewhere) }, vehiqlabs_VCI_IO);
	assert_eq!(elsewhere.nominal.bit_rate, 0);
	assert_eq!(unsafe { table.can_running.unwrap()(device, ptr::null_mut()) }, vehiqlabs_VCI_INVALID);
	assert_eq!(unsafe { table.device_close.unwrap()(device) }, vehiqlabs_VCI_OK);
	close(&table);
}

#[test]
fn a_function_the_module_type_lacks_is_unsupported_before_its_arguments() {
	let table = opened::<Full>();
	let device = open_device(&table, KEY_CAN);
	let mut value = 0;
	assert_eq!(unsafe { table.device_reset.unwrap()(device) }, vehiqlabs_VCI_UNSUPPORTED);
	assert_eq!(unsafe { table.battery_voltage.unwrap()(device, ptr::null_mut()) }, vehiqlabs_VCI_UNSUPPORTED);
	assert_eq!(unsafe { table.set_programming_voltage.unwrap()(device, 0, 9, 9) }, vehiqlabs_VCI_UNSUPPORTED);
	assert_eq!(unsafe { table.ignition_state.unwrap()(device, 1, &raw mut value) }, vehiqlabs_VCI_UNSUPPORTED);
	assert_eq!(
		unsafe { table.device_sign.unwrap()(device, ptr::null(), ptr::null_mut()) },
		vehiqlabs_VCI_UNSUPPORTED
	);
	assert_eq!(unsafe { table.can_running.unwrap()(device, ptr::null_mut()) }, vehiqlabs_VCI_UNSUPPORTED);
	assert_eq!(unsafe { table.device_reset.unwrap()(ptr::null_mut()) }, vehiqlabs_VCI_INVALID);
	assert_eq!(unsafe { table.device_close.unwrap()(device) }, vehiqlabs_VCI_OK);
	let panicking = open_device(&table, KEY_PANICS);
	assert_eq!(unsafe { table.device_reset.unwrap()(panicking) }, vehiqlabs_VCI_IO);
	assert_eq!(unsafe { table.battery_voltage.unwrap()(panicking, &raw mut value) }, vehiqlabs_VCI_IO);
	assert_eq!(unsafe { table.device_close.unwrap()(panicking) }, vehiqlabs_VCI_IO);
	close(&table);
}
