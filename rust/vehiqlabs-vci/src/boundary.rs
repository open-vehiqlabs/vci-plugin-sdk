use crate::abi::vehiqlabs_VCI_IO;
use crate::error::{Error, Result, code_of};
use crate::events::Events;
use core::any::Any;
use core::marker::PhantomData;
use core::ptr::NonNull;
use std::panic::{AssertUnwindSafe, catch_unwind};

fn dropped(mut payload: Box<dyn Any + Send>) {
	while let Err(again) = catch_unwind(AssertUnwindSafe(|| drop(payload))) {
		payload = again;
	}
}

pub(crate) fn guarded(call: impl FnOnce() -> Result) -> i32 {
	match catch_unwind(AssertUnwindSafe(call)) {
		Ok(answer) => code_of(answer),
		Err(payload) => {
			dropped(payload);
			vehiqlabs_VCI_IO
		}
	}
}

pub(crate) fn guarded_quietly(call: impl FnOnce()) {
	if let Err(payload) = catch_unwind(AssertUnwindSafe(call)) {
		dropped(payload);
	}
}

pub(crate) unsafe fn borrowed<'call, T>(record: *const T) -> Result<&'call T> {
	unsafe { record.as_ref() }.ok_or(Error::Invalid)
}

pub(crate) unsafe fn borrowed_slice<'call, T>(start: *const T, count: u32) -> Result<&'call [T]> {
	if count == 0 {
		return Ok(&[]);
	}
	if start.is_null() {
		return Err(Error::Invalid);
	}
	Ok(unsafe { core::slice::from_raw_parts(start, count as usize) })
}

pub(crate) unsafe fn object_of<'call, T, Handle>(handle: *mut Handle) -> Result<&'call mut T> {
	unsafe { handle.cast::<T>().as_mut() }.ok_or(Error::Invalid)
}

pub(crate) unsafe fn shared_of<'call, T, Handle>(handle: *mut Handle) -> Result<&'call T> {
	unsafe { borrowed(handle.cast::<T>()) }
}

pub(crate) unsafe fn owned_of<T, Handle>(handle: *mut Handle) -> Result<Box<T>> {
	if handle.is_null() {
		return Err(Error::Invalid);
	}
	Ok(unsafe { Box::from_raw(handle.cast::<T>()) })
}

pub(crate) fn handle_of<Handle, T>(object: T) -> *mut Handle {
	Box::into_raw(Box::new(object)).cast()
}

pub(crate) struct Out<'call, T> {
	target: NonNull<T>,
	call: PhantomData<&'call mut T>,
}

impl<T> Out<'_, T> {
	pub(crate) unsafe fn of(target: *mut T) -> Result<Self> {
		NonNull::new(target).map(|target| Self { target, call: PhantomData }).ok_or(Error::Invalid)
	}

	pub(crate) fn write(&mut self, value: T) {
		unsafe { self.target.as_ptr().write(value) };
	}
}

pub(crate) unsafe fn list<T: Copy>(records: &[T], start: *mut T, capacity: u32, count: *mut u32) -> Result {
	let mut count = unsafe { Out::of(count) }?;
	let mut listed = unsafe { Events::from_raw(start, capacity) }?;
	for record in records {
		if !listed.push(*record) {
			break;
		}
	}
	count.write(u32::try_from(records.len()).unwrap_or(u32::MAX));
	Ok(())
}

pub(crate) unsafe fn received<T>(start: *mut T, capacity: u32, count: *mut u32, receive: impl FnOnce(&mut Events<'_, T>) -> Result) -> Result {
	let mut count = unsafe { Out::of(count) }?;
	let mut events = unsafe { Events::from_raw(start, capacity) }?;
	receive(&mut events)?;
	count.write(events.written());
	Ok(())
}

pub(crate) unsafe fn given<T>(target: *mut T, give: impl FnOnce() -> Result<T>) -> Result {
	let mut target = unsafe { Out::of(target) }?;
	target.write(give()?);
	Ok(())
}

pub(crate) unsafe fn sent(driver_status: *mut u32, send: impl FnOnce(&mut u32) -> Result) -> Result {
	let mut target = unsafe { Out::of(driver_status) }?;
	target.write(0);
	let mut status = 0;
	let answer = send(&mut status);
	target.write(status);
	answer
}
