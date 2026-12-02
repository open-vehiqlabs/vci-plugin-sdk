include!("base/plugin.rs");

can_group!();
uart_group!();
impl vehiqlabs_vci::UartRetime for Line {
	fn set_baud_rate(&self, _: u32) -> Result {
		Ok(())
	}
}

plugin!(Capabilities::new().can().uart_retime());
