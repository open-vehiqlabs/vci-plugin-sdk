include!("base/plugin.rs");

uart_group!();

plugin!(Capabilities::new().uart().uart_retime());
