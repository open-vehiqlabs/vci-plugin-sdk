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

fn constant_of(line: &str) -> Option<String> {
	let (name, value) = line.strip_prefix("#define ")?.split_once(' ')?;
	let value = value.trim();
	let (kind, literal) = if value.starts_with('"') {
		("&str", value)
	} else if let Some(digits) = value.strip_prefix("UINT64_C(").and_then(|rest| rest.strip_suffix(')')) {
		("u64", digits)
	} else {
		("u32", value.strip_suffix('u')?)
	};
	Some(format!("pub const {name}: {kind} = {literal};\n"))
}

fn main() {
	let facts = facts_file();
	println!("cargo::rerun-if-changed={}", facts.display());
	let constants: String = fs::read_to_string(&facts).unwrap().lines().filter_map(constant_of).collect();
	fs::write(PathBuf::from(env::var_os("OUT_DIR").unwrap()).join("example_devices.rs"), constants).unwrap();
}
