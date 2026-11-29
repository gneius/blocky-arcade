#include "Renderer.h"
#include "Config.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace game {
namespace {
constexpr uint16_t rgb(unsigned long c) {
  return uint16_t((((c >> 19) & 31) << 11) | (((c >> 10) & 63) << 5) | ((c >> 3) & 31));
}
constexpr uint16_t col(unsigned long c) { return rgb(c); }
constexpr uint16_t White = col(0xF8F4DF);
constexpr uint16_t Black = col(0x101321);
constexpr uint16_t Yellow = col(0xFFE36A);
int wrap(int x, int width) { int a=x%width; return a<0?a+width:a; }
void chunky(TFT_eSprite &s,int x,int y,int w,int h,uint16_t body,uint16_t top,uint16_t shadow){
  if(w<=0||h<=0)return;
  s.fillRect(x,y,w,h,body);
  s.drawFastHLine(x,y,w,top);
  s.drawFastVLine(x,y,h,top);
  s.drawFastHLine(x,y+h-1,w,shadow);
  s.drawFastVLine(x+w-1,y,h,shadow);
}
}

void Renderer::cloud(int x,int y,uint16_t bright,uint16_t shadow){
  g.fillRect(x+5,y+6,32,5,shadow);
  g.fillRect(x+12,y,16,7,bright);
  g.fillRect(x+1,y+7,40,4,bright);
  g.fillRect(x+9,y+10,24,3,shadow);
}
void Renderer::trees(int x,int y,uint16_t leaves){
  g.fillRect(x+11,y-8,5,32,col(0x67452E));
  g.fillRect(x+12,y-7,2,28,col(0xA87648));
  g.fillRect(x+3,y-17,22,13,leaves);
  g.fillRect(x+8,y-23,14,9,leaves);
  g.fillRect(x,y-12,29,8,leaves);
  g.fillRect(x+9,y-19,8,3,col(0x7CD27A));
}

void Renderer::birdBackground(const BirdGame &b){
  int s=int(b.scroll);
  if(b.biome==0){
    g.fillSprite(col(0x68BFF5));
    g.fillRect(0,14,240,44,col(0x76C7F5));
    g.fillRect(0,58,240,66,col(0xACDFDC));
    for(int i=-1;i<5;i++)cloud(12+i*87-wrap(s/9,87),25+(i%2?12:0),col(0xFFFFFF),col(0xDAF4F8));
    for(int i=-1;i<5;i++){
      int x=14+i*95-wrap(s/7,95);
      g.fillRect(x+12,90,70,34,col(0x8EBFC0));
      g.fillRect(x+27,76,37,15,col(0xA5CECF));
      g.fillRect(x+38,65,19,12,col(0xBADCDC));
    }
    for(int i=-1;i<6;i++){
      int x=8+i*62-wrap(s/3,62);
      trees(x,105+(i%2?6:0),col(0x387D59));
      g.fillRect(x+37,119,3,4,White);
      g.fillRect(x+35,121,7,2,White);
      g.drawPixel(x+38,121,col(0xF3B34E));
    }
  }else if(b.biome==1){
    g.fillSprite(col(0x29111D));
    g.fillRect(0,14,240,38,col(0x431721));
    g.fillRect(0,52,240,51,col(0x71232C));
    g.fillRect(0,103,240,21,col(0xBA3928));
    for(int i=-1;i<6;i++){
      int x=11+i*53-wrap(s/7,53);
      g.fillRect(x,14,21,32+i%3*9,col(0x231A27));
      g.fillRect(x+4,61+i%3*12,30,64,col(0x4D2632));
      g.fillRect(x+27,48,5,75,col(0xF06928));
      g.fillRect(x+28,57,2,64,col(0xFFC150));
    }
    for(int i=0;i<21;i++){
      int x=wrap(i*61+17-s/3,240),y=20+((i*31+int(b.elapsed*17))%98);
      g.fillRect(x,y,2,2,(i%2)?col(0xF0A34D):col(0xAC3D36));
    }
  }else{
    g.fillSprite(col(0x151126));
    g.fillRect(0,14,240,31,col(0x21183B));
    g.fillRect(0,45,240,40,col(0x382450));
    g.fillRect(0,85,240,39,col(0x694278));
    for(int i=0;i<30;i++){
      int x=wrap(i*67+3-s/12,240),y=16+i*23%94;
      g.fillRect(x,y,i%8?1:2,1,(i%3)?col(0x9876BE):col(0xF2BDFF));
    }
    for(int i=-1;i<6;i++){
      int x=23+i*69-wrap(s/5,69),y=91+i%3*8;
      g.fillRect(x,y,34,6,col(0xD5D0A4));
      g.fillRect(x+4,y+6,26,7,col(0xABA58B));
      g.fillRect(x+13,y+13,9,4,col(0x777080));
      if(i%2==0){g.fillRect(x+20,y-21,5,21,col(0x28243F));g.fillRect(x+20,y-23,5,3,col(0xE497EF));}
    }
  }
}

void Renderer::birdGround(const BirdGame &b){
  int shift=wrap(int(b.scroll),14);
  uint16_t a=col(0x945A37),edge=col(0x60B54C),speck=col(0xAC7949);
  if(b.biome==1){a=col(0x401F2A);edge=col(0xEF6C27);speck=col(0xF2A64D);}
  if(b.biome==2){a=col(0x827C75);edge=col(0xD0C99F);speck=col(0xB7AFA1);}
  g.fillRect(0,124,240,11,a);
  g.fillRect(0,124,240,3,edge);
  for(int x=-14-shift;x<240;x+=14){g.fillRect(x+2,129,6,3,speck);g.fillRect(x+10,132,3,3,col(0x383041));}
}
void Renderer::birdPipe(const BirdGame &b,const BirdPipe &p){
  int x=int(p.x),w=b.level().width;
  if(x+w<-3||x>243)return;
  int opening=p.opening>0?p.opening:b.currentOpening();
  int t=p.gapY-opening/2,bt=t+opening;
  uint16_t a=col(0x93603A),hi=col(0xC38B53),edge=col(0x70402D),cap=col(0x5CAD42);
  if(b.biome==1){a=col(0x51404B);hi=col(0x8B6671);edge=col(0x261F2D);cap=col(0xA74743);}
  if(b.biome==2){a=col(0x474056);hi=col(0x6D5B8C);edge=col(0x282039);cap=col(0xD0B995);}
  auto drawPart=[&](int y0,int y1,bool topPart){
    if(y1<=y0)return;
    chunky(g,x,y0,w,y1-y0,a,hi,edge);
    g.fillRect(x+3,y0,2,y1-y0,hi);
    for(int y=y0+4;y+3<y1;y+=9){g.fillRect(x+7,y,6,3,hi);g.fillRect(x+13,y+4,4,3,edge);}
    chunky(g,x-2,topPart?y1-5:y0,w+4,5,cap,hi,edge);
    if(b.biome==0){g.fillRect(x+2,topPart?y1-5:y0,7,2,col(0xA1DC63));}
    if(b.biome==1){g.fillRect(x+3,topPart?y1-3:y0+2,4,2,col(0xFA7A35));}
    if(b.biome==2){g.fillRect(x+3,topPart?y1-3:y0+2,3,2,col(0xC97FE8));}
  };
  drawPart(cfg::Hud,t,true);
  drawPart(bt,cfg::Ground,false);
}
void Renderer::birdSprite(int x,int y,bool wingUp,bool crash){
  int bx=x-6,by=y-5;
  g.fillRect(bx+2,by+1,9,8,Black);g.fillRect(bx+4,by,6,2,Black);
  g.fillRect(bx+4,by+2,6,6,col(0xFBF9F0));
  g.fillRect(bx+2,by+4,3,4,col(0xE3EFFF));
  g.fillRect(bx+9,by+3,2,2,Black);g.drawPixel(bx+9,by+3,White);
  g.fillRect(bx+9,by+5,4,3,col(0xF8B13B));g.fillRect(bx+10,by+7,3,1,col(0xD86C26));
  if(wingUp){g.fillRect(bx+1,by,4,3,White);g.fillRect(bx,by-2,3,3,col(0xDAEAF8));}
  else{g.fillRect(bx,by+5,5,4,col(0xDEE9F3));g.fillRect(bx+2,by+8,3,2,White);}
  g.fillRect(bx+4,by+9,2,2,col(0xE97328));g.fillRect(bx+8,by+9,2,2,col(0xE97328));
  if(crash){g.drawPixel(bx+8,by+4,col(0xE8454F));g.fillRect(bx-5,by-4,2,2,Yellow);}
}

void Renderer::dinoBackground(const DinoGame &d){
  int s=int(d.scroll);
  if(d.biome==0){
    // Fossil Badlands: sand and terracotta mesas, warm sun, fossil outlines.
    g.fillSprite(col(0xF7C57C));
    g.fillRect(0,14,240,39,col(0xF9D18E));g.fillRect(0,53,240,71,col(0xF3B575));
    g.fillRect(184,25,18,18,col(0xFFF1B3));
    for(int i=-1;i<6;i++){
      int x=i*70+10-wrap(s/8,70);
      g.fillRect(x+8,68,43,56,col(0xB25B40));
      g.fillRect(x+15,55,29,13,col(0xC97648));
      g.fillRect(x+20,45,18,12,col(0xE29A61));
      g.fillRect(x+8,79,43,5,col(0xE2945D));
      g.fillRect(x+10,96,38,4,col(0x8C463D));
    }
    for(int i=-1;i<7;i++){
      int x=i*49+18-wrap(s/3,49);
      g.fillRect(x+5,104,3,20,col(0x356A50));
      g.fillRect(x+1,109,5,3,col(0x4B8755));g.fillRect(x+1,103,3,11,col(0x4B8755));
      g.fillRect(x+10,107,4,3,col(0x4B8755));g.fillRect(x+11,101,3,10,col(0x4B8755));
      if(i%3==0){
        g.fillRect(x+25,115,17,3,col(0xF6E2BD));g.fillRect(x+27,108,4,8,col(0xF6E2BD));
        g.fillRect(x+36,108,4,8,col(0xF6E2BD));
      }
    }
    for(int i=0;i<8;i++){int x=wrap(i*43+5-s/2,240),y=91+(i*7)%27;g.drawPixel(x,y,col(0xFADEAC));}
  }else{
    // Moonbase Siege: alien moon, technological structures, cyan and acidic lime.
    g.fillSprite(col(0x0B102A));
    g.fillRect(0,14,240,40,col(0x12183C));g.fillRect(0,54,240,70,col(0x22294B));
    g.fillRect(195,23,17,17,col(0xB1DBDD));g.fillRect(200,26,5,5,col(0x6D9AA5));
    for(int i=0;i<29;i++){
      int x=wrap(i*53+13-s/14,240),y=16+(i*29)%88;
      g.fillRect(x,y,(i%6)?1:2,1,(i%3)?col(0x8FBAE0):col(0xE8FFE2));
    }
    for(int i=-1;i<7;i++){
      int x=i*61+15-wrap(s/6,61);
      g.fillRect(x+12,82,37,42,col(0x303A58));
      g.fillRect(x+17,67,27,15,col(0x3F4B68));
      g.fillRect(x+23,59,14,10,col(0x688296));
      g.fillRect(x+21,84,6,5,col(0x6ED8EA));
      g.fillRect(x+34,84,6,5,col(0xA6EA65));
      g.fillRect(x+16,102,28,3,col(0x6278A2));
      g.fillRect(x+28,52,3,8,col(0xB5FC9E));
      g.fillRect(x+26,50,7,3,col(0xB5FC9E));
    }
    for(int i=-1;i<6;i++){
      int x=i*51+10-wrap(s/3,51);
      g.fillRect(x,114,43,10,col(0x5A7184));
      g.fillRect(x+9,111,17,4,col(0x84A7A9));
      g.fillRect(x+34,113,3,2,col(0x8EEFEA));
    }
  }
}
void Renderer::dinoGround(const DinoGame &d){
  int s=wrap(int(d.scroll),16);
  uint16_t ground=col(0x9B5E3C),rim=col(0xE7AD68),accent=col(0x6B4538);
  if(d.biome==1){ground=col(0x38455F);rim=col(0x8FE8EC);accent=col(0x617999);}
  g.fillRect(0,124,240,11,ground);g.fillRect(0,124,240,2,rim);
  for(int x=-16-s;x<240;x+=16){
    g.fillRect(x+2,129,7,2,accent);
    g.fillRect(x+11,132,3,2,rim);
  }
}
void Renderer::rock(const DinoGame &d,const Rock &r){
  if(!r.active)return;
  int x=int(r.x),h=r.height,w=r.width,y=cfg::Ground-h;
  if(x+w<0||x>240)return;
  if(d.biome==0){
    // Layered stone/bone obstacles, rectangular not pipes.
    chunky(g,x,y+2,w,h-2,col(0x9F513E),col(0xCB7C54),col(0x6B392F));
    g.fillRect(x+2,y,4,7,col(0xDDA16C));
    g.fillRect(x+6,y+4,7,3,col(0xE9BA81));
    g.fillRect(x+w-4,y+8,2,3,col(0x6C4338));
  }else{
    // Metal hazard crates and laser pylons.
    chunky(g,x,y,w,h,col(0x46526A),col(0x7AA0B9),col(0x192438));
    g.fillRect(x+3,y+4,w-6,3,col(0x94F0BD));
    g.fillRect(x+3,y+9,w-6,2,col(0x214A67));
    g.fillRect(x+1,y+2,2,2,col(0xA9EBF1));
    g.fillRect(x+w-4,y+2,2,2,col(0xA9EBF1));
  }
}
void Renderer::dinoSprite(int x,int foot,bool running,bool crash){
  // New ~23 x 21 sprite, roughly 25% larger than the first release.
  // Game collisions use dinoCfg::HitLeft/HitRight/HitHeight to match.
  const int y=foot-dinoCfg::SpriteHeight;
  const uint16_t body=col(0x77CB5A),light=col(0xB8ED71),shade=col(0x396E51);
  // Main outline, larger head/body and distinctive square snout.
  g.fillRect(x+4,y+8,14,11,Black);
  g.fillRect(x+10,y+1,10,15,Black);
  g.fillRect(x+11,y+2,8,12,body);
  g.fillRect(x+13,y+2,6,3,light);
  g.fillRect(x+5,y+9,12,9,body);
  g.fillRect(x+2,y+12,5,5,shade);       // stepped tail
  g.fillRect(x,y+14,5,3,shade);
  g.fillRect(x+5,y+10,3,5,shade);       // near-side arm
  g.fillRect(x+18,y+8,5,4,body);       // snout
  g.fillRect(x+18,y+11,5,2,Black);     // mouth
  g.fillRect(x+17,y+5,3,3,Black);      // eye
  g.drawPixel(x+18,y+5,White);
  g.fillRect(x+12,y+15,3,2,shade);     // torso detail
  if(running){
    g.fillRect(x+6,y+18,4,3,Black);
    g.fillRect(x+15,y+16,4,5,shade);
  }else{
    g.fillRect(x+6,y+16,4,5,shade);
    g.fillRect(x+15,y+18,4,3,Black);
  }
  if(crash){g.fillRect(x+17,y+5,3,3,col(0xEE544A));g.fillRect(x-3,y+1,3,3,Yellow);}
}


void Renderer::threat(const DinoGame &d){
 const Threat &t=d.threat;
 if(t.stage==ThreatStage::Idle||t.stage==ThreatStage::Done)return;
 const bool warning=t.stage==ThreatStage::Warning;
 const uint16_t accent=t.type==ThreatType::Alien?col(0xFB95BC):col(0xFFC17D);
 // Show the trajectory before firing; the attack never changes its target midflight.
 if(warning){
  for(int i=0;i<=24;i+=2){
   float x=0,y=0;
   DinoGame::shotPosition(t,float(i)/24.0f,x,y);
   g.fillRect(int(x)-1,int(y)-1,3,2,accent);
  }
  g.fillRect(int(t.endX)-6,cfg::Ground-3,12,3,
             (int(d.elapsed*8)%2)?accent:White);
  g.setTextColor(accent,col(0x182035));
  g.drawString("!",int(t.startX)-11,17,2);
 }else{
  float prevX=0,prevY=0;
  DinoGame::shotPosition(t,std::max(0.0f,t.progress-.045f),prevX,prevY);
  if(t.type==ThreatType::Meteor){
   g.fillRect(int(prevX)-3,int(prevY)-3,6,6,col(0xFF9F59));
   g.fillRect(int(t.x)-6,int(t.y)-5,12,10,col(0xC36D4B));
   g.fillRect(int(t.x)-4,int(t.y)-7,8,4,col(0xFFC778));
   g.fillRect(int(t.x)-2,int(t.y)-2,4,4,col(0x833A36));
  }else{
   g.fillRect(int(prevX)-3,int(prevY)-1,6,3,col(0xF9E4FF));
   g.fillRect(int(t.x)-7,int(t.y)-2,14,5,col(0xFB81A7));
   g.fillRect(int(t.x)-5,int(t.y)-1,10,2,col(0xFFF5CC));
  }
 }
 if(t.type==ThreatType::Alien){
  const int x=int(t.startX),y=int(t.startY);
  g.fillRect(x-12,y-8,23,6,col(0x557D98));
  g.fillRect(x-7,y-12,13,5,col(0x8CDAEB));
  g.fillRect(x-5,y-5,4,2,col(0xB9FF8A));
  g.fillRect(x+3,y-5,4,2,col(0xB9FF8A));
 }
}

void Renderer::batteryIcon(uint16_t background) {
  // Compact status: x=88..145, y=2..11. Distinct from score/best fields.
  const int x = 90, y = 3;
  const uint16_t fg = !battery_.available ? col(0xA7B1BA) :
      battery_.percent <= 20 ? col(0xFF6D67) :
      battery_.percent <= 45 ? col(0xF5BE62) : col(0x8EF0A0);
  g.drawRect(x, y, 15, 9, fg);
  g.fillRect(x + 15, y + 2, 2, 5, fg); // battery terminal
  if (battery_.available) {
    const int filled = (int(battery_.percent) * 11 + 50) / 100;
    if (filled > 0) g.fillRect(x + 2, y + 2, filled, 5, fg);
  } else {
    g.fillRect(x + 6, y + 3, 2, 3, fg);
  }
  char label[8];
  if (battery_.available) {
    snprintf(label, sizeof(label), "%u%%", unsigned(battery_.percent));
  } else {
    snprintf(label, sizeof(label), "--");
  }
  g.setTextColor(fg, background);
  g.drawString(label, x + 19, 4, 1);
}

void Renderer::hud(uint8_t selection,const char* shortTitle,
                   uint32_t score,uint32_t best,bool bonus){
 uint16_t accent=col(0x8DE873),bg=col(0x193C4A);
 if(selection==1){accent=col(0xFF8658);bg=col(0x31151E);}
 if(selection==2){accent=col(0xF9B56A);bg=col(0x554038);}
 if(selection==3){accent=col(0x95ECB6);bg=col(0x152138);}
 if(selection==4){accent=col(0xF781E6);bg=col(0x2C164A);}
 if(selection==5){accent=col(0xFFF0A3);bg=col(0x624B23);}
 g.fillRect(0,0,cfg::W,14,bg);g.fillRect(0,13,cfg::W,1,accent);
 g.fillRect(3,3,16,9,accent);
 g.setTextColor(Black,accent);
 char n[8];snprintf(n,sizeof(n),"%u",unsigned(selection+1));
 g.drawString(n,7,4,1);
 g.setTextColor(White,bg);g.drawString(shortTitle,24,4,1);
 batteryIcon(bg);
 g.drawRightString("BEST",209,4,1);
 char record[12],value[12];
 snprintf(record,sizeof(record),"%lu",(unsigned long)best);
 snprintf(value,sizeof(value),"%lu",(unsigned long)score);
 g.setTextColor(Yellow,bg);g.drawRightString(record,237,4,1);
 g.setTextColor(bonus?Yellow:White,bg);g.drawRightString(value,174,4,1);
}

void Renderer::panel(const char* gameName,const char* lvl,const char* hint,
                     uint32_t score,uint32_t best,State state,uint8_t selection){
 uint16_t trim=col(0x8DE873);
 switch(selection){
 case 1:trim=col(0xFF8658);break;
 case 2:trim=col(0xF9B56A);break;
 case 3:trim=col(0x95ECB6);break;
 case 4:trim=col(0xF781E6);break;
 case 5:trim=col(0xFFF0A3);break;
 }
 g.fillRect(23,26,198,92,col(0x101420));
 chunky(g,20,24,200,92,col(0x111827),trim,col(0x44516C));
 g.fillRect(24,28,192,3,trim);
 g.setTextColor(White,col(0x111827));
 g.drawCentreString(state==State::GameOver?"GAME OVER":"BLOCKY ARCADE",120,35,2);
 g.setTextColor(trim,col(0x111827));g.drawCentreString(gameName,120,57,2);
 g.setTextColor(White,col(0x111827));
 if(state==State::GameOver){
  char record[48];snprintf(record,sizeof(record),"SCORE %lu  BEST %lu",(unsigned long)score,(unsigned long)best);
  g.drawCentreString(record,120,76,1);
  g.setTextColor(Yellow,col(0x111827));g.drawCentreString("LOWER: RETRY",120,90,1);
 }else{
  g.drawCentreString(lvl,120,74,1);
  g.setTextColor(Yellow,col(0x111827));g.drawCentreString(hint,120,89,1);
 }
 g.setTextColor(White,col(0x111827));g.drawCentreString("HOLD BOTH 1s: MENU",120,103,1);
 g.fillRect(24,112,192,2,trim);
}
void Renderer::deathBanner(const char* text){
 chunky(g,77,52,86,27,col(0x3C1B2A),col(0xF18A62),col(0x3B1B23));
 g.setTextColor(White,col(0x3C1B2A));g.drawCentreString(text,120,59,2);
}
void Renderer::bird(const BirdGame& b){
 birdBackground(b);
 if(b.state==State::Ready){BirdPipe p;p.x=208;p.gapY=74;p.active=true;p.opening=b.currentOpening();birdPipe(b,p);}
 else for(const auto& p:b.pipes)if(p.active)birdPipe(b,p);
 birdGround(b);
 birdSprite(55,int(b.birdY),b.velocity<0||int(b.elapsed*9)%2==0,b.state==State::Dying);
 hud(b.biome,b.level().shortTitle,b.score,b.best[b.biome],b.flash>0);
 if(b.state==State::Ready)panel("BLOCKY BIRD",b.level().title,"LOWER: FLAP / START",b.score,b.best[b.biome],b.state,b.biome);
 else if(b.state==State::GameOver)panel("BLOCKY BIRD",b.level().title,"",b.score,b.best[b.biome],b.state,b.biome);
 else if(b.state==State::Dying)deathBanner("CRASH!");
}
void Renderer::dino(const DinoGame& d){
 dinoBackground(d);
 if(d.state==State::Ready){Rock r;r.x=205;r.height=d.level().gapOrHeight;r.width=d.level().width;r.active=true;rock(d,r);}
 else for(const auto& r:d.rocks)if(r.active)rock(d,r);
 if(d.state==State::Playing||d.state==State::Dying)threat(d);
 dinoGround(d);
 float feet=d.state==State::Ready?cfg::Ground-1.5f+1.5f*std::sin(d.elapsed*3.5f):d.feet;
 dinoSprite(dinoCfg::SpriteX,int(feet),d.grounded()&&int(d.elapsed*11)%2==0,d.state==State::Dying);
 if(d.state==State::Playing&&d.jumpsUsed()==2&&d.vy<0){
  g.fillRect(37,int(feet)+1,3,2,Yellow);g.fillRect(44,int(feet)+3,2,2,White);
 }
 hud(d.biome+2,d.level().shortTitle,d.score,d.best[d.biome],d.flash>0);
 if(d.state==State::Ready)panel("DINO DASH",d.level().title,"LOWER: JUMP x2",d.score,d.best[d.biome],d.state,d.biome+2);
 else if(d.state==State::GameOver)panel("DINO DASH",d.level().title,"",d.score,d.best[d.biome],d.state,d.biome+2);
 else if(d.state==State::Dying)deathBanner("OUCH!");
}

void Renderer::stackBackground(const StackGame& s){
 const int shift=int(s.scroll);
 if(s.biome==0){
  // CLOCKWORK FOUNDRY: neon violet + hot pink on plum, distinct from every other game.
  g.fillSprite(col(0x120927));g.fillRect(0,14,240,33,col(0x211040));
  g.fillRect(0,47,240,48,col(0x3A2062));g.fillRect(0,95,240,29,col(0x4C2466));
  for(int i=-1;i<7;i++){
   const int x=i*48+3-wrap(shift/14,48);
   g.fillRect(x+3,62,28,62,col(0x201238));
   g.fillRect(x+7,56,20,8,col(0x74419D));
   g.fillRect(x+11,73,5,13,col(0xF45BC4));g.fillRect(x+21,84,4,7,col(0x9D5EC4));
   g.fillRect(x+16,25,4,35,col(0x351953));g.fillRect(x+13,22,11,5,col(0xBD68E5));
  }
  for(int i=0;i<8;i++){
   const int x=wrap(i*53+22-shift/4,240);
   g.fillRect(x,109,10,10,col(0xC54DE7));g.fillRect(x+3,110,3,8,col(0xFFA7E1));
  }
 }else{
  // SOLAR TEMPLE: high-key cream + pale gold + white, not desert orange or moonbase teal.
  g.fillSprite(col(0xFFF1BE));g.fillRect(0,14,240,35,col(0xFFF6D5));
  g.fillRect(0,49,240,49,col(0xF9DF86));g.fillRect(0,98,240,26,col(0xFFE5A2));
  g.fillRect(183,23,30,30,col(0xFFFAEA));
  g.fillRect(189,18,18,39,col(0xFFF3C0));
  for(int i=-1;i<6;i++){
   const int x=i*54+8-wrap(shift/18,54);
   g.fillRect(x+4,65,37,59,col(0xEAC86E));
   g.fillRect(x+7,60,31,7,col(0xFFF6DD));
   g.fillRect(x+14,45,16,17,col(0xF5D583));
   g.fillRect(x+18,78,9,32,col(0xFFEDB9));
   g.fillRect(x+10,100,30,3,col(0xD9A947));
  }
  for(int i=0;i<8;i++){
   const int x=wrap(i*37+13-shift/3,240);
   g.fillRect(x,111,8,8,col(0xFFF8E8));g.fillRect(x+2,112,3,6,col(0xF4C85A));
  }
 }
}
void Renderer::stackBlock(int x,int y,int w,int h,bool placed,int level,uint8_t biome){
 if(biome==0){
  const uint16_t body=col(level%2?0xAB64D7:0x8242B9);
  chunky(g,x,y,w,h,body,col(0xF98FE5),col(0x392151));
  for(int k=4;k<w-2;k+=11)g.fillRect(x+k,y+3,3,2,col(0xD68DFA));
  if(!placed)g.fillRect(x,y-2,w,2,col(0xFFB2F3));
 }else{
  const uint16_t body=col(level%2?0xE7B942:0xF6D469);
  chunky(g,x,y,w,h,body,col(0xFFFBEF),col(0xAD8539));
  for(int k=4;k<w-2;k+=11)g.fillRect(x+k,y+3,3,2,col(0xFFF3C2));
  if(!placed)g.fillRect(x,y-2,w,2,col(0xFFFDF2));
 }
}
void Renderer::stack(const StackGame& s){
 stackBackground(s);
 const int height=8,base=116;
 const int cam=std::max(0,(s.count-9)*height);
 if(s.biome==0){
  g.fillRect(0,121,240,14,col(0x251238));g.fillRect(0,121,240,2,col(0xFF73D5));
 }else{
  g.fillRect(0,121,240,14,col(0x9E7B36));g.fillRect(0,121,240,2,col(0xFFF9E6));
 }
 for(int i=0;i<s.count;i++){
  const StackBlock& b=s.blocks[i];
  const int y=base-i*height+cam;
  if(y>=14&&y<=132)stackBlock(int(b.x),y,int(b.width),height,true,i,s.biome);
 }
 const int movingY=base-s.count*height+cam;
 if(movingY>=14&&movingY<=132)
  stackBlock(int(s.moving.x),movingY,int(s.moving.width),height,false,s.count,s.biome);
 if(s.state==State::Playing){
  g.fillRect(5,18,111,10,col(0x21182C));g.setTextColor(White,col(0x21182C));
  g.drawString("DROP WHEN ALIGNED",8,19,1);
 }
 hud(4+s.biome,s.level().shortTitle,s.score,s.best[s.biome],s.flash>0);
 if(s.state==State::Ready)panel("TOWER STACK",s.level().title,"LOWER: DROP",s.score,s.best[s.biome],s.state,4+s.biome);
 else if(s.state==State::GameOver)panel("TOWER STACK",s.level().title,"",s.score,s.best[s.biome],s.state,4+s.biome);
 else if(s.state==State::Dying)deathBanner("MISSED!");
}
void Renderer::selectionMenu(uint8_t cursor) {
 // Fits the native 240x135 LCD: 14px header, six 15px rows, 14px footer.
 const uint16_t bg=col(0x121A2A), panel=col(0x1C283A), ink=col(0xF6F4F0);
 static const char* items[6]={
   "BIRD / MEADOW", "BIRD / NETHER", "DINO / BADLANDS",
   "DINO / MOONBASE", "STACK / FOUNDRY", "STACK / SOLAR TEMPLE"
 };
 static const uint16_t accents[6]={
   col(0x8DE873), col(0xFF8658), col(0xF9B56A),
   col(0x95ECB6), col(0xF781E6), col(0xFFF0A3)
 };
 g.fillSprite(bg);
 for (int i=0;i<5;i++) {
   int x=i*57+7;
   g.fillRect(x,17,2,99,col(0x1B2537));
 }
 g.fillRect(0,0,240,14,col(0x0B1020));
 g.setTextColor(ink,col(0x0B1020));
 g.drawString("SELECT GAME",5,3,1);
 batteryIcon(col(0x0B1020));
 g.setTextColor(col(0xB3C3DB),col(0x0B1020));
 g.drawRightString("6 WORLDS",237,4,1);
 for (uint8_t i=0;i<6;i++) {
   const int y=18+i*16;
   const bool chosen=i==cursor;
   const uint16_t fill=chosen?col(0x303451):panel;
   g.fillRect(6,y,228,15,fill);
   if (chosen) {
     g.fillRect(6,y,4,15,accents[i]);
     g.drawRect(6,y,228,15,accents[i]);
   } else {
     g.fillRect(6,y,3,15,col(0x415063));
   }
   char line[26];snprintf(line,sizeof(line),"%u  %s",unsigned(i+1),items[i]);
   g.setTextColor(chosen?accents[i]:ink,fill);
   g.drawString(line,15,y+4,1);
   if (chosen) {
     g.setTextColor(col(0xFFE672),fill);
     g.drawRightString("<",226,y+4,1);
   }
 }
 g.fillRect(0,117,240,18,col(0x0B1020));
 g.setTextColor(col(0xFFE672),col(0x0B1020));
 g.drawCentreString("TOP: NEXT    BOTTOM: PLAY",120,123,1);
}

void Renderer::screensaver(uint32_t elapsedMs){
 // Deliberately low-complexity, mostly dark LCD screensaver; moved text every few seconds.
 g.fillSprite(col(0x070717));
 const int shift=int((elapsedMs/3000)%7)-3;
 const uint16_t violet=col(0xAB73E3),pink=col(0xF0A8EC),dim=col(0x3C285B);
 for(int i=0;i<16;i++){
  const int x=(i*61+11+int(elapsedMs/230)%240)%240;
  const int y=17+(i*43)%100;
  g.fillRect(x,y,1+(i%3==0),1+(i%5==0),i%2?dim:violet);
 }
 g.fillRect(27+shift,38,186,62,col(0x1C1535));
 g.drawRect(27+shift,38,186,62,dim);
 g.fillRect(31+shift,42,178,2,violet);
 g.setTextColor(pink,col(0x1C1535));
 g.drawCentreString("Oscar",120+shift,50,4);
 g.setTextColor(col(0xB9A7D6),col(0x1C1535));
 g.drawCentreString("PRESS ANY BUTTON",120+shift,86,1);
}
} // namespace game
