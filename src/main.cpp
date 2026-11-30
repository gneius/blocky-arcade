#include <Arduino.h>
#include <Preferences.h>
#include <TFT_eSPI.h>
#include <esp_sleep.h>
#include <driver/rtc_io.h>
#include "BirdGame.h"
#include "DinoGame.h"
#include "StackGame.h"
#include "TetrisGame.h"
#include "ShooterGame.h"
#include "RacingGame.h"
#include "Renderer.h"
#include "Input.h"
#include "Config.h"
#include "ArcadeSelection.h"
#include "ArcadeControls.h"
#include "BatteryMonitor.h"
#include "IdlePower.h"
#include "BluetoothAudio.h"

using namespace game;
static TFT_eSPI display;
static TFT_eSprite framebuffer(&display);
static Renderer renderer(framebuffer);
static BirdGame bird;
static DinoGame dino;
static StackGame tower;
static TetrisGame tetris;
static ShooterGame shooter;
static RacingGame racer;
static bool screenPortrait=false;
static Button topButton;
static Button bottomButton;
static Preferences nvs;
static battery::Monitor batteryMonitor;
static power::IdlePower idle(cfg::ScreensaverAfterMs,cfg::DeepSleepAfterMs);
static bool nvsAvailable=false;
static uint8_t selection=4; // Default starting game: Tower Stack / Foundry.
static uint8_t menuCursor=4; // Menu highlight never changes the active game.
static control::ArcadeControls controls;
static audio::BluetoothAudio bluetooth;
static bool bluetoothSettings=false;
static bool settingsWaitRelease=false;
static unsigned settingsCursor=0;
static constexpr unsigned MaxVisibleDevices=12;
static audio::Device settingsDevices[MaxVisibleDevices];
static unsigned settingsDeviceCount=0;
static bool settingsScanActive=false;
static uint32_t guardUntil=0;
static uint32_t lastTick=0,lastFrame=0,reportedAt=0;
static uint32_t frames=0;
static float accumulator=0;

// RTC fast-memory survives deep sleep but not a normal cold reboot.
// Never write NVS for the current selection on every button press.
RTC_DATA_ATTR static uint32_t lastWorldMagic = 0;
RTC_DATA_ATTR static uint8_t lastWorldSelected = 0;
static constexpr uint32_t kWorldMagic = 0x4F534352; // "OSCR"

static GameId currentGame(){return Worlds[selection].game;}
static const char* currentTitle(){
 switch(currentGame()){
  case GameId::Bird:return bird.level().title;
  case GameId::Dino:return dino.level().title;
  case GameId::Stack:return tower.level().title;
  case GameId::Tetris:return "CLASSIC TETRIS";
  case GameId::Shooter:return "SPACE SHOOTER";
  case GameId::Racing:return "TRAFFIC RACER";
 }
 return "TRAFFIC RACER";
}
static uint32_t currentScore(){
 switch(currentGame()){
  case GameId::Bird:return bird.score;
  case GameId::Dino:return dino.score;
  case GameId::Stack:return tower.score;
  case GameId::Tetris:return tetris.score;
  case GameId::Shooter:return shooter.score;
  case GameId::Racing:return racer.score;
 }
 return racer.score;
}
static State currentState(){
 switch(currentGame()){
  case GameId::Bird:return bird.state;
  case GameId::Dino:return dino.state;
  case GameId::Stack:return tower.state;
  case GameId::Tetris:return tetris.state;
  case GameId::Shooter:return shooter.state;
  case GameId::Racing:return racer.state;
 }
 return racer.state;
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
  case GameId::Stack: tower.biome=0;tower.ready();break;
  case GameId::Tetris: tetris.ready();break;
  case GameId::Shooter: shooter.ready();break;
  case GameId::Racing: racer.ready();break;
 }
}
static void primary(){
 switch(currentGame()){
  case GameId::Bird:
   if(bird.state==State::Ready||bird.state==State::GameOver)bird.start();
   else if(bird.state==State::Playing)bird.flap();
   break;
  case GameId::Dino:
   if(dino.state==State::Ready||dino.state==State::GameOver)dino.start();
   else if(dino.state==State::Playing)dino.jump();
   break;
  case GameId::Stack:
   if(tower.state==State::Ready||tower.state==State::GameOver)tower.start();
   else if(tower.state==State::Playing)tower.drop();
   break;
  case GameId::Tetris:
   if(tetris.state==State::Ready||tetris.state==State::GameOver)tetris.start();
   break;
  case GameId::Shooter:
   if(shooter.state==State::Ready||shooter.state==State::GameOver)shooter.start();
   break;
  case GameId::Racing:
   if(racer.state==State::Ready||racer.state==State::GameOver)racer.start();
   break;
 }
}
static void tetrisMove(control::Event e){
 if(tetris.state!=State::Playing){
  if(e==control::Event::Left||e==control::Event::Right)tetris.start();
  return;
 }
 switch(e){
  case control::Event::Left: tetris.left();break;
  case control::Event::Right: tetris.right();break;
  case control::Event::Rotate: tetris.rotate();break;
  case control::Event::SoftDrop: tetris.softDrop();break;
  default:break;
 }
}
static void shooterMove(control::Event e){
 if(shooter.state!=State::Playing){
  if(e==control::Event::Left||e==control::Event::Right)shooter.start();
  return;
 }
 if(e==control::Event::Left)shooter.move(-1);
 if(e==control::Event::Right)shooter.move(1);
}
static void racingMove(control::Event e){
 if(racer.state!=State::Playing){
  if(e==control::Event::Left||e==control::Event::Right)racer.start();
  return;
 }
 if(e==control::Event::Left)racer.steer(-1);
 if(e==control::Event::Right)racer.steer(1);
}
static void step(float dt){
 switch(currentGame()){
  case GameId::Bird:bird.update(dt);break;
  case GameId::Dino:dino.update(dt);break;
  case GameId::Stack:tower.update(dt);break;
  case GameId::Tetris:tetris.update(dt);break;
  case GameId::Shooter:shooter.update(dt);break;
  case GameId::Racing:racer.update(dt);break;
 }
}
// Reuse one framebuffer. Tetris, Shooter and Racing use portrait 135x240;
// the other games and selection menu remain landscape 240x135.
static void setOrientation(bool portrait){
 if(screenPortrait==portrait)return;
 framebuffer.deleteSprite();
 display.setRotation(portrait?cfg::TetrisRotation:cfg::Rotation);
 const int w=portrait?cfg::PortraitW:cfg::W;
 const int h=portrait?cfg::PortraitH:cfg::H;
 if(display.width()!=w||display.height()!=h)fail("Wrong LCD rotation dimensions");
 framebuffer.setColorDepth(16);
 if(!framebuffer.createSprite(w,h)){
  Serial.println("16-bit framebuffer allocation failed, trying 8-bit");
  framebuffer.setColorDepth(8);
  if(!framebuffer.createSprite(w,h))fail("Rotation framebuffer failure");
 }
 screenPortrait=portrait;
}
static void refreshBluetoothDevices(){
 settingsDeviceCount=0;
 const unsigned count=bluetooth.deviceCount();
 for(unsigned i=0;i<count && settingsDeviceCount<MaxVisibleDevices;++i){
  if(bluetooth.device(i,settingsDevices[settingsDeviceCount]))++settingsDeviceCount;
 }
}
static void drawFrame(){
 const GameId game=currentGame();
 setOrientation(!bluetoothSettings&&!controls.menuOpen()&&(game==GameId::Tetris||game==GameId::Shooter||game==GameId::Racing));
 renderer.setBattery(batteryMonitor.status());
 if(bluetoothSettings){
  const char* names[MaxVisibleDevices];
  for(unsigned i=0;i<settingsDeviceCount;++i)names[i]=settingsDevices[i].name;
  renderer.bluetoothSettings(settingsCursor,bluetooth.scanning(),bluetooth.scanFailed(),
                             bluetooth.connected(),bluetooth.volume(),names,settingsDeviceCount);
  framebuffer.pushSprite(0,0);
  return;
 }
 if(controls.menuOpen()){renderer.selectionMenu(menuCursor);framebuffer.pushSprite(0,0);return;}
 switch(game){
  case GameId::Bird:renderer.bird(bird);break;
  case GameId::Dino:renderer.dino(dino);break;
  case GameId::Stack:renderer.stack(tower);break;
  case GameId::Tetris:renderer.tetris(tetris);break;
  case GameId::Shooter:renderer.shooter(shooter);break;
  case GameId::Racing:renderer.racing(racer);break;
 }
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
  if(nvsAvailable)nvs.putUInt("t0",value);
  Serial.printf("Stack best: %lu\n",static_cast<unsigned long>(value));
 }
 if(tetris.takeRecord(value)){
  if(nvsAvailable)nvs.putUInt("tet",value);
  Serial.printf("Tetris best: %lu\n",static_cast<unsigned long>(value));
 }
 if(shooter.takeRecord(value)){
  if(nvsAvailable)nvs.putUInt("sh0",value);
  Serial.printf("Shooter best: %lu\n",static_cast<unsigned long>(value));
 }
 if(racer.takeRecord(value)){
  if(nvsAvailable)nvs.putUInt("rc0",value);
  Serial.printf("Racing best: %lu\n",static_cast<unsigned long>(value));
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
  tower.best[0]=nvs.getUInt("t0",0);
  tetris.best=nvs.getUInt("tet",0);
  shooter.best=nvs.getUInt("sh0",0);
  racer.best=nvs.getUInt("rc0",0);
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
 bluetooth.begin();
 tetris.seed(micros()^0xA463C9EDu);
 shooter.seed(micros()^0x5389182Bu);
 racer.seed(micros()^0x9C8D217Bu);
 bird.ready();dino.ready();tower.ready();tetris.ready();shooter.ready();racer.ready();readySelection();
 // Cold boot opens the eight-item menu with Foundry highlighted. Deep-sleep
 // wake restores the previously selected game to its READY screen instead.
 menuCursor=selection;
 controls.begin(!wokeFromTop,wokeFromTop);
 batteryMonitor.update(millis());
 drawFrame();
 Serial.printf("BLOCKY ARCADE v6.10 6 games / 8 options + five-row menu + universal idle sleep, %dx%d rotation=%u\n",
               display.width(),display.height(),unsigned(cfg::Rotation));
 Serial.printf("UPPER MENU NEXT/WAKE=GPIO%d; LOWER ACTION/MENU SELECT=GPIO%d (active LOW)\n",cfg::PinUpper,cfg::PinLower);
 Serial.println("Bird/Dino/Tower use bottom action; Tetris/Shooter/Racing use both buttons; hold both 1 second for menu.");
 Serial.println("1 Meadow, 2 Nether, 3 Badlands, 4 Moonbase, 5 Foundry, 6 Tetris, 7 Space Shooter, 8 Traffic Racer");
 Serial.println("TETRIS (portrait): top=left, bottom=right, short both=rotate, hold both 1s=menu");
 Serial.println("SHOOTER (portrait): top=left, bottom=right (hold to move); automatic firing");
 Serial.println("RACING (portrait): top=left lane, bottom=right lane; car drives automatically");
 Serial.println("No button activity for 30s -> Oscar (including active games); 60s -> deep sleep.");
 if(wokeFromTop)Serial.printf("Woke from deep sleep: restored world %u\n",unsigned(selection+1));
 const uint32_t now=millis();
 idle.begin(now);
 guardUntil=now+cfg::InputGuardMs;
 lastTick=micros();lastFrame=now;reportedAt=now;
}
void loop(){
 const uint32_t now=millis();
 bluetooth.update();
 topButton.poll(digitalRead(cfg::PinUpper)==LOW,now,cfg::DebounceMs);
 bottomButton.poll(digitalRead(cfg::PinLower)==LOW,now,cfg::DebounceMs);
 const bool upperEdge=topButton.press();
 const bool lowerEdge=bottomButton.press();
 const bool upperDown=topButton.down();
 const bool lowerDown=bottomButton.down();
 const bool showingSaver=idle.phase()==power::Phase::Screensaver;

 // The first button press in the screensaver dismisses it, not the game/menu.
 // A held button remains physical activity (e.g. steering); gameplay progress
 // by itself cannot reset the timer. The screensaver pauses game simulation.
 if(upperEdge||lowerEdge||upperDown||lowerDown)idle.activity(now);
 if(bluetoothSettings && settingsScanActive && !bluetooth.scanning()){
  const unsigned oldCount=settingsDeviceCount;
  refreshBluetoothDevices();
  if(settingsCursor>oldCount)settingsCursor+=settingsDeviceCount-oldCount;
  settingsScanActive=false;
 }
 if(showingSaver&&(upperEdge||lowerEdge)){
  if(bluetoothSettings)settingsWaitRelease=true;
  else controls.consumeUntilReleased();
  drawFrame();
 }else if(bluetoothSettings){
  if(settingsWaitRelease){
   if(!upperDown&&!lowerDown)settingsWaitRelease=false;
  }else if(upperEdge&&!lowerDown){
   settingsCursor=(settingsCursor+1)%(settingsDeviceCount+3);
   drawFrame();
  }else if(lowerEdge&&!upperDown){
   if(settingsCursor==0){
    if(!bluetooth.scanning()){
     bluetooth.scan();
     settingsScanActive=bluetooth.scanning();
     settingsDeviceCount=0;
    }
   }else if(settingsCursor<=settingsDeviceCount){
    bluetooth.connect(settingsCursor-1);
   }else if(settingsCursor==settingsDeviceCount+1){
    bluetooth.setVolume(uint8_t((bluetooth.volume()+10)%110));
    bluetooth.play(660,100);
   }else{
    bluetoothSettings=false;
    controls.begin(true,true);
    menuCursor=WorldCount;
   }
   settingsWaitRelease=true;
   drawFrame();
  }
 }else{
  const GameId game=currentGame();
  const control::Event event=controls.update(now,upperEdge,lowerEdge,upperDown,lowerDown,game==GameId::Tetris,game==GameId::Shooter,game==GameId::Racing);
  switch(event){
   case control::Event::OpenMenu:
    menuCursor=selection; // highlight currently active game, not a separate hidden world
    Serial.printf("Game menu opened: option %u\n",unsigned(menuCursor+1));
    drawFrame();
    break;
   case control::Event::Next:
    menuCursor=uint8_t((menuCursor+1)%(WorldCount+1));
    Serial.printf("Menu highlight %u/%u\n",unsigned(menuCursor+1),unsigned(WorldCount+1));
    drawFrame();
    break;
   case control::Event::Select:
    if(menuCursor==WorldCount){
     bluetoothSettings=true;
     settingsWaitRelease=true;
     settingsCursor=0;
     settingsScanActive=bluetooth.scanning();
     if(settingsScanActive)settingsDeviceCount=0;
     else refreshBluetoothDevices();
     drawFrame();
     break;
    }
    selection=menuCursor;
    readySelection();
    primary(); // bottom confirmation selects AND starts the game
    guardUntil=now+cfg::InputGuardMs;
    Serial.printf("Started %u/%u: %s\n",unsigned(selection+1),unsigned(WorldCount),currentTitle());
    drawFrame();
    break;
   case control::Event::Action:
    if(int32_t(now-guardUntil)>=0){primary();bluetooth.play(440,65);}
    break;
   case control::Event::Left:
   case control::Event::Right:
   case control::Event::Rotate:
   case control::Event::SoftDrop:
    if(int32_t(now-guardUntil)>=0){
     if(game==GameId::Tetris)tetrisMove(event);
     else if(game==GameId::Shooter)shooterMove(event);
     else if(game==GameId::Racing)racingMove(event);
     bluetooth.play(event==control::Event::Rotate?660:440,45);
    }
    break;
   case control::Event::None:break;
  }
#ifdef ARCADE_DIAGNOSTIC
  if(upperEdge)Serial.printf("UPPER GPIO%d pressed\n",cfg::PinUpper);
  if(lowerEdge)Serial.printf("LOWER GPIO%d pressed\n",cfg::PinLower);
#endif
 }

 // Inactivity is based solely on physical button input, independent of game
 // state: automatic firing, gravity, traffic and animation are NOT activity.
 const power::Phase phase=idle.update(now);
 if(phase==power::Phase::DeepSleepDue&&cfg::DeepSleepEnabled){
  enterDeepSleep();
 }
 if(phase!=power::Phase::Awake){
  if(phase==power::Phase::Screensaver||!cfg::DeepSleepEnabled){
   if(uint32_t(now-lastFrame)>=cfg::ScreensaverFrameMs){
    lastFrame=now;
    renderer.screensaver(idle.idleMs(now)-cfg::ScreensaverAfterMs,screenPortrait);
    framebuffer.pushSprite(0,0);
   }
  }
  lastTick=micros();accumulator=0.0f;
  delay(8);
  return;
 }

 batteryMonitor.update(now);
 if(bluetoothSettings||controls.gameplayPaused()){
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
 const uint32_t previousScore=currentScore();
 const State previousState=currentState();
 const uint32_t previousPassed=racer.passed;
 while(accumulator>=cfg::Step&&updates<6){
  step(cfg::Step);accumulator-=cfg::Step;++updates;
 }
 if(updates==6)accumulator=0;
 if(previousState==State::Playing && currentState()==State::GameOver)bluetooth.play(180,220);
 else if(currentGame()==GameId::Racing ? racer.passed>previousPassed : currentScore()>previousScore)
  bluetooth.play(880,90);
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
extern "C" bool arcade_test_bluetooth_settings(){return bluetoothSettings;}
extern "C" unsigned arcade_test_bluetooth_cursor(){return settingsCursor;}
extern "C" uint8_t arcade_test_bluetooth_volume(){return bluetooth.volume();}
extern "C" uint32_t arcade_test_score(){return currentScore();}
extern "C" bool arcade_test_chord_active(){return controls.chordInProgress();}
extern "C" bool arcade_test_portrait(){return screenPortrait;}
extern "C" int arcade_test_tetris_piece_x(){return tetris.falling.x;}
extern "C" int arcade_test_tetris_piece_y(){return tetris.falling.y;}
extern "C" int arcade_test_tetris_rotation(){return tetris.falling.rotation;}
extern "C" uint32_t arcade_test_tetris_best(){return tetris.best;}
extern "C" float arcade_test_shooter_x(){return shooter.playerX;}
extern "C" int arcade_test_shooter_lives(){return shooter.lives;}
extern "C" int arcade_test_shooter_bullets(){int n=0;for(const auto& s:shooter.playerShots)if(s.active)++n;return n;}
extern "C" int arcade_test_racing_lane(){return racer.lane;}
extern "C" int arcade_test_racing_traffic(){int n=0;for(const auto& c:racer.cars)if(c.active)++n;return n;}
#endif
