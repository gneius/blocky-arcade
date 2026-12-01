# Agent guidance

## How to work

- Make the requested change rather than stopping at a proposal. Prefer focused, readable code and practical stability improvements; apply clean-code and SOLID principles without unnecessary abstraction.
- Preserve existing behavior unless the request changes it. Use existing project patterns and keep documentation and relevant tests in sync.
- Verify changes with the narrowest useful tests and, for firmware changes, an ESP32 build. For display changes, inspect a rendered preview or the physical screen when available. State clearly what was and was not verified, especially Bluetooth pairing, sound, and physical controls.
- Report concisely: what changed, verification performed, firmware upload status, and the pull request link when applicable.

## GitHub workflow

- The repository's default branch is `master`. Fetch the latest remote state before starting from it; do not overwrite uncommitted work.
- For project changes, use a descriptive branch, commit the intended changes, push it, open a pull request against `master`, and merge it when requested. The owner has previously preferred creating and merging PRs directly rather than waiting for review.
- Do not add GitHub Actions workflows or depend on GitHub Actions for verification. Run appropriate checks locally.
- Do not push or merge unrelated work; preserve the user's local changes.

## Firmware and board

- Target the original ESP32-D0WD T-Display with 16 MB flash and CH9102, not the T-Display S3. The PlatformIO environment is `lilygo-t-display`.
- Build with `pio run -e lilygo-t-display`. Native regression tests are in `test/native/run.sh`; use a compatible Bash and C++ compiler.
- When the user asks to update firmware, identify the connected serial port with `pio device list`, build and upload using `pio run -e lilygo-t-display -t upload --upload-port <port>`, and report whether flash verification succeeded. Do not assume a previous COM port is still the correct device; check the board and configured flash size if uncertain.
- A successful upload is not proof of correct display, controls, Bluetooth pairing, or audio playback. Report hardware limitations rather than claiming unobserved behavior.

## Standalone Lua games

- For new or updated independently uploadable Lua games, use the [create-arcade-game skill](.agents/skills/create-arcade-game/SKILL.md). It covers design, SDK compatibility, game-specific tests, canonical packaging, and delivery. Do not modify firmware or built-in games for a standalone package.
