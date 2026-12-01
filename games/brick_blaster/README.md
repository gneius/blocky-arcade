# Brick Blaster

A built-in portrait brick-breaker for the Lua arcade firmware. Top moves left, bottom moves right; hold either to repeat. Ball serves automatically. Reset returns to the device menu.

Four rotating formations, armored bricks, three starting lives, wide-paddle and slow-ball power-ups, extra lives (max five), progressive capped speed and persistent high scores.

The built-in package retains ID brick_blaster and world classic, so previously uploaded copies share their high scores with the embedded game. Do not upload the obsolete v1 package again; update the firmware instead.

Build and flash the default PlatformIO target (lua-arcade). The native recovery target retains its original eight worlds. The game-specific stress test is test/native/brick_blaster_tests.cpp and runs through test/native/run_lua_spike.sh.

Physical board performance, display transfer and button response still need hardware validation.
