#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
lua="$root/lib/arcade_lua/src"
for source in "$lua"/*.c; do
  "${CC:-cc}" -std=c99 -O2 -I"$lua" -c "$source" -o "$tmp/$(basename "$source" .c).o"
done
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -I"$root/include" "$root/test/native/rhythm_buttons_tests.cpp" -o "$tmp/rhythm_buttons"
"$tmp/rhythm_buttons"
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

# Build the manifest-generated catalog on host and verify native menu metadata.
python3 "$root/tools/embed_games.py" "$root" "$tmp/ArcadeBuiltinSources.h"
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -DARCADE_LUA_ARCADE \
  -I"$root/include" -I"$tmp" "$root/src/runtime/GameCatalog.cpp" \
  "$root/test/native/builtin_catalog_tests.cpp" -o "$tmp/builtin_catalog"

# Exercise the promoted flash-resident games through the production VM.
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -DARCADE_LUA_ARCADE \
  -I"$lua" -I"$root/include" -I"$tmp" "$root/src/runtime/GameCatalog.cpp" \
  "$root/src/runtime/LuaGameRuntime.cpp" "$root/test/native/builtin_runtime_tests.cpp" "$tmp"/*.o -lm -o "$tmp/builtin_runtime"
"$tmp/builtin_runtime"
"$tmp/builtin_catalog"

# Generate package fixtures with the actual developer tool.
python3 "$root/tools/pack_game.py" "$root/examples/tap_target/manifest.json" "$tmp/v1.arcade"
python3 - "$root" "$tmp" <<'PY'
import importlib.util, json, pathlib, sys
root, tmp = map(pathlib.Path, sys.argv[1:])
spec = importlib.util.spec_from_file_location("packer", root/"tools/pack_game.py")
packer = importlib.util.module_from_spec(spec)
spec.loader.exec_module(packer)
manifest = json.loads((root/"examples/tap_target/manifest.json").read_text())
source = (root/"examples/tap_target/main.lua").read_bytes()
manifest["version"] = 2
(tmp/"v2.arcade").write_bytes(packer.build(manifest, source))
(tmp/"invalid.arcade").write_bytes(packer.build(manifest, b"return +"))
# Test-only: simulate a previously uploaded copy from before promotion.
brick = json.loads((root/"games/brick_blaster/manifest.json").read_text())
packer.RESERVED.remove("brick_blaster")
(tmp/"old_brick.arcade").write_bytes(packer.build(brick, (root/"games/brick_blaster/main.lua").read_bytes()))
for game in ("beat_rush", "dragon_rider", "penguin_post", "power_flow"):
    directory = root / "games" / game
    old = json.loads((directory / "manifest.json").read_text())
    try:
        packer.build(old, (directory / "main.lua").read_bytes())
    except ValueError as exc:
        assert "reserved built-in ID" in str(exc)
    else:
        raise AssertionError(f"{game} was not reserved")
    # Override only for a migration fixture representing an old uploaded copy.
    packer.RESERVED.remove(game)
    (tmp / (game + ".arcade")).write_bytes(packer.build(old, (directory / "main.lua").read_bytes()))
PY
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -DARCADE_LUA_ARCADE \
  -I"$lua" -I"$root/include" -I"$root/test/native/fs_stubs" \
  "$root/src/runtime/PackageStore.cpp" "$root/src/runtime/LuaGameRuntime.cpp" \
  "$root/test/native/package_store_tests.cpp" "$tmp"/*.o -lm -lmbedcrypto -o "$tmp/package_store"
"$tmp/package_store" "$tmp/flash" "$tmp/v1.arcade" "$tmp/v2.arcade" "$tmp/invalid.arcade" "$tmp/old_brick.arcade" "$tmp/beat_rush.arcade" "$tmp/dragon_rider.arcade" "$tmp/penguin_post.arcade" "$tmp/power_flow.arcade"
# Validate syntax of the exact JS embedded in the device portal.
python3 - "$root" "$tmp" <<'PY'
import pathlib, sys
root, tmp = map(pathlib.Path, sys.argv[1:])
html = (root/"include/runtime/PortalPage.h").read_text()
(tmp/"portal.js").write_text(html.split("<script>", 1)[1].split("</script>", 1)[0])
PY
node --check "$tmp/portal.js"
node "$root/test/native/portal_state_tests.js" "$tmp/portal.js"

# Exercise Brick Blaster against the vendored interpreter and production adapter.
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -I"$lua" -I"$root/include" \
  "$root/src/runtime/LuaGameRuntime.cpp" "$root/test/native/brick_blaster_tests.cpp" "$tmp"/*.o -lm -o "$tmp/brick_blaster"
"$tmp/brick_blaster" "$root/games/brick_blaster/main.lua"

# Beat Rush runs in the actual production Lua adapter, including edge timing.
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -I"$lua" -I"$root/include" \
  "$root/src/runtime/LuaGameRuntime.cpp" "$root/test/native/beat_rush_tests.cpp" "$tmp"/*.o -lm -o "$tmp/beat_rush"
"$tmp/beat_rush" "$root/games/beat_rush/main.lua"
