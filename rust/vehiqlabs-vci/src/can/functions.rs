use super::{CanChannel, CanDevice, CanFilter, CanRetime, CanRunning, rules};
use crate::abi::{
	vehiqlabs_VCI_CAP_CAN, vehiqlabs_VCI_CAP_CAN_FILTER, vehiqlabs_VCI_CAP_CAN_RETIME, vehiqlabs_VCI_CAP_CAN_RUNNING, vehiqlabs_vci_can_event,
	vehiqlabs_vci_can_frame, vehiqlabs_vci_can_id, vehiqlabs_vci_can_setup, vehiqlabs_vci_can_timing, vehiqlabs_vci_channel, vehiqlabs_vci_channel_info,
	vehiqlabs_vci_device,
};
use crate::boundary::{borrowed, borrowed_slice, guarded, received, sent};
use crate::channel::{ALWAYS_PRESENT, Flush, Flusher, Group, channel_handle, open_channel};
use crate::device::{capabilities_of, device_of};
use crate::instance::Instance;

pub(crate) type CanOf<I> = <<I as Instance>::Device as CanDevice>::Channel;

pub(crate) unsafe extern "system" fn can_running<I: Instance>(handle: *mut vehiqlabs_vci_device, setup: *mut vehiqlabs_vci_can_setup) -> i32
where
	I::Device: CanRunning,
{
	guarded(|| {
		let device = unsafe { device_of::<I>(handle, vehiqlabs_VCI_CAP_CAN | vehiqlabs_VCI_CAP_CAN_RUNNING) }?;
		let mut running = *unsafe { borrowed(setup.cast_const()) }?;
		device.can_running(&mut running)?;
		unsafe { setup.write(running) };
		Ok(())
	})
}

pub(crate) unsafe extern "system" fn can_check<I: Instance>(handle: *mut vehiqlabs_vci_device, setup: *const vehiqlabs_vci_can_setup) -> i32
where
	I::Device: CanDevice,
{
	guarded(|| {
		let device = unsafe { device_of::<I>(handle, vehiqlabs_VCI_CAP_CAN) }?;
		let setup = unsafe { borrowed(setup) }?;
		rules::setup(setup)?;
		device.can_check(setup)
	})
}

unsafe fn open<I: Instance>(
	handle: *mut vehiqlabs_vci_device,
	setup: *const vehiqlabs_vci_can_setup,
	channel: *mut *mut vehiqlabs_vci_channel,
	info: *mut vehiqlabs_vci_channel_info,
	flusher: Flusher<CanOf<I>>,
) -> i32
where
	I::Device: CanDevice,
{
	guarded(|| {
		let device = unsafe { device_of::<I>(handle, vehiqlabs_VCI_CAP_CAN) }?;
		let setup = unsafe { borrowed(setup) }?;
		rules::setup(setup)?;
		let capabilities = capabilities_of::<I>(device);
		unsafe { open_channel(Group::Can, |filled| device.can_open(setup, filled), capabilities, flusher, channel, info) }
	})
}

pub(crate) unsafe extern "system" fn can_open<I: Instance>(
	handle: *mut vehiqlabs_vci_device,
	setup: *const vehiqlabs_vci_can_setup,
	channel: *mut *mut vehiqlabs_vci_channel,
	info: *mut vehiqlabs_vci_channel_info,
) -> i32
where
	I::Device: CanDevice,
{
	unsafe { open::<I>(handle, setup, channel, info, None) }
}

pub(crate) unsafe extern "system" fn can_open_flushing<I: Instance>(
	handle: *mut vehiqlabs_vci_device,
	setup: *const vehiqlabs_vci_can_setup,
	channel: *mut *mut vehiqlabs_vci_channel,
	info: *mut vehiqlabs_vci_channel_info,
) -> i32
where
	I::Device: CanDevice,
	CanOf<I>: Flush,
{
	unsafe { open::<I>(handle, setup, channel, info, Some(<CanOf<I> as Flush>::flush)) }
}

pub(crate) unsafe extern "system" fn can_transmit<C: CanChannel>(
	handle: *mut vehiqlabs_vci_channel,
	frame: *const vehiqlabs_vci_can_frame,
	driver_status: *mut u32,
) -> i32 {
	guarded(|| {
		let transmit = |status: &mut u32| {
			let channel = unsafe { channel_handle(handle) }?.supporting::<C>(&[Group::Can], ALWAYS_PRESENT)?;
			let frame = unsafe { borrowed(frame) }?;
			rules::frame(frame)?;
			channel.transmit(frame, status)
		};
		unsafe { sent(driver_status, transmit) }
	})
}

pub(crate) unsafe extern "system" fn can_receive<C: CanChannel>(
	handle: *mut vehiqlabs_vci_channel,
	events: *mut vehiqlabs_vci_can_event,
	capacity: u32,
	count: *mut u32,
) -> i32 {
	guarded(|| {
		let channel = unsafe { channel_handle(handle) }?.supporting::<C>(&[Group::Can], ALWAYS_PRESENT)?;
		unsafe { received(events, capacity, count, |events| channel.receive(events)) }
	})
}

pub(crate) unsafe extern "system" fn can_accept<C: CanFilter>(handle: *mut vehiqlabs_vci_channel, ids: *const vehiqlabs_vci_can_id, count: u32) -> i32 {
	guarded(|| {
		let channel = unsafe { channel_handle(handle) }?.supporting::<C>(&[Group::Can], vehiqlabs_VCI_CAP_CAN_FILTER)?;
		let ids = unsafe { borrowed_slice(ids, count) }?;
		rules::ids(ids)?;
		channel.accept(ids)
	})
}

pub(crate) unsafe extern "system" fn can_set_timing<C: CanRetime>(
	handle: *mut vehiqlabs_vci_channel,
	nominal: *const vehiqlabs_vci_can_timing,
	data: *const vehiqlabs_vci_can_timing,
) -> i32 {
	guarded(|| {
		let channel = unsafe { channel_handle(handle) }?.supporting::<C>(&[Group::Can], vehiqlabs_VCI_CAP_CAN_RETIME)?;
		let nominal = unsafe { borrowed(nominal) }?;
		let data = unsafe { borrowed(data) }?;
		rules::timings(nominal, data)?;
		channel.set_timing(nominal, data)
	})
}
