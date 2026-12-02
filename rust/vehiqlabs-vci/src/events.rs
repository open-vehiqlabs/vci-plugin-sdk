use crate::error::{Error, Result};
use core::marker::PhantomData;

/// The array of the host that a receive function fills, one event after another.
pub struct Events<'host, T> {
	start: *mut T,
	capacity: u32,
	len: u32,
	host: PhantomData<&'host mut [T]>,
}

impl<T> Events<'_, T> {
	pub(crate) unsafe fn from_raw(start: *mut T, capacity: u32) -> Result<Self> {
		if start.is_null() && capacity != 0 {
			return Err(Error::Invalid);
		}
		Ok(Self {
			start,
			capacity,
			len: 0,
			host: PhantomData,
		})
	}

	/// Writes `event` after the events written before and answers `true`, or answers `false` when the array is full.
	#[must_use = "an event that does not fit is not delivered"]
	pub fn push(&mut self, event: T) -> bool {
		if self.is_full() {
			return false;
		}
		unsafe { self.start.add(self.len as usize).write(event) };
		self.len += 1;
		true
	}

	/// Whether the array has room for no more event.
	#[must_use]
	pub fn is_full(&self) -> bool {
		self.len == self.capacity
	}

	pub(crate) fn written(&self) -> u32 {
		self.len
	}
}
