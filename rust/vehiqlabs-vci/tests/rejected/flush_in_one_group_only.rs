include!("base/plugin.rs");

can_group!();
uart_group!();
line_flushes!();

plugin!(Capabilities::new().can().can_flush().uart());
