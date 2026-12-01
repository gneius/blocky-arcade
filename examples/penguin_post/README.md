# Penguin Post v1

A standalone portrait-mode Blocky Arcade game recovered from the original uploaded .arcade package. The Lua payload is unchanged; the manifest was reconstructed from the package header.

## Build and install

From the repository root:

```sh
python3 tools/pack_game.py examples/penguin_post/manifest.json penguin_post-v1.arcade
```

The resulting package reproduces the supplied 4,843-byte original exactly (SHA-256: be156ef9c1b493e716ea61f02237dcddd7ca0106c60e4898e16a22179d0d371b). Select INSTALL GAMES in the device menu, connect to its Wi-Fi network and upload the raw file at http://192.168.4.1/.

## Play

Top button hops to the next moving floe. Bottom button throws mail from the last floe. A green indicator predicts a safe landing or delivery. Repeated button events activate wind bracing. Reset returns to the firmware menu. Three lives; 100 points per delivery; difficulty increases every two deliveries up to level 12. High scores are persistent.

## Validation

Run `cd examples/penguin_post && lua5.4 test_game.lua` with stock Lua 5.4. Host regression passed 122,346 checks across 120,000 autoplay ticks plus targeted score persistence, graphics argument, missed landing, game-over and retry tests. Highest score 8,000; maximum level 12; five autoplay game overs (the bot restarts). This is not proof of flawless play or physical device performance. Graphics argument limits were checked, not pixel-perfect LCD rendering. Production C++ runtime, memory quota, firmware CI and hardware installation are not validated here. The original source is preserved rather than adjusted for gameplay balance.
