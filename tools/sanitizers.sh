#!/bin/sh
set -eu

compiler=${1:-clang}
shift || true
modes="$*"
build=build-sanitizers-$compiler${modes:+-modes}
flags="-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -g"
library=""
if [ "$compiler" = clang ]; then
	c=clang
	cxx=clang++
	library="-stdlib=libc++"
else
	c=gcc
	cxx=g++
fi

CC=$c CXX=$cxx CFLAGS="$flags" CXXFLAGS="$flags $library $modes" LDFLAGS="-fsanitize=address,undefined $library" \
	cmake -S . -B "$build" -DCMAKE_BUILD_TYPE=Debug -DCMAKE_COMPILE_WARNING_AS_ERROR=ON -Dvehiqlabs_VCI_STATIC_RUNTIME=OFF
cmake --build "$build"
ASAN_OPTIONS=detect_leaks=1 ctest --test-dir "$build" --output-on-failure --exclude-regex vehiqlabs_vci_rejected
