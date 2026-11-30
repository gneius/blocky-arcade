# Blocky Arcade — Verification and hardware checklist (portrait shooter PR)

## PR change verification

- Space Shooter now draws and plays in 135×240 portrait; the selection menu stays 240×135 landscape.
- Oscar is a moving, bouncing panel in both orientations, using independent reflected X/Y motion.
- Tetris remains unchanged: short simultaneous tap rotates, bottom-hold soft drop, one-second simultaneous hold opens menu. No hard drop.
- Unit and firmware integration tests cover geometry, menu orientation, Oscar bounds/reflections, and Tetris's one-second chord.
- Test command: `bash test/native/run.sh`. Actual ESP32 compilation/flash and device-side timing still require hardware verification.

## Previous v6.10 baseline

## Implemented in the downloadable source

- **Six games, eight menu entries:** two Blocky Bird, two Dino Dash, one Tower Stack Foundry, Tetris, Space Shooter and Traffic Racer. Solar Temple and Zigzag are not selectable.
- **Five 14px-high custom pixel-font rows per full menu page**, two pages (5+3). Cold boot highlights Foundry on page 1. Top cycles; bottom selects and starts. Holding both one full second from any game opens the menu.
- **Preserved Bird/Dino/Tower bottom-only controls** and added Tetris (portrait left/right/short-chord rotation/soft drop), Shooter (landscape left/right, auto-fire), Racing (portrait left/right lanes, auto-drive).
- **Universal Oscar idle policy:** no button input for 30 seconds triggers the screensaver on any screen, including live games; their simulations pause. Another 30 seconds (60 total) triggers deep sleep. Only actual physical presses/held buttons, not engine progress, reset idle. First saver-dismissing press does not perform a game action. Waking via GPIO0 restores current game to READY state, not the interrupted active session.
- **Preserved battery monitor, separate NVS records, original board pins and landscape rotation 3.** Portrait rotation 0 is used for Tetris/Racer.

## Successfully exercised in the current environment

- **GCC host tests (`-std=c++17 -O2 -Wall -Wextra -Werror`):** game engines, input state machine, timer wraparound, battery ADC model, all eight world mappings.
- **Full firmware host integration with stubbed Arduino/TFT/ESP-IDF APIs:** cold boot default, selection wrapping, 60ms button-chord detection, one-second menu hold, Tetris rotation/movement/gravity, Shooter auto-fire/steering, Racing lane steering, TFT portrait/landscape switching, deep-sleep GPIO0 EXT0 configuration and backlight/battery-divider off.
- **Universal idle regression:** menu, running Tower, Bird, Dino, Tetris, Shooter, and Racer enter Oscar at 30s and sleep at 60s. A no-op upper-button press resets the clock. Press while Oscar is displayed dismisses it without taking gameplay action. Gravity/autofire/traffic cease updates during Oscar. Sleep eligibility is **not** tied to `game::State`.
- **C++ source parse against native hardware stubs**, including the production renderer and `main.cpp`.
- **Production-code visual previews:** eight worlds (six landscape/two portrait), two illustrated five/three-row menu pages, the Oscar screen in both orientations, ready states and battery gauge.

## Not verified here

- **Real PlatformIO toolchain compile and firmware binary:** the Espressif/PlatformIO toolchain is unavailable. The ZIP includes compilable project source but **no verified `.bin`**.
- Upload or gameplay on the actual TENSTAR/LILYGO board, GPIO35 button mapping/pull-up, actual LCD colors/panel rotation and frame rate.
- True EXT0 deep-sleep current consumption and GPIO0 BOOT/strapping behavior after waking; precise battery percentage with a real LiPo cell and the clone's resistor divider.

## Physical-device acceptance tests

1. Run `pio run -e lilygo-t-display` and `pio run -e lilygo-t-display -t upload` on a workstation with PlatformIO; inspect serial output at 115200 baud.
2. On cold boot, verify Foundry #5 is highlighted. Confirm five readable menu entries on page one (Bird/Dino/Foundry), then options 6–8 on page two (Tetris/Shooter/Racer).
3. Bird/Dino/Tower: top alone must do nothing, bottom starts/acts; Dino bottom twice supports midair double-jump. Hold both for 1s without a stray flap/drop.
4. Tetris and Racer: verify portrait orientation with buttons below screen, correct left/right directions. Tetris: quick both rotates; long both opens menu; bottom hold soft-drops.
5. Shooter: verify 240×135 orientation, only horizontal movement, automatic shots, three lives and waves.
6. **While a game is visibly playing, stop all button input for 30 seconds.** Oscar must appear and freeze the game. Press bottom: return to the same run without a jump/drop or extra movement.
7. Stop input again for **60 seconds total**. Screen and backlight must switch off. Press the top button and check wake to last game's READY screen. Check battery level display.
8. Repeat 30/60-second test from the game-selection menu, READY and GAME OVER screens. A button held down is intentionally considered active input.
9. Verify each game's high score persists across power cycles. A run interrupted by deep sleep is not resumed or guaranteed to set a new high score.

**Release boundary:** Source and native simulations are tested; on-device success is **not** claimed.
