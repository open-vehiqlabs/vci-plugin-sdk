#!/bin/sh
set -eu

rename_sample() {
	for file in yours/example_*; do
		mv "$file" "yours/yours_${file#yours/example_}"
	done
	sed -i 's/example_/yours_/g; s/EXAMPLE_/YOURS_/g; s/Example/Yours/g' yours/*
}

rm -rf yours yours_vci.so contract
c++ -std=c++23 -Iinclude tests/contract*.cpp -o contract -ldl -pthread

mkdir yours
cp sample/example_devices.h sample/example_vci.h sample/example_vci.c sample/channel.c sample/lock.c sample/can.c sample/uart.c sample/exports.def yours/
rename_sample
cc -std=c11 -O2 -fPIC -shared -fvisibility=hidden -Iinclude yours/*.c -o yours_vci.so -lpthread
./contract ./yours_vci.so
rm -rf yours yours_vci.so

mkdir yours
cp sample/example_devices.h sample/cpp/can_checks.hpp sample/cpp/event_queue.hpp sample/cpp/example_cpp_vci.hpp sample/cpp/example_cpp_vci.cpp sample/cpp/channel.cpp sample/cpp/can.cpp sample/exports.def yours/
rename_sample
c++ -std=c++23 -O2 -fPIC -shared -fvisibility=hidden -Iinclude yours/*.cpp -o yours_vci.so -static-libstdc++ -static-libgcc -Wl,--exclude-libs,ALL -lpthread
./contract ./yours_vci.so
rm -rf yours yours_vci.so

mkdir yours
cp sample/example_devices.h sample/rust/Cargo.toml sample/rust/build.rs sample/rust/example_rust_vci.rs sample/rust/channel.rs sample/rust/can.rs yours/
sed -i 's|path = "../../rust/vehiqlabs-vci"|path = "../rust/vehiqlabs-vci"|' yours/Cargo.toml
rename_sample
cargo build --release --manifest-path yours/Cargo.toml
./contract yours/target/release/libyours_rust_vci.so
rm -rf yours contract
