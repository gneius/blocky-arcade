# Tiny Garden v1

A standalone portrait puzzle for the original LilyGo T-Display (135 x 240), using the existing Rhythm button-state profile. No audio or firmware changes.

Slide movable hedges into adjacent open channel or dry-soil tiles. Water floods orthogonally through connected unblocked channels; rocks and dry soil block water. Flowers bloom when reached. The gold outline marks the hedge, and the mint outline and arrow mark its legal destination.

- Top tap cycles legal slides; hold top for 400 ms to cycle backward, repeating every 12 ticks.
- Bottom tap executes the selected slide; after victory, it advances the level.
- Hold both buttons for one second to restart an unfinished board; reset returns to the firmware menu.
- Levels 1–5: 3x3, one flower; 6–12: 4x4, two flowers; 13+: 5x5, three flowers. Thirty base boards with seeded rotations and reflections; layouts repeat over long sessions. Par is the shortest slide count, verified independently by BFS. Three stars at par, two within par+3, otherwise one. Score gains 100+25*stars per clear. High scores persist; level progress is session-only. No time limit.

## Build and install

From the repository root:

```sh
python3 tools/pack_game.py examples/tiny_garden/manifest.json tiny_garden-v1.arcade
```

Select INSTALL GAMES, join the arcade Wi-Fi, open http://192.168.4.1/ and upload the raw .arcade package. Existing firmware must support the Rhythm profile.

## Verification

Run `cd examples/tiny_garden && lua5.4 test_game.lua`. Local stock Lua 5.4 regression passed 1,200 levels, 207 distinct transformed layouts, 3,168,843 checks, and 120,000 idle ticks. Tests independently solve boards via BFS and replay the solutions via button input. The package was built with a byte-identical copy of the repository packer and its digest and embedded Lua were checked. Package SHA-256: `f8d4903e6399d41b41b6f9cb7a7221d6d41fce868b26b402f3a59b208bdb2a09`.

Exact vendored C++ runtime and hardware validation remain outstanding (the local container cannot clone the repository). Physical LCD, button timing and memory usage remain unverified. The game is standalone, not embedded in the firmware catalog.
