#!/usr/bin/env bash
set -euo pipefail
package_dir="$(cd -- "$(dirname -- "$0")/.." && pwd)"
test_dir="$package_dir/build-tests"
mkdir -p "$test_dir"
g++ -std=c++20 -O2 -Wall -Wextra -Werror -pedantic \
  -I "$package_dir/overlay/MD.emu/src/main" \
  "$package_dir/tests/ram_search_test.cpp" -o "$test_dir/ram_search_test"
"$test_dir/ram_search_test"
