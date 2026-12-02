use std::collections::BTreeSet;
use std::fmt::Write as _;
use std::fs;
use std::path::{Path, PathBuf};
use std::process::Command;

mod c_type;

use c_type::c_type_of;

pub struct Layout {
	pub name: &'static str,
	pub size: usize,
	pub align: usize,
	pub fields: &'static [Field],
}

pub struct Field {
	pub name: &'static str,
	pub offset: usize,
	pub size: usize,
	pub type_name: &'static str,
}

fn layouts() -> Vec<&'static Layout> {
	[
		super::LAYOUTS,
		super::core_records::LAYOUTS,
		super::can::LAYOUTS,
		super::uart::LAYOUTS,
		super::j1850::LAYOUTS,
		super::ethernet::LAYOUTS,
	]
	.into_iter()
	.flatten()
	.collect()
}

fn values() -> Vec<(&'static str, i128)> {
	[
		super::VALUES,
		super::base::VALUES,
		super::core_records::VALUES,
		super::can::VALUES,
		super::uart::VALUES,
		super::j1850::VALUES,
		super::ethernet::VALUES,
	]
	.into_iter()
	.flatten()
	.copied()
	.collect()
}

fn include_folder() -> PathBuf {
	Path::new(env!("CARGO_MANIFEST_DIR")).join("../../include")
}

fn headers() -> String {
	let mut text = String::new();
	for entry in fs::read_dir(include_folder()).unwrap() {
		let path = entry.unwrap().path();
		if path.extension().is_some_and(|extension| extension == "h") {
			text += &fs::read_to_string(path).unwrap();
		}
	}
	text
}

fn layout_program() -> String {
	let mut source = String::from("#include <stddef.h>\n#include <string.h>\n#include \"vehiqlabs_vci.h\"\n");
	for layout in layouts() {
		let name = layout.name;
		writeln!(source, "_Static_assert(sizeof({name}) == {}, \"{name} size\");", layout.size).unwrap();
		writeln!(source, "_Static_assert(_Alignof({name}) == {}, \"{name} alignment\");", layout.align).unwrap();
		for field in layout.fields {
			let (field_name, offset, size) = (field.name, field.offset, field.size);
			let c_type = c_type_of(field.type_name);
			writeln!(
				source,
				"_Static_assert(offsetof({name}, {field_name}) == {offset}, \"{name}.{field_name} offset\");"
			)
			.unwrap();
			writeln!(
				source,
				"_Static_assert(sizeof((({name}*)0)->{field_name}) == {size}, \"{name}.{field_name} size\");"
			)
			.unwrap();
			writeln!(
				source,
				"_Static_assert(_Generic((({name}*)0)->{field_name}, {c_type}: 1, default: 0), \"{name}.{field_name} type\");"
			)
			.unwrap();
		}
	}
	for (name, type_name) in super::ALIASES {
		let c_type = c_type_of(type_name);
		writeln!(source, "_Static_assert(_Generic(({name})0, {c_type}: 1, default: 0), \"{name} type\");").unwrap();
	}
	for (name, value) in values() {
		writeln!(
			source,
			"_Static_assert((unsigned long long)({name}) == {}ull, \"{name}\");",
			u128::try_from(value).unwrap()
		)
		.unwrap();
	}
	for major in 0..3_u16 {
		for minor in 0..3_u16 {
			let compatible = u8::from(super::vehiqlabs_VCI_ABI_COMPATIBLE(major, minor));
			writeln!(
				source,
				"_Static_assert(vehiqlabs_VCI_ABI_COMPATIBLE({major}u, {minor}u) == {compatible}, \"compatible {major}.{minor}\");"
			)
			.unwrap();
		}
	}
	writeln!(
		source,
		"int main(void) {{ return strcmp(vehiqlabs_VCI_SIGN_CONTEXT, \"{}\") != 0; }}",
		super::vehiqlabs_VCI_SIGN_CONTEXT
	)
	.unwrap();
	source
}

#[cfg(not(target_env = "msvc"))]
fn compiler(source: &Path, program: &Path) -> Command {
	let mut command = Command::new(std::env::var_os("CC").unwrap_or_else(|| "cc".into()));
	command.arg("-std=c11").arg("-I").arg(include_folder()).arg(source).arg("-o").arg(program);
	command
}

#[cfg(target_env = "msvc")]
fn compiler(source: &Path, program: &Path) -> Command {
	let target = format!("{}-pc-windows-msvc", std::env::consts::ARCH);
	let mut command = cc::windows_registry::find_tool(&target, "cl.exe").unwrap().to_command();
	let objects = program.with_extension("obj");
	command.arg("/nologo").arg("/std:c11").arg("/I").arg(include_folder()).arg(source);
	command.arg(format!("/Fo{}", objects.display())).arg(format!("/Fe{}", program.display()));
	command
}

#[test]
#[cfg_attr(miri, ignore)]
fn every_record_value_and_table_slot_matches_the_c_headers() {
	let folder = std::env::temp_dir().join(format!("vehiqlabs-vci-layout-{}", std::process::id()));
	fs::create_dir_all(&folder).unwrap();
	let source = folder.join("layout.c");
	let program = folder.join("layout.exe");
	fs::write(&source, layout_program()).unwrap();
	let compiled = compiler(&source, &program).output().unwrap();
	assert!(
		compiled.status.success(),
		"{}{}",
		String::from_utf8_lossy(&compiled.stdout),
		String::from_utf8_lossy(&compiled.stderr)
	);
	assert!(Command::new(&program).status().unwrap().success(), "vehiqlabs_VCI_SIGN_CONTEXT differs");
	fs::remove_dir_all(folder).unwrap();
}

#[test]
fn every_record_is_tiled_by_its_fields() {
	for layout in layouts() {
		let mut end = 0;
		for field in layout.fields {
			assert_eq!(field.offset, end, "{}.{} follows the field before it", layout.name, field.name);
			end += field.size;
		}
		assert_eq!(end, layout.size, "{} has no padding", layout.name);
	}
}

#[test]
#[cfg_attr(miri, ignore)]
fn the_c_headers_declare_nothing_else() {
	let headers = headers();
	let records: BTreeSet<String> = layouts().iter().map(|layout| layout.name.to_owned()).collect();
	let structs: BTreeSet<String> = headers
		.lines()
		.filter(|line| line.ends_with('{'))
		.filter_map(|line| line.strip_prefix("typedef struct "))
		.map(|rest| rest.trim_end_matches([' ', '{']).to_owned())
		.collect();
	assert_eq!(structs, records);
	let mut values: BTreeSet<String> = values().iter().map(|(name, _)| (*name).to_owned()).collect();
	values.insert(String::from("vehiqlabs_VCI_SIGN_CONTEXT"));
	let defines: BTreeSet<String> = headers
		.lines()
		.filter_map(|line| line.strip_prefix("#define "))
		.filter(|rest| {
			rest.split_once(' ')
				.is_some_and(|(name, value)| !name.contains('(') && !value.starts_with("__") && !value.starts_with("extern"))
		})
		.map(|rest| rest.split(' ').next().unwrap().to_owned())
		.collect();
	assert_eq!(defines, values);
}
