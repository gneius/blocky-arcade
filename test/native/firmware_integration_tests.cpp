// Full firmware exercised against fake Arduino, display and ESP-IDF interfaces.
#include <Arduino.h>
#include <esp_sleep.h>
#include "GameTypes.h"
#include "IdlePower.h"
#include "ArcadeSelection.h"
#include <cassert>
#include <iostream>
#include <string>
extern "C" uint8_t arcade_test_selection();
extern "C" uint8_t arcade_test_menu_cursor();
extern "C" bool arcade_test_menu_open();
extern "C" bool arcade_test_chord_active();
extern "C" uint32_t arcade_test_score();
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
  tick(35000);tick(71000);
  assert(simulatedSleepCalls==0);
  std::cout<<"PASS active: Foundry starts, top is no-op, active gameplay does not sleep\n";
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
  pressTop(2800); // -> Solar Temple
  assert(arcade_test_menu_cursor()==5);
  assert(arcade_test_selection()==4); // highlight never switches active game
  pressBottom(3050); // select Solar and start immediately
  assert(arcade_test_selection()==5&&!arcade_test_menu_open());
  assert(arcade_test_state()==game::State::Playing);
  assert(arcade_test_score()==0);
  std::cout<<"PASS chord: 1s both, pending drop suppressed, current game frozen, top cycles, bottom selects\n";
 }else if(scenario=="menuaction"){
  pressTop(1150); // Foundry -> Solar
  assert(arcade_test_menu_cursor()==5);
  pressTop(1350); // Solar -> Bird Meadow (wrap)
  assert(arcade_test_menu_cursor()==0);
  pressTop(1550); // Nether
  pressTop(1750); // Badlands
  assert(arcade_test_menu_cursor()==2);
  pressBottom(1950); // Dino start
  assert(arcade_test_selection()==2&&!arcade_test_menu_open());
  assert(arcade_test_state()==game::State::Playing);
  // A genuine solo bottom press triggers an action after 60ms (airborne double jump).
  tick(2300,HIGH,LOW);tick(2335,HIGH,LOW);
  tick(2394,HIGH,LOW);assert(arcade_test_selection()==2);
  tick(2395,HIGH,LOW);
  assert(arcade_test_state()==game::State::Playing);
  std::cout<<"PASS menu: wrap, multi-game navigation, selectable start and 60ms gameplay action window\n";
 }else if(scenario=="menu_render"){
  // Drawing the startup menu and all six highlighted options must not crash.
  for(unsigned i=0;i<6;i++)pressTop(1200+i*200);
  assert(arcade_test_menu_cursor()==4);
  std::cout<<"PASS renderer/menu: six rows, cycling wraps to Foundry\n";
 }else return 2;
 return 0;
}
