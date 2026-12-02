use crate::lines::Line;
use vehiqlabs_vci::abi::{
	vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO, vehiqlabs_vci_can_setup, vehiqlabs_vci_channel_info, vehiqlabs_vci_device_entry, vehiqlabs_vci_device_info,
	vehiqlabs_vci_host, vehiqlabs_vci_module_type, vehiqlabs_vci_route,
};
use vehiqlabs_vci::{CanDevice, Capabilities, Device, Instance, Result};

pub struct Bare;

impl Instance for Bare {
	type Device = Bare;

	const CAPABILITIES: Capabilities<Self> = Capabilities::new().can();

	fn open(_: &vehiqlabs_vci_host, _: &str) -> Result<Self> {
		Ok(Self)
	}

	fn module_types(&self) -> Result<Vec<vehiqlabs_vci_module_type>> {
		Ok(Vec::new())
	}

	fn module_routes(&self, _: u32) -> Result<Vec<vehiqlabs_vci_route>> {
		Ok(Vec::new())
	}

	fn devices(&self) -> Result<Vec<vehiqlabs_vci_device_entry>> {
		Ok(Vec::new())
	}

	fn device_open(&mut self, _: u64, _: &mut vehiqlabs_vci_device_info) -> Result<Self> {
		Ok(Self)
	}
}

impl Device for Bare {}

impl CanDevice for Bare {
	type Channel = Line;

	fn can_check(&self, _: &vehiqlabs_vci_can_setup) -> Result {
		Ok(())
	}

	fn can_open(&mut self, _: &vehiqlabs_vci_can_setup, info: &mut vehiqlabs_vci_channel_info) -> Result<Line> {
		info.flags = vehiqlabs_VCI_CHANNEL_INFO_FLAG_ECHO;
		Ok(Line { is_failing: false })
	}
}
