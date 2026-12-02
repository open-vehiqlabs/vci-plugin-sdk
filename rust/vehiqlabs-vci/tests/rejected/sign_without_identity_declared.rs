include!("base/plugin.rs");

can_group!();
impl vehiqlabs_vci::Identity for Gadget {
	fn identity(&self) -> Result<vehiqlabs_vci::abi::vehiqlabs_vci_device_identity> {
		Ok(vehiqlabs_vci::abi::vehiqlabs_vci_device_identity::ZERO)
	}
}
impl vehiqlabs_vci::Sign for Gadget {
	fn sign(&mut self, _: &vehiqlabs_vci::abi::vehiqlabs_vci_challenge) -> Result<vehiqlabs_vci::abi::vehiqlabs_vci_signature> {
		Ok(vehiqlabs_vci::abi::vehiqlabs_vci_signature::ZERO)
	}
}

plugin!(Capabilities::new().can().sign());
