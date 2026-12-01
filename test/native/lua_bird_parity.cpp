#include "BirdGame.h"
#include "runtime/LuaGameRuntime.h"
#include <algorithm>
#include <cassert>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace rt=arcade::runtime;
namespace {
class Source final : public rt::ISource {
  const std::string& text_;
  size_t offset_=0;
public:
  explicit Source(const std::string& text):text_(text) {}
  rt::Result read(uint8_t* dst,size_t cap,size_t& count) override {
    count=std::min({cap,text_.size()-offset_,size_t(97)});
    std::memcpy(dst,text_.data()+offset_,count); offset_+=count;
    return rt::Result::Ok;
  }
};
struct Graphics final : rt::IGraphics {
  unsigned draws=0;
  rt::Result draw(){++draws;return rt::Result::Ok;}
  rt::Result clear(rt::Color) override{return draw();}
  rt::Result fillRect(rt::Rect,rt::Color) override{return draw();}
  rt::Result drawRect(rt::Rect,rt::Color) override{return draw();}
  rt::Result line(int16_t,int16_t,int16_t,int16_t,rt::Color) override{return draw();}
  rt::Result circle(int16_t,int16_t,int16_t,rt::Color,bool) override{return draw();}
  rt::Result pixel(int16_t,int16_t,rt::Color) override{return draw();}
  rt::Result text(int16_t,int16_t,uint8_t,uint8_t,rt::Color,rt::Color,const char*,size_t) override{return draw();}
};
void compare(rt::LuaGameRuntime& lua,game::BirdGame& native) {
  rt::Snapshot s{};
  assert(lua.snapshot(s)==rt::Result::Ok);
  assert(unsigned(s.state)==unsigned(native.state)&&s.score==native.score&&s.best==native.best[native.biome]);
  uint32_t best=0; uint8_t slot=0;
  const bool dirty=native.takeRecord(slot,best);
  rt::Record record{};
  assert(lua.takeRecord(record)==rt::Result::Ok);
  assert(record.dirty==dirty&&(!dirty||(record.best==best&&slot==native.biome)));
}
}
int main(int argc,char** argv) {
  assert(argc==2);
  std::ifstream file(argv[1],std::ios::binary);
  assert(file);
  const std::string script{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
  game::BirdGame native;
  rt::LuaGameRuntime lua(64*1024);
  rt::StartContext context{};
  Graphics graphics;
  uint32_t highest=0;
  for(unsigned round=0;round<8;++round) {
    native.biome=round%2;
    native.ready();
    context.world.variant=native.biome;
    std::strcpy(context.world.id,native.biome?"bird_nether":"bird_meadow");
    context.best=native.best[native.biome];
    Source source(script);
    assert(lua.load(source)==rt::Result::Ok);
    assert(lua.initialize(context)==rt::Result::Ok);
    compare(lua,native);
    assert(lua.render(graphics)==rt::Result::Ok);
    for(unsigned frame=0;frame<20000;++frame) {
      bool action=false;
      if(native.state==game::State::Ready||native.state==game::State::GameOver)
        action=frame%37==0;
      else if(native.state==game::State::Playing) {
        float target=73;
        float nearest=10000;
        for(const auto& p:native.pipes) {
          if(p.active&&p.x+native.level().width>=50&&p.x<nearest) {
            nearest=p.x; target=float(p.gapY)+11;
          }
        }
        action=native.birdY>target&&native.velocity>0;
        if(round>=2&&frame%3000>2800) action=false;
      }
      if(action) {
        if(native.state==game::State::Playing) native.flap();
        else native.start();
        assert(lua.input(rt::Event::Action,0)==rt::Result::Ok);
      }
      native.update(rt::FixedStepSeconds);
      assert(lua.tick()==rt::Result::Ok);
      compare(lua,native);
      highest=std::max(highest,native.score);
      if(frame%25==0) assert(lua.render(graphics)==rt::Result::Ok);
    }
    assert(lua.exportSession(context.previous)==rt::Result::Ok&&context.previous.size==4);
    lua.unload();
    assert(lua.memory().used()==0);
  }
  assert(highest>32 && graphics.draws>0); // Reach minimum gap and the speed-up stage.
  std::cout<<"PASS Blocky Bird: 160000 ticks across both worlds, records and session continuity; max score "<<highest<<"\n";
}
