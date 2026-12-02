use crate::plugin::{Full, Plain};
use std::panic::catch_unwind;
use vehiqlabs_vci::{Capabilities, Instance};

type Declaration = fn() -> Capabilities<Full>;

#[test]
fn a_declaration_made_at_run_time_gives_the_bits_of_the_constant() {
	let full = Capabilities::<Full>::new()
		.reset()
		.battery()
		.programming_voltage()
		.ignition()
		.identity()
		.sign()
		.routing()
		.can()
		.can_fd()
		.can_filter()
		.can_running()
		.can_retime()
		.can_flush()
		.uart()
		.uart_five_baud()
		.uart_auto_baud()
		.uart_retime()
		.uart_flush()
		.j1850()
		.j1850_retime()
		.j1850_flush()
		.ethernet()
		.ethernet_activation()
		.ethernet_flush()
		.checked();
	assert_eq!(full.bits(), Full::CAPABILITIES.bits());
	let plain = Capabilities::<Plain>::new().can().uart().j1850().ethernet().checked();
	assert_eq!(plain.bits(), Plain::CAPABILITIES.bits());
	let flushed_first = Capabilities::<Plain>::new()
		.can_flush()
		.can()
		.uart_flush()
		.uart()
		.j1850_flush()
		.j1850()
		.ethernet_flush()
		.ethernet()
		.checked();
	assert_eq!(flushed_first.bits(), Full::CAPABILITIES.bits() & flushed_first.bits());
}

#[test]
fn a_declaration_that_breaks_a_rule_is_refused_by_its_check() {
	let refused: [Declaration; 16] = [
		|| Capabilities::new().routing(),
		|| Capabilities::new().can().sign(),
		|| Capabilities::new().uart().can_fd(),
		|| Capabilities::new().uart().can_filter(),
		|| Capabilities::new().uart().can_running(),
		|| Capabilities::new().uart().can_retime(),
		|| Capabilities::new().can().uart_five_baud(),
		|| Capabilities::new().uart().uart_auto_baud(),
		|| Capabilities::new().can().uart_retime(),
		|| Capabilities::new().can().j1850_retime(),
		|| Capabilities::new().can().ethernet_activation(),
		|| Capabilities::new().can().uart_flush(),
		|| Capabilities::new().can().uart().uart_flush(),
		|| Capabilities::new().can().can_flush().uart(),
		|| Capabilities::new().can().can_flush().j1850(),
		|| Capabilities::new().can().can_flush().ethernet(),
	];
	for (index, declaration) in refused.into_iter().enumerate() {
		assert!(catch_unwind(|| declaration().checked().bits()).is_err(), "declaration {index}");
	}
}
