use super::{J1850Channel, J1850Device, J1850Retime, rules};
use crate::abi::{
	vehiqlabs_VCI_CAP_J1850, vehiqlabs_VCI_CAP_J1850_RETIME, vehiqlabs_vci_channel, vehiqlabs_vci_channel_info, vehiqlabs_vci_device,
	vehiqlabs_vci_j1850_event, vehiqlabs_vci_j1850_frame, vehiqlabs_vci_j1850_setup,
};
use crate::boundary::{borrowed, guarded, received, sent};
use crate::channel::{ALWAYS_PRESENT, Flush, Flusher, Group, channel_handle, open_channel};
use crate::device::{capabilities_of, device_of};
use crate::instance::Instance;

pub(crate) type J1850Of<I> = <<I as Instance>::Device as J1850Device>::Channel;

pub(crate) unsafe extern "system" fn j1850_check<I: Instance>(handle: *mut vehiqlabs_vci_device, setup: *const vehiqlabs_vci_j1850_setup) -> i32
where
	I::Device: J1850Device,
{
	guarded(|| {
		let device = unsafe { device_of::<I>(handle, vehiqlabs_VCI_CAP_J1850) }?;
		let setup = unsafe { borrowed(setup) }?;
		rules::setup(setup)?;
		device.j1850_check(setup)
	})
}

unsafe fn open<I: Instance>(
	handle: *mut vehiqlabs_vci_device,
	setup: *const vehiqlabs_vci_j1850_setup,
	channel: *mut *mut vehiqlabs_vci_channel,
	info: *mut vehiqlabs_vci_channel_info,
	flusher: Flusher<J1850Of<I>>,
) -> i32
where
	I::Device: J1850Device,
{
	guarded(|| {
		let device = unsafe { device_of::<I>(handle, vehiqlabs_VCI_CAP_J1850) }?;
		let setup = unsafe { borrowed(setup) }?;
		rules::setup(setup)?;
		let capabilities = capabilities_of::<I>(device);
		unsafe { open_channel(Group::J1850, |filled| device.j1850_open(setup, filled), capabilities, flusher, channel, info) }
	})
}

pub(crate) unsafe extern "system" fn j1850_open<I: Instance>(
	handle: *mut vehiqlabs_vci_device,
	setup: *const vehiqlabs_vci_j1850_setup,
	channel: *mut *mut vehiqlabs_vci_channel,
	info: *mut vehiqlabs_vci_channel_info,
) -> i32
where
	I::Device: J1850Device,
{
	unsafe { open::<I>(handle, setup, channel, info, None) }
}

pub(crate) unsafe extern "system" fn j1850_open_flushing<I: Instance>(
	handle: *mut vehiqlabs_vci_device,
	setup: *const vehiqlabs_vci_j1850_setup,
	channel: *mut *mut vehiqlabs_vci_channel,
	info: *mut vehiqlabs_vci_channel_info,
) -> i32
where
	I::Device: J1850Device,
	J1850Of<I>: Flush,
{
	unsafe { open::<I>(handle, setup, channel, info, Some(<J1850Of<I> as Flush>::flush)) }
}

pub(crate) unsafe extern "system" fn j1850_transmit<C: J1850Channel>(
	handle: *mut vehiqlabs_vci_channel,
	frame: *const vehiqlabs_vci_j1850_frame,
	driver_status: *mut u32,
) -> i32 {
	guarded(|| {
		let transmit = |status: &mut u32| {
			let channel = unsafe { channel_handle(handle) }?.supporting::<C>(&[Group::J1850], ALWAYS_PRESENT)?;
			let frame = unsafe { borrowed(frame) }?;
			rules::frame(frame)?;
			channel.transmit(frame, status)
		};
		unsafe { sent(driver_status, transmit) }
	})
}

pub(crate) unsafe extern "system" fn j1850_receive<C: J1850Channel>(
	handle: *mut vehiqlabs_vci_channel,
	events: *mut vehiqlabs_vci_j1850_event,
	capacity: u32,
	count: *mut u32,
) -> i32 {
	guarded(|| {
		let channel = unsafe { channel_handle(handle) }?.supporting::<C>(&[Group::J1850], ALWAYS_PRESENT)?;
		unsafe { received(events, capacity, count, |events| channel.receive(events)) }
	})
}

pub(crate) unsafe extern "system" fn j1850_set_bit_rate<C: J1850Retime>(handle: *mut vehiqlabs_vci_channel, bit_rate: u32) -> i32 {
	guarded(|| {
		let channel = unsafe { channel_handle(handle) }?.supporting::<C>(&[Group::J1850], vehiqlabs_VCI_CAP_J1850_RETIME)?;
		rules::bit_rate(bit_rate)?;
		channel.set_bit_rate(bit_rate)
	})
}
