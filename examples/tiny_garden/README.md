# Tiny Garden

A portrait puzzle for the 135 x 240 T-Display. Slide hedges along their fixed axes to unblock irrigation channels and make every flower bloom. Blue channels are watered; pink flowers are blooming. Rocks, other hedges, taps and flowers block movement. No timer or audio.

- Top tap: select the next hedge.
- Top hold (0.5 seconds): reverse the selected hedge's arrow.
- Bottom tap: slide one cell in the arrow direction, or advance after victory.
- Hold both (1 second): restart the current unsolved board. Short chords are consumed.
- Hardware reset returns to the arcade menu.

Levels 1–4 use 3x3 boards, 5–10 use 4x4 boards, 11+ use 5x5 boards. Branches, extra hedges and parking guards increase complexity; after level 20 the difficulty is capped, with randomized rotations, reflections, lanes and rocks. Boards are generated from templates with known solutions, not arbitrary unrestricted mazes. Stars use the number of hedges as a par proxy rather than an exact solver. Each star earns 100 points; best score persists through the host. Level progress is session-local and restarts on reload.

Build from repository root:
```sh
python3 tools/pack_game.py examples/tiny_garden/manifest.json tiny_garden-v1.arcade
lua5.4 examples/tiny_garden/test_game.lua examples/tiny_garden/main.lua
```

Install via INSTALL GAMES and http://192.168.4.1/ on firmware supporting the rhythm button-state profile. No firmware or built-in catalog changes.

Host Lua 5.4: 2,048 generated boards solved via button events; 1,798,172 assertions, 120,000 stress ticks, drawing-coordinate bounds and scoring checks. The production sandbox, 80 KiB VM cap and physical LCD/button performance are not yet verified. No claim of hardware acceptance.
