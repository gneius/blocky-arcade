#include "ArcadeControls.h"
#include <cassert>
#include <cstdint>
#include <iostream>
using control::ArcadeControls;
using control::Event;
int main(){
 ArcadeControls ui;
 ui.begin(true);
 assert(ui.menuOpen());
 assert(ui.update(100, true, false, true, false)==Event::Next);
 assert(ui.update(130, false, false, true, false)==Event::None);
 assert(ui.update(170, false, false, false, false)==Event::None);
 assert(ui.update(200, false, true, false, true)==Event::Select);
 assert(!ui.menuOpen()&&ui.gameplayPaused());
 // Selection press is consumed until both released, not a game drop.
 assert(ui.update(400, false, false, false, true)==Event::None);
 assert(ui.update(450, false, false, false, false)==Event::None);
 assert(!ui.gameplayPaused());
 // Upper alone is no-op even if held for a long time.
 assert(ui.update(500, true, false, true, false)==Event::None);
 assert(ui.update(2500, false, false, true, false)==Event::None);
 assert(ui.update(2530, false, false, false, false)==Event::None);
 // Lower action is delayed slightly for detecting a combo.
 assert(ui.update(2600, false, true, false, true)==Event::None);
 assert(ui.update(2659, false, false, false, true)==Event::None);
 assert(ui.update(2660, false, false, false, true)==Event::Action);
 assert(ui.update(2900, false, false, false, true)==Event::None);
 assert(ui.update(3000, false, false, false, false)==Event::None);
 // Lower-first chord must cancel any pending gameplay action.
 assert(ui.update(3100, false, true, false, true)==Event::None);
 assert(ui.update(3140, true, false, true, true)==Event::None);
 assert(ui.chordInProgress());
 assert(ui.update(4140, false, false, true, true)==Event::OpenMenu);
 assert(ui.menuOpen());
 assert(ui.update(4160, false, false, true, true)==Event::None);
 assert(ui.update(4200, false, false, false, false)==Event::None);
 assert(ui.update(4220, true, false, true, false)==Event::Next);
 assert(ui.update(4240, false, false, false, false)==Event::None);
 assert(ui.update(4260, false, true, false, true)==Event::Select);
 // A failed (short) chord must not turn into a jump/drop.
 ui.begin(false);
 assert(ui.update(100, true, true, true, true)==Event::None);
 assert(ui.update(500, false, false, true, false)==Event::None);
 assert(ui.gameplayPaused());
 assert(ui.update(510, false, true, false, true)==Event::None);
 assert(ui.update(600, false, false, false, false)==Event::None);
 assert(ui.update(700, false, true, false, true)==Event::None);
 assert(ui.update(760, false, false, false, true)==Event::Action);
 // Upper-first combo must prevent accidental lower action.
 ui.begin(false);
 assert(ui.update(100, true, false, true, false)==Event::None);
 assert(ui.update(210, false, true, true, true)==Event::None);
 assert(ui.update(1210, false, false, true, true)==Event::OpenMenu);
 // Long-press threshold is exactly one second, including millis rollover.
 ui.begin(false);
 const uint32_t x=UINT32_MAX-700u;
 assert(ui.update(x, true, true, true, true)==Event::None);
 assert(ui.update(x+999u, false, false, true, true)==Event::None);
 assert(ui.update(x+1000u, false, false, true, true)==Event::OpenMenu);
 std::cout<<"PASS: menu key policy, no-op top, 1s chord, hold and abort, action suppression, menu selection and rollover\n";
}
