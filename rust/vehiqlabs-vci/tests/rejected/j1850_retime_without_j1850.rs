include!("base/plugin.rs");

can_group!();
j1850_group!();
impl vehiqlabs_vci::J1850Retime for Line {
	fn set_bit_rate(&self, _: u32) -> Result {
		Ok(())
	}
}

plugin!(Capabilities::new().can().j1850_retime());
