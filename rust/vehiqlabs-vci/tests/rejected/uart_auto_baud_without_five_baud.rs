include!("base/plugin.rs");

can_group!();

plugin!(Capabilities::new().can().uart_auto_baud());
