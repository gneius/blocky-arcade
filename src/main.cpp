#include <Arduino.h>
#include <Preferences.h>
#include <TFT_eSPI.h>
#include <esp_sleep.h>
#include <driver/rtc_io.h>
#include "BirdGame.h"
#include "DinoGame.h"
#include "StackGame.h"
#include "Renderer.h"
#include "Input.h"
#include "Config.h"
#include "ArcadeSelection.h"
#include "ArcadeControls.h"
#include "BatteryMonitor.h"
#include "IdlePower.h"

using namespace game;
static TFT_eSPI display;
static TFT_eSprite framebuffer(&display);
static Renderer renderer(framebuffer);
static BirdGame bird;
static DinoGame dino;
static StackGame tower;
static Button topButton;
static Button bottomButton;
static Preferences nvs;
static battery::Monitor batteryMonitor;
static power::IdlePower idle(cfg::ScreensaverAfterMs,cfg::DeepSleepAfterMs);
static bool nvsAvailable=false;
static uint8_t selection=4; // Default starting game: Tower Stack / Foundry.
static uint8_t menuCursor=4; // Menu highlight never changes the active game.
static control::ArcadeControls controls;
static uint32_t guardUntil=0;
static uint32_t lastTick=0,lastFrame=0,reportedAt=0;
static uint32_t frames=0;
static float accumulator=0;

// RTC fast-memory survives deep sleep but not a normal cold reboot.
// Never write NVS for the current selection on every button press.
RTC_DATA_ATTR static uint32_t lastWorldMagic = 0;
RTC_DATA_ATTR static uint8_t lastWorldSelected = 0;
static constexpr uint32_t kWorldMagic = 0x4F534352; // "OSCR"

static const char* currentTitle(){
 if(selection<2)return bird.level().title;
 if(selection<4)return dino.level().title;
 return tower.level().title;
}
static uint32_t currentScore(){
 if(selection<2)return bird.score;
 if(selection<4)return dino.score;
 return tower.score;
}
static State currentState(){
 if(selection<2)return bird.state;
 if(selection<4)return dino.state;
 return tower.state;
}
static bool canIdle(){
 if(controls.menuOpen()) return true;
 const State s=currentState();
 return s==State::Ready || s==State::GameOver;
}
static void fail(const char* text){
 Serial.print("FATAL: ");Serial.println(text);
 display.fillScreen(TFT_BLACK);
 display.setTextColor(TFT_RED,TFT_BLACK);
 display.drawCentreString("BLOCKY ARCADE",120,39,2);
 display.setTextColor(TFT_WHITE,TFT_BLACK);
 display.drawCentreString(text,120,67,1);
 for(;;)delay(1000);
}
static void readySelection(){
 const WorldOption option=Worlds[selection];
 switch(option.game){
  case GameId::Bird: bird.biome=option.biome;bird.ready();break;
  case GameId::Dino: dino.biome=option.biome;dino.ready();break;
  case GameId::Stack: tower.biome=option.biome;tower.ready();break;
 }
}
static void primary(){
 if(selection<2){
  if(bird.state==State::Ready||bird.state==State::GameOver)bird.start();
  else if(bird.state==State::Playing)bird.flap();
 }else if(selection<4){
  if(dino.state==State::Ready||dino.state==State::GameOver)dino.start();
  else if(dino.state==State::Playing)dino.jump();
 }else{
  if(tower.state==State::Ready||tower.state==State::GameOver)tower.start();
  else if(tower.state==State::Playing)tower.drop();
 }
}
static void step(float dt){
 if(selection<2)bird.update(dt);
 else if(selection<4)dino.update(dt);
 else tower.update(dt);
}
static void drawFrame(){
 renderer.setBattery(batteryMonitor.status());
 if(controls.menuOpen()){renderer.selectionMenu(menuCursor);framebuffer.pushSprite(0,0);return;}
 if(selection<2)renderer.bird(bird);
 else if(selection<4)renderer.dino(dino);
 else renderer.stack(tower);
 framebuffer.pushSprite(0,0);
}
static void saveRecords(){
 uint8_t biome=0;uint32_t value=0;
 if(bird.takeRecord(biome,value)){
  if(nvsAvailable){char key[5];snprintf(key,sizeof(key),"b%u",unsigned(biome));nvs.putUInt(key,value);}
  Serial.printf("Bird %u best: %lu\n",unsigned(biome),static_cast<unsigned long>(value));
 }
 if(dino.takeRecord(biome,value)){
  // Preserve earlier v4 high scores: Moonbase is stored as d2.
  if(nvsAvailable)nvs.putUInt(biome==0?"d0":"d2",value);
  Serial.printf("Dino %u best: %lu\n",unsigned(biome),static_cast<unsigned long>(value));
 }
 if(tower.takeRecord(biome,value)){
  if(nvsAvailable){char key[5];snprintf(key,sizeof(key),"t%u",unsigned(biome));nvs.putUInt(key,value);}
  Serial.printf("Stack %u best: %lu\n",unsigned(biome),static_cast<unsigned long>(value));
 }
}
static void enterDeepSleep(){
 if(!cfg::DeepSleepEnabled)return;
 // GPIO0 is an RTC IO and the original T-Display's upper/BOOT button.
 // Requiring it released before sleep prevents immediate self-wakeup.
 if(digitalRead(cfg::PinUpper)==LOW)return;
 saveRecords();
 // Configure EXT0 while the display is still available for errors.
 const gpio_num_t wakePin=static_cast<gpio_num_t>(cfg::PinUpper);
 esp_err_t err=esp_sleep_enable_ext0_wakeup(wakePin,0);
 if(err!=ESP_OK){
  Serial.printf("Cannot enable upper-button deep-sleep wake: %d\n",int(err));
  return;
 }
 lastWorldMagic=kWorldMagic;
 lastWorldSelected=selection;
 Serial.printf("Deep sleep: upper GPIO%d LOW wakes, selection=%u\n",
               cfg::PinUpper,unsigned(selection+1));
 Serial.flush();
 // Display OFF and SLEEP IN commands: ST7789 DCS 0x28 / 0x10.
 display.writecommand(0x28);
 delay(15);
 display.writecommand(0x10);
 digitalWrite(cfg::PinBL,LOW);
 if(cfg::BatterySenseEnabled)digitalWrite(cfg::PinBatteryEnable,LOW);
 if(cfg::PinUpper==0){
  // Keep wake input HIGH while idle. GPIO35, if substituted, needs board pull-up.
  rtc_gpio_pullup_en(GPIO_NUM_0);
  rtc_gpio_pulldown_dis(GPIO_NUM_0);
 }
 esp_deep_sleep_start(); // returns only if ESP-IDF fails to enter sleep
}
void setup(){
 Serial.begin(115200);delay(30);
 const bool wokeFromTop = esp_sleep_get_wakeup_cause()==ESP_SLEEP_WAKEUP_EXT0;
 if(wokeFromTop){
  // RTC mode can persist after wake; restore the normal GPIO controller.
  rtc_gpio_deinit(static_cast<gpio_num_t>(cfg::PinUpper));
  if(lastWorldMagic==kWorldMagic && lastWorldSelected<WorldCount)
   selection=lastWorldSelected;
 }
 batteryMonitor.begin();
 pinMode(cfg::PinUpper,cfg::PinUpper==0?INPUT_PULLUP:INPUT);
 pinMode(cfg::PinLower,cfg::PinLower==0?INPUT_PULLUP:INPUT);
 topButton.begin(digitalRead(cfg::PinUpper)==LOW,millis());
 bottomButton.begin(digitalRead(cfg::PinLower)==LOW,millis());
 pinMode(cfg::PinBL,OUTPUT);digitalWrite(cfg::PinBL,LOW);
 display.init();
 display.setRotation(cfg::Rotation); // User-confirmed 180-degree rotation correction.
 display.invertDisplay(true);
 display.fillScreen(TFT_BLACK);
 digitalWrite(cfg::PinBL,HIGH);
 if(display.width()!=cfg::W||display.height()!=cfg::H)fail("Expected 240 x 135 display");
 framebuffer.setColorDepth(16);
 if(!framebuffer.createSprite(cfg::W,cfg::H)){
  Serial.println("16-bit sprite unavailable; trying 8-bit buffer");
  framebuffer.setColorDepth(8);
  if(!framebuffer.createSprite(cfg::W,cfg::H))fail("Framebuffer allocation failed");
 }
 nvsAvailable=nvs.begin("blockyarcade",false);
 if(nvsAvailable){
  bird.best[0]=nvs.getUInt("b0",0);bird.best[1]=nvs.getUInt("b1",0);
  dino.best[0]=nvs.getUInt("d0",0);dino.best[1]=nvs.getUInt("d2",0);
  tower.best[0]=nvs.getUInt("t0",0);tower.best[1]=nvs.getUInt("t1",0);
 }else Serial.println("Warning: NVS high scores unavailable");
 if(nvsAvailable){
  Preferences legacy;
  if(legacy.begin("blocky-bird",true)){
   for(unsigned i=0;i<2;i++){
    char key[8],newKey[5];
    snprintf(key,sizeof(key),"best%u",i);
    snprintf(newKey,sizeof(newKey),"b%u",i);
    uint32_t old=legacy.getUInt(key,0);
    if(old>bird.best[i]){bird.best[i]=old;nvs.putUInt(newKey,old);}
   }
   legacy.end();
  }
 }
 bird.ready();dino.ready();tower.ready();readySelection();
 // Cold boot opens the six-item menu with Foundry highlighted. Deep-sleep
 // wake restores the previously selected game to its READY screen instead.
 menuCursor=selection;
 controls.begin(!wokeFromTop,wokeFromTop);
 batteryMonitor.update(millis());
 drawFrame();
 Serial.printf("BLOCKY ARCADE v6.4 3 games / 6 worlds + menu, %dx%d rotation=%u\n",
               display.width(),display.height(),unsigned(cfg::Rotation));
 Serial.printf("UPPER MENU NEXT/WAKE=GPIO%d; LOWER ACTION/MENU SELECT=GPIO%d (active LOW)\n",cfg::PinUpper,cfg::PinLower);
 Serial.println("During play upper is no-op; hold both 1 second to open menu.");
 Serial.println("1 Meadow, 2 Nether, 3 Badlands, 4 Moonbase, 5 Violet Foundry, 6 Solar Temple");
 Serial.println("Idle 30s -> Oscar saver; idle 60s -> deep sleep; active gameplay stays awake.");
 if(wokeFromTop)Serial.printf("Woke from deep sleep: restored world %u\n",unsigned(selection+1));
 const uint32_t now=millis();
 idle.begin(now);
 guardUntil=now+cfg::InputGuardMs;
 lastTick=micros();lastFrame=now;reportedAt=now;
}
void loop(){
 const uint32_t now=millis();
 topButton.poll(digitalRead(cfg::PinUpper)==LOW,now,cfg::DebounceMs);
 bottomButton.poll(digitalRead(cfg::PinLower)==LOW,now,cfg::DebounceMs);
 const bool upperEdge=topButton.press();
 const bool lowerEdge=bottomButton.press();
 const bool upperDown=topButton.down();
 const bool lowerDown=bottomButton.down();
 const bool showingSaver=idle.phase()==power::Phase::Screensaver;

 // The first button press in the screensaver dismisses it, not the game/menu.
 // Keeping either button down counts as activity and prevents sleeping mid-chord.
 if(upperEdge||lowerEdge||upperDown||lowerDown)idle.activity(now);
 if(showingSaver&&(upperEdge||lowerEdge)){
  controls.consumeUntilReleased();
  drawFrame();
 }else{
  const control::Event event=controls.update(now,upperEdge,lowerEdge,upperDown,lowerDown);
  switch(event){
   case control::Event::OpenMenu:
    menuCursor=selection; // highlight currently active game, not a separate hidden world
    Serial.printf("Game menu opened: option %u\n",unsigned(menuCursor+1));
    drawFrame();
    break;
   case control::Event::Next:
    menuCursor=nextWorld(menuCursor);
    Serial.printf("Menu highlight %u/%u\n",unsigned(menuCursor+1),unsigned(WorldCount));
    drawFrame();
    break;
   case control::Event::Select:
    selection=menuCursor;
    readySelection();
    primary(); // bottom confirmation selects AND starts the game
    guardUntil=now+cfg::InputGuardMs;
    Serial.printf("Started %u/%u: %s\n",unsigned(selection+1),unsigned(WorldCount),currentTitle());
    drawFrame();
    break;
   case control::Event::Action:
    if(int32_t(now-guardUntil)>=0)primary();
    break;
   case control::Event::None:break;
  }
#ifdef ARCADE_DIAGNOSTIC
  if(upperEdge)Serial.printf("UPPER GPIO%d pressed\n",cfg::PinUpper);
  if(lowerEdge)Serial.printf("LOWER GPIO%d pressed\n",cfg::PinLower);
#endif
 }

 const power::Phase phase=idle.update(now,canIdle());
 if(phase==power::Phase::DeepSleepDue&&cfg::DeepSleepEnabled){
  enterDeepSleep();
 }
 if(phase!=power::Phase::Awake){
  if(phase==power::Phase::Screensaver||!cfg::DeepSleepEnabled){
   if(uint32_t(now-lastFrame)>=cfg::ScreensaverFrameMs){
    lastFrame=now;
    renderer.screensaver(idle.idleMs(now)-cfg::ScreensaverAfterMs);
    framebuffer.pushSprite(0,0);
   }
  }
  lastTick=micros();accumulator=0.0f;
  delay(8);
  return;
 }

 batteryMonitor.update(now);
 if(controls.gameplayPaused()){
  // Freeze live gameplay while the menu is open or a 1-second chord is pending.
  // Reset the time accumulator so resuming does not teleport obstacles or the bird.
  lastTick=micros();accumulator=0.0f;
  saveRecords();
  if(uint32_t(now-lastFrame)>=100){lastFrame=now;drawFrame();}
  delay(1);
  return;
 }
 const uint32_t stamp=micros();
 float delta=float(uint32_t(stamp-lastTick))*.000001f;
 lastTick=stamp;
 if(delta>.10f)delta=.10f;
 accumulator+=delta;
 unsigned updates=0;
 while(accumulator>=cfg::Step&&updates<6){
  step(cfg::Step);accumulator-=cfg::Step;++updates;
 }
 if(updates==6)accumulator=0;
 saveRecords();
 if(uint32_t(now-lastFrame)>=cfg::FrameMs){lastFrame=now;drawFrame();++frames;}
 if(uint32_t(now-reportedAt)>=5000){
  const battery::Status bs=batteryMonitor.status();
  Serial.printf("%u/%u %s FPS=%lu heap=%lu score=%lu battery=%d mV (%u%%) valid=%u\n",
   unsigned(selection+1),unsigned(WorldCount),currentTitle(),static_cast<unsigned long>(frames/5),
   static_cast<unsigned long>(ESP.getFreeHeap()),static_cast<unsigned long>(currentScore()),
   bs.millivolts,unsigned(bs.percent),unsigned(bs.available));
  frames=0;reportedAt=now;
 }
 delay(1);
}

#ifdef ARCADE_NATIVE_TEST
// Read-only assertions for host-side integration tests, not present in firmware.
extern "C" uint8_t arcade_test_selection(){return selection;}
extern "C" game::State arcade_test_state(){return currentState();}
extern "C" power::Phase arcade_test_power_phase(){return idle.phase();}
extern "C" bool arcade_test_menu_open(){return controls.menuOpen();}
extern "C" uint8_t arcade_test_menu_cursor(){return menuCursor;}
extern "C" uint32_t arcade_test_score(){return currentScore();}
extern "C" bool arcade_test_chord_active(){return controls.chordInProgress();}
#endif
