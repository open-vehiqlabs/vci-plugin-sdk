use crate::abi::{
	vehiqlabs_VCI_BUSY, vehiqlabs_VCI_CONFLICT, vehiqlabs_VCI_IN_USE, vehiqlabs_VCI_INVALID, vehiqlabs_VCI_IO, vehiqlabs_VCI_LOST, vehiqlabs_VCI_OK,
	vehiqlabs_VCI_UNSUPPORTED,
};

/// Every result of the interface but `vehiqlabs_VCI_OK`, which is `Ok` of [`Result`].
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(i32)]
pub enum Error {
	/// `vehiqlabs_VCI_BUSY`
	Busy = vehiqlabs_VCI_BUSY,
	/// `vehiqlabs_VCI_UNSUPPORTED`
	Unsupported = vehiqlabs_VCI_UNSUPPORTED,
	/// `vehiqlabs_VCI_IO`
	Io = vehiqlabs_VCI_IO,
	/// `vehiqlabs_VCI_LOST`
	Lost = vehiqlabs_VCI_LOST,
	/// `vehiqlabs_VCI_IN_USE`
	InUse = vehiqlabs_VCI_IN_USE,
	/// `vehiqlabs_VCI_INVALID`
	Invalid = vehiqlabs_VCI_INVALID,
	/// `vehiqlabs_VCI_CONFLICT`
	Conflict = vehiqlabs_VCI_CONFLICT,
}

impl core::fmt::Display for Error {
	fn fmt(&self, formatter: &mut core::fmt::Formatter<'_>) -> core::fmt::Result {
		formatter.write_str(match self {
			Self::Busy => "vehiqlabs_VCI_BUSY",
			Self::Unsupported => "vehiqlabs_VCI_UNSUPPORTED",
			Self::Io => "vehiqlabs_VCI_IO",
			Self::Lost => "vehiqlabs_VCI_LOST",
			Self::InUse => "vehiqlabs_VCI_IN_USE",
			Self::Invalid => "vehiqlabs_VCI_INVALID",
			Self::Conflict => "vehiqlabs_VCI_CONFLICT",
		})
	}
}

impl std::error::Error for Error {}

/// The answer of a member: a value, or the [`Error`] the function returns.
pub type Result<T = ()> = core::result::Result<T, Error>;

pub(crate) const fn code_of(answer: Result) -> i32 {
	match answer {
		Ok(()) => vehiqlabs_VCI_OK,
		Err(error) => error as i32,
	}
}

pub(crate) const fn valid(is_valid: bool) -> Result {
	if is_valid { Ok(()) } else { Err(Error::Invalid) }
}
