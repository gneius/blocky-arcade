---
name: create-arcade-game
description: Create, revise, test and package standalone Lua games for the Blocky Arcade ESP32 Wi-Fi installer. Use when asked for a new arcade game, a new world, an update to an uploaded game, or a ready-to-upload .arcade file; not for firmware changes.
---

# Create an uploadable Blocky Arcade game

## Outcome

Deliver an actual binary `.arcade` package and its editable Lua source and JSON manifest. The game runs on the existing Lua firmware; installing it must not require rebuilding or flashing firmware. Use this workflow for one game at a time, including updates to an existing user game.

## 1. Establish the brief

- Use the user's existing requirements. Resolve the game concept, gameplay loop, orientation, two-button controls, art/theme, difficulty progression, score, failure/restart rules, and optional worlds. Ask only about decisions that materially change gameplay; otherwise select sensible defaults and report them.
- Design for the original 240x135 landscape / 135x240 portrait T-Display. Favor readable pixel art, large obstacles/targets, short labels, a compact HUD and immediate feedback. Include a clear control hint on the READY screen and a retry hint on GAME OVER.
- Choose a control profile from the actual host mapping, not an invented gesture. See `references/runtime-and-validation.md`. Preserve the host's one-second both-button menu gesture, idle/sleep behavior and button dispatch delays.
- For updates, inspect the existing manifest and source. Keep package and world IDs stable to preserve scores, and choose a positive version strictly greater than the installed version. If the installed version is unknown, state that it must be checked rather than promising the update will install. Do not overwrite built-ins.

## 2. Read the current repository contract

From the repository root, inspect these files at the target revision before writing code:

- `docs/lua-game-sdk.md`, `docs/wifi-game-portal.md`
- `include/runtime/GameRuntime.h`, `include/runtime/PackageFormat.h`, `include/ArcadeControls.h`
- `src/runtime/LuaGameRuntime.cpp` and `src/runtime/GameLauncher.cpp`
- `tools/pack_game.py`, `examples/tap_target/manifest.json`, `examples/tap_target/main.lua`

Use the nearest built-in Lua game under `games/` as a gameplay/rendering reference, but keep the new game independent. The current code is authoritative if a skill note is stale. If repository access or an executable packaging environment is unavailable, say so; do not invent a package format, claim tests ran, or provide a fictitious download link.

## 3. Implement

Create a new working directory (e.g. `examples/<package-id>/` if the user wants source in the repository, otherwise a separate output directory). Do not change existing games, native code, SDK, flash layout, or built-in catalog for a standalone game. Do not add the new game to firmware embedding.

Create:
- `manifest.json`: copy the sample shape and choose valid package/world IDs, title, version, variant, orientation and controls.
- `main.lua`: one self-contained UTF-8 Lua source file returning the seven required callbacks and `api_version=1`.
- `README.md`: controls, objective, scoring, difficulty, install instructions, version and test status.
- Game-specific regression tests or a deterministic input trace in a separate test file. Tests are not packaged into the game.

Separate state, update/physics, input, collision, scoring and drawing into cohesive local functions. Keep drawing exclusively in render; do not advance simulation, consume randomness or change scores there. Use the fixed simulation dt, bounded object pools, explicit integer graphics coordinates and a seed-based local PRNG if randomness is needed. Use only the sandbox allowlist; no external assets, modules, file/network I/O, audio or native dependencies. Preserve the saved best score on initialization and report a new record only once via take_record; keep session bytes bounded and accept an empty previous session. A fresh selection receives an Action event even for directional games: handle it deliberately. Do not assume the host passes held-button state on every tick.

Keep challenges fair: start approachable, cap difficulty, keep a physically achievable route and avoid unavoidable overlapping hazards. For games with jump physics test obstacle clearance and timing; for dodging games test reaction windows and spawn spacing; for grid games test edges, occupancy and game-over. Do not add mechanics the available buttons cannot express.

## 4. Validate, then build the actual file

Follow `references/runtime-and-validation.md`. Test the generated game itself, not merely the existing sample or SDK tests. Exercise each world, initialization with saved scores, intended input sequence, tick/render/snapshot, record consumption, game-over/retry (where applicable), session export/reload and a longer deterministic stress trace. Use the vendored Lua and production LuaGameRuntime with the firmware's 80 KiB VM cap; report peak usage and any untested scenarios. A mock browser or stock Lua check is supplementary, not proof of SDK compatibility.

Use the repository packer, never handwrite the binary envelope or rename a ZIP:

```sh
python3 tools/pack_game.py path/to/manifest.json path/to/game.arcade
```

Verify the output is nonempty, matches the canonical packer output, has a valid digest and contains the exact tested Lua source. Use the versioned filename `<package-id>-v<version>.arcade` by default. Keep editable files separate; the device accepts the raw .arcade file, not a ZIP of the sources.

If a test or build fails, fix it and rerun. If tools cannot execute Lua, report that limitation and distinguish a packaged-but-runtime-untested build from a tested build. Do not silently mark an incomplete artifact ready for production.

## 5. Deliver and install

Provide a direct link to the actual .arcade file when the environment supports file downloads, plus source/manifest (or a source ZIP), concise gameplay/controls and verification results. In a repository-only environment, give exact paths and the pack command; do not pretend a binary was attached. Only commit source or publish a package when the user requests it; no automatic firmware flash, merge, deployment or release.

For a board already running the Lua firmware: choose INSTALL GAMES on the device, join its temporary Blocky Wi-Fi using the displayed QR or credentials, open http://192.168.4.1/ in the full browser if needed, select the .arcade file, upload, wait for successful validation, disconnect, then select the game in the menu. If storage is uninitialized, follow the hardware guide and confirm flash capacity/backups before any format. Updates require a newer version; rollback and removal are available in the portal. Physical gameplay, heap, FPS and power interruption remain unverified until tested on the board.

## Completion checklist

- [ ] User requirements and control profile match; defaults disclosed.
- [ ] Valid unique manifest, standalone Lua, all callbacks, no firmware changes.
- [ ] Generated game exercised with production runtime or explicit test blocker.
- [ ] Actual canonical .arcade produced and verified, source retained.
- [ ] User receives file/path, controls, install steps and honest test status.
