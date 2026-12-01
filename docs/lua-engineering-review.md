# Lua migration engineering and review gates

Apply these gates to every implementation commit in PR #8. The native behavior baseline is commit 3bc87217fb22947a2b1f890684ae3950a0107c60.

## Architecture and clean code

- Prefer the simplest implementation that meets current requirements. No speculative frameworks, generic factories, dependency injection containers, or unnecessary wrappers.
- Follow SOLID pragmatically: single responsibility for runtime, native graphics, catalog, installer, transport and radio coordination; dependency inversion at hardware/runtime/storage boundaries; narrow interfaces; interchangeable implementations must satisfy the same contract. Use concrete types and ordinary functions elsewhere.
- Keep dependencies directional: games depend on the portable SDK, not hardware; transports depend on the installer, not filesystem or Lua; host owns orchestration. Avoid circular dependencies, hidden shared state, and duplicated rules.
- Use short, cohesive functions, descriptive names, explicit ownership and lifetime, bounded buffers, explicit failure paths and early returns. Avoid deeply nested control flow and comments that merely restate code. Explain non-obvious parity, security or memory constraints.
- Preserve existing game behavior exactly. Do not refactor gameplay algorithms and port language in the same change unless a tested mechanical adaptation is necessary. Preserve numeric semantics, state transitions, rendering and input traces.
- Reuse common helpers where there is real duplication, not merely superficial resemblance. Keep Lua game packages independently installable and editable, with no game-specific host branches.
- Keep allocations and abstraction overhead low. Document limits with measured evidence, not arbitrary optimization. Prefer predictable execution and simple failure recovery on ESP32.

## Test and review workflow

1. Define a small, testable change and its acceptance criteria before implementation.
2. Write focused tests, implement the minimum solution, run the relevant tests and existing regressions. Keep commits cohesive and reviewable.
3. Review the complete diff for correctness, clarity, unnecessary complexity, regressions, ownership, resource leaks, allocation overflow, sandbox escapes, invalid input, timeouts and interruption recovery. Fix findings and rerun tests. For Lua ports, compare against seeded native traces and visual goldens.
4. Record what actually ran and what remains unverified. Host tests and sanitizers are not hardware validation. Do not mark acceptance gates complete from source review alone.
5. Before merge, review the entire accumulated PR with a fresh independent review, address findings, rerun full tests, and obtain physical device acceptance. No merge or deployment without approval.

## Initial review (contracts and quota allocator)

Reviewed all initial implementation files and the native test runner. Fixed unbounded identifier reads by accepting explicit lengths (and a bounded array overload); added per-world catalog metadata without script execution; explicitly constructed allocator header metadata for C++17; expanded tests for malformed/nonterminated input and Lua allocator callback semantics.

Validated exact Git blob contents of the three runtime headers and runtime_contract_tests.cpp at commit 3da85a5d8ef0c685bb9d8d87aa1bd915f4686903 against local copies. Targeted tests passed using g++ C++17 -O2 -Wall -Wextra -Werror and separately using AddressSanitizer and UndefinedBehaviorSanitizer. The tests exercise identifier/chunk bounds, quota denials, realloc preservation, alignment, allocation accounting and repeated release.

Remaining: full native regression suite, real Lua integration and sandbox, actual ESP32 toolchain and hardware profiling, all game ports and visual/behavioral parity, wireless installation, and final independent review. The allocator cap covers retained payload plus its own header, not system allocator metadata or temporary realloc peak; measure target overhead separately. No firmware behavior has been changed yet.

## Follow-up independent review fixes

- Deletion markers must contain the committed one-byte value. Failed marker writes and failed cleanup are covered by host recovery tests.
- Pending NVS scores are retained by stable namespace/key in a fixed 72-entry RAM buffer. One record is retried per second, the current record is retried on game exit, and all remaining records are attempted before deep sleep. Power loss or persistent flash failure cannot guarantee durability; buffer exhaustion is reported explicitly. The extra static RAM (about 2.6 KiB) needs hardware measurement.
- The portal keeps controls locked until post-upload refresh completes, handles aborted uploads, and receives package limits from the server. The embedded JS is exercised using a controlled network-response host test.
- Built-in source and menu metadata are generated from the existing game manifests, with stable package order, legacy score keys, menu colors and labels verified by a host catalog test. The Lua ports keep standalone scripts and exact numerical behavior; the follow-up Lua edits are identifier-only.
- This follow-up requires a fresh CI pass and the existing hardware acceptance checklist. It does not change the package wire format or restore audio.
