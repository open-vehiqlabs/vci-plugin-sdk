use super::{UartChannel, UartDevice, UartRetime, rules};
use crate::abi::{
	vehiqlabs_VCI_CAP_UART, vehiqlabs_VCI_CAP_UART_RETIME, vehiqlabs_vci_channel, vehiqlabs_vci_channel_info, vehiqlabs_vci_device,
	vehiqlabs_vci_uart_event, vehiqlabs_vci_uart_pattern, vehiqlabs_vci_uart_setup,
};
use crate::boundary::{borrowed, guarded, received, sent};
use crate::channel::{ALWAYS_PRESENT, Flush, Flusher, Group, channel_handle, open_channel};
use crate::device::{capabilities_of, device_of};
use crate::instance::Instance;

pub(crate) type UartOf<I> = <<I as Instance>::Device as UartDevice>::Channel;

pub(crate) unsafe extern "system" fn uart_check<I: Instance>(handle: *mut vehiqlabs_vci_device, setup: *const vehiqlabs_vci_uart_setup) -> i32
where
	I::Device: UartDevice,
{
	guarded(|| {
		let device = unsafe { device_of::<I>(handle, vehiqlabs_VCI_CAP_UART) }?;
		let setup = unsafe { borrowed(setup) }?;
		rules::setup(setup)?;
		device.uart_check(setup)
	})
}

unsafe fn open<I: Instance>(
	handle: *mut vehiqlabs_vci_device,
	setup: *const vehiqlabs_vci_uart_setup,
	channel: *mut *mut vehiqlabs_vci_channel,
	info: *mut vehiqlabs_vci_channel_info,
	flusher: Flusher<UartOf<I>>,
) -> i32
where
	I::Device: UartDevice,
{
	guarded(|| {
		let device = unsafe { device_of::<I>(handle, vehiqlabs_VCI_CAP_UART) }?;
		let setup = unsafe { borrowed(setup) }?;
		rules::setup(setup)?;
		let capabilities = capabilities_of::<I>(device);
		unsafe { open_channel(Group::Uart, |filled| device.uart_open(setup, filled), capabilities, flusher, channel, info) }
	})
}

pub(crate) unsafe extern "system" fn uart_open<I: Instance>(
	handle: *mut vehiqlabs_vci_device,
	setup: *const vehiqlabs_vci_uart_setup,
	channel: *mut *mut vehiqlabs_vci_channel,
	info: *mut vehiqlabs_vci_channel_info,
) -> i32
where
	I::Device: UartDevice,
{
	unsafe { open::<I>(handle, setup, channel, info, None) }
}

pub(crate) unsafe extern "system" fn uart_open_flushing<I: Instance>(
	handle: *mut vehiqlabs_vci_device,
	setup: *const vehiqlabs_vci_uart_setup,
	channel: *mut *mut vehiqlabs_vci_channel,
	info: *mut vehiqlabs_vci_channel_info,
) -> i32
where
	I::Device: UartDevice,
	UartOf<I>: Flush,
{
	unsafe { open::<I>(handle, setup, channel, info, Some(<UartOf<I> as Flush>::flush)) }
}

pub(crate) unsafe extern "system" fn uart_send<C: UartChannel>(
	handle: *mut vehiqlabs_vci_channel,
	pattern: *const vehiqlabs_vci_uart_pattern,
	driver_status: *mut u32,
) -> i32 {
	guarded(|| {
		let send = |status: &mut u32| {
			let channel = unsafe { channel_handle(handle) }?.supporting::<C>(&[Group::Uart], ALWAYS_PRESENT)?;
			let pattern = unsafe { borrowed(pattern) }?;
			rules::pattern(pattern)?;
			channel.send(pattern, status)
		};
		unsafe { sent(driver_status, send) }
	})
}

pub(crate) unsafe extern "system" fn uart_receive<C: UartChannel>(
	handle: *mut vehiqlabs_vci_channel,
	events: *mut vehiqlabs_vci_uart_event,
	capacity: u32,
	count: *mut u32,
) -> i32 {
	guarded(|| {
		let channel = unsafe { channel_handle(handle) }?.supporting::<C>(&[Group::Uart], ALWAYS_PRESENT)?;
		unsafe { received(events, capacity, count, |events| channel.receive(events)) }
	})
}

pub(crate) unsafe extern "system" fn uart_set_baud_rate<C: UartRetime>(handle: *mut vehiqlabs_vci_channel, baud_rate: u32) -> i32 {
	guarded(|| {
		let channel = unsafe { channel_handle(handle) }?.supporting::<C>(&[Group::Uart], vehiqlabs_VCI_CAP_UART_RETIME)?;
		rules::baud_rate(baud_rate)?;
		channel.set_baud_rate(baud_rate)
	})
}
