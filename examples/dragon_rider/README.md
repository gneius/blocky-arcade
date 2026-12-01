# Dragon Rider: Escape from the Hidden World — v1

Unofficial fan-made How to Train Your Dragon-inspired game for Blocky Arcade on the original LilyGo T-Display. Original procedural pixel-art graphics; no film artwork, music, external assets or official affiliation.

## Build and install
From the repository root:
```sh
python3 tools/pack_game.py examples/dragon_rider/manifest.json dragon_rider-v1.arcade
```
On existing Lua firmware select INSTALL GAMES, join the displayed temporary Blocky Wi-Fi network, open http://192.168.4.1/ in a full browser and upload the raw .arcade file. No firmware changes are required.

## Play
Top cycles valid actions; bottom executes; reset returns to the firmware menu. Chords are ignored. The Tetris control profile provides nonrepeating single presses. Enemies act only after committed actions.

Collect a cage key, free a dragon and reach the gate. Defeat chiefs on floors 4, 8 and 12. Gold outlines identify the selected action target. Hiccup begins with 6 HP, 2-damage strikes and one fish. Toothless deals 3 damage at range 3, Gronckle blocks damage for two enemy turns, and Nadder deals 2 damage at range 5. Unlock the latter two companions through rescues and select a dragon between floors. Health and weapon upgrades occur after floors 4 and 8. Victory on floor 12. High scores persist; mid-run saves are not supported.

## Tests
Run `cd examples/dragon_rider && lua5.4 test_game.lua`. Tests use a restricted SDK-shaped host environment and graphics checks. The delivered source passed 40/40 deterministic playthroughs and 120,000 additional ticks in the original host test. Production runtime memory, actual LCD behavior, and physical installation remain unverified. This PR adds a standalone example, not a built-in game.
