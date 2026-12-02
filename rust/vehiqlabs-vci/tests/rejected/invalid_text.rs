include!("base/plugin.rs");

can_group!();
const NAME: vehiqlabs_vci::Text = vehiqlabs_vci::Text::new("it's");
const _: vehiqlabs_vci::Text = NAME;

plugin!(Capabilities::new().can());
