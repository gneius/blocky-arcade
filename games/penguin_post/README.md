# Penguin Post v1

A standalone portrait-mode Blocky Arcade game recovered from the original uploaded .arcade package. The Lua payload is unchanged; the manifest was reconstructed from the package header.

## Install
Built into the default `lua-arcade` firmware. Select PENGUIN POST in the menu; an older uploaded copy is removed on upgrade and its score retained. Original uploaded Lua payload is unchanged.

## Play

Top button hops to the next moving floe. Bottom button throws mail from the last floe. A green indicator predicts a safe landing or delivery. Repeated button events activate wind bracing. Reset returns to the firmware menu. Three lives; 100 points per delivery; difficulty increases every two deliveries up to level 12. High scores are persistent.

## Validation

Run `cd games/penguin_post && lua5.4 test_game.lua` with stock Lua 5.4. Host regression passed 122,346 checks across 120,000 autoplay ticks plus targeted score persistence, graphics argument, missed landing, game-over and retry tests. Highest score 8,000; maximum level 12; five autoplay game overs (the bot restarts). This is not proof of flawless play or physical device performance. Graphics argument limits were checked, not pixel-perfect LCD rendering. Production C++ runtime, memory quota, firmware CI and hardware installation are not validated here. The original source is preserved rather than adjusted for gameplay balance.

