// Full firmware exercised against fake Arduino, display and ESP-IDF interfaces.
#include <Arduino.h>
#include <esp_sleep.h>
#include "GameTypes.h"
#include "IdlePower.h"
#include "ArcadeSelection.h"
#include "MenuLayout.h"
#include <cassert>
#include <iostream>
#include <string>
extern "C" uint8_t arcade_test_selection();
extern "C" uint8_t arcade_test_menu_cursor();
extern "C" bool arcade_test_menu_open();
extern "C" bool arcade_test_chord_active();
extern "C" uint32_t arcade_test_score();
extern "C" bool arcade_test_portrait();
extern "C" int arcade_test_tetris_piece_x();
extern "C" int arcade_test_tetris_piece_y();
extern "C" int arcade_test_tetris_rotation();
extern "C" float arcade_test_shooter_x();
extern "C" int arcade_test_shooter_lives();
extern "C" int arcade_test_shooter_bullets();
extern "C" int arcade_test_racing_lane();
extern "C" int arcade_test_racing_traffic();
extern "C" game::State arcade_test_state();
extern "C" power::Phase arcade_test_power_phase();
extern void setup();
extern void loop();
static void tick(uint32_t ms, int top = HIGH, int bottom = HIGH) {
 demoMillis=ms;pinValues[0]=top;pinValues[35]=bottom;loop();
}
static void pressTop(uint32_t start){
 tick(start,LOW,HIGH);tick(start+35,LOW,HIGH);
 tick(start+80,HIGH,HIGH);tick(start+115,HIGH,HIGH);
}
static void pressBottom(uint32_t start){
 tick(start,HIGH,LOW);tick(start+35,HIGH,LOW);
 tick(start+100,HIGH,LOW);tick(start+130,HIGH,HIGH);
 tick(start+165,HIGH,HIGH);
}
int main(int argc,char** argv){
 assert(argc==2);
 pinValues[0]=HIGH;pinValues[35]=HIGH;
 demoMillis=1000;
 setup();
 std::string scenario=argv[1];
 // Cold boot goes to the menu, with option 1 highlighted and no game playing.
 assert(arcade_test_selection()==0);
 assert(arcade_test_menu_cursor()==0);
 assert(arcade_test_menu_open());
 assert(arcade_test_state()==game::State::Ready);
 if(scenario=="idle"){
  tick(30999);
  assert(arcade_test_power_phase()==power::Phase::Awake);
  tick(31000);
  assert(arcade_test_power_phase()==power::Phase::Screensaver);
  assert(simulatedSleepCalls==0);
  tick(60999);
  assert(simulatedSleepCalls==0);
  tick(61000);
  assert(simulatedSleepCalls==1);
  assert(simulatedWakePin==0&&simulatedWakeLevel==0);
  assert(pinValues[4]==LOW);
  assert(pinValues[14]==LOW);
  std::cout<<"PASS menu idle: 30s Oscar, 60s deep sleep, backlight and battery divider off\n";
 }else if(scenario=="active"){
  for(int i=0;i<4;i++)pressTop(1150+200*i); // option 1 -> Foundry
  pressBottom(2200); // select Foundry, start Tower Stack
  assert(!arcade_test_menu_open());
  assert(arcade_test_selection()==4);
  assert(arcade_test_state()==game::State::Playing);
  pressTop(2400); // no-op: must not switch games or drop block
  assert(!arcade_test_menu_open()&&arcade_test_selection()==4);
  assert(arcade_test_score()==0);
  // Gameplay is still active, but an unpressed button no longer keeps it awake.
  tick(31500);
  assert(arcade_test_power_phase()==power::Phase::Awake);
  tick(32500);
  assert(arcade_test_power_phase()==power::Phase::Screensaver);
  assert(arcade_test_state()==game::State::Playing); // frozen, NOT game over
  assert(simulatedSleepCalls==0);
  tick(62500);
  assert(simulatedSleepCalls==1);
  assert(simulatedWakePin==0 && simulatedWakeLevel==0);
  std::cout<<"PASS active: running Tower Stack freezes at 30s and sleeps at 60s without inputs\n";
 }else if(scenario=="active_bird"){
  pressBottom(1150); // option 1 is already highlighted: start Bird Meadow
  assert(arcade_test_selection()==0 && arcade_test_state()==game::State::Playing);
  tick(34000);
  assert(arcade_test_power_phase()==power::Phase::Screensaver);
  tick(64000);
  assert(simulatedSleepCalls==1);
  std::cout<<"PASS active Bird: no flap for 30s -> Oscar; 60s -> sleep\n";
 }else if(scenario=="active_dino"){
  pressTop(1150);pressTop(1350); // option 1 -> Dino Badlands
  pressBottom(1600);
  assert(arcade_test_selection()==2 && arcade_test_state()==game::State::Playing);
  tick(34000);
  assert(arcade_test_power_phase()==power::Phase::Screensaver);
  tick(64000);
  assert(simulatedSleepCalls==1);
  std::cout<<"PASS active Dino: no jump for 30s -> Oscar; 60s -> sleep\n";
 }else if(scenario=="upper_resets_idle"){
  for(int i=0;i<4;i++)pressTop(1150+200*i); // option 1 -> Foundry
  pressBottom(2200); // Foundry active
  pressTop(21000); // No-op game action, still physical button activity
  assert(arcade_test_selection()==4 && arcade_test_state()==game::State::Playing);
  tick(51079);
  assert(arcade_test_power_phase()==power::Phase::Awake);
  tick(51080);
  assert(arcade_test_power_phase()==power::Phase::Screensaver);
  tick(81080);
  assert(simulatedSleepCalls==1);
  std::cout<<"PASS upper no-op press resets idle clock even during active play\n";
 }else if(scenario=="active_saverwake"){
  for(int i=0;i<4;i++)pressTop(1150+200*i); // option 1 -> Foundry
  pressBottom(2200); // Foundry running
  assert(arcade_test_state()==game::State::Playing);
  tick(33000);
  assert(arcade_test_power_phase()==power::Phase::Screensaver);
  const uint32_t score=arcade_test_score();
  pressBottom(33100); // presses dismiss the saver, NOT drop another block
  assert(arcade_test_power_phase()==power::Phase::Awake);
  assert(arcade_test_state()==game::State::Playing);
  assert(arcade_test_score()==score);
  tick(63300);
  assert(arcade_test_power_phase()==power::Phase::Screensaver);
  assert(simulatedSleepCalls==0);
  tick(93300);
  assert(simulatedSleepCalls==1);
  std::cout<<"PASS active saver resume: press dismisses without acting, then new 30/60s countdown\n";
 }else if(scenario=="active_tetris"){
  for(int i=0;i<5;i++)pressTop(1150+200*i); // option 1 -> Tetris
  pressBottom(2200); // starts portrait Tetris
  assert(arcade_test_state()==game::State::Playing && arcade_test_portrait());
  const int y=arcade_test_tetris_piece_y();
  tick(33000);
  assert(arcade_test_power_phase()==power::Phase::Screensaver);
  tick(43000);
  assert(arcade_test_tetris_piece_y()==y); // gravity paused in screensaver
  assert(arcade_test_portrait()); // portrait Oscar renders in 135x240
  tick(63000);
  assert(simulatedSleepCalls==1);
  std::cout<<"PASS active Tetris: gravity paused in portrait Oscar, then deep sleep\n";
 }else if(scenario=="active_shooter"){
  for(int i=0;i<6;i++)pressTop(1150+200*i); // option 1 -> Shooter
  pressBottom(2400);
  assert(arcade_test_selection()==6&&arcade_test_state()==game::State::Playing);
  assert(arcade_test_portrait()); // Shooter rotates the LCD to 135x240
  tick(33000);
  assert(arcade_test_power_phase()==power::Phase::Screensaver);
  const int n=arcade_test_shooter_bullets();
  tick(43000);
  assert(arcade_test_shooter_bullets()==n); // auto-fire cannot reset idle
  assert(arcade_test_portrait()); // Oscar uses portrait too
  tick(63000);
  assert(simulatedSleepCalls==1);
  std::cout<<"PASS active Shooter: auto-fire cannot keep firmware awake\n";
 }else if(scenario=="active_racing"){
  for(int i=0;i<7;i++)pressTop(1150+200*i); // option 1 -> Racing
  pressBottom(2600);
  assert(arcade_test_selection()==7&&arcade_test_portrait());
  tick(33500);
  assert(arcade_test_power_phase()==power::Phase::Screensaver);
  const int n=arcade_test_racing_traffic();
  tick(43500);
  assert(arcade_test_racing_traffic()==n); // traffic frozen in saver
  tick(63500);
  assert(simulatedSleepCalls==1);
  std::cout<<"PASS active Racing: automatic road travel does not prevent sleep\n";
 }else if(scenario=="saverwake"){
  tick(31000);
  assert(arcade_test_power_phase()==power::Phase::Screensaver);
  pressBottom(31100); // dismiss only, not select game
  assert(arcade_test_power_phase()==power::Phase::Awake);
  assert(arcade_test_menu_open()&&arcade_test_state()==game::State::Ready);
  tick(61229);
  assert(arcade_test_power_phase()==power::Phase::Awake);
  tick(61230);
  assert(arcade_test_power_phase()==power::Phase::Screensaver);
  std::cout<<"PASS screensaver: bottom wakes without selecting and re-arms idle timer\n";
 }else if(scenario=="chordcancel"){
  for(int i=0;i<4;i++)pressTop(1150+200*i); // option 1 -> Foundry
  pressBottom(2200); // Foundry playing
  assert(!arcade_test_menu_open());
  tick(2800,HIGH,LOW);tick(2835,HIGH,LOW); // pending single action
  tick(2855,LOW,LOW);tick(2890,LOW,LOW);  // combo before 60ms action deadline
  assert(arcade_test_chord_active());
  tick(3890,LOW,LOW); // long hold: no menu, current game keeps running
  assert(!arcade_test_menu_open()&&arcade_test_score()==0);
  tick(3910,HIGH,HIGH);tick(3950,HIGH,HIGH); // release; chord consumed
  assert(!arcade_test_menu_open()&&arcade_test_state()==game::State::Playing);
  std::cout<<"PASS chord: pending drop suppressed, long hold stays in-game, release consumed\n";
 }else if(scenario=="menuaction"){
  for(int i=0;i<5;i++)pressTop(1150+200*i); // option 1 -> Tetris
  assert(arcade_test_menu_cursor()==5);
  pressTop(2350); // Tetris -> Shooter (page 2)
  assert(arcade_test_menu_cursor()==6);
  pressTop(2550); // Shooter -> Racing
  assert(arcade_test_menu_cursor()==7);
  pressTop(2750); // Racing -> Bird Meadow (wrap)
  assert(arcade_test_menu_cursor()==0);
  pressTop(2950); // Nether
  pressTop(3150); // Badlands
  assert(arcade_test_menu_cursor()==2);
  pressBottom(3400); // Dino start
  assert(arcade_test_selection()==2&&!arcade_test_menu_open());
  assert(arcade_test_state()==game::State::Playing);
  // A genuine solo bottom press triggers an action after 60ms (airborne double jump).
  tick(3600,HIGH,LOW);tick(3635,HIGH,LOW);
  tick(3694,HIGH,LOW);assert(arcade_test_selection()==2);
  tick(3695,HIGH,LOW);
  assert(arcade_test_state()==game::State::Playing);
  std::cout<<"PASS menu: wrap, multi-game navigation, selectable start and 60ms gameplay action window\n";
 }else if(scenario=="tetris"){
  for(int i=0;i<5;i++)pressTop(1150+200*i); // option 1 -> Tetris
  pressBottom(2200); // select/start Tetris
  assert(arcade_test_selection()==5&&!arcade_test_menu_open());
  assert(arcade_test_portrait()&&arcade_test_state()==game::State::Playing);
  int x=arcade_test_tetris_piece_x();
  pressTop(2450);
  assert(arcade_test_tetris_piece_x()==x-1);
  pressBottom(2650);
  assert(arcade_test_tetris_piece_x()==x);
  tick(2900,LOW,LOW);tick(2935,LOW,LOW);
  tick(3070,HIGH,HIGH);tick(3105,HIGH,HIGH); // quick chord released -> rotate
  assert(arcade_test_tetris_rotation()==1);
  tick(3200,LOW,LOW);tick(3235,LOW,LOW);
  int dropStart=arcade_test_tetris_piece_y();
  tick(3590,LOW,LOW); // chord held 350 ms -> soft drop
  assert(arcade_test_tetris_piece_y()>dropStart);
  tick(3610,LOW,LOW);
  tick(3680,LOW,LOW); // repeated chord soft drop
  assert(arcade_test_tetris_piece_y()>dropStart);
  const int rot=arcade_test_tetris_rotation();
  tick(3800,HIGH,HIGH); // release after drops: consumed, no rotate
  assert(arcade_test_tetris_rotation()==rot);
  tick(4000,LOW,LOW);tick(4035,LOW,LOW);
  const int yBeforeChord=arcade_test_tetris_piece_y();
  tick(4535,LOW,LOW); // 500 ms chord hold: soft drops, never a menu
  assert(arcade_test_tetris_piece_y()>yBeforeChord);
  assert(!arcade_test_menu_open()&&arcade_test_portrait());
  tick(4560,HIGH,HIGH);
  std::cout<<"PASS Tetris integration: portrait, left/right, rotate, chord soft drop, no menu\n";
 }else if(scenario=="shooter"){
  for(int i=0;i<6;i++)pressTop(1150+200*i); // option 1 -> Shooter
  pressBottom(2400); // select/start space shooter
  assert(arcade_test_selection()==6&&!arcade_test_menu_open());
  assert(arcade_test_portrait()&&arcade_test_state()==game::State::Playing);
  assert(arcade_test_shooter_x()==67.0f&&arcade_test_shooter_lives()==3);
  pressTop(2650); // left
  assert(arcade_test_shooter_x()<67.0f);
  float x=arcade_test_shooter_x();
  pressBottom(2850); // right
  assert(arcade_test_shooter_x()>x);
  // Sustained button press causes repeated horizontal moves, not any shot trigger.
  tick(3150,LOW,HIGH);tick(3185,LOW,HIGH);
  for(int i=1;i<=12;i++)tick(3185+i*50,LOW,HIGH);
  assert(arcade_test_shooter_x()<67.0f);
  tick(3850,HIGH,HIGH);tick(3885,HIGH,HIGH);
  for(int i=1;i<=50;i++)tick(3885+i*20);
  assert(arcade_test_shooter_bullets()>0); // automatic firing
  float before=arcade_test_shooter_x();
  tick(5100,LOW,LOW);tick(5135,LOW,LOW);
  tick(5190,HIGH,HIGH);tick(5225,HIGH,HIGH); // short chord: consumed, no turn
  assert(arcade_test_shooter_x()==before);
  tick(5350,LOW,LOW);tick(5385,LOW,LOW);
  tick(6385,LOW,LOW); // long chord: no menu, shooter keeps playing in portrait
  assert(!arcade_test_menu_open()&&arcade_test_portrait());
  tick(6410,HIGH,HIGH);
  std::cout<<"PASS shooter integration: portrait play, 2-way movement, auto-fire, chords consumed, no menu\n";
 }else if(scenario=="racing"){
  for(int i=0;i<7;i++)pressTop(1150+200*i); // option 1 -> Racing
  pressBottom(2600); // select and start racer
  assert(arcade_test_selection()==7&&!arcade_test_menu_open());
  assert(arcade_test_portrait()&&arcade_test_state()==game::State::Playing);
  assert(arcade_test_racing_lane()==1);
  pressTop(2830);assert(arcade_test_racing_lane()==0);
  pressTop(3030);assert(arcade_test_racing_lane()==0);
  pressBottom(3250);assert(arcade_test_racing_lane()==1);
  pressBottom(3450);assert(arcade_test_racing_lane()==2);
  // A short simultaneous tap has no steering effect in racing.
  tick(3700,LOW,LOW);tick(3735,LOW,LOW);
  tick(3820,HIGH,HIGH);tick(3855,HIGH,HIGH);
  assert(arcade_test_racing_lane()==2);
  // A long simultaneous hold is consumed: no menu, no steering.
  tick(4050,LOW,LOW);tick(4085,LOW,LOW);tick(5085,LOW,LOW);
  assert(!arcade_test_menu_open()&&arcade_test_portrait());
  assert(arcade_test_racing_lane()==2);
  tick(5110,HIGH,HIGH);
  std::cout<<"PASS racing integration: portrait, left/right lane, chords consumed, no menu\n";
 }else if(scenario=="menu_render"){
  // Render both pages; option 1 is the first entry of page 1.
  assert(game::MenuLayout::pageFor(arcade_test_menu_cursor())==0);
  for(unsigned i=0;i<5;i++)pressTop(1150+200*i); // option 1 -> Tetris, page 2 (boundary at item 6)
  assert(arcade_test_menu_cursor()==5);
  pressTop(2350); // -> Shooter, page 2
  assert(arcade_test_menu_cursor()==6);
  for(unsigned i=0;i<6;i++)pressTop(2550+200*i);
  assert(arcade_test_menu_cursor()==4);
  std::cout<<"PASS renderer/menu: eight selections, five/three rows, wrapping to Foundry\n";
 }else return 2;
 return 0;
}
