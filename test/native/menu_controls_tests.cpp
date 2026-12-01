#include "ArcadeControls.h"
#include "MenuLayout.h"
#include <cassert>
#include <cstdint>
#include <iostream>
using control::ArcadeControls;
using control::Event;
static_assert(game::MenuLayout::PerPage==5,"Menu must show exactly 5 options per full page");
static_assert(game::MenuLayout::PageCount==2,"Menu must have 2 pages");
static_assert(game::MenuLayout::pageFor(4)==0,"Foundry is item 5 on page 1");
static_assert(game::MenuLayout::pageFor(5)==1,"Tetris starts page 2");
static_assert(game::MenuLayout::firstOnPage(7)==5,"Racing shares page 2");
static_assert(game::MenuLayout::entriesOnPage(4)==5,"Page 1 has five entries");
static_assert(game::MenuLayout::entriesOnPage(5)==3,"Page 2 has three entries");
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
 // Lower-first chord cancels any pending action; a long hold is no menu.
 assert(ui.update(3100, false, true, false, true)==Event::None);
 assert(ui.update(3140, true, false, true, true)==Event::None);
 assert(ui.chordInProgress());
 assert(ui.update(4140, false, false, true, true)==Event::None);
 assert(!ui.menuOpen());
 assert(ui.update(4200, false, false, false, false)==Event::None); // release consumes
 assert(!ui.chordInProgress()&&ui.gameplayPaused()); // consumed until the next poll sees both released
 assert(ui.update(4240, false, false, false, false)==Event::None);
 assert(!ui.gameplayPaused());
 // A failed (short) chord must not turn into a jump/drop.
 ui.begin(false);
 assert(ui.update(100, true, true, true, true)==Event::None);
 assert(ui.update(500, false, false, true, false)==Event::None);
 assert(ui.gameplayPaused());
 assert(ui.update(510, false, true, false, true)==Event::None);
 assert(ui.update(600, false, false, false, false)==Event::None);
 assert(ui.update(700, false, true, false, true)==Event::None);
 assert(ui.update(760, false, false, false, true)==Event::Action);
 // Upper-first chord suppresses the accidental lower action and never opens a menu.
 ui.begin(false);
 assert(ui.update(100, true, false, true, false)==Event::None);
 assert(ui.update(210, false, true, true, true)==Event::None);
 assert(ui.chordInProgress());
 assert(ui.update(1210, false, false, true, true)==Event::None);
 assert(!ui.menuOpen()&&!ui.gameplayPaused()); // a chord no longer pauses gameplay
 assert(ui.update(1230, false, false, false, false)==Event::None);
 // Chord soft-drop timing survives millis rollover (Tetris).
 ui.begin(false);
 const uint32_t x=UINT32_MAX-100u;
 assert(ui.update(x, true, true, true, true, true)==Event::None);
 assert(ui.update(x+349u, false, false, true, true, true)==Event::None);
 assert(ui.update(x+350u, false, false, true, true, true)==Event::SoftDrop);
 assert(ui.update(x+439u, false, false, true, true, true)==Event::None);
 assert(ui.update(x+440u, false, false, true, true, true)==Event::SoftDrop);
 // In Tetris: A left, B right; holding B alone no longer soft-drops.
 ui.begin(false);
 assert(ui.update(10,true,false,true,false,true)==Event::None);
 assert(ui.update(70,false,false,true,false,true)==Event::Left);
 assert(ui.update(90,false,false,false,false,true)==Event::None);
 assert(ui.update(100,false,true,false,true,true)==Event::None);
 assert(ui.update(160,false,false,false,true,true)==Event::Right);
 assert(ui.update(510,false,false,false,true,true)==Event::None);
 assert(ui.update(2000,false,false,false,true,true)==Event::None);
 // Short chord still rotates in Tetris.
 ui.begin(false);
 assert(ui.update(100,true,true,true,true,true)==Event::None);
 assert(ui.update(150,false,false,true,true,true)==Event::None);
 assert(ui.update(230,false,false,false,true,true)==Event::Rotate);
 assert(ui.update(240,false,false,false,true,true)==Event::None); // consumed
 assert(ui.update(250,false,false,false,false,true)==Event::None);
 // Chord hold soft-drops repeatedly and does not rotate on release.
 ui.begin(false);
 assert(ui.update(100,true,true,true,true,true)==Event::None);
 assert(ui.update(450,false,false,true,true,true)==Event::SoftDrop);
 assert(ui.update(451,false,false,true,true,true)==Event::None);
 assert(ui.update(540,false,false,true,true,true)==Event::SoftDrop);
 assert(ui.update(600,false,false,false,false,true)==Event::None); // no rotate after drops
 // A very long chord keeps dropping, never hard-drops and never opens the menu.
 ui.begin(false);
 assert(ui.update(100,true,true,true,true,true)==Event::None);
 assert(ui.update(450,false,false,true,true,true)==Event::SoftDrop);
 assert(ui.update(1170,false,false,true,true,true)==Event::SoftDrop);
 assert(!ui.menuOpen());
 assert(ui.update(1400,false,false,false,false,true)==Event::None);
 assert(!ui.menuOpen());
 ui.begin(false);
 assert(ui.update(10,true,false,true,false,false,true)==Event::None);
 assert(ui.update(70,false,false,true,false,false,true)==Event::Left);
 assert(ui.update(120,false,false,true,false,false,true)==Event::Left); // auto-repeat
 assert(ui.update(135,false,false,false,false,false,true)==Event::None);
 assert(ui.update(150,false,true,false,true,false,true)==Event::None);
 assert(ui.update(210,false,false,false,true,false,true)==Event::Right);
 ui.begin(false);
 assert(ui.update(100,true,true,true,true,false,true)==Event::None);
 assert(ui.update(190,false,false,false,true,false,true)==Event::None); // short chord consumed
 assert(ui.update(200,false,false,false,false,false,true)==Event::None);
 assert(ui.update(400,true,true,true,true,false,true)==Event::None);
 assert(ui.update(1400,false,false,true,true,false,true)==Event::None); // long chord: no menu, no steering
 assert(!ui.menuOpen());
 assert(ui.update(1420,false,false,false,false,false,true)==Event::None);
 ui.begin(false);
 assert(ui.update(100,true,false,true,false,false,false,true)==Event::None);
 assert(ui.update(160,false,false,true,false,false,false,true)==Event::Left);
 assert(ui.update(380,false,false,true,false,false,false,true)==Event::Left); // deliberate repeat
 assert(ui.update(390,false,false,false,false,false,false,true)==Event::None);
 assert(ui.update(460,false,true,false,true,false,false,true)==Event::None);
 assert(ui.update(520,false,false,false,true,false,false,true)==Event::Right);
 ui.begin(false);
 assert(ui.update(100,true,true,true,true,false,false,true)==Event::None);
 assert(ui.update(220,false,false,true,false,false,false,true)==Event::None); // short chord no steering
 assert(ui.update(240,false,false,false,false,false,false,true)==Event::None);
 assert(ui.update(1100,true,true,true,true,false,false,true)==Event::None);
 assert(ui.update(2100,false,false,true,true,false,false,true)==Event::None); // long chord: no menu
 assert(!ui.menuOpen());
 assert(ui.update(2120,false,false,false,false,false,false,true)==Event::None);
 std::cout<<"PASS Racing controls: left/right repeat, chords consumed, no menu\n";
 std::cout<<"PASS Shooter controls: A-left, B-right, hold-repeat, chords consumed, no menu\n";
 std::cout<<"PASS Tetris controls: A-left, B-right, chord soft-drop, short chord rotate, no menu, NO hard drop\n";
 std::cout<<"PASS: menu key policy, no-op top, chord actions and aborts, action suppression, menu selection and rollover\n";
}
