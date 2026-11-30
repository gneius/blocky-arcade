#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
flags=(-std=c++17 -O2 -Wall -Wextra -Werror -I"$root/include")
g++ "${flags[@]}" -DARCADE_NATIVE_TEST \
 "$root/src/BirdGame.cpp" "$root/src/DinoGame.cpp" \
 "$root/src/StackGame.cpp" "$root/src/TetrisGame.cpp" "$root/src/ShooterGame.cpp" "$root/src/RacingGame.cpp" \
 "$root/test/native/game_tests.cpp" -o /tmp/blocky-arcade-v6-tests
/tmp/blocky-arcade-v6-tests
# Shared game/menu control policy, including top no-op and one-second chord.
g++ "${flags[@]}" "$root/test/native/menu_controls_tests.cpp" \
 -o /tmp/blocky-arcade-v64-menu-controls
/tmp/blocky-arcade-v64-menu-controls
# Pure bouncing Oscar screensaver model: bounds and reflections in both orientations.
g++ "${flags[@]}" "$root/test/native/oscar_motion_tests.cpp" -o /tmp/blocky-arcade-oscar-tests
/tmp/blocky-arcade-oscar-tests
# Battery gauge (pure model) and hardware reader (stubbed ADC): regression tests.
g++ "${flags[@]}" -I"$root/test/native/stubs" \
 "$root/src/BatteryGauge.cpp" "$root/src/BatteryMonitor.cpp" \
 "$root/test/native/battery_tests.cpp" -o /tmp/blocky-arcade-battery-tests
/tmp/blocky-arcade-battery-tests
# Exercise the production Bluetooth discovery callbacks against ESP-IDF shims.
g++ "${flags[@]}" -I"$root/test/native/bt_stubs" \
 "$root/src/BluetoothAudio.cpp" "$root/test/native/bluetooth_discovery_tests.cpp" \
 -o /tmp/blocky-arcade-bluetooth-discovery
/tmp/blocky-arcade-bluetooth-discovery
# Arduino/Preferences/TFT_eSPI API shims: syntax check only, not an actual ESP32 build.
g++ "${flags[@]}" -DARCADE_NATIVE_TEST -I"$root/test/native/stubs" -fsyntax-only \
 "$root/src/BirdGame.cpp" "$root/src/DinoGame.cpp" \
 "$root/src/StackGame.cpp" "$root/src/TetrisGame.cpp" "$root/src/ShooterGame.cpp" "$root/src/RacingGame.cpp" \
 "$root/src/Renderer.cpp" "$root/src/main.cpp" "$root/src/BluetoothAudio.cpp" \
 "$root/src/BatteryGauge.cpp" "$root/src/BatteryMonitor.cpp"
echo "PASS: all production source files parse against native hardware API shims"
# Whole-firmware timer/power integration using stubbed TFT/Arduino/ESP-IDF.
g++ "${flags[@]}" -DARCADE_NATIVE_TEST -I"$root/test/native/stubs" \
 "$root/src/BirdGame.cpp" "$root/src/DinoGame.cpp" "$root/src/StackGame.cpp" "$root/src/TetrisGame.cpp" "$root/src/ShooterGame.cpp" "$root/src/RacingGame.cpp" \
 "$root/src/Renderer.cpp" "$root/src/BatteryGauge.cpp" "$root/src/BatteryMonitor.cpp" "$root/src/BluetoothAudio.cpp" \
 "$root/src/main.cpp" "$root/test/native/firmware_integration_tests.cpp" \
 -o /tmp/blocky-arcade-v64-firmware-integration
/tmp/blocky-arcade-v64-firmware-integration idle
/tmp/blocky-arcade-v64-firmware-integration active
/tmp/blocky-arcade-v64-firmware-integration active_bird
/tmp/blocky-arcade-v64-firmware-integration active_dino
/tmp/blocky-arcade-v64-firmware-integration upper_resets_idle
/tmp/blocky-arcade-v64-firmware-integration active_saverwake
/tmp/blocky-arcade-v64-firmware-integration active_tetris
/tmp/blocky-arcade-v64-firmware-integration active_shooter
/tmp/blocky-arcade-v64-firmware-integration active_racing
/tmp/blocky-arcade-v64-firmware-integration saverwake
/tmp/blocky-arcade-v64-firmware-integration menucombo
/tmp/blocky-arcade-v64-firmware-integration menuaction
/tmp/blocky-arcade-v64-firmware-integration menu_render
/tmp/blocky-arcade-v64-firmware-integration tetris
/tmp/blocky-arcade-v64-firmware-integration shooter
/tmp/blocky-arcade-v64-firmware-integration racing
/tmp/blocky-arcade-v64-firmware-integration bluetooth

# Runtime SDK contracts and bounded Lua allocator (no hardware dependency).
runtime_test="$(mktemp)"
trap 'rm -f "$runtime_test"' EXIT
g++ "${flags[@]}" "$root/test/native/runtime_contract_tests.cpp" -o "$runtime_test"
"$runtime_test"
