#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
if ! pkg-config --exists lua5.4; then
  echo "Lua 5.4 development headers are required (e.g. liblua5.4-dev on Debian)." >&2
  exit 1
fi
read -r -a cflags <<< "$(pkg-config --cflags lua5.4)"
read -r -a libs <<< "$(pkg-config --libs lua5.4)"
binary="$(mktemp)"
trap 'rm -f "$binary"' EXIT
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror "${cflags[@]}" \
  -I"$root/include" "$root/test/native/lua_vm_spike.cpp" "${libs[@]}" -o "$binary"
"$binary"
