#include "Renderer.h"
#include "BatteryGauge.h"
#include <iostream>
#include <string>
using namespace game;
int main(int argc,char* argv[]){
 if(argc!=2)return 1;
 TFT_eSPI lcd;TFT_eSprite frame(&lcd);
 frame.createSprite(240,135);
 Renderer draw(frame);
 battery::Gauge gauge;
 gauge.accept(3790); // demonstrate measured-looking 56% state on every HUD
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
 for(int i=0;i<2;i++){
  StackGame s;s.biome=i;s.start();s.best[i]=i*8+12;
  for(int n=0;n<5;n++){s.moving.x=79;s.drop();}
  s.moving.x=119;s.elapsed=1.8f;
  draw.stack(s);frame.save(out+"/world_"+std::to_string(i+5));
  if(i==0){s.ready();draw.stack(s);frame.save(out+"/stack_ready");}
 }
 draw.selectionMenu(4);frame.save(out+"/game_menu_foundry");
 draw.selectionMenu(5);frame.save(out+"/game_menu_solar");
 draw.screensaver(3500);frame.save(out+"/oscar_screensaver");
 std::cout<<"Rendered six gameplay worlds, two menu states, ready screens and Oscar from the production renderer\n";
}
