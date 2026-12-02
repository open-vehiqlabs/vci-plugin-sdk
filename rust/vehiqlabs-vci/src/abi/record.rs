pub(crate) trait Zero {
	const ZERO: Self;
}

macro_rules! zero_numbers {
	($($number:ty),*) => {
		$(impl Zero for $number {
			const ZERO: Self = 0;
		})*
	};
}

zero_numbers!(i8, u8, u16, u32, u64);

impl<T: Zero, const N: usize> Zero for [T; N] {
	const ZERO: Self = [T::ZERO; N];
}

impl<T> Zero for Option<T> {
	const ZERO: Self = None;
}

impl<T> Zero for *mut T {
	const ZERO: Self = core::ptr::null_mut();
}

macro_rules! records {
	($($(#[$meta:meta])* pub struct $name:ident { $(pub $field:ident: $type:ty,)* })*) => {
		$(
			$(#[$meta])*
			#[repr(C)]
			pub struct $name {
				$(pub $field: $type,)*
			}

			impl $name {
				/// The record with every field zero.
				pub const ZERO: Self = Self { $($field: <$type as $crate::abi::record::Zero>::ZERO,)* };
			}

			impl $crate::abi::record::Zero for $name {
				const ZERO: Self = Self::ZERO;
			}
		)*

		#[cfg(test)]
		pub(super) const LAYOUTS: &[$crate::abi::layout::Layout] = &[$($crate::abi::layout::Layout {
			name: stringify!($name),
			size: size_of::<$name>(),
			align: align_of::<$name>(),
			fields: &[$($crate::abi::layout::Field {
				name: stringify!($field),
				offset: core::mem::offset_of!($name, $field),
				size: size_of::<$type>(),
				type_name: stringify!($type),
			},)*],
		},)*];
	};
}

macro_rules! aliases {
	($(pub type $name:ident = $type:ty;)*) => {
		$(pub type $name = $type;)*

		#[cfg(test)]
		pub(super) const ALIASES: &[(&str, &str)] = &[$((stringify!($name), stringify!($type)),)*];
	};
}

macro_rules! constants {
	($(pub const $name:ident: $type:ty = $value:expr;)*) => {
		$(pub const $name: $type = $value;)*

		#[cfg(test)]
		#[allow(clippy::cast_lossless, clippy::cast_possible_wrap)]
		pub(super) const VALUES: &[(&str, i128)] = &[$((stringify!($name), $name as i128),)*];
	};
}
