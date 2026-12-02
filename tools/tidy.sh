#!/bin/sh
set -eu

build=${1:-build-tidy}
CC=clang CXX=clang++ CXXFLAGS="-stdlib=libc++" LDFLAGS="-stdlib=libc++" \
	cmake -S . -B "$build" -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
mkdir -p "$build/tidy"
python3 - "$build/compile_commands.json" "$build/tidy/compile_commands.json" <<'PYTHON'
import json
import sys

commands = json.load(open(sys.argv[1]))
kept = []
variants = set()
for command in commands:
    variant = (command['file'], tuple(sorted(argument for argument in command['command'].split() if argument.startswith('-D'))))
    if '-DREJECTED_' not in command['command'] and variant not in variants:
        variants.add(variant)
        kept.append(command)
json.dump(kept, open(sys.argv[2], 'w'), indent=1)
PYTHON
failed=0
clang-tidy-18 --quiet include/vehiqlabs_vci*.hpp -- -x c++ -std=c++23 -stdlib=libc++ -Iinclude || failed=1
clang-tidy-18 --quiet -p "$build/tidy" sample/cpp/*.cpp tests/*.cpp || failed=1
clang-tidy-18 --quiet -p "$build/tidy" --config-file=tools/tidy-c.yaml sample/*.c || failed=1
exit $failed
