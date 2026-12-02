use crate::abi::{vehiqlabs_VCI_CONNECTOR_DEVICE, vehiqlabs_VCI_CONNECTOR_VEHICLE};

pub(crate) const fn is_connector(connector: u32) -> bool {
	connector == vehiqlabs_VCI_CONNECTOR_VEHICLE || connector == vehiqlabs_VCI_CONNECTOR_DEVICE
}

pub(crate) fn is_zero<T: Default + PartialEq>(values: &[T]) -> bool {
	values.iter().all(|value| *value == T::default())
}
