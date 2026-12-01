// Black-box gameplay stress test: observes the public graphics and runtime API only.
#include "runtime/LuaGameRuntime.h"
#include <algorithm>
#include <cassert>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>
using namespace arcade::runtime;

class Source final : public ISource {
  const std::string& data_;
  size_t offset_=0;
public:
  explicit Source(const std::string& data):data_(data){}
  Result read(uint8_t* out,size_t cap,size_t& count) override {
    count=std::min({cap,data_.size()-offset_,size_t(173)});
    if(count) std::memcpy(out,data_.data()+offset_,count);
    offset_+=count; return Result::Ok;
  }
};
class Graphics final : public IGraphics {
public:
  int ballX=-1,ballY=-1,paddle=-1,lives=0,level=0,bricks=0,armor=0;
  bool ready=false,wide=false,slow=false,batteryAvailable=true;
  std::vector<int> bonuses;
  void battery(bool& available,uint8_t& percent) const override {available=batteryAvailable;percent=82;}
  Result clear(Color) override {
    ballX=ballY=paddle=-1;lives=level=bricks=armor=0;
    ready=wide=slow=false;bonuses.clear();return Result::Ok;
  }
  Result fillRect(Rect r,Color) override {
    assert(r.x>=0&&r.y>=0&&r.x+r.w<=135&&r.y+r.h<=240);
    if(r.y==211&&r.h==5)paddle=r.x+r.w/2;
    if(r.y==231&&r.w==5&&r.h==5)++lives;
    if(r.w==19&&r.h==9&&r.y>=43&&r.y<=91)++bricks;
    return Result::Ok;
  }
  Result drawRect(Rect r,Color) override {if(r.w==9&&r.h==3)++armor;return Result::Ok;}
  Result line(int16_t,int16_t,int16_t,int16_t,Color) override {return Result::Ok;}
  Result circle(int16_t x,int16_t y,int16_t,Color,bool) override {
    assert(x>=5&&x<=130&&y>=37&&y<=228);ballX=x;ballY=y;return Result::Ok;
  }
  Result pixel(int16_t,int16_t,Color) override {return Result::Ok;}
  Result text(int16_t x,int16_t y,uint8_t,uint8_t,Color,Color,const char* data,size_t n) override {
    const std::string s(data,n);
    if(y==230&&x>=22&&x<=34&&n==1&&s[0]>='0'&&s[0]<='9')level=level*10+s[0]-'0';
    if(s=="GET READY")ready=true;
    if(y==230){wide=s=="WIDE"||s=="W+S";slow=s=="SLOW"||s=="W+S";}
    if(s=="W"||s=="S"||s=="+")bonuses.push_back(x);
    return Result::Ok;
  }
};
void ok(Result result){assert(result==Result::Ok);}
Snapshot snapshot(LuaGameRuntime& game){Snapshot s{};ok(game.snapshot(s));return s;}
void event(LuaGameRuntime& game,Event e){ok(game.input(e,e==Event::Left?1:e==Event::Right?2:0));}

int main(int argc,char** argv) {
  assert(argc==2);std::ifstream file(argv[1],std::ios::binary);assert(file);
  const std::string source{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
  LuaGameRuntime game(80*1024);Graphics g;
  StartContext ctx{};std::strcpy(ctx.world.id,"classic");
  ctx.world.orientation=Orientation::Portrait;ctx.world.controls=ControlProfile::Shooter;
  ctx.seed=0x12345678;ctx.best=20;
  const auto load=[&]{Source src(source);ok(game.load(src));ok(game.initialize(ctx));};
  const auto render=[&]{ok(game.render(g));};
  load();render();auto s=snapshot(game);
  assert(s.state==State::Ready&&s.score==0&&s.best==20&&g.bricks==24&&g.lives==3);
  g.batteryAvailable=false;render();g.batteryAvailable=true;
  Session session{};ok(game.exportSession(session));assert(session.size==0);
  event(game,Event::Action);
  for(int i=0;i<30;++i)event(game,Event::Left);
  render();assert(g.paddle==21&&g.ballX==21);
  for(int i=0;i<30;++i)event(game,Event::Right);
  render();assert(g.paddle==114&&g.ballX==114);
  for(int i=0;i<8;++i)event(game,Event::Left);
  for(unsigned i=0;i<9000&&snapshot(game).state!=State::GameOver;++i){
    if(i%3==0){render();if(!g.ready&&g.ballY>155)event(game,g.ballX>67?Event::Left:Event::Right);}
    ok(game.tick());
  }
  assert(snapshot(game).state==State::GameOver);render();assert(g.lives==0);
  event(game,Event::Right);render();s=snapshot(game);
  assert(s.state==State::Playing&&s.score==0&&s.best>=20&&g.lives==3&&g.bricks==24);
  uint32_t persisted=20;Record record{};
  ok(game.takeRecord(record));if(record.dirty){assert(record.best>persisted);persisted=record.best;}
  ok(game.takeRecord(record));assert(!record.dirty);
  unsigned maxLevel=1,maxScore=0,maxLives=3,wideFrames=0,slowFrames=0,armorFrames=0,records=0;
  uint32_t random=0x9a23;
  for(unsigned i=0;i<120000;++i){
    render();s=snapshot(game);
    maxLevel=std::max(maxLevel,unsigned(g.level));maxScore=std::max(maxScore,s.score);
    maxLives=std::max(maxLives,unsigned(g.lives));wideFrames+=g.wide;slowFrames+=g.slow;armorFrames+=g.armor>0;
    if(s.state==State::GameOver)event(game,Event::Left);
    else if(i%3==0){
      random=random*1664525u+1013904223u;
      int target=g.ballX;
      if(g.ready)target=67;
      else if(g.ballY<160&&!g.bonuses.empty())target=g.bonuses.front();
      else if(g.ballY>=160)target+=int((random>>24)%9)-4+((i/420)%2?7:-7);
      if(target<g.paddle-3)event(game,Event::Left);
      else if(target>g.paddle+3)event(game,Event::Right);
    }
    ok(game.tick());
    ok(game.takeRecord(record));if(record.dirty){assert(record.best>persisted);persisted=record.best;++records;}
    if(i%1000==0){auto before=snapshot(game);render();render();auto after=snapshot(game);
      assert(before.state==after.state&&before.score==after.score&&before.best==after.best);}
  }
  assert(maxLevel>=3&&maxScore>=400&&maxLives>=4&&wideFrames&&slowFrames&&armorFrames&&records);
  assert(game.memory().peak()<=80*1024&&game.memory().denials()==0);
  std::cout<<"PASS Brick Blaster: 120000 ticks, level "<<maxLevel<<", peak "<<game.memory().peak()<<" bytes\n";
  game.unload();assert(game.memory().used()==0);ctx.best=persisted;
  for(unsigned i=0;i<25;++i){
    load();assert(snapshot(game).best==persisted);event(game,Event::Action);
    for(unsigned j=0;j<120;++j){ok(game.tick());render();}
    assert(game.memory().denials()==0);game.unload();assert(game.memory().used()==0);
  }
}
