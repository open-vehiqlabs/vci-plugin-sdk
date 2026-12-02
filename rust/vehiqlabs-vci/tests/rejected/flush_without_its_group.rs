include!("base/plugin.rs");

can_group!();
impl vehiqlabs_vci::Flush for Line {
	fn flush(&self) -> Result {
		Ok(())
	}
}

plugin!(Capabilities::new().routing().can_flush());
