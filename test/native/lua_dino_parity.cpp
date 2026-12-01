#include "DinoGame.h"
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
void compare(rt::LuaGameRuntime& lua,game::DinoGame& native) {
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
  game::DinoGame native;
  // 64-bit host allocations have larger pointers and allocator headers.
  // This is a parity test, not the ESP32 memory feasibility gate.
  rt::LuaGameRuntime lua(96*1024);
  rt::StartContext context{};
  Graphics graphics;
  uint32_t highest=0;
  for(unsigned round=0;round<8;++round) {
    native.biome=round%2;
    native.ready();
    context.world.variant=native.biome;
    std::strcpy(context.world.id,native.biome?"dino_moonbase":"dino_badlands");
    context.best=native.best[native.biome];
    Source source(script);
    const auto loaded=lua.load(source);
    if(loaded!=rt::Result::Ok) std::cerr<<"Dino load result="<<unsigned(loaded)<<" peak="<<lua.memory().peak()<<" denials="<<lua.memory().denials()<<'\n';
    assert(loaded==rt::Result::Ok);
    assert(lua.initialize(context)==rt::Result::Ok);
    compare(lua,native);
    assert(lua.render(graphics)==rt::Result::Ok);
    for(unsigned frame=0;frame<15000;++frame) {
      bool action=false;
      if(native.state==game::State::Ready||native.state==game::State::GameOver)
        action=frame%37==0;
      else if(native.state==game::State::Playing) {
        for(const auto& r:native.rocks) {
          if(r.active&&r.x>=44&&r.x<90&&native.grounded()) action=true;
        }
        if(native.jumpsUsed()==1&&native.vy>20&&frame%5==0) action=true;
        if(native.threat.stage==game::ThreatStage::Flying&&native.threat.x<78&&native.threat.x>42&&native.grounded()) action=true;
        if(frame%3000>2800) action=false;
      }
      if(action) {
        if(native.state==game::State::Playing) native.jump();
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
  assert(highest>0 && graphics.draws>0);
  std::cout<<"Dino host VM peak: "<<lua.memory().peak()<<" bytes\n";
  std::cout<<"PASS Dino Dash: 120000 ticks across both worlds, records and session continuity; max score "<<highest<<"\n";
}
