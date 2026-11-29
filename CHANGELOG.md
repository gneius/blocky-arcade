# Changelog

## v6.4 — Dedicated two-button selection menu

- Preserved three games and six environments; removed upper-button gameplay cycling.
- Upper button is a no-op during gameplay. Lower button remains the sole game action, start, and retry.
- Hold both onboard buttons for **one second** to open a six-row selection menu. Game physics freeze while the combination is detected and while the menu is open.
- Menu upper button moves to the next world; lower button selects and immediately starts it. Hold presses are consumed until both buttons are released to prevent accidental starts or drops.
- Added a brief 60 ms lower-button dispatch delay to detect a nearly simultaneous menu combination, including when the lower button is pressed first.
- On cold boot, show menu with **Tower Stack — Foundry** selected. After deep-sleep wake, restore the last selected world to READY, consuming the held wake button.
- Preserved per-world NVS scores, previous bird/dino/stack gameplay, 180-degree landscape rotation, battery indicator, Oscar screensaver at 30s, and GPIO0 deep sleep at 60s. The menu itself is idle-eligible; active gameplay remains exempt.
- Added native menu policy tests, full-firmware integration scenarios, and code-rendered menu preview.
- Actual ESP32 PlatformIO compile and physical GPIO0 wake remain unverified here.


## v6.3 — Oscar screen saver and three-game arcade

- Removed Zigzag game, code, and selectable environment; retained its old NVS data untouched for backwards compatibility.
- Retained two Blocky Bird and two Dino Dash worlds; added a second Tower Stack level (Solar Temple) and changed Clockwork Foundry to violet/magenta pixel art. Solar Temple uses bright cream and golden geometric art.
- Six-option cycle is Bird 0/1 → Dino 0/1 → Stack 0/1 → Bird 0, top to select, bottom to act; rotation 3 and battery gauge unchanged.
- Added 30-second Oscar screensaver (font 4; 8fps) and 60-second total idle-time deep sleep for READY or GAME OVER screens, with active gameplay exempt.
- Deep sleep turns off the ST7789/backlight and uses active-low RTC EXT0 on the upper GPIO0 button; after wake, reinitializes the display and restores last selected world from RTC memory.
- Screensaver wakes with either button without applying a game action; deep sleep wakes with upper button only. Added pure C++ inactivity/rollover tests and renderer preview.
- Actual sleep/wake reliability and current draw on TENSTAR clone need hardware validation, especially the GPIO0 boot-strapping behavior.



## v6.2 — Battery gauge

- Added a battery status icon and voltage-derived percentage in the HUD for all six environments. No new menus or button actions.
- Added battery voltage sensing for the original ESP32 T-Display (GPIO34 via GPIO14 enable), using median ADC sampling every 10 seconds and configurable divider/calibration.
- Shows `--` for disabled or implausible voltage readings. Percentage is explicitly approximate and does not claim charging status.
- Added native battery conversion, invalid-input, calibration, sampling interval and GPIO14 power-gating tests. Regenerated UI previews.
- Preserved rotation 3, two-button controls, six-environment order, gameplay logic and existing NVS high-score mappings.


## v6.1 — Six-world edition (2026-11-21)

- Retained Overworld Meadow and Nether Caverns for **Blocky Bird**, Fossil Badlands and Moonbase Siege for **Dino Dash**.
- Removed Zigzag's **Coral Causeway** and Tower Stack's **Candy Skyline** from the selection cycle, game configuration tables, rendered art, and preview assets. Retained **Neon Circuit** and **Clockwork Foundry**.
- Changed the button cycle from eight options to **six**: Bird 0/1 → Dino 0/1 → Zig 0 → Stack 0 → Bird 0. Updated HUD numbering and READY/GAME OVER hints from 1–8 to 1–6.
- Simplified Zigzag and Tower Stack graphics to use only their remaining environments. Saved records remain `z0` and `t0`; prior `z1`, `t1` NVS entries are preserved, not overwritten or cleared.
- Preserved current mechanics: Bird's progressive safe opening and speed curve, Dino's single/double jump and safer obstacle landings / slow arcing attacks, Zigzag's bounded endless track and Tower Stack's perfect/trim/drop logic.
- Added a centralized compile-time selection table and native tests for cycle order, new option count, and single-level Zig/Stack configuration.
- Controls unchanged: **upper** selects next, **lower** performs action. Corrected 180° display orientation (`rotation=3`) retained.
- Rebuilt production-code previews for six options and updated documentation. Hardware/PlatformIO compilation has not been performed in this environment.
