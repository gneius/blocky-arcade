#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
lua="$root/lib/arcade_lua/src"
for source in "$lua"/*.c; do
  "${CC:-cc}" -std=c99 -O2 -I"$lua" -c "$source" -o "$tmp/$(basename "$source" .c).o"
done
for test in lua_vm_spike lua_game_runtime_tests; do
  "${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -I"$lua" -I"$root/include" \
    "$root/src/runtime/LuaGameRuntime.cpp" "$root/test/native/$test.cpp" "$tmp"/*.o -lm -o "$tmp/$test"
  "$tmp/$test"
done

"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -I"$lua" -I"$root/include" \
  "$root/src/runtime/LuaGameRuntime.cpp" "$root/src/StackGame.cpp" "$root/test/native/stack_lua_parity_tests.cpp" "$tmp"/*.o -lm -o "$tmp/stack_parity"
"$tmp/stack_parity" "$root/games/tower_stack/main.lua"

"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -I"$lua" -I"$root/include" \
  "$root/src/runtime/LuaGameRuntime.cpp" "$root/src/RacingGame.cpp" "$root/test/native/lua_racing_parity.cpp" "$tmp"/*.o -lm -o "$tmp/racing_parity"
"$tmp/racing_parity" "$root/games/traffic-racer/main.lua"


"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -I"$lua" -I"$root/include" \
  "$root/src/runtime/LuaGameRuntime.cpp" "$root/src/BirdGame.cpp" "$root/test/native/lua_bird_parity.cpp" "$tmp"/*.o -lm -o "$tmp/bird_parity"
"$tmp/bird_parity" "$root/games/blocky_bird/main.lua"


"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -I"$lua" -I"$root/include" \
  "$root/src/runtime/LuaGameRuntime.cpp" "$root/src/DinoGame.cpp" "$root/test/native/lua_dino_parity.cpp" "$tmp"/*.o -lm -o "$tmp/dino_parity"
"$tmp/dino_parity" "$root/games/dino_dash/main.lua"

"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -I"$lua" -I"$root/include" \
  "$root/src/runtime/LuaGameRuntime.cpp" "$root/src/TetrisGame.cpp" "$root/test/native/lua_tetris_parity.cpp" "$tmp"/*.o -lm -o "$tmp/tetris_parity"
"$tmp/tetris_parity" "$root/games/tetris/main.lua"


"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -I"$lua" -I"$root/include" \
  "$root/src/runtime/LuaGameRuntime.cpp" "$root/src/ShooterGame.cpp" "$root/test/native/lua_shooter_parity.cpp" "$tmp"/*.o -lm -o "$tmp/shooter_parity"
"$tmp/shooter_parity" "$root/games/space_shooter/main.lua"

"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -I"$root/include" "$root/test/native/package_format_tests.cpp" -o "$tmp/package_format"
"$tmp/package_format"

"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -I"$lua" -I"$root/include" -I"$root/test/native/stubs" \
  "$root/src/runtime/LuaGameRuntime.cpp" "$root/src/runtime/TftGraphics.cpp" \
  "$root/src/BirdGame.cpp" "$root/src/DinoGame.cpp" "$root/src/StackGame.cpp" "$root/src/TetrisGame.cpp" \
  "$root/src/ShooterGame.cpp" "$root/src/RacingGame.cpp" "$root/src/Renderer.cpp" "$root/src/BatteryGauge.cpp" \
  "$root/test/native/lua_visual_parity.cpp" "$tmp"/*.o -lm -o "$tmp/visual_parity"
"$tmp/visual_parity" "$root"
