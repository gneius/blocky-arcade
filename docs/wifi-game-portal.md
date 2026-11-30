# Wi-Fi game installation portal

Status: acceptance specification; implement only after Lua interpreter integration and direct migration of all six original games/eight worlds, including parity gates. Keep the Wi-Fi portal independent from the optional browser game studio and BLE client.

## User journey

1. Select Install Games on the arcade's existing two-button menu. Pause gameplay, persist records, release the active Lua VM, and prepare Wi-Fi resources.
2. Create a temporary device-local Wi-Fi access point with a unique session password. Display the SSID, password, and local URL on the 240×135 display; provide readable paging if required. Captive-portal detection may open the portal automatically on supported phones/laptops. Always provide the explicit local URL (e.g. http://192.168.4.1/); do not rely on captive-portal popups or DNS interception alone.
3. Connect a phone or laptop, open the device-served portal, and select a Lua .arcade package from Files or drag it onto the upload area. No app, internet, account, compiler, or external dependencies required.
4. Show package name/version/size, transfer progress, validation status, and clear errors. Require physical approval for untrusted/developer packages according to installer policy. Validate before publishing; show success only after durable commit and catalog refresh. Handle duplicate/version conflicts and insufficient storage without overwriting existing games.
5. Provide a compact installed-game list with titles, versions, update/remove controls and available storage. Protect recovery packages, confirm destructive actions, and preserve high scores. End installation mode from the device or portal, close the temporary Wi-Fi session, restore the prior selection and return to the launcher where the newly installed game is selectable.

## UI quality and resource constraints

- A restrained arcade-inspired visual identity: dark ink background, high-contrast text, a single accent, compact wordmark, ample whitespace, one prominent Upload Game action, rounded but not excessive surfaces. Avoid decoration that obscures the primary workflow.
- Responsive single-column layout on phones, readable on desktop; native file picker works on iOS Safari, Android and desktop. No required drag-and-drop, hover or custom keyboard interactions. Accessible labels, visible focus, sufficient contrast, clear progress/status announcements and usable touch targets.
- Plain HTML/CSS and minimal JavaScript, no external fonts, frameworks, CDNs, tracking, or internet assets. Serve static assets from flash, stream bounded upload chunks, and never load an entire package in RAM just to upload it. Use a single transport-independent package installer; the HTTP adapter has no game execution or storage business logic.
- Session authentication, physical presence, explicit timeout, one writer, request and size limits; AP is local-only. Do not accept arbitrary file paths or executable native payloads. No unauthenticated LAN installer. Keep Wi-Fi off during normal gameplay when not required; do not initialize Bluetooth or audio; preserve user settings.

## Acceptance tests

- Phone and laptop can connect to AP and reach the portal even without internet; both captive-portal detection and explicit URL fallback tested. iPhone Safari file picker and normal browser supported.
- Correct package upload, new game visible without reboot/reflash, update/remove and score preservation. Progress and success states reflect actual installer acknowledgments; no misleading success after transfer alone.
- Invalid package, wrong session, interrupted upload, retry, storage full, duplicate, downgrade policy, power-loss rollback and session expiry; actionable errors and existing games intact.
- Responsive layouts at narrow mobile and desktop widths; keyboard navigation, contrast, progress and error accessibility. Measure flash footprint, peak heap, largest free block and upload performance on original ESP32. No change to game graphics or behavior as a side effect.
- Use mock installer for UI/API contract tests; validate on real board before claiming completion.

Design choices: a temporary local AP and device-hosted lightweight portal are the initial defaults. Automatic opening is best effort and varies by OS; explicit URL remains mandatory. Final visual palette and exact package format can be refined during the portal phase. This specification does not represent an implemented portal.
