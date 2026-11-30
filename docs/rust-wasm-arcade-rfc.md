# RFC: Rust/WebAssembly arcade runtime and installable games

Status: draft design; implementation and hardware verification outstanding.
Baseline: Blocky Arcade v6.10, original ESP32-D0WD T-Display (240×135 landscape / 135×240 portrait, two buttons), PlatformIO Arduino C++ firmware on master. The existing firmware remains the behavioral oracle until parity is proven.

## Objectives

- Write games in Rust, compile to portable WebAssembly, test the identical module in a browser and install it on the arcade from a laptop or phone.
- Install, update, select and remove additional games without rebuilding or flashing firmware. Support both local Wi-Fi and BLE transfer with one package protocol.
- Port all six existing games and eight selectable worlds one-to-one: physics, timings, visuals, controls, scores, orientation, difficulty, animations and lifecycle. No intentional gameplay or UI redesign.
- Retain native firmware ownership of hardware, rendering primitives, game launcher, high-score persistence, battery gauge, Bluetooth audio and idle/sleep policy.
- Preserve a known-good native recovery build while iterating. No production merge or deployment until physical-device tests pass.

## Baseline and constraints

Current src/main.cpp statically holds all six game states, shares a single TFT_eSprite framebuffer, runs fixed 1/60 s simulation steps (max six per iteration) and targets a 33 ms display interval. The 16-bit pixel payload is 64,800 bytes; existing 8-bit fallback is 32,400 bytes. All native game states together are on the order of 1.5 KiB, excluding renderer, tasks and libraries. Bluetooth Classic A2DP currently initializes at boot in src/BluetoothAudio.cpp; it uses BTDM, Bluedroid and a persistence task. There is no current Wi-Fi game installer. The 16 MB flash configuration is not a physical measurement; partitions.csv has a 3 MiB factory app and 0xCF0000 storage partition (SPIFFS subtype); no OTA slots. Verify actual flash, PSRAM, heap and largest contiguous block on the board before changing partitions. Do not assume PSRAM or 520 KiB of allocatable heap.

## Architecture

- Firmware host (C++): hardware drivers/TFT_eSPI, input decoding, fixed tick scheduler, launcher, native drawing/audio APIs, NVS, sleep and power management. Refactor Renderer into reusable primitives and shared UI; existing per-game artwork must be reproduced through portable drawing calls, not hard-coded host logic keyed to the six original game IDs. New games must not require a host firmware change.
- Runtime adapter: IGameRuntime contract with load, initialize, input, tick, render, state/score reporting, unload, and fault recovery. Native adapter wraps existing games for comparison and fallback; WAMR adapter runs one module instance at a time. Keep WAMR-specific code behind the adapter.
- SDK: Rust no_std, wasm32v1-none candidate, panic=abort, fixed arrays and explicitly bounded stack/linear memory. No WASI, threads, filesystem or unrestricted system imports. One stable ABI shared by native host, browser and test harness; separate Rust workspace from firmware. Prefer integer tick counts and existing f32 semantics; preserve current PRNG algorithms, seeds and random-call order. Do not silently change gameplay to simplify the port.
- Catalog / storage: IGameStore and IPackageInstaller interfaces; transactional package slots, stable IDs and versions, discovery of newly installed titles, read-only built-in recovery packages. Separate user game content from firmware. Host owns selection, settings and system overlay; game owns its state and draws game-specific visuals with generic primitives.
- Transport: ITransferTransport with Wi-Fi HTTP and BLE GATT implementations; transport-independent framing, staging, authentication, validation, commit and status. No transport may write arbitrary flash or invoke runtime imports.
- Developer tools: Rust CLI build/package/validate/upload, same wasm in a local browser simulator with screen orientation and two-button controls, then browser-based editor and optional authenticated sandboxed remote compiler for phone development. No cloud dependency for local play or Wi-Fi transfer.

### Runtime feasibility gate

Espressif publishes a WAMR ESP-IDF component (https://components.espressif.com/components/espressif/wasm-micro-runtime/examples/esp-idf?language=en); this is not evidence that it is a drop-in PlatformIO Arduino dependency. Spike an interpreter-only build on original Xtensa ESP32; pin tested SDK/toolchain/component versions. Prefer retaining current Arduino drivers (Arduino-as-IDF-component if necessary); require existing build/test path to remain functional. Disable WASI/JIT/AOT initially. AOT is optional later only if Xtensa tooling/support and isolation are verified. Rust target reference: https://doc.rust-lang.org/rustc/platform-support/wasm32v1-none.html.

Measure baseline and runtime flash image, free internal 8-bit heap, minimum heap, largest allocatable block, task stack high-water marks, Wasm module loader/instance peak, linear memory, exec stack, per-tick/per-frame times and failures. Standard Wasm linear memory pages are 64 KiB: tiny game structs do not imply tiny module allocation. Target one initial/max page with a small explicit Rust stack inside it; verify actual linker output, reject unexpected memory growth or imports. Budget separately for WAMR metadata, executable environment stack, module bytes and native task stacks. Use bounded runtime allocation and safe unload on failure. Test idle, gameplay, menu, Bluetooth disconnected/connected/streaming, Wi-Fi/BLE provisioning, and repeated load/unload. First attempt full 16-bit framebuffer; compare 8-bit fallback and tiled rendering only if needed (golden visual checks, timing, palette and no tearing). Do not trade visual parity for memory without owner review.

Provisional go/no-go on real board: sustain existing ~30 FPS target and 60 Hz simulation on each game, no watchdog resets, no unbounded allocations, no meaningful performance degradation vs native baseline (report frame time p50/p95/p99, missed ticks and input latency), at least 20 KiB internal heap headroom and largest contiguous free block >=16 KiB after worst-case load, no monotonic leak over 100 cycles; adjust only with recorded evidence and owner approval. These margins are hypotheses, not measured capabilities. If infeasible, stop and document alternative configuration rather than silently requiring newer hardware.

## ABI v1 candidate (contract before implementation)

Use explicit i32/u32/f32 scalars and validated module memory offsets; C-compatible fixed-width little-endian structures only if documented. No C++ or Rust object layouts across boundary. Module exports:
- arcade_abi_version() -> i32
- arcade_init(world: i32, seed: i32, best: i32) -> i32 status
- arcade_input(event: i32, held_mask: i32) -> i32
- arcade_tick() -> i32 (one fixed 1/60 second step)
- arcade_render() -> i32
- arcade_state() -> i32 (Ready, Playing, Dying, GameOver, with explicit enum values)
- arcade_score() -> i32 (u32 bit pattern)
- arcade_best() -> i32
- arcade_take_record() -> i32 (dirty flag; host reads best and maps stable world ID)
- arcade_shutdown() -> i32

Contract to specify reset/start semantics (including menu start in the same selection), stable event mapping for primary/left/right/rotate/soft drop, input held/repeat behavior, sound events (action, score, game over; Racing uses passed-car events rather than distance score), portrait orientation and pause/resume. The host can expose separate generic audio-event imports or module event flags; ensure exact current semantics with parity fixtures.

Imports namespace arcade_v1: bounded clear/fill_rect/draw_rect/line/circle/pixel/text/bitmap primitives with RGB565 colors, clip rules and checked lengths; documented font metrics and exact text alignment; optional bounded batch drawing API to reduce Wasm-to-host crossings, designed only after profiling. Generic tone(frequency,duration), deterministic host clock only if necessary; no network, NVS, Bluetooth or GPIO import. Host owns physical input, display rotation, system overlays, high score persistence and power state. Validate coordinates, signed dimensions, memory offsets, length overflow, text encoding, asset and draw-call quotas; fail closed. Use an instruction/fuel or verified interruption mechanism to stop infinite loops; watchdog alone is not a safe cancellation mechanism. Do not execute downloaded modules until isolation/timeout behavior is demonstrated. Treat render as read-only for game state (enforce with tests). Version the ABI and reject incompatible modules prior to activation. Freeze exact signatures, return codes and enums in phase 1 and test them on both hosts.

## One-to-one migration matrix

| Module/world | Current behavior to preserve | Score key |
| --- | --- | --- |
| Blocky Bird / Overworld Meadow, Nether Caverns | existing flap/physics, spawn sequence, score-based gap narrowing to safe minimum, then obstacle speed-up, visual themes | b0, b1 |
| Dino Dash / Fossil Badlands, Moonbase Siege | single and second midair jump, no third jump until ground/obstacle landing, safe top landing vs lethal side collision, curved projectile warnings and hazards, themes | d0, d2 |
| Tower Stack / Clockwork Foundry | exact moving block overlap/drop, speed progression, 64-block bounded state, current artwork | t0 |
| Tetris / Classic Blocks | 10×20 board, seven-bag RNG, rotation, left/right, held soft drop, gravity, scoring, portrait | tet |
| Space Shooter / Galactic Defense | portrait, auto-fire, held lateral movement, formation, waves, enemy shots, lives, invulnerability | sh0 |
| Traffic Racer / Highway Sprint | portrait, three lanes, auto-drive, bounded traffic, lane repeat, distance/pass scoring, passed-car sound events | rc0 |

Preserve menu order, five-row pagination, Foundry default, both-button 1 s menu chord, short Tetris rotate chord and 60 ms dispatch window; no unintended action when opening menu. Preserve high-score migration from legacy b0/b1 data and Dino d2 mapping; use new namespace/ID mapping for downloaded games (no collision or overwrite of legacy keys). Preserve 30 s Oscar screensaver and 60 s total inactivity deep sleep; first input dismisses saver without game action; wake restores selected game's READY state rather than live run. Preserve orientation, battery calibration behavior, audio settings/reconnect, existing GPIO mapping. Keep built-in menu order and settings entry accessible even with additional games; extend pagination dynamically. Removed worlds remain removed. No forced redesign or control remapping.

## Package v1 and installer

Proposed .arcade package: bounded binary envelope, UTF-8 manifest with schema version, stable package ID, semver, ABI version, module SHA-256, module length, world entries (stable world IDs, display titles, orientation and control profile), optional bounded assets with hashes and license metadata. Reject duplicate IDs, reserved IDs, path traversal, malformed manifests, unknown imports, invalid Wasm, excessive sizes and memory limits before activation. Initial caps for feasibility testing: 64 KiB module, 256 KiB total package, 4 KiB manifest, one 64 KiB linear memory page, 32 installed user packages; revise from measurements. Built-in packages can be exempt from user count only, not runtime limits without explicit review. Stream bounded chunks to staging, never buffer whole package just for transfer; measure WAMR loader copy separately. Hashes check integrity, not authenticity. Require local physical confirmation of install session, short-lived random session credential over an appropriately protected channel, one active writer, request limits, and explicit confirmation for untrusted packages. Design signed trusted packages (pinned signing keys, signed canonical manifest and hashes); local developer unsigned installs only via deliberate on-device development mode. Define signature/key policy before implementing production acceptance.

Install state machine: begin -> transfer chunks (offset, length, sequence/checksum) -> verify package -> validate module/manifest -> stage catalog -> atomically commit -> refresh launcher -> ack version. Idempotent chunk retries, resume or safe abort, timeouts and progress, insufficient-space handling, power-loss recovery, quarantine bad versions, rollback to previous verified version. Never remove active or protected recovery package; unload/restart before replacing active package. Use filesystem transaction or two-generation catalog with integrity markers and boot recovery; prove semantics on actual flash/filesystem, no assumption that a rename alone is power-loss safe. Store packages and scores across sleep/reboot; no firmware OTA required for game updates. Current partition has no OTA slots; do not change table or format user storage automatically.

### Wi-Fi and Bluetooth

- Wi-Fi primary: device-local install mode selected from menu, either existing LAN or board AP with temporary WPA2 credential and explicit on-device pairing; no internet-facing installer. Device-hosted same-origin upload page usable on phone/laptop avoids HTTPS studio -> HTTP mixed-content/private-network issues. LAN mode must have authenticated encrypted transfer or be deferred until security is solved; AP mode plus protected physical session is initial candidate. CLI may use same protocol. Disable Wi-Fi outside install mode; pause game, unload module and preserve scores before installation. Coordinate idle/sleep with transfer (bounded session timeout) rather than changing existing normal gameplay policy.
- BLE alternative: GATT service with control/data/status characteristics, negotiated MTU, chunked writes, acknowledged offsets, reconnect/resume, pairing/bonding plus session authentication and physical confirmation. Not A2DP and not Bluetooth Classic serial. Desktop/Android compatible browser or native client; iPhone Safari has no native Web Bluetooth support (https://caniuse.com/web-bluetooth), so native CoreBluetooth companion or compatible extension/client is needed. Wi-Fi path must work without any phone app.
- Radio coordinator owns exclusive install/gameplay lifecycle, Classic audio suspend/reconnect and Wi-Fi/BLE coexistence. Existing BTDM/Bluedroid setup is not assumed reusable as-is for GATT. No unnecessary simultaneous radio stacks; measure heap with BT audio connected, BLE installer and Wi-Fi modes. Restore prior audio settings and game selection on exit/failure. Do not permanently release BT memory if later reinitialization is required; test teardown/restart on board.

## Implementation sequence and deliverables

1. Contracts and baseline: pin source revision, create ABI/SDK and runtime/store/transport interfaces, native adapter, memory/latency instrumentation, deterministic native traces and RGB565 golden fixtures for all worlds. Keep tests green. Separate commit for contracts.
2. Vertical slice: interpreter integration + minimal no_std Rust module, bounded memory/interrupt tests, one representative game (Bird), generic rendering, identical browser module, parity traces and physical benchmarks. Gate continuation on target hardware.
3. Port all six modules and eight worlds in small commits; compare every game to native oracle. Preserve visuals/audio/menu/sleep/score behavior. Keep native fallback until acceptance.
4. Package catalog + transactional storage and recovery; dynamically load a previously unknown game in launcher with no firmware change. Negative tests, power-loss cases and memory tests.
5. Wi-Fi installer + CLI/browser upload page, end-to-end laptop and phone acceptance. BLE adapter + supported client, Classic A2DP coexistence/recovery tests. Separate transport commits.
6. Developer workflow: SDK docs, templates, one extra independently built game, browser simulator matching two physical buttons, optional phone-friendly editor and sandboxed compile service if local compilation is not viable. Provide detailed setup, packaging and deployment instructions; keep cloud compilation optional and separate from local installation.
7. Independent code review, fixes, CI and physical acceptance report; no merge or flash deployment by this PR.

## Test strategy (TDD)

- Run existing bash test/native/run.sh and renderer preview tests unchanged; add Rust unit tests and wasm ABI tests in CI. Pin toolchain, compare deterministic native-vs-Wasm traces under seeded random sequences and scripted input at 60 Hz. Check state, positions with documented float tolerance, collision, score, transitions, spawn timing, audio events and high-score updates. Pixel-golden comparisons on representative frames, orientations, menus, screensaver and game-over; require explicit rationale for any differences. Test browser-vs-WAMR same module bytes and input stream.
- Hardware gate: compile PlatformIO/IDF target and inspect firmware/map/partition sizes; flash only with approval; test all eight worlds, two buttons, 30/60 s sleep and wake, Bluetooth earbuds, battery display, long session, repeated rotations/load/unload and performance/memory under all radio modes. Report exact build flags and observed values.
- Installer: Wi-Fi and BLE success, same package hash, interrupted upload/reconnect, duplicate/chunk reorder, corruption, incompatible ABI, oversized module, malformed Wasm, unsupported imports, infinite loop, out-of-bounds draw/memory, quota exhaustion, unauthorized/expired session, storage full, interrupted commit/power cut, update rollback, delete active package denial, reboot persistence and recovery.
- Final demonstration: build a ninth selectable game from Rust on laptop; run identical Wasm in browser; upload from laptop over Wi-Fi and from supported phone client over BLE (also verify iPhone Wi-Fi); select it immediately on board; play, persist score, update, remove, reboot and return to unchanged original eight options. Verify firmware binary hash unchanged across game installations.

## Non-goals / decisions needing confirmation

No gameplay changes; no general-purpose OS, native downloadable machine code, cloud dependency, or mandatory migration to ESP32-S3. Keep current C++ host rather than rewriting hardware code in Rust. WAMR interpreter and Wi-Fi-first sequencing are proposed defaults; exact runtime/toolchain, memory caps, storage format and BLE phone client remain validation decisions. The initial draft PR is an architecture and acceptance contract, not an implemented firmware or a claim of parity. Do not merge until all implementation phases, review and real-board verification pass.
