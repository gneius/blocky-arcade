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
extern "C" bool arcade_test_bluetooth_settings();
extern "C" unsigned arcade_test_bluetooth_cursor();
extern "C" uint8_t arcade_test_bluetooth_volume();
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
 // Cold boot goes to menu, with Foundry highlighted and no game playing.
 assert(arcade_test_selection()==4);
 assert(arcade_test_menu_cursor()==4);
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
  pressBottom(1200); // select Foundry, start Tower Stack
  assert(!arcade_test_menu_open());
  assert(arcade_test_selection()==4);
  assert(arcade_test_state()==game::State::Playing);
  pressTop(1500); // no-op: must not switch games or drop block
  assert(!arcade_test_menu_open()&&arcade_test_selection()==4);
  assert(arcade_test_score()==0);
  // Gameplay is still active, but an unpressed button no longer keeps it awake.
  tick(31500);
  assert(arcade_test_power_phase()==power::Phase::Awake);
  tick(32000);
  assert(arcade_test_power_phase()==power::Phase::Screensaver);
  assert(arcade_test_state()==game::State::Playing); // frozen, NOT game over
  assert(simulatedSleepCalls==0);
  tick(62000);
  assert(simulatedSleepCalls==1);
  assert(simulatedWakePin==0 && simulatedWakeLevel==0);
  std::cout<<"PASS active: running Tower Stack freezes at 30s and sleeps at 60s without inputs\n";
 }else if(scenario=="active_bird"){
  for(int i=0;i<5;i++)pressTop(1150+200*i); // Foundry -> Bluetooth -> Bird Meadow
  pressBottom(2200);
  assert(arcade_test_selection()==0 && arcade_test_state()==game::State::Playing);
  tick(34000);
  assert(arcade_test_power_phase()==power::Phase::Screensaver);
  tick(64000);
  assert(simulatedSleepCalls==1);
  std::cout<<"PASS active Bird: no flap for 30s -> Oscar; 60s -> sleep\n";
 }else if(scenario=="active_dino"){
  for(int i=0;i<7;i++)pressTop(1150+200*i); // Foundry -> Bluetooth -> Dino Badlands
  pressBottom(2650);
  assert(arcade_test_selection()==2 && arcade_test_state()==game::State::Playing);
  tick(34000);
  assert(arcade_test_power_phase()==power::Phase::Screensaver);
  tick(64000);
  assert(simulatedSleepCalls==1);
  std::cout<<"PASS active Dino: no jump for 30s -> Oscar; 60s -> sleep\n";
 }else if(scenario=="upper_resets_idle"){
  pressBottom(1200); // Foundry active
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
  pressBottom(1200); // Foundry running
  assert(arcade_test_state()==game::State::Playing);
  tick(32000);
  assert(arcade_test_power_phase()==power::Phase::Screensaver);
  const uint32_t score=arcade_test_score();
  pressBottom(32100); // presses dismiss the saver, NOT drop another block
  assert(arcade_test_power_phase()==power::Phase::Awake);
  assert(arcade_test_state()==game::State::Playing);
  assert(arcade_test_score()==score);
  tick(62300);
  assert(arcade_test_power_phase()==power::Phase::Screensaver);
  assert(simulatedSleepCalls==0);
  tick(92300);
  assert(simulatedSleepCalls==1);
  std::cout<<"PASS active saver resume: press dismisses without acting, then new 30/60s countdown\n";
 }else if(scenario=="active_tetris"){
  pressTop(1150); // Foundry -> Tetris
  pressBottom(1400); // starts portrait Tetris
  assert(arcade_test_state()==game::State::Playing && arcade_test_portrait());
  const int y=arcade_test_tetris_piece_y();
  tick(32000);
  assert(arcade_test_power_phase()==power::Phase::Screensaver);
  tick(42000);
  assert(arcade_test_tetris_piece_y()==y); // gravity paused in screensaver
  assert(arcade_test_portrait()); // portrait Oscar renders in 135x240
  tick(62000);
  assert(simulatedSleepCalls==1);
  std::cout<<"PASS active Tetris: gravity paused in portrait Oscar, then deep sleep\n";
 }else if(scenario=="active_shooter"){
  pressTop(1150);pressTop(1350); // Foundry -> Tetris -> Shooter
  pressBottom(1550);
  assert(arcade_test_selection()==6&&arcade_test_state()==game::State::Playing);
  assert(arcade_test_portrait()); // Shooter rotates the LCD to 135x240
  tick(32000);
  assert(arcade_test_power_phase()==power::Phase::Screensaver);
  const int n=arcade_test_shooter_bullets();
  tick(42000);
  assert(arcade_test_shooter_bullets()==n); // auto-fire cannot reset idle
  assert(arcade_test_portrait()); // Oscar uses portrait too
  tick(62000);
  assert(simulatedSleepCalls==1);
  std::cout<<"PASS active Shooter: auto-fire cannot keep firmware awake\n";
 }else if(scenario=="active_racing"){
  pressTop(1150);pressTop(1350);pressTop(1550); // -> Racing
  pressBottom(1750);
  assert(arcade_test_selection()==7&&arcade_test_portrait());
  tick(32500);
  assert(arcade_test_power_phase()==power::Phase::Screensaver);
  const int n=arcade_test_racing_traffic();
  tick(42000);
  assert(arcade_test_racing_traffic()==n); // traffic frozen in saver
  tick(62500);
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
 }else if(scenario=="menucombo"){
  pressBottom(1200); // Foundry playing
  assert(!arcade_test_menu_open());
  tick(1500,HIGH,LOW);tick(1535,HIGH,LOW); // pending single action
  tick(1555,LOW,LOW);tick(1590,LOW,LOW);  // combo before 60ms action deadline
  assert(arcade_test_chord_active());
  tick(2589,LOW,LOW);
  assert(!arcade_test_menu_open()&&arcade_test_score()==0);
  tick(2590,LOW,LOW); // held both for 1 second
  assert(arcade_test_menu_open()&&arcade_test_score()==0);
  assert(arcade_test_menu_cursor()==4);
  tick(2610,HIGH,HIGH);tick(2650,HIGH,HIGH); // release to enable navigation
  pressTop(2800); // -> Tetris
  assert(arcade_test_menu_cursor()==5);
  assert(arcade_test_selection()==4); // highlight never switches active game
  pressBottom(3050); // select Tetris and start immediately
  assert(arcade_test_selection()==5&&!arcade_test_menu_open());
  assert(arcade_test_state()==game::State::Playing);
  assert(arcade_test_score()==0&&arcade_test_portrait());
  std::cout<<"PASS chord: 1s both, pending drop suppressed, current game frozen, top cycles, bottom selects\n";
 }else if(scenario=="menuaction"){
  pressTop(1150); // Foundry -> Tetris
  assert(arcade_test_menu_cursor()==5);
  pressTop(1350); // Tetris -> Shooter (page 2)
  assert(arcade_test_menu_cursor()==6);
  pressTop(1550); // Shooter -> Racing
  assert(arcade_test_menu_cursor()==7);
  pressTop(1750); // Racing -> Bluetooth settings
  assert(arcade_test_menu_cursor()==8);
  pressTop(1950); // -> Bird Meadow (wrap)
  assert(arcade_test_menu_cursor()==0);
  pressTop(2150); // Nether
  pressTop(2350); // Badlands
  assert(arcade_test_menu_cursor()==2);
  pressBottom(2550); // Dino start
  assert(arcade_test_selection()==2&&!arcade_test_menu_open());
  assert(arcade_test_state()==game::State::Playing);
  // A genuine solo bottom press triggers an action after 60ms (airborne double jump).
  tick(2750,HIGH,LOW);tick(2785,HIGH,LOW);
  tick(2844,HIGH,LOW);assert(arcade_test_selection()==2);
  tick(2845,HIGH,LOW);
  assert(arcade_test_state()==game::State::Playing);
  std::cout<<"PASS menu: wrap, multi-game navigation, selectable start and 60ms gameplay action window\n";
 }else if(scenario=="tetris"){
  pressTop(1150); // Foundry -> Tetris
  pressBottom(1400); // select/start Tetris
  assert(arcade_test_selection()==5&&!arcade_test_menu_open());
  assert(arcade_test_portrait()&&arcade_test_state()==game::State::Playing);
  int x=arcade_test_tetris_piece_x();
  pressTop(1650);
  assert(arcade_test_tetris_piece_x()==x-1);
  pressBottom(1850);
  assert(arcade_test_tetris_piece_x()==x);
  tick(2100,LOW,LOW);tick(2135,LOW,LOW);
  tick(2270,HIGH,HIGH);tick(2305,HIGH,HIGH); // quick chord released -> rotate
  assert(arcade_test_tetris_rotation()==1);
  tick(2400,HIGH,LOW);tick(2435,HIGH,LOW);
  tick(2500,HIGH,LOW); // B right
  int dropStart=arcade_test_tetris_piece_y();
  tick(2790,HIGH,LOW); // B soft-drop after 350 ms
  assert(arcade_test_tetris_piece_y()>dropStart);
  tick(2810,HIGH,HIGH);tick(2845,HIGH,HIGH);
  tick(3000,LOW,LOW);tick(3035,LOW,LOW);
  const int yBeforeChord=arcade_test_tetris_piece_y();
  tick(3535,LOW,LOW); // 500 ms hold: cannot trigger a hard drop
  assert(arcade_test_tetris_piece_y()==yBeforeChord);
  tick(4035,LOW,LOW); // 1 second both -> game menu landscape
  assert(arcade_test_menu_open()&&!arcade_test_portrait());
  assert(arcade_test_menu_cursor()==5);
  std::cout<<"PASS Tetris integration: portrait, left/right, rotate, soft drop, 1s menu, landscape restore\n";
 }else if(scenario=="shooter"){
  pressTop(1150); // Foundry -> Tetris
  pressTop(1350); // Tetris -> Shooter, second page
  assert(arcade_test_menu_cursor()==6);
  pressBottom(1550); // select/start space shooter
  assert(arcade_test_selection()==6&&!arcade_test_menu_open());
  assert(arcade_test_portrait()&&arcade_test_state()==game::State::Playing);
  assert(arcade_test_shooter_x()==67.0f&&arcade_test_shooter_lives()==3);
  pressTop(1800); // left
  assert(arcade_test_shooter_x()<67.0f);
  float x=arcade_test_shooter_x();
  pressBottom(2000); // right
  assert(arcade_test_shooter_x()>x);
  // Sustained button press causes repeated horizontal moves, not any shot trigger.
  tick(2300,LOW,HIGH);tick(2335,LOW,HIGH);
  for(int i=1;i<=12;i++)tick(2335+i*50,LOW,HIGH);
  assert(arcade_test_shooter_x()<67.0f);
  tick(3000,HIGH,HIGH);tick(3035,HIGH,HIGH);
  for(int i=1;i<=50;i++)tick(3035+i*20);
  assert(arcade_test_shooter_bullets()>0); // automatic firing
  float before=arcade_test_shooter_x();
  tick(4250,LOW,LOW);tick(4285,LOW,LOW);
  tick(4340,HIGH,HIGH);tick(4375,HIGH,HIGH); // short chord: consumed, no turn
  assert(arcade_test_shooter_x()==before);
  tick(4500,LOW,LOW);tick(4535,LOW,LOW);
  tick(5535,LOW,LOW);
  assert(arcade_test_menu_open()&&!arcade_test_portrait());
  assert(arcade_test_menu_cursor()==6);
  std::cout<<"PASS shooter integration: portrait play, landscape menu, 2-way movement, auto-fire, 1s menu\n";
 }else if(scenario=="racing"){
  pressTop(1150); // Foundry -> Tetris
  pressTop(1350); // -> Shooter
  pressTop(1550); // -> Racing, page 2
  assert(arcade_test_menu_cursor()==7);
  pressBottom(1750); // select and start racer
  assert(arcade_test_selection()==7&&!arcade_test_menu_open());
  assert(arcade_test_portrait()&&arcade_test_state()==game::State::Playing);
  assert(arcade_test_racing_lane()==1);
  pressTop(1980);assert(arcade_test_racing_lane()==0);
  pressTop(2180);assert(arcade_test_racing_lane()==0);
  pressBottom(2400);assert(arcade_test_racing_lane()==1);
  pressBottom(2600);assert(arcade_test_racing_lane()==2);
  // A short simultaneous tap has no steering effect in racing.
  tick(2850,LOW,LOW);tick(2885,LOW,LOW);
  tick(2970,HIGH,HIGH);tick(3005,HIGH,HIGH);
  assert(arcade_test_racing_lane()==2);
  // Long simultaneous hold returns to the same landscape menu.
  tick(3200,LOW,LOW);tick(3235,LOW,LOW);tick(4235,LOW,LOW);
  assert(arcade_test_menu_open()&&!arcade_test_portrait());
  assert(arcade_test_menu_cursor()==7);
  std::cout<<"PASS racing integration: portrait, left/right lane, short chord consumed, 1s menu\n";
 }else if(scenario=="menu_render"){
  // Render both pages; Foundry is the final entry on the first page.
  assert(game::MenuLayout::pageFor(arcade_test_menu_cursor())==0);
  pressTop(1200); // Foundry -> Tetris, page 2 (boundary at item 6)
  assert(arcade_test_menu_cursor()==5);
  pressTop(1400); // -> Shooter, page 2
  assert(arcade_test_menu_cursor()==6);
  for(unsigned i=0;i<7;i++)pressTop(1600+i*200);
  assert(arcade_test_menu_cursor()==4);
  std::cout<<"PASS renderer/menu: nine selections, five/four rows, wrapping to Foundry\n";
 }else if(scenario=="bluetooth"){
  for(int i=0;i<4;++i)pressTop(1150+i*200);
  assert(arcade_test_menu_cursor()==8);
  pressBottom(2000);
  assert(arcade_test_bluetooth_settings()&&!arcade_test_portrait());
  assert(arcade_test_selection()==4&&arcade_test_bluetooth_cursor()==0);
  const uint8_t volume=arcade_test_bluetooth_volume();
  pressTop(2250); // volume when no devices are discovered
  assert(arcade_test_bluetooth_cursor()==1);
  pressBottom(2450);
  assert(arcade_test_bluetooth_volume()==uint8_t((volume+10)%110));
  pressTop(2650); // back
  pressBottom(2850);
  assert(!arcade_test_bluetooth_settings()&&arcade_test_menu_open());
  assert(arcade_test_menu_cursor()==8&&arcade_test_selection()==4);
  std::cout<<"PASS Bluetooth settings: navigation, volume and return without changing game\n";
 }else return 2;
 return 0;
}
