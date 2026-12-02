include!("base/plugin.rs");

ethernet_group!();
line_flushes!();

plugin!(Capabilities::new().ethernet().ethernet_flush());
