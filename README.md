# Blocky Arcade v6.10 — Five-Row Arcade Menu

A self-contained **PlatformIO C++ firmware source project** for the **original ESP32 T-Display**, including the TENSTAR/LILYGO-style ESP32-D0WD / CH9102 board with a 1.14-inch ST7789 screen and two physical buttons. Six distinct games, eight selectable options, redesigned five-item-per-page game menu, estimated battery gauge, and screen-independent inactivity power management.

**Target:** 240 × 135 LCD in landscape, 135 × 240 in portrait. This configuration is for the **original ESP32** model, **not T-Display S3**. Landscape uses the user-corrected `setRotation(3)` with USB/buttons to the **left** of the screen. Tetris, Space Shooter and Racing use portrait rotation `0`, intended for the buttons to sit **below** the screen when the board is turned. Check the physical orientation on your clone.

![Eight game previews produced by the C++ renderer](docs/eight-options-preview.png)

## Game selection and controls

On a cold power-on/reset, the **SELECT** menu appears with **Tower Stack — Foundry (option 5)** highlighted. The menu shows up to five entries per page (5 on page 1, 4 on page 2), including Bluetooth setup. Each row has a colored selection highlight.

- **Open game menu at any time:** hold **both** buttons simultaneously for **1 full second**. Release them before navigating. Gameplay pauses while the chord is detected and the menu is open.
- **In the menu:** press **top** to cycle through the eight games and Bluetooth setup; press **bottom** to select. Selecting a game starts a fresh run. The next press is ignored until the buttons are released.
- **Bird / Dino / Tower:** bottom button is the existing gameplay action (flap, jump / double jump, drop). Top alone remains a no-op.
- **Tetris (portrait):** top = move left, bottom = move right. Short simultaneous press/release of both = rotate; **hold bottom** to soft-drop faster. Gravity is automatic. **Hold both for one full second to open the selection menu**; no hard-drop action is assigned.
- **Space Shooter (portrait):** top = move left, bottom = move right. Hold a button to continue moving. The ship **fires automatically**; no forward/backward movement or firing button.
- **Traffic Racer (portrait):** top = steer one lane left, bottom = steer one lane right. Holding repeats steering slowly. **Driving is automatic**. Dodge traffic; no accelerator or forward/backward control.

In the menu, top advances one option, automatically crossing between pages; bottom starts the highlighted game. The current game remains paused until selection. The footer shows the button mapping and a 1/2 or 2/2 page indicator.

A 60 ms action dispatch window helps distinguish a single press from a both-button chord. Short two-button chords do not trigger unwanted actions outside Tetris. After deep-sleep wake, the board returns to the previously selected game's **READY** screen (not the interrupted live run).

| No. | Game | Environment | Orientation | High-score key |
|---:|---|---|---|---|
| 1 | Blocky Bird | Overworld Meadow | Landscape | `b0` |
| 2 | Blocky Bird | Nether Caverns | Landscape | `b1` |
| 3 | Dino Dash | Fossil Badlands | Landscape | `d0` |
| 4 | Dino Dash | Moonbase Siege | Landscape | `d2` (legacy-compatible) |
| **5** | **Tower Stack** | **Clockwork Foundry** | **Landscape** | **`t0`** |
| 6 | Tetris | Classic Blocks | Portrait | `tet` |
| 7 | Space Shooter | Galactic Defense | Portrait | `sh0` |
| 8 | Traffic Racer | Highway Sprint | Portrait | `rc0` |

Tower Stack's earlier Solar Temple theme has been **removed**, and Zigzag remains removed. The original Bird and Dino physics have not been changed by this release. Each selectable world has its own record; old scores for removed themes are left untouched in NVS, not displayed.

![Page 1: Bird/Dino and Tower Foundry](docs/menu_page_1_foundry.png)
![Page 2: Tetris, Space Shooter and Traffic Racer](docs/menu_page_2_tetris.png)

## Bluetooth audio

Select **Bluetooth** from the game menu. Put the earbuds in pairing mode, select **Scan**, wait for discovery to finish, and select the device by name. Top advances through the settings; bottom selects. Select **Volume** repeatedly to change the saved default in 10% steps, and **Back** to return to the game menu. The last connected device and volume are retained across restarts; the firmware attempts to reconnect automatically.

The original ESP32 uses Bluetooth Classic A2DP; BLE-only audio devices are not supported. Scanning lists up to 12 discoverable Bluetooth Classic devices, including devices that may not support audio; unnamed devices appear by address. Results appear after the scan finishes (about 10 seconds). If no earbuds appear, disconnect them from other devices, put them in Classic pairing mode, and scan again. **SCAN FAILED** means discovery could not be started; restart the board and retry. Pairing that requires entering a passkey is not supported. Game actions, scores and game-over events produce short tones only while an audio device is connected. Bluetooth audio may introduce latency and increase power use; compatibility and pairing behavior depend on the earbuds.

## Oscar screensaver and deep sleep — universal inactivity

**Idle means no physical button activity, regardless of the current game or screen.** Automatic shooting, falling blocks, traffic movement, background animations, elapsed gameplay, menu rendering and scores **never** reset the inactivity timer. Pressing *either* button (including top when it is a no-op in Bird/Dino/Tower) resets the timer. **Continuing to hold a button counts as activity**, preventing sleep during deliberate held steering or a menu chord.

| Time since the last button activity | Action |
|---|---|
| **0–30 seconds** | Normal display and gameplay |
| **30 seconds** | Show the larger-font **Oscar** screensaver, with the Oscar word bouncing off all four display edges in either orientation, **even during an actively running game**. Pause game simulation underneath it. |
| **30–60 seconds** | First press of **either** button dismisses Oscar, **without performing a game action**, restores the paused game/menu and restarts the full inactivity countdown. |
| **60 seconds total** | Shut down the ST7789 display/backlight and battery sense divider, then enter **ESP32 deep sleep**. |
| **Wake from deep sleep** | Press **top (GPIO0)**. MCU reboots, restores last selected option, and opens its READY state. The interrupted run is **not** restored. |

These thresholds are measured from the **same last button activity**, not 60 seconds after the screensaver starts. The 30-second/60-second behavior also applies to READY, GAME OVER, the selection menu, and **all six actively playing games**. Oscar bounces within the available display bounds in both portrait and landscape.

![Oscar landscape screensaver](docs/oscar_landscape.png)
![Oscar portrait screensaver](docs/oscar_portrait.png)

**Hardware caveat:** GPIO0 is the ESP32's BOOT strapping pin *and* an RTC-capable deep-sleep wake input. The firmware requests active-low `EXT0` wake on GPIO0. Some clones may boot into flash/download mode if that pin remains low during wake/restart. Test on the actual device; if unreliable, temporarily set `cfg::DeepSleepEnabled=false` in `include/Config.h`. The screensaver remains active even with deep sleep disabled. A normal bottom-button press **does not** wake the ESP32 from deep sleep.

## Battery gauge

The percentage is an **approximation from battery voltage**, not a coulomb counter or precise remaining-capacity reading. The original T-Display battery divider is enabled with **GPIO14** and sampled through **GPIO34**, refreshed about every 10 seconds. A different TENSTAR clone may need changes to calibration or `cfg::BatterySenseEnabled` in `include/Config.h`. Missing/invalid measurements show `--` rather than an invented percentage.

## Build and flash

1. Install **VS Code** and the **PlatformIO IDE** extension.
2. Extract this ZIP and open the included `BlockyArcade-ESP32-v6.10-Five-Row-Menu` folder (the folder containing `platformio.ini`).
3. Connect the original ESP32 T-Display with a data-capable USB-C cable; select the `lilygo-t-display` PlatformIO environment.
4. Run **Build**, then **Upload**, or use a terminal:

```sh
pio run -e lilygo-t-display
pio run -e lilygo-t-display -t upload
pio device monitor -b 115200
```

Optional serial diagnostics:

```sh
pio run -e diagnostic -t upload
pio device monitor -b 115200
```

The project's `platformio.ini` specifies Arduino-ESP32, TFT_eSPI and the ST7789 pins. PlatformIO will fetch their dependencies on your build machine. The included custom partition table is for a **16 MB** module; change flash size and partitions if your clone has less flash.

| Hardware connection | GPIO |
|---|---:|
| ST7789 MOSI / CLK / CS | 19 / 18 / 5 |
| ST7789 DC / Reset / Backlight | 16 / 23 / 4 |
| Top A / wake | 0 |
| Bottom B | 35 |
| Battery ADC / enable | 34 / 14 |

GPIO35 is input-only and has no internal pull-up: it relies on the board's physical pull-up. The firmware does not require new buttons or rewiring for compatible original T-Display boards.

## Native tests and verification

```sh
bash test/native/run.sh
python3 test/native/render_preview.py  # uses g++, Pillow, system DejaVu font
```

The test suite covers Bird, Dino, Tower, Tetris, portrait Shooter, Racer, Oscar bouncing motion, input debounce/chords, the eight-option menu and five/three-row paging, NVS score update events, battery sensing, timer wraparound, universal 30/60-second sleep during active gameplay, LCD portrait/landscape switching and deep-sleep pin configuration **using mock hardware APIs**.

**Verification boundary:** Host-side GCC/Clang C++ tests and renderer previews are not a substitute for an actual ESP32 toolchain build, flashing or a hardware wake/voltage check. No precompiled `firmware.bin` is included. See `BUILD_REPORT.md` for the exact coverage and physical-board acceptance checklist.

## Project organization

- `include/ArcadeSelection.h`: centrally defined eight-option menu sequence.
- `include/MenuLayout.h`: fixed five-option pages shared by renderer and tests.
- `include/ArcadeControls.h`, `include/Input.h`: mode-dependent controls, chord timing and debounce.
- `include/IdlePower.h`: game-independent inactivity state machine, 30/60-second phases.
- `src/main.cpp`: main loop, sleep/wake and hardware integration, NVS record persistence, dynamic orientation.
- `src/{BirdGame,DinoGame,StackGame,TetrisGame,ShooterGame,RacingGame}.cpp`: isolated game logic.
- `src/Renderer.cpp`: production pixel renderer, readable five-row custom-font menus and Oscar screensaver.
- `test/native/*`: pure/native unit, stubbed firmware integration and renderer-image tests.

All visuals are original pixel graphics. The game requires no network access.
