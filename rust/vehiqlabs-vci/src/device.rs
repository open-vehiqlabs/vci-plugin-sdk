use crate::abi::{
	vehiqlabs_VCI_CAP_BATTERY, vehiqlabs_VCI_CAP_IDENTITY, vehiqlabs_VCI_CAP_IGNITION, vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE, vehiqlabs_VCI_CAP_RESET,
	vehiqlabs_VCI_CAP_SIGN, vehiqlabs_VCI_PROGRAMMING_GROUND, vehiqlabs_VCI_PROGRAMMING_OFF, vehiqlabs_VCI_PROGRAMMING_VOLTAGE, vehiqlabs_vci_challenge,
	vehiqlabs_vci_device, vehiqlabs_vci_device_identity, vehiqlabs_vci_signature,
};
use crate::boundary::{borrowed, given, guarded, object_of};
use crate::error::{Error, Result, valid};
use crate::instance::Instance;

/// The device the instance opens in `device_open`; its handle is the object itself.
pub trait Device: Sized + Send + 'static {
	/// The capabilities of the device's module type; the table's capabilities when it is not implemented.
	///
	/// A function whose bit the device lacks answers `vehiqlabs_VCI_UNSUPPORTED` without a call of its member.
	fn capabilities(&self) -> u64 {
		u64::MAX
	}

	/// `device_close`; the device is dropped after it in any case.
	fn close(self) -> Result {
		Ok(())
	}
}

/// `device_reset`, declared by `.reset()`.
#[diagnostic::on_unimplemented(
	message = "vehiqlabs_VCI_CAP_RESET is declared, so the device `{Self}` needs: impl Reset {{ fn reset(&mut self) -> Result }}"
)]
pub trait Reset: Device {
	/// Restarts the device's controllers.
	fn reset(&mut self) -> Result;
}

/// `battery_voltage`, declared by `.battery()`.
#[diagnostic::on_unimplemented(
	message = "vehiqlabs_VCI_CAP_BATTERY is declared, so the device `{Self}` needs: impl Battery {{ fn battery_voltage(&self) -> Result<u32> }}"
)]
pub trait Battery: Device {
	/// The battery voltage in millivolts.
	fn battery_voltage(&self) -> Result<u32>;
}

/// `set_programming_voltage` and `programming_voltage`, declared by `.programming_voltage()`.
///
/// A mode the interface does not define and a voltage that does not fit the mode are `vehiqlabs_VCI_INVALID` before a call.
#[diagnostic::on_unimplemented(
	message = "vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE is declared, so the device `{Self}` needs: impl ProgrammingVoltage {{ fn \
	           set_programming_voltage(&mut self, pin: u32, mode: u32, millivolts: u32) -> Result; fn programming_voltage(&self) -> Result<u32> }}"
)]
pub trait ProgrammingVoltage: Device {
	/// Drives `pin` with `mode` and, for `vehiqlabs_VCI_PROGRAMMING_VOLTAGE`, `millivolts`.
	fn set_programming_voltage(&mut self, pin: u32, mode: u32, millivolts: u32) -> Result;

	/// The voltage on the driven pin in millivolts, 0 when it is off or grounded.
	fn programming_voltage(&self) -> Result<u32>;
}

/// `ignition_state`, declared by `.ignition()`.
#[diagnostic::on_unimplemented(
	message = "vehiqlabs_VCI_CAP_IGNITION is declared, so the device `{Self}` needs: impl Ignition {{ fn ignition_state(&self, pin: u32) -> Result<u32> }}"
)]
pub trait Ignition: Device {
	/// `vehiqlabs_VCI_IGNITION_OFF` or `vehiqlabs_VCI_IGNITION_ON` on `pin`.
	fn ignition_state(&self, pin: u32) -> Result<u32>;
}

/// `device_identity`, declared by `.identity()`.
#[diagnostic::on_unimplemented(
	message = "vehiqlabs_VCI_CAP_IDENTITY is declared, so the device `{Self}` needs: impl Identity {{ fn identity(&self) -> \
	           Result<vehiqlabs_vci_device_identity> }}"
)]
pub trait Identity: Device {
	/// The identity, the same every time.
	fn identity(&self) -> Result<vehiqlabs_vci_device_identity>;
}

/// `device_sign`, declared by `.sign()`.
#[diagnostic::on_unimplemented(
	message = "vehiqlabs_VCI_CAP_SIGN is declared, so the device `{Self}` needs: impl Sign {{ fn sign(&mut self, challenge: &vehiqlabs_vci_challenge) -> \
	           Result<vehiqlabs_vci_signature> }}"
)]
pub trait Sign: Identity {
	/// The signature of `challenge` with the key of the identity.
	fn sign(&mut self, challenge: &vehiqlabs_vci_challenge) -> Result<vehiqlabs_vci_signature>;
}

pub(crate) fn capabilities_of<I: Instance>(device: &I::Device) -> u64 {
	I::CAPABILITIES.bits() & device.capabilities()
}

pub(crate) unsafe fn device_of<'call, I: Instance>(handle: *mut vehiqlabs_vci_device, bit: u64) -> Result<&'call mut I::Device> {
	let device = unsafe { object_of::<I::Device, _>(handle) }?;
	if capabilities_of::<I>(device) & bit != bit {
		return Err(Error::Unsupported);
	}
	Ok(device)
}

const fn is_programming(mode: u32, millivolts: u32) -> bool {
	if mode == vehiqlabs_VCI_PROGRAMMING_VOLTAGE {
		millivolts != 0
	} else {
		(mode == vehiqlabs_VCI_PROGRAMMING_OFF || mode == vehiqlabs_VCI_PROGRAMMING_GROUND) && millivolts == 0
	}
}

pub(crate) unsafe extern "system" fn device_reset<I: Instance>(handle: *mut vehiqlabs_vci_device) -> i32
where
	I::Device: Reset,
{
	guarded(|| unsafe { device_of::<I>(handle, vehiqlabs_VCI_CAP_RESET) }?.reset())
}

pub(crate) unsafe extern "system" fn battery_voltage<I: Instance>(handle: *mut vehiqlabs_vci_device, millivolts: *mut u32) -> i32
where
	I::Device: Battery,
{
	guarded(|| {
		let device = unsafe { device_of::<I>(handle, vehiqlabs_VCI_CAP_BATTERY) }?;
		unsafe { given(millivolts, || device.battery_voltage()) }
	})
}

pub(crate) unsafe extern "system" fn set_programming_voltage<I: Instance>(handle: *mut vehiqlabs_vci_device, pin: u32, mode: u32, millivolts: u32) -> i32
where
	I::Device: ProgrammingVoltage,
{
	guarded(|| {
		let device = unsafe { device_of::<I>(handle, vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE) }?;
		valid(is_programming(mode, millivolts))?;
		device.set_programming_voltage(pin, mode, millivolts)
	})
}

pub(crate) unsafe extern "system" fn programming_voltage<I: Instance>(handle: *mut vehiqlabs_vci_device, millivolts: *mut u32) -> i32
where
	I::Device: ProgrammingVoltage,
{
	guarded(|| {
		let device = unsafe { device_of::<I>(handle, vehiqlabs_VCI_CAP_PROGRAMMING_VOLTAGE) }?;
		unsafe { given(millivolts, || device.programming_voltage()) }
	})
}

pub(crate) unsafe extern "system" fn ignition_state<I: Instance>(handle: *mut vehiqlabs_vci_device, pin: u32, state: *mut u32) -> i32
where
	I::Device: Ignition,
{
	guarded(|| {
		let device = unsafe { device_of::<I>(handle, vehiqlabs_VCI_CAP_IGNITION) }?;
		unsafe { given(state, || device.ignition_state(pin)) }
	})
}

pub(crate) unsafe extern "system" fn device_identity<I: Instance>(handle: *mut vehiqlabs_vci_device, identity: *mut vehiqlabs_vci_device_identity) -> i32
where
	I::Device: Identity,
{
	guarded(|| {
		let device = unsafe { device_of::<I>(handle, vehiqlabs_VCI_CAP_IDENTITY) }?;
		unsafe { given(identity, || device.identity()) }
	})
}

pub(crate) unsafe extern "system" fn device_sign<I: Instance>(
	handle: *mut vehiqlabs_vci_device,
	challenge: *const vehiqlabs_vci_challenge,
	signature: *mut vehiqlabs_vci_signature,
) -> i32
where
	I::Device: Sign,
{
	guarded(|| {
		let device = unsafe { device_of::<I>(handle, vehiqlabs_VCI_CAP_SIGN) }?;
		let challenge = unsafe { borrowed(challenge) }?;
		unsafe { given(signature, || device.sign(challenge)) }
	})
}
