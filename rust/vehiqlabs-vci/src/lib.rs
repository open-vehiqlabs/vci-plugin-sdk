//! The Rust layer of the vehiqlabs VCI plug-in SDK.
//!
//! A plug-in implements [`Instance`], [`Device`] and the traits of its bus groups, declares its [`Capabilities`] and exports its entry with
//! [`entry!`]; the crate fills the table of [`abi`] from them. No panic leaves a function of the table: it becomes `vehiqlabs_VCI_IO`.

pub mod abi;
mod boundary;
mod can;
mod capabilities;
mod channel;
mod device;
mod entry;
mod error;
mod ethernet;
mod events;
mod instance;
mod j1850;
mod rules;
mod text;
mod uart;

pub use can::{CanChannel, CanDevice, CanFilter, CanRetime, CanRunning};
pub use capabilities::Capabilities;
pub use channel::{Channel, Flush};
pub use device::{Battery, Device, Identity, Ignition, ProgrammingVoltage, Reset, Sign};
#[doc(hidden)]
pub use entry::enter;
pub use error::{Error, Result};
pub use ethernet::{EthernetActivation, EthernetChannel, EthernetDevice, IpSocket};
pub use events::Events;
pub use instance::Instance;
pub use j1850::{J1850Channel, J1850Device, J1850Retime};
pub use text::Text;
pub use uart::{UartChannel, UartDevice, UartRetime};
