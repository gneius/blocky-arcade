// Native and Lua draw into the exact same RGB565 mock display. Text is
// checked as commands (including background, font and alignment), not glyph pixels.
#include "Renderer.h"
#include "runtime/TftGraphics.h"
#include "runtime/LuaGameRuntime.h"
#include <algorithm>
#include <cassert>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <type_traits>

namespace rt=arcade::runtime;
using namespace game;
namespace {
class Source final : public rt::ISource {
  const std::string& data_;
  size_t pos_=0;
public:
  explicit Source(const std::string& data):data_(data){}
  rt::Result read(uint8_t* out,size_t cap,size_t& count) override {
    count=std::min(cap,data_.size()-pos_);
    std::memcpy(out,data_.data()+pos_,count); pos_+=count;
    return rt::Result::Ok;
  }
};
bool sameLabel(const TFT_eSprite::Label& a,const TFT_eSprite::Label& b) {
  return a.text==b.text&&a.x==b.x&&a.y==b.y&&a.font==b.font&&
    a.align==b.align&&a.color==b.color&&a.bg==b.bg;
}
void compare(const TFT_eSprite& native,const TFT_eSprite& lua,const char* id,unsigned frame) {
  const auto& a=native.pixels(); const auto& b=lua.pixels();
  const auto diff=std::mismatch(a.begin(),a.end(),b.begin(),b.end());
  if(diff.first!=a.end()||diff.second!=b.end()) {
    std::cerr<<id<<" frame="<<frame<<" first different pixel="<<(diff.first-a.begin());
    if(diff.first!=a.end()&&diff.second!=b.end())std::cerr<<" native="<<*diff.first<<" lua="<<*diff.second;
    std::cerr<<'\n'; std::abort();
  }
  const auto& x=native.labels(); const auto& y=lua.labels();
  if(x.size()!=y.size()) {
    std::cerr<<id<<" frame="<<frame<<" text count "<<x.size()<<" vs "<<y.size()<<'\n'; std::abort();
  }
  for(size_t i=0;i<x.size();++i) if(!sameLabel(x[i],y[i])) {
    std::cerr<<id<<" frame="<<frame<<" text "<<i<<" native="<<x[i].text<<" lua="<<y[i].text<<'\n'; std::abort();
  }
}
template<class Game>
void draw(Renderer& r,const Game& g) {
  if constexpr(std::is_same_v<Game,BirdGame>) r.bird(g);
  else if constexpr(std::is_same_v<Game,DinoGame>) r.dino(g);
  else if constexpr(std::is_same_v<Game,StackGame>) r.stack(g);
  else if constexpr(std::is_same_v<Game,TetrisGame>) r.tetris(g);
  else if constexpr(std::is_same_v<Game,ShooterGame>) r.shooter(g);
  else r.racing(g);
}
template<class Game>
void input(Game& g,rt::Event event) {
  if(g.state==State::Ready||g.state==State::GameOver) {
    if(event==rt::Event::Action||event==rt::Event::Left||event==rt::Event::Right)g.start();
    return;
  }
  if(g.state!=State::Playing) return;
  if constexpr(std::is_same_v<Game,BirdGame>) {if(event==rt::Event::Action)g.flap();}
  else if constexpr(std::is_same_v<Game,DinoGame>) {if(event==rt::Event::Action)g.jump();}
  else if constexpr(std::is_same_v<Game,StackGame>) {if(event==rt::Event::Action)g.drop();}
  else if constexpr(std::is_same_v<Game,TetrisGame>) {
    if(event==rt::Event::Left)g.left();
    if(event==rt::Event::Right)g.right();
    if(event==rt::Event::Rotate)g.rotate();
    if(event==rt::Event::SoftDrop)g.softDrop();
  } else if constexpr(std::is_same_v<Game,ShooterGame>) {
    if(event==rt::Event::Left)g.move(-1);
    if(event==rt::Event::Right)g.move(1);
  } else {
    if(event==rt::Event::Left)g.steer(-1);
    if(event==rt::Event::Right)g.steer(1);
  }
}
uint32_t random(uint32_t& x){x^=x<<13;x^=x>>17;x^=x<<5;return x;}
template<class Game>
void check(const std::string& root,const char* path,const char* id,uint8_t variant,rt::ControlProfile profile) {
  constexpr bool landscape=std::is_same_v<Game,BirdGame>||std::is_same_v<Game,DinoGame>||std::is_same_v<Game,StackGame>;
  Game native;
  if constexpr(landscape){native.biome=variant;native.best[variant]=123;}
  else{native.seed(0x12345678);native.best=123;}
  native.ready();
  std::ifstream file(root+"/"+path,std::ios::binary);assert(file);
  const std::string script{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
  Source source(script);rt::LuaGameRuntime lua(96*1024);
  rt::StartContext context{};std::strcpy(context.world.id,id);
  context.world.variant=variant;context.world.controls=profile;
  context.world.orientation=landscape?rt::Orientation::Landscape:rt::Orientation::Portrait;
  context.seed=0x12345678;context.best=123;
  assert(lua.load(source)==rt::Result::Ok&&lua.initialize(context)==rt::Result::Ok);
  TFT_eSPI display;TFT_eSprite a(&display),b(&display);
  a.createSprite(landscape?240:135,landscape?135:240);
  b.createSprite(landscape?240:135,landscape?135:240);
  Renderer renderer(a);rt::TftGraphics graphics(b);
  battery::Gauge battery;battery.accept(3790);
  renderer.setBattery(battery.status());graphics.setBattery(battery.status());
  uint32_t inputs=0x452881;
  unsigned frames=0;
  for(unsigned tick=0;tick<9000;++tick) {
    if(tick%13==0||tick<3) {
      draw(renderer,native);assert(lua.render(graphics)==rt::Result::Ok);
      compare(a,b,id,tick);++frames;
    }
    rt::Event event=rt::Event::None;
    if(tick>30&&(native.state==State::Ready||native.state==State::GameOver)&&tick%29==0)event=rt::Event::Action;
    else if(native.state==State::Playing&&tick%23==0) {
      if constexpr(landscape)event=rt::Event::Action;
      else if(profile==rt::ControlProfile::Tetris)event=static_cast<rt::Event>(2+random(inputs)%4);
      else event=(random(inputs)&1)?rt::Event::Left:rt::Event::Right;
    }
    if(event!=rt::Event::None){input(native,event);assert(lua.input(event,0)==rt::Result::Ok);}
    native.update(rt::FixedStepSeconds);assert(lua.tick()==rt::Result::Ok);
  }
  lua.unload();assert(lua.memory().used()==0);
  std::cout<<"PASS RGB565 and text "<<id<<": "<<frames<<" frames\n";
}
}
int main(int argc,char** argv){
  assert(argc==2);const std::string root=argv[1];
  check<BirdGame>(root,"games/blocky_bird/main.lua","bird_meadow",0,rt::ControlProfile::ActionOnly);
  check<BirdGame>(root,"games/blocky_bird/main.lua","bird_nether",1,rt::ControlProfile::ActionOnly);
  check<DinoGame>(root,"games/dino_dash/main.lua","dino_badlands",0,rt::ControlProfile::ActionOnly);
  check<DinoGame>(root,"games/dino_dash/main.lua","dino_moonbase",1,rt::ControlProfile::ActionOnly);
  check<StackGame>(root,"games/tower_stack/main.lua","tower_foundry",0,rt::ControlProfile::ActionOnly);
  check<TetrisGame>(root,"games/tetris/main.lua","classic_tetris",0,rt::ControlProfile::Tetris);
  check<ShooterGame>(root,"games/space_shooter/main.lua","space_shooter",0,rt::ControlProfile::Shooter);
  check<RacingGame>(root,"games/traffic-racer/main.lua","highway_sprint",0,rt::ControlProfile::Racing);
}
