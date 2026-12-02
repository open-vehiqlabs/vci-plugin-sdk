include!("base/plugin.rs");

ethernet_group!();

plugin!(Capabilities::new().ethernet().ethernet_activation());
