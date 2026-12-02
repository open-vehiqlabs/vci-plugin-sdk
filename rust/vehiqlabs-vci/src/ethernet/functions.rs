use super::{EthernetActivation, EthernetChannel, EthernetDevice, IpSocket, rules};
use crate::abi::{
	vehiqlabs_VCI_CAP_ETHERNET, vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION, vehiqlabs_VCI_IP_SOCKET_STREAM, vehiqlabs_vci_channel, vehiqlabs_vci_channel_info,
	vehiqlabs_vci_device, vehiqlabs_vci_ethernet_event, vehiqlabs_vci_ethernet_setup, vehiqlabs_vci_ethernet_state, vehiqlabs_vci_interface_address,
	vehiqlabs_vci_ip_event, vehiqlabs_vci_ip_packet, vehiqlabs_vci_ip_setup,
};
use crate::boundary::{borrowed, given, guarded, list, received, sent};
use crate::channel::{ALWAYS_PRESENT, Flush, Flusher, Group, SOCKETS, channel_handle, open_channel};
use crate::device::{capabilities_of, device_of};
use crate::instance::Instance;

pub(crate) type EthernetOf<I> = <<I as Instance>::Device as EthernetDevice>::Channel;
pub(crate) type SocketOf<E> = <E as EthernetChannel>::Socket;

unsafe fn open<I: Instance>(
	handle: *mut vehiqlabs_vci_device,
	setup: *const vehiqlabs_vci_ethernet_setup,
	channel: *mut *mut vehiqlabs_vci_channel,
	info: *mut vehiqlabs_vci_channel_info,
	flusher: Flusher<EthernetOf<I>>,
) -> i32
where
	I::Device: EthernetDevice,
{
	guarded(|| {
		let device = unsafe { device_of::<I>(handle, vehiqlabs_VCI_CAP_ETHERNET) }?;
		let setup = unsafe { borrowed(setup) }?;
		rules::setup(setup)?;
		let capabilities = capabilities_of::<I>(device);
		unsafe {
			open_channel(
				Group::Ethernet,
				|filled| device.ethernet_open(setup, filled),
				capabilities,
				flusher,
				channel,
				info,
			)
		}
	})
}

pub(crate) unsafe extern "system" fn ethernet_open<I: Instance>(
	handle: *mut vehiqlabs_vci_device,
	setup: *const vehiqlabs_vci_ethernet_setup,
	channel: *mut *mut vehiqlabs_vci_channel,
	info: *mut vehiqlabs_vci_channel_info,
) -> i32
where
	I::Device: EthernetDevice,
{
	unsafe { open::<I>(handle, setup, channel, info, None) }
}

pub(crate) unsafe extern "system" fn ethernet_open_flushing<I: Instance>(
	handle: *mut vehiqlabs_vci_device,
	setup: *const vehiqlabs_vci_ethernet_setup,
	channel: *mut *mut vehiqlabs_vci_channel,
	info: *mut vehiqlabs_vci_channel_info,
) -> i32
where
	I::Device: EthernetDevice,
	EthernetOf<I>: Flush,
{
	unsafe { open::<I>(handle, setup, channel, info, Some(<EthernetOf<I> as Flush>::flush)) }
}

pub(crate) unsafe extern "system" fn ethernet_state<E: EthernetChannel>(
	handle: *mut vehiqlabs_vci_channel,
	state: *mut vehiqlabs_vci_ethernet_state,
) -> i32 {
	guarded(|| {
		let channel = unsafe { channel_handle(handle) }?.supporting::<E>(&[Group::Ethernet], ALWAYS_PRESENT)?;
		unsafe { given(state, || channel.state()) }
	})
}

pub(crate) unsafe extern "system" fn ethernet_receive<E: EthernetChannel>(
	handle: *mut vehiqlabs_vci_channel,
	events: *mut vehiqlabs_vci_ethernet_event,
	capacity: u32,
	count: *mut u32,
) -> i32 {
	guarded(|| {
		let channel = unsafe { channel_handle(handle) }?.supporting::<E>(&[Group::Ethernet], ALWAYS_PRESENT)?;
		unsafe { received(events, capacity, count, |events| channel.receive(events)) }
	})
}

pub(crate) unsafe extern "system" fn ethernet_addresses<E: EthernetChannel>(
	handle: *mut vehiqlabs_vci_channel,
	addresses: *mut vehiqlabs_vci_interface_address,
	capacity: u32,
	count: *mut u32,
) -> i32 {
	guarded(|| {
		let channel = unsafe { channel_handle(handle) }?.supporting::<E>(&[Group::Ethernet], ALWAYS_PRESENT)?;
		unsafe { list(&channel.addresses()?, addresses, capacity, count) }
	})
}

pub(crate) unsafe extern "system" fn set_ethernet_activation<E: EthernetActivation>(handle: *mut vehiqlabs_vci_channel, is_active: u32) -> i32 {
	guarded(|| {
		let channel = unsafe { channel_handle(handle) }?.supporting::<E>(&[Group::Ethernet], vehiqlabs_VCI_CAP_ETHERNET_ACTIVATION)?;
		channel.set_activation(rules::activation(is_active)?)
	})
}

unsafe fn open_socket<E: EthernetChannel>(
	handle: *mut vehiqlabs_vci_channel,
	setup: *const vehiqlabs_vci_ip_setup,
	socket: *mut *mut vehiqlabs_vci_channel,
	info: *mut vehiqlabs_vci_channel_info,
	flusher: Flusher<SocketOf<E>>,
) -> i32 {
	guarded(|| {
		let ethernet = unsafe { channel_handle(handle) }?;
		let channel = ethernet.supporting::<E>(&[Group::Ethernet], ALWAYS_PRESENT)?;
		let setup = unsafe { borrowed(setup) }?;
		rules::ip_setup(setup)?;
		let group = if setup.kind == vehiqlabs_VCI_IP_SOCKET_STREAM {
			Group::Stream
		} else {
			Group::Datagram
		};
		unsafe { open_channel(group, |filled| channel.ip_open(setup, filled), ethernet.capabilities(), flusher, socket, info) }
	})
}

pub(crate) unsafe extern "system" fn ip_open<E: EthernetChannel>(
	handle: *mut vehiqlabs_vci_channel,
	setup: *const vehiqlabs_vci_ip_setup,
	socket: *mut *mut vehiqlabs_vci_channel,
	info: *mut vehiqlabs_vci_channel_info,
) -> i32 {
	unsafe { open_socket::<E>(handle, setup, socket, info, None) }
}

pub(crate) unsafe extern "system" fn ip_open_flushing<E: EthernetChannel>(
	handle: *mut vehiqlabs_vci_channel,
	setup: *const vehiqlabs_vci_ip_setup,
	socket: *mut *mut vehiqlabs_vci_channel,
	info: *mut vehiqlabs_vci_channel_info,
) -> i32
where
	SocketOf<E>: Flush,
{
	unsafe { open_socket::<E>(handle, setup, socket, info, Some(<SocketOf<E> as Flush>::flush)) }
}

pub(crate) unsafe extern "system" fn ip_send<S: IpSocket>(
	handle: *mut vehiqlabs_vci_channel,
	packet: *const vehiqlabs_vci_ip_packet,
	driver_status: *mut u32,
) -> i32 {
	guarded(|| {
		let send = |status: &mut u32| {
			let opened = unsafe { channel_handle(handle) }?;
			let socket = opened.supporting::<S>(SOCKETS, ALWAYS_PRESENT)?;
			let packet = unsafe { borrowed(packet) }?;
			rules::packet(packet, opened.group() == Group::Datagram)?;
			socket.send(packet, status)
		};
		unsafe { sent(driver_status, send) }
	})
}

pub(crate) unsafe extern "system" fn ip_receive<S: IpSocket>(
	handle: *mut vehiqlabs_vci_channel,
	events: *mut vehiqlabs_vci_ip_event,
	capacity: u32,
	count: *mut u32,
) -> i32 {
	guarded(|| {
		let socket = unsafe { channel_handle(handle) }?.supporting::<S>(SOCKETS, ALWAYS_PRESENT)?;
		unsafe { received(events, capacity, count, |events| socket.receive(events)) }
	})
}
