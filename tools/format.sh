#!/bin/sh
set -eu

find include sample tests \( -name '*.c' -o -name '*.h' -o -name '*.cpp' -o -name '*.hpp' \) -print0 | xargs -0 clang-format-18 --style=file --dry-run --Werror
