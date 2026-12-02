use crate::abi::{
	vehiqlabs_vci_device, vehiqlabs_vci_device_entry, vehiqlabs_vci_device_info, vehiqlabs_vci_host, vehiqlabs_vci_instance, vehiqlabs_vci_module_type,
	vehiqlabs_vci_route,
};
use crate::boundary::{Out, guarded, handle_of, list, object_of, owned_of};
use crate::capabilities::Capabilities;
use crate::device::Device;
use crate::error::Result;

/// The instance the entry opens; its handle is the object itself.
pub trait Instance: Sized + Send + 'static {
	/// The device that [`Instance::device_open`] opens.
	type Device: Device;

	/// The `capabilities` of the table and the functions they put into it.
	const CAPABILITIES: Capabilities<Self>;

	/// Opens an instance for each entry with the host record and its configuration text.
	///
	/// A plug-in that allows one instance at a time answers [`Error::InUse`](crate::Error::InUse) while one is open.
	fn open(host: &vehiqlabs_vci_host, config: &str) -> Result<Self>;

	/// `close`; the instance is dropped after it in any case.
	fn close(self) -> Result {
		Ok(())
	}

	/// `module_types`: every module type, at least one.
	fn module_types(&self) -> Result<Vec<vehiqlabs_vci_module_type>>;

	/// `module_routes`: the routes of the module type at `module_type` in the listing of [`Instance::module_types`].
	fn module_routes(&self, module_type: u32) -> Result<Vec<vehiqlabs_vci_route>>;

	/// `devices`: the attached devices.
	fn devices(&self) -> Result<Vec<vehiqlabs_vci_device_entry>>;

	/// `device_open`: opens the device with `key` and fills `info`, which starts all zero.
	fn device_open(&mut self, key: u64, info: &mut vehiqlabs_vci_device_info) -> Result<Self::Device>;
}

pub(crate) unsafe extern "system" fn close<I: Instance>(handle: *mut vehiqlabs_vci_instance) -> i32 {
	guarded(|| unsafe { owned_of::<I, _>(handle) }?.close())
}

pub(crate) unsafe extern "system" fn module_types<I: Instance>(
	handle: *mut vehiqlabs_vci_instance,
	types: *mut vehiqlabs_vci_module_type,
	capacity: u32,
	count: *mut u32,
) -> i32 {
	guarded(|| {
		let instance = unsafe { object_of::<I, _>(handle) }?;
		unsafe { list(&instance.module_types()?, types, capacity, count) }
	})
}

pub(crate) unsafe extern "system" fn module_routes<I: Instance>(
	handle: *mut vehiqlabs_vci_instance,
	module_type: u32,
	routes: *mut vehiqlabs_vci_route,
	capacity: u32,
	count: *mut u32,
) -> i32 {
	guarded(|| {
		let instance = unsafe { object_of::<I, _>(handle) }?;
		unsafe { list(&instance.module_routes(module_type)?, routes, capacity, count) }
	})
}

pub(crate) unsafe extern "system" fn devices<I: Instance>(
	handle: *mut vehiqlabs_vci_instance,
	entries: *mut vehiqlabs_vci_device_entry,
	capacity: u32,
	count: *mut u32,
) -> i32 {
	guarded(|| {
		let instance = unsafe { object_of::<I, _>(handle) }?;
		unsafe { list(&instance.devices()?, entries, capacity, count) }
	})
}

pub(crate) unsafe extern "system" fn device_open<I: Instance>(
	handle: *mut vehiqlabs_vci_instance,
	key: u64,
	device: *mut *mut vehiqlabs_vci_device,
	info: *mut vehiqlabs_vci_device_info,
) -> i32 {
	guarded(|| {
		let instance = unsafe { object_of::<I, _>(handle) }?;
		let mut device = unsafe { Out::of(device) }?;
		let mut info = unsafe { Out::of(info) }?;
		let mut filled = vehiqlabs_vci_device_info::ZERO;
		let opened = instance.device_open(key, &mut filled)?;
		info.write(filled);
		device.write(handle_of(opened));
		Ok(())
	})
}

pub(crate) unsafe extern "system" fn device_close<I: Instance>(handle: *mut vehiqlabs_vci_device) -> i32 {
	guarded(|| unsafe { owned_of::<I::Device, _>(handle) }?.close())
}
