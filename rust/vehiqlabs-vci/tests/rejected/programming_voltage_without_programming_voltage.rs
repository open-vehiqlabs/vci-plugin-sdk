include!("base/plugin.rs");

can_group!();

plugin!(Capabilities::new().can().programming_voltage());
