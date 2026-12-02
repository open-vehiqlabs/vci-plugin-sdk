use crate::abi::vehiqlabs_VCI_TEXT_SIZE;
use core::ffi::c_char;

/// The text of a 64-byte text field: 1 to 63 printable ASCII characters without the apostrophe.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Text {
	bytes: [u8; vehiqlabs_VCI_TEXT_SIZE],
}

impl Text {
	/// Makes a text in a constant, which does not compile for a value that breaks the rule.
	///
	/// # Panics
	///
	/// When `value` is no text; [`Text::of`] checks a value at run time instead.
	#[must_use]
	pub const fn new(value: &str) -> Self {
		match Self::of(value) {
			Some(text) => text,
			None => panic!("a text holds 1 to 63 printable ASCII characters without apostrophe"),
		}
	}

	/// The text of `value`, or `None` when `value` breaks the rule.
	#[must_use]
	pub const fn of(value: &str) -> Option<Self> {
		let characters = value.as_bytes();
		if characters.is_empty() || characters.len() >= vehiqlabs_VCI_TEXT_SIZE {
			return None;
		}
		let mut bytes = [0; vehiqlabs_VCI_TEXT_SIZE];
		let mut index = 0;
		while index < characters.len() {
			let character = characters[index];
			if character < 0x20 || character > 0x7E || character == b'\'' {
				return None;
			}
			bytes[index] = character;
			index += 1;
		}
		Some(Self { bytes })
	}

	/// Fills a text field of a record with the text, its NUL and zeros after it.
	pub fn write(&self, field: &mut [c_char; vehiqlabs_VCI_TEXT_SIZE]) {
		for (target, byte) in field.iter_mut().zip(self.bytes) {
			*target = c_char::from_ne_bytes([byte]);
		}
	}
}
