include!("base/plugin.rs");

j1850_group!();

plugin!(Capabilities::new().j1850().j1850_retime());
