use crate::abi::{vehiqlabs_VCI_CAP_FLUSH, vehiqlabs_vci_channel, vehiqlabs_vci_channel_info};
use crate::boundary::{Out, guarded, guarded_quietly, handle_of, owned_of, shared_of};
use crate::error::{Error, Result};
use core::any::Any;

/// The functions every channel has: `channel_wait`, `channel_wake` and `channel_close`.
///
/// The host calls a channel from its reader, its writer and any thread that wakes it at the same time, so every member takes `&self`.
pub trait Channel: Sized + Send + Sync + 'static {
	/// `channel_wait`: returns when an event is ready, after [`Channel::wake`] or when `timeout_ns` ends.
	fn wait(&self, timeout_ns: u64) -> Result;

	/// `channel_wake`: ends a wait now, or the next one when none runs.
	fn wake(&self);

	/// `channel_close`: leaves the bus; the channel is dropped after it in any case.
	fn close(self) -> Result {
		Ok(())
	}
}

/// `channel_flush`, declared for every bus group by its `*_flush` capability.
#[diagnostic::on_unimplemented(
	message = "vehiqlabs_VCI_CAP_FLUSH is declared, so the channel `{Self}` needs: impl Flush {{ fn flush(&self) -> Result }}",
	label = "this channel has no flush"
)]
pub trait Flush: Channel {
	/// Drops what the hardware holds for sending.
	fn flush(&self) -> Result;
}

pub(crate) type Flusher<C> = Option<fn(&C) -> Result>;

pub(crate) const ALWAYS_PRESENT: u64 = 0;

trait OpenChannel: Send + Sync {
	fn wait(&self, timeout_ns: u64) -> Result;
	fn wake(&self);
	fn flush(&self) -> Result;
	fn close(self: Box<Self>) -> Result;
	fn as_any(&self) -> &dyn Any;
}

struct Opened<C> {
	channel: C,
	flusher: Flusher<C>,
}

impl<C: Channel> OpenChannel for Opened<C> {
	fn wait(&self, timeout_ns: u64) -> Result {
		self.channel.wait(timeout_ns)
	}

	fn wake(&self) {
		self.channel.wake();
	}

	fn flush(&self) -> Result {
		self.flusher.ok_or(Error::Unsupported).and_then(|flush| flush(&self.channel))
	}

	fn close(self: Box<Self>) -> Result {
		self.channel.close()
	}

	fn as_any(&self) -> &dyn Any {
		&self.channel
	}
}

#[derive(Clone, Copy, PartialEq, Eq)]
pub(crate) enum Group {
	Can,
	Uart,
	J1850,
	Ethernet,
	Datagram,
	Stream,
}

pub(crate) const SOCKETS: &[Group] = &[Group::Datagram, Group::Stream];

pub(crate) struct ChannelHandle {
	group: Group,
	capabilities: u64,
	open: Box<dyn OpenChannel>,
}

impl ChannelHandle {
	pub(crate) const fn capabilities(&self) -> u64 {
		self.capabilities
	}

	pub(crate) const fn group(&self) -> Group {
		self.group
	}

	pub(crate) fn supporting<C: Channel>(&self, groups: &[Group], bit: u64) -> Result<&C> {
		if self.capabilities & bit != bit {
			return Err(Error::Unsupported);
		}
		if !groups.contains(&self.group) {
			return Err(Error::Invalid);
		}
		self.open.as_any().downcast_ref::<C>().ok_or(Error::Invalid)
	}
}

pub(crate) unsafe fn channel_handle<'call>(handle: *mut vehiqlabs_vci_channel) -> Result<&'call ChannelHandle> {
	unsafe { shared_of(handle) }
}

pub(crate) unsafe fn open_channel<C: Channel>(
	group: Group,
	opened: impl FnOnce(&mut vehiqlabs_vci_channel_info) -> Result<C>,
	capabilities: u64,
	flusher: Flusher<C>,
	channel: *mut *mut vehiqlabs_vci_channel,
	info: *mut vehiqlabs_vci_channel_info,
) -> Result {
	let mut channel = unsafe { Out::of(channel) }?;
	let mut info = unsafe { Out::of(info) }?;
	let mut filled = vehiqlabs_vci_channel_info::ZERO;
	let opened = opened(&mut filled)?;
	let flusher = if capabilities & vehiqlabs_VCI_CAP_FLUSH == 0 { None } else { flusher };
	let open: Box<dyn OpenChannel> = Box::new(Opened { channel: opened, flusher });
	info.write(filled);
	channel.write(handle_of(ChannelHandle { group, capabilities, open }));
	Ok(())
}

pub(crate) unsafe extern "system" fn channel_close(handle: *mut vehiqlabs_vci_channel) -> i32 {
	guarded(|| unsafe { owned_of::<ChannelHandle, _>(handle) }?.open.close())
}

pub(crate) unsafe extern "system" fn channel_wait(handle: *mut vehiqlabs_vci_channel, timeout_ns: u64) -> i32 {
	guarded(|| unsafe { channel_handle(handle) }?.open.wait(timeout_ns))
}

pub(crate) unsafe extern "system" fn channel_wake(handle: *mut vehiqlabs_vci_channel) {
	guarded_quietly(|| {
		if let Ok(channel) = unsafe { channel_handle(handle) } {
			channel.open.wake();
		}
	});
}

pub(crate) unsafe extern "system" fn channel_flush(handle: *mut vehiqlabs_vci_channel) -> i32 {
	guarded(|| unsafe { channel_handle(handle) }?.open.flush())
}
