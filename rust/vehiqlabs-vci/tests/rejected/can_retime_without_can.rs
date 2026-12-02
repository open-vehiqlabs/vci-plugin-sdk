include!("base/plugin.rs");

can_group!();
impl vehiqlabs_vci::CanRetime for Line {
	fn set_timing(&self, _: &vehiqlabs_vci::abi::vehiqlabs_vci_can_timing, _: &vehiqlabs_vci::abi::vehiqlabs_vci_can_timing) -> Result {
		Ok(())
	}
}

plugin!(Capabilities::new().can_retime());
