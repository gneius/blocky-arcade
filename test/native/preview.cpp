// Offline visual regression fixtures call the actual ESP32 renderer with a
// pixel framebuffer stub. These are NOT photographs from physical hardware.
#include "Renderer.h"
#include "BatteryGauge.h"
#include <iostream>
#include <string>
using namespace game;
int main(int argc,char* argv[]){
 if(argc!=2)return 1;
 TFT_eSPI lcd;
 TFT_eSprite frame(&lcd);
 frame.createSprite(240,135);
 Renderer draw(frame);
 battery::Gauge gauge;
 gauge.accept(3790);
 draw.setBattery(gauge.status());
 const std::string out=argv[1];
 for(int i=0;i<2;i++){
  BirdGame b;b.biome=i;b.start();b.scroll=47;b.elapsed=1.2f;
  b.best[i]=i*17+23;b.score=4+i;
  b.birdY=67;b.pipes[0]={142,73,true,false,b.currentOpening()};
  b.pipes[1]={238,71,true,false,b.currentOpening()};
  draw.bird(b);frame.save(out+"/world_"+std::to_string(i+1));
  if(i==0){b.ready();draw.bird(b);frame.save(out+"/bird_ready");}
 }
 for(int i=0;i<2;i++){
  DinoGame d;d.biome=i;d.start();d.scroll=76;d.elapsed=2.1f;
  d.best[i]=i*11+9;d.score=i+6;d.feet=102;
  d.rocks[0]={138,i==0?16:20,i==0?17:20,true,false};
  d.rocks[1]={242,i==0?16:19,i==0?17:20,true,false};
  if(i==1){
   d.threat.type=ThreatType::Alien;
   d.threat.stage=ThreatStage::Warning;
   d.threat.startX=218;d.threat.startY=32;d.threat.endX=71;d.threat.endY=117;
  }else{
   d.threat.type=ThreatType::Meteor;
   d.threat.stage=ThreatStage::Flying;
   d.threat.startX=224;d.threat.startY=21;d.threat.endX=113;d.threat.endY=117;
   d.threat.progress=.29f;
   DinoGame::shotPosition(d.threat,d.threat.progress,d.threat.x,d.threat.y);
  }
  draw.dino(d);frame.save(out+"/world_"+std::to_string(i+3));
 }
 {
  StackGame s;s.biome=0;s.start();s.best[0]=12;
  for(int n=0;n<5;n++){s.moving.x=79;s.drop();}
  s.moving.x=119;s.elapsed=1.8f;
  draw.stack(s);frame.save(out+"/world_5");
  s.ready();draw.stack(s);frame.save(out+"/stack_ready");
 }
 {
  // Tetris and Racing are displayed portrait, with both physical buttons
  // below the LCD when the user turns the board.
  frame.deleteSprite();frame.createSprite(135,240);
  TetrisGame t;t.seed(123);t.start();t.best=1300;t.score=420;t.lines=4;
  for(int x=0;x<10;x++){if(x%3!=1)t.cells[19][x]=uint8_t(x%7+1);}
  for(int x=1;x<9;x+=3)t.cells[18][x]=uint8_t(x%7+1);
  draw.tetris(t);frame.save(out+"/world_6");
  t.ready();draw.tetris(t);frame.save(out+"/tetris_ready");
  RacingGame r;r.seed(123);r.start();r.best=930;r.score=310;r.travel=155;
  r.cars[0]={56.0f,0,1,true};
  r.cars[1]={115.0f,2,4,true};
  r.cars[2]={-8.0f,1,0,true};
  draw.racing(r);frame.save(out+"/world_8");
  r.ready();draw.racing(r);frame.save(out+"/racing_ready");
  draw.screensaver(3500,true);frame.save(out+"/oscar_portrait");
 }
 frame.deleteSprite();frame.createSprite(240,135);
 {
  ShooterGame s;s.seed(1337);s.start();s.best=650;s.score=220;s.wave=3;s.elapsed=2.0f;
  for(int row=0;row<ShooterGame::EnemyRows;row++)for(int col=0;col<ShooterGame::EnemyCols;col++)
   if((row+col)%4==0)s.enemies[row][col]=false;
  s.playerShots[0]={120.0f,70.0f,true};
  s.enemyShots[0]={149.0f,94.0f,true};
  draw.shooter(s);frame.save(out+"/world_7");
  s.ready();draw.shooter(s);frame.save(out+"/shooter_ready");
 }
 draw.selectionMenu(0);frame.save(out+"/menu_page_1_bird");
 draw.selectionMenu(4);frame.save(out+"/menu_page_1_foundry");
 draw.selectionMenu(5);frame.save(out+"/menu_page_2_tetris");
 
 draw.screensaver(3500);frame.save(out+"/oscar_landscape");
 std::cout<<"Rendered 8 ESP32 worlds (6 landscape/2 portrait), 2 menu pages (5+3 rows), 2 Oscar orientations\n";
}
