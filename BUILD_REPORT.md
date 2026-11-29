# Build and test report — Blocky Arcade v6.4 (Game Menu)

## Implemented

- Based on **v6.3 Oscar Edition**, preserving the complete Bird, Dino, and Tower engines and all six environments.
- Removed upper-button single-press world cycling during gameplay. Gameplay remains single-button lower action.
- Implemented a **one-second hold of both buttons** to open a pause-and-select game menu; upper cycles six worlds, lower chooses and starts the selected world.
- Added an isolated, hardware-independent `ArcadeControls` state machine to handle input gating, 60ms combination-detection delay, consumed chord attempts, and held-button release guards.
- Cold boot defaults to selection menu with **Tower Stack — Clockwork Foundry (#5)** highlighted. Deep-sleep wake restores the active world in READY state.
- Added production-renderer game menu with six rows, selection highlighting and battery indicator; changed ready/game-over instructions from “UPPER NEXT” to “HOLD BOTH 1s: MENU”.
- Retained the previous battery ADC reading, six separate high scores, 30-second Oscar screensaver, 60-second total deep sleep, GPIO0 wake, backlight switching, and TFT rotation `3`.

## Verified in this environment

- **PASS:** Native C++ gameplay tests: Bird progression/gaps/speed, Dino fixed/double jump/platform landings/projectiles, Tower trimming/drop/reset/high scores.
- **PASS:** Independent menu-input policy tests: cold menu state, next/select, top gameplay no-op, 60ms bottom action delay, both-button one-second hold, lower-first chord cancellation, early-aborted chord, press consumption until release, millis rollover.
- **PASS:** Battery and idle-power tests, including wake input behavior and rollover.
- **PASS:** Full firmware linked with mocked Arduino/TFT/ESP-IDF interfaces: 30/60s sleep timings, menu sleep, active play exempt, screensaver wake, default Foundry start, upper no-op, combo opening without block drop, menu cycling and selection.
- **PASS:** Full production source C++ syntax checks against mock APIs with `-Wall -Wextra -Werror`.
- **PASS:** Code-rendered menu/screensaver/gameplay previews, including selected Foundry highlight and displayed battery percentage.

## Not verified

- A real **PlatformIO ESP32 toolchain compile** or downloadable `firmware.bin`. PlatformIO and Espressif packages were not installed; package retrieval from the tool environment failed.
- Upload to TENSTAR CH9102 device, physical top/bottom mapping and active-low GPIO35 pull-up, actual TFT orientation/panel color order.
- LCD memory usage, FPS and any game-play latency at 30 FPS on physical hardware.
- EXT0 deep-sleep wake when top GPIO0 is held low through boot, flash/NVS persistence, LiPo voltage calibration and actual standby battery current.

## Hardware acceptance checklist

1. Build with `pio run -e lilygo-t-display` and upload with `pio run -e lilygo-t-display -t upload`.
2. Confirm cold boot opens selection menu, Foundry (#5) highlighted, with six entries and battery indicator.
3. Press TOP in the menu to cycle 5 → 6 → 1; press BOTTOM to select/start.
4. While a game runs, press TOP only: **no change**. Press BOTTOM: game action still works; Dino second airborne press double-jumps.
5. Hold TOP and BOTTOM together for at least 1 second. Menu appears and no block/drop/flap should be inadvertently triggered. The active game must pause during detection.
6. Release both. TOP cycles, BOTTOM starts the newly highlighted game; confirm menu presses do not leak into gameplay.
7. On menu/ready/game-over idle for 30s, Oscar appears; either button dismisses it without selecting. At 60s idle, deep sleep should start; top should wake to the last active game's READY screen.
8. Verify the six high scores persist, the original gameplay difficulty remains, TFT rotation is correct, and battery percentage is plausible.

**Deliverable:** Source ZIP containing PlatformIO project. No physical hardware testing or ESP32 binary is claimed.
