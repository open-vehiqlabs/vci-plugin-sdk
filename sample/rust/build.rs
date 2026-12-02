use std::env;
use std::fs;
use std::path::PathBuf;

fn facts_file() -> PathBuf {
	let folder = PathBuf::from(env::var_os("CARGO_MANIFEST_DIR").unwrap());
	[folder.join("example_devices.h"), folder.join("../example_devices.h")]
		.into_iter()
		.find(|path| path.exists())
		.expect("example_devices.h is beside Cargo.toml or in the folder above it")
}

fn constant_of(name: &str, value: &str) -> Option<String> {
	if value.len() >= 2 && value.starts_with('"') && value.ends_with('"') {
		return Some(format!("pub const {name}: &str = {value};\n"));
	}
	let (kind, digits) = match value.strip_prefix("UINT64_C(").and_then(|rest| rest.strip_suffix(')')) {
		Some(digits) => ("u64", digits),
		None => ("u32", value.strip_suffix('u')?),
	};
	let is_number = !digits.is_empty() && digits.bytes().all(|byte| byte.is_ascii_alphanumeric());
	is_number.then(|| format!("pub const {name}: {kind} = {digits};\n"))
}

fn main() {
	let facts = facts_file();
	println!("cargo::rerun-if-changed={}", facts.display());
	let text = fs::read_to_string(&facts).unwrap();
	let guard = text
		.lines()
		.find_map(|line| line.strip_prefix("#ifndef "))
		.unwrap_or_default()
		.trim()
		.to_owned();
	let mut constants = String::new();
	for (number, line) in (1..).zip(text.lines()) {
		let Some(definition) = line.strip_prefix("#define ") else { continue };
		let (name, value) = definition.split_once(' ').unwrap_or((definition, ""));
		if name == guard {
			continue;
		}
		let constant = constant_of(name, value.trim());
		constants += &constant.unwrap_or_else(|| panic!("{}:{number}: cannot turn this definition into a Rust constant: {line}", facts.display()));
	}
	fs::write(PathBuf::from(env::var_os("OUT_DIR").unwrap()).join("example_devices.rs"), constants).unwrap();
}
