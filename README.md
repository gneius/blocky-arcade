# Blocky Arcade v6.4 — Two-Button Game Menu

**Complete PlatformIO source project for the original 1.14-inch ESP32 T-Display.** Three games, six environments, on-device game-selection menu, estimated battery percentage, and the Oscar screensaver/deep-sleep feature. The game works offline with no additional buttons or wiring on compatible boards.

**Hardware:** TENSTAR / original LILYGO-style ESP32-D0WD, 16 MB flash, CH9102 USB-C, 240 × 135 ST7789 display, two onboard active-low buttons. **Not for T-Display S3.** Keep the USB/buttons **left** of the landscape display. LCD rotation is **3** (the previously requested 180-degree correction).

![Game menu showing Foundry selected](docs/game_menu_foundry.png)

## Button scheme

| Context | Top button, GPIO0 | Bottom button, GPIO35 |
|---|---|---|
| **Inside a game** | **No action** | Flap, jump/double jump, or drop; start/retry on READY/GAME OVER |
| **Hold BOTH simultaneously for 1 second** | Together: open the game-selection menu | Together: open the game-selection menu |
| **Selection menu** | Cycle through six options (wrap after #6) | Select highlighted option **and start** a fresh run |
| **Oscar screensaver** | Dismiss only, no game action | Dismiss only, no game action |
| **Deep sleep** | Wake the ESP32 (EXT0, GPIO0 low) | No action |

**Startup:** On a normal/cold boot, the **game-selection menu opens with Tower Stack — Foundry (#5) highlighted**. Press the bottom button to start it, or use the top button to cycle, then bottom to select. After a deep-sleep wake, the firmware restores the last active environment to its READY screen (not directly into gameplay).

**To switch games while playing:** Press and hold **both** buttons for one full second. The current game freezes while the simultaneous press is being detected. Release both buttons, then press **top** to navigate and **bottom** to start the highlighted selection. The pending lower-button game action is canceled when the chord is detected; releasing the combination early does not perform a delayed flap/jump/drop. For reliable menu activation, press the two buttons together (or the top button first).

**Responsiveness trade-off:** To distinguish a normal bottom press from a nearly simultaneous two-button press, the bottom gameplay action is dispatched **60 milliseconds after its debounced press**, provided the upper button was not also pressed. That short extra delay is intentional; no jump height or game physics parameters have been changed.

## Six selectable worlds

| Option | Game | Environment | Bottom-button action |
|---:|---|---|---|
| 1 | Blocky Bird | Overworld Meadow | Flap |
| 2 | Blocky Bird | Nether Caverns | Flap |
| 3 | Dino Dash | Fossil Badlands | Jump / second jump in air |
| 4 | Dino Dash | Moonbase Siege | Jump / second jump in air |
| **5** | **Tower Stack** | **Clockwork Foundry** | **Drop moving block** |
| 6 | Tower Stack | Solar Temple | Drop moving block |

![All six themed game worlds](docs/six-worlds-preview.png)

**Preserved mechanics:** Blocky Bird starts with wide gaps, reduces them to a biome-specific safe minimum, then gradually speeds up. Dino Dash supports a single-tap jump and one easy airborne double jump, without press-and-hold height boost; landings on obstacle tops are safe, while side collisions remain fatal. Meteor/alien attacks are slow, warned in advance, and travel on diagonal arcs. Tower Stack trims misaligned blocks, rewards near-perfect drops and has independent persistent high scores for both themes. All six worlds store separate best scores in NVS.

## Build and upload

1. Install **VS Code** with the **PlatformIO IDE** extension.
2. Open the extracted **`BlockyArcade-ESP32-v6.4-Game-Menu`** project folder (the folder containing `platformio.ini`).
3. Connect a data-capable USB-C cable to the ESP32 T-Display.
4. Select the `lilygo-t-display` environment and use PlatformIO **Build** and **Upload**, or run:

```bash
pio run -e lilygo-t-display
pio run -e lilygo-t-display -t upload
pio device monitor -b 115200
```

The first PlatformIO build downloads Arduino-ESP32 and TFT_eSPI. This project supplies the display pins and setup through `platformio.ini` so no global TFT library edits are needed. The upstream `TOUCH_CS` warning and unused-local warning are suppressed in build flags.

### Diagnostic mode and board setup

```bash
pio run -e diagnostic -t upload
pio device monitor -b 115200
```

Use Serial Monitor to check that the physical upper and lower buttons correspond to GPIO0 and GPIO35. If the physical buttons are reversed on your clone, adjust `cfg::PinUpper` and `cfg::PinLower` in `include/Config.h`; GPIO35 has **no internal pull-up**, so it must have a board-level pull-up. Also verify that USB/buttons are on the left with the display upright; `cfg::Rotation=3` is the user-selected correction.

| Connection | GPIO |
|---|---:|
| ST7789 MOSI / CLK / CS | 19 / 18 / 5 |
| ST7789 DC / RST / backlight | 16 / 23 / 4 |
| Top / menu-next / deep-sleep wake | 0 |
| Bottom / gameplay action / menu-select | 35 |
| Battery voltage / divider enable | 34 / 14 |

`platformio.ini` uses 16 MB flash with a custom partition table. For a 4 MB clone, use the default 4 MB partitions and flash settings rather than the supplied 16 MB layout.

## Oscar screensaver, battery gauge, deep sleep

![Oscar screensaver](docs/oscar_screensaver.png)

- **30 seconds inactive:** show animated **Oscar** in a larger font. Either button dismisses the saver without selecting or starting anything.
- **60 seconds total inactivity:** turn off/sleep the ST7789, turn off backlight and GPIO14 battery-voltage divider, then enter ESP32 deep sleep.
- **Wake:** press the **top (GPIO0)** button. The MCU restarts and returns to the previously selected game's READY screen. The wake press is consumed until released.
- Auto-sleep is allowed on the game-selection menu, READY or GAME OVER screens; a running game is exempt. Holding both buttons does not count as inactivity.
- Battery icon and approximate voltage-derived percentage are visible on the game HUD and game-selection menu. Actual accuracy depends on your board's ADC/resistor calibration; invalid readings show `--`.

**Important:** GPIO0 is both a deep-sleep-capable RTC pin and the ESP32's BOOT strapping pin. Because the board has not been physically tested in this environment, verify that pressing top reliably wakes your particular TENSTAR board without entering download mode. If it doesn't, set `cfg::DeepSleepEnabled = false` in `include/Config.h` until the hardware is checked. The screensaver will still operate.

## Files and customization

- `include/ArcadeControls.h`: independently testable menu/chord/input policy; `kChordHoldMs=1000`, `kActionDelayMs=60`.
- `include/ArcadeSelection.h`: the six menu selections and cycling order.
- `src/main.cpp`: hardware input, menu state, NVS, battery, timing, power integration.
- `src/Renderer.cpp`: game HUD, six-row selection menu, scenes and Oscar screen.
- `src/BirdGame.cpp`, `src/DinoGame.cpp`, `src/StackGame.cpp`: unchanged gameplay engines.
- `include/Config.h`: pins, corrected rotation, 30/60-second power thresholds, battery settings.

### Tests

```bash
bash test/native/run.sh
python test/native/render_preview.py  # needs Python Pillow and g++
```

The tests cover game mechanics, independent selection index, input edge/debounce, top no-op, simultaneous one-second hold, early aborted hold, prevention of inadvertent block drops, selecting/restarting games, all six menu options, battery gauge, 30/60-second inactivity, wake-button configuration, and C++ source syntax. The rendering previews are generated from production C++ game-rendering code with a local font rasterizer, **not** from a physical board.

**Build limitation:** Native GCC/Clang and simulated-hardware checks were run, but this environment did **not** have the ESP32 PlatformIO toolchain to produce or verify an actual `firmware.bin`. Run the PlatformIO commands on your development machine before flashing. `BUILD_REPORT.md` separates verified and unverified steps.

## Troubleshooting

- **The menu won't open:** Hold both physical buttons for **at least one second** after their presses are debounced. Release them both before navigating. Press both near the same time, or hold top first and then bottom.
- **Bottom press seems slow:** Intentional 60 ms chord-detection delay; can be tuned in `ArcadeControls.h`.
- **No battery percent:** Check GPIO34/GPIO14 voltage-divider circuit, battery connection and calibration. Clones can set `BatterySenseEnabled=false`.
- **Black or upside-down screen:** Verify ST7789 pins/rotation, GPIO4 backlight, CH9102 serial output and USB data cable.
- **Upload fails:** GPIO0 is BOOT; don't hold top while cold booting unless you intend to enter download mode. Lower upload speed to 115200 if serial upload is unstable.
- **Sleep never wakes:** Hardware-verify GPIO0 LOW on press, pull-up and RTC EXT0 behavior; disable deep sleep if the clone is incompatible.

The game art is original block-style pixel art and does not include proprietary Minecraft or Flappy Bird assets.
