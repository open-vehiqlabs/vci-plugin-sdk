#!/bin/sh
set -eu

build=${1:-build-rust-coverage}
crate=rust/vehiqlabs-vci/Cargo.toml
sample=sample/rust/Cargo.toml
full="--ignore-filename-regex /tests/|build\.rs --fail-under-lines 100 --fail-under-functions 100 --fail-under-regions 100"
rm -rf "$build"
mkdir -p "$build"

CARGO_TARGET_DIR="$PWD/$build/crate" cargo llvm-cov --locked --manifest-path "$crate" --lib --test table $full

c++ -std=c++23 -Iinclude tests/contract*.cpp -o "$build/contract" -ldl -pthread
c++ -std=c++23 -Iinclude -Isample tests/samples*.cpp -o "$build/samples" -ldl
export CARGO_TARGET_DIR="$PWD/$build/sample"
eval "$(cargo llvm-cov show-env --sh --manifest-path "$sample")"
cargo build --locked --manifest-path "$sample"
plugin="$CARGO_TARGET_DIR/debug/libexample_rust_vci.so"
"$build/contract" "$plugin" --partner 2
"$build/contract" "$plugin" --device 2 --partner 1
"$build/samples" "$plugin" example_rust_vci
cargo llvm-cov report --manifest-path "$sample" $full
