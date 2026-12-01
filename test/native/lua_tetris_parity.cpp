#include "TetrisGame.h"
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
void nativeInput(game::TetrisGame& native,rt::Event event) {
  if(native.state!=game::State::Playing) {
    if(event==rt::Event::Action||event==rt::Event::Left||event==rt::Event::Right) native.start();
    return;
  }
  if(event==rt::Event::Left) native.left();
  if(event==rt::Event::Right) native.right();
  if(event==rt::Event::Rotate) native.rotate();
  if(event==rt::Event::SoftDrop) native.softDrop();
}
uint32_t random(uint32_t& state) {
  state^=state<<13; state^=state>>17; state^=state<<5;
  return state;
}
void compare(rt::LuaGameRuntime& lua,game::TetrisGame& native) {
  rt::Snapshot s{};
  assert(lua.snapshot(s)==rt::Result::Ok);
  assert(unsigned(s.state)==unsigned(native.state)&&s.score==native.score&&s.best==native.best);
  uint32_t best=0;
  const bool dirty=native.takeRecord(best);
  rt::Record record{};
  assert(lua.takeRecord(record)==rt::Result::Ok);
  assert(record.dirty==dirty&&(!dirty||record.best==best));
}
}
int main(int argc,char** argv) {
  assert(argc==2);
  std::ifstream file(argv[1],std::ios::binary);
  assert(file);
  const std::string script{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
  assert(!script.empty());
  constexpr uint32_t seeds[]={0,1,UINT32_MAX,123456789,0xDA175EEDu,42,913,17};
  rt::LuaGameRuntime lua(64*1024);
  Graphics graphics;
  uint32_t inputs=971;
  unsigned ticks=0;
  for(const auto seed:seeds) {
    game::TetrisGame native;
    native.seed(seed); native.best=5; native.ready();
    Source source(script);
    rt::StartContext context{};
    std::strcpy(context.world.id,"classic_tetris");
    context.world.orientation=rt::Orientation::Portrait;
    context.world.controls=rt::ControlProfile::Tetris;
    context.seed=seed; context.best=5;
    assert(lua.load(source)==rt::Result::Ok);
    assert(lua.initialize(context)==rt::Result::Ok);
    compare(lua,native);
    assert(lua.render(graphics)==rt::Result::Ok);
    for(unsigned frame=0;frame<15000;++frame) {
      rt::Event event=rt::Event::None;
      if(native.state!=game::State::Playing&&frame%8==0) event=rt::Event::Action;
      else if(random(inputs)%3==0) event=static_cast<rt::Event>(2+random(inputs)%4);
      if(event!=rt::Event::None) {
        nativeInput(native,event);
        assert(lua.input(event,0)==rt::Result::Ok);
      }
      native.update(rt::FixedStepSeconds);
      assert(lua.tick()==rt::Result::Ok);
      compare(lua,native);
      if(frame%25==0) assert(lua.render(graphics)==rt::Result::Ok);
      // Re-select the same game with its previous RNG state and preserved record.
      if(frame==7499) {
        assert(lua.exportSession(context.previous)==rt::Result::Ok&&context.previous.size==12);
        context.best=native.best;
        native.ready();
        lua.unload();
        assert(lua.memory().used()==0);
        Source again(script);
        assert(lua.load(again)==rt::Result::Ok);
        assert(lua.initialize(context)==rt::Result::Ok);
        compare(lua,native);
      }
      ++ticks;
    }
    lua.unload();
    assert(lua.memory().used()==0);
  }
  assert(graphics.draws>0);
  std::cout<<"PASS Tetris: "<<ticks<<" native/Lua ticks, records, rendering calls and reselection\n";
}
