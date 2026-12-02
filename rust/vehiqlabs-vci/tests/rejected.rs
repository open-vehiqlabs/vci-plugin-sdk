#[test]
#[cfg_attr(miri, ignore)]
fn a_plugin_that_breaks_a_capability_rule_does_not_compile() {
	trybuild::TestCases::new().compile_fail("tests/rejected/*.rs");
}
