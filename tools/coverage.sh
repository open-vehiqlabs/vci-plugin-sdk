#!/bin/sh
set -eu

llvm=${LLVM_BIN:-/usr/lib/llvm-18/bin}
build=${1:-build-coverage}
flags="-fprofile-instr-generate -fcoverage-mapping"

CC=clang CXX=clang++ CFLAGS="$flags" CXXFLAGS="$flags -stdlib=libc++" LDFLAGS="$flags -stdlib=libc++" \
	cmake -S . -B "$build" -DCMAKE_BUILD_TYPE=Debug -DCMAKE_COMPILE_WARNING_AS_ERROR=ON
cmake --build "$build" --target example_vci example_cpp_vci vehiqlabs_vci_wrapper_test
clang++ -std=c++23 -stdlib=libc++ -Iinclude tests/contract*.cpp -o "$build/contract" -ldl -pthread
clang++ -std=c++23 -stdlib=libc++ -Iinclude -Isample tests/samples*.cpp -o "$build/samples" -ldl

LLVM_PROFILE_FILE="$build/c-contract.profraw" "$build/contract" "$build/example_vci.so" --partner 2
LLVM_PROFILE_FILE="$build/c-basic.profraw" "$build/contract" "$build/example_vci.so" --device 2 --partner 1
LLVM_PROFILE_FILE="$build/c-sample.profraw" "$build/samples" "$build/example_vci.so" example_vci
LLVM_PROFILE_FILE="$build/cpp-contract.profraw" "$build/contract" "$build/example_cpp_vci.so" --partner 2
LLVM_PROFILE_FILE="$build/cpp-sample.profraw" "$build/samples" "$build/example_cpp_vci.so" example_cpp_vci
LLVM_PROFILE_FILE="$build/wrapper-test.profraw" "$build/vehiqlabs_vci_wrapper_test"

failed=0
measure() {
	"$llvm/llvm-profdata" merge -sparse "$build/$1"-*.profraw -o "$build/$1.profdata"
	"$llvm/llvm-cov" report "$build/$2" -instr-profile="$build/$1.profdata" $3 | tee "$build/$1.txt"
	total=$(grep '^TOTAL' "$build/$1.txt")
	if [ "$(echo "$total" | grep -o '100.00%' | wc -l)" -ne 4 ]; then
		echo "$1: regions, functions, lines and branches are not all covered"
		failed=1
	fi
}
measure c example_vci.so "sample/can.c sample/channel.c sample/example_vci.c sample/lock.c sample/uart.c"
measure cpp example_cpp_vci.so "sample/cpp"
measure wrapper vehiqlabs_vci_wrapper_test "$(echo include/vehiqlabs_vci*.hpp)"
exit $failed
