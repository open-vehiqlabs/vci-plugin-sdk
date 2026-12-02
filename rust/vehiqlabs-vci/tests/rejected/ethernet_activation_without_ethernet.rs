include!("base/plugin.rs");

can_group!();
ethernet_group!();
impl vehiqlabs_vci::EthernetActivation for Line {
	fn set_activation(&self, _: bool) -> Result {
		Ok(())
	}
}

plugin!(Capabilities::new().can().ethernet_activation());
