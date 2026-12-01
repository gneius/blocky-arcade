# Power & Flow v1
Built-in portrait Lua arcade puzzle for the original LilyGo T-Display (135 x 240). No audio. Uses the existing `rhythm` control profile (event 6 button masks, including releases).

## Play
Tap top to select next editable tile; hold top 400 ms to select backwards, repeating every 11 simulation ticks. Tap bottom to rotate clockwise; after clearing, tap bottom to advance. Reset returns to firmware menu. No timer or game over. Connected wires glow yellow, pipes blue. All destinations must be supplied with no open ends on live networks. Combined boards require power at the fixed pump before water flows through it. District progress resets on a new launch; the host stores best score per world.

Levels 1–4 use 3x3, 5–10 use 4x4, 11+ use 5x5. Electricity and water alternate; every third level from 12 is combined. Single-utility layouts use randomized monotone routes and extra branches, combined layouts use a transformed pump template with randomized extra branches. Fixed endpoints and rotationally symmetric tiles are skipped. Generation builds a valid solution before scrambling. Three stars for finishing within the solution rotation budget, two for within budget plus editable tile count, one otherwise. Score per clear is 100 + 25*stars + min(100,5*level); score and level are bounded (9,999,999 and 9,999).

## Install
Built into the default `lua-arcade` firmware. Select POWER & FLOW from the menu. Older uploaded copies are removed on upgrade; scores are retained.

## Tests
Run `cd games/power_flow && lua5.4 test.lua`. Stock host Lua 5.4 regression: 2,000 generated boards solved (50 seeds x 40 levels), 995,164 checks and 120,000 stress ticks passed. Physical LCD, input, memory and frame rate still require device testing.
