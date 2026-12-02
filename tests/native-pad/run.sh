#!/usr/bin/env bash
set -euo pipefail
test_dir="$(cd -- "$(dirname -- "$0")" && pwd)"
core_dir="$1/MD.emu/src/genplus-gx/input_hw"
mkdir -p "$test_dir/../../build-tests"
c++ -std=c++20 -O2 -I"$test_dir" -I"$core_dir" "$test_dir/test.cpp" "$core_dir/gamepad.cc" -o "$test_dir/../../build-tests/native-pad-test"
"$test_dir/../../build-tests/native-pad-test"
