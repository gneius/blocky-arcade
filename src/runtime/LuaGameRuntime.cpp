#include "runtime/LuaGameRuntime.h"
#include <cmath>
#include <cstring>
extern "C" {
#include <lualib.h>
}

namespace arcade::runtime {
namespace {
constexpr int InstructionBudget=200000; // provisional: benchmark on ESP32
constexpr uint32_t MaxDrawCalls=4096, MaxDrawWork=1000000;
constexpr const char* Methods[]={"init","input","tick","render","snapshot","take_record","export_session"};
static_assert(sizeof(lua_Integer)>=8,"SDK requires exact uint32 values");

struct Reader {
  ISource& source;
  uint8_t buffer[512]{};
  size_t total=0;
  Result error=Result::Ok;
  bool done=false;
};
const char* readChunk(lua_State*,void* context,size_t* size) {
  auto& r=*static_cast<Reader*>(context);
  *size=0;
  if(r.done) return nullptr;
  size_t count=0;
  r.error=r.source.read(r.buffer,sizeof(r.buffer),count);
  if(r.error==Result::Ok && (count>sizeof(r.buffer)||count>LuaVm::MaxSourceBytes-r.total))
    r.error=Result::LimitExceeded;
  if(r.error!=Result::Ok||!count) { r.done=true; return nullptr; }
  r.total+=count; *size=count;
  return reinterpret_cast<const char*>(r.buffer);
}
void copyAllowed(lua_State* L,int from,int to,const char* const* names,size_t count) {
  for(size_t i=0;i<count;++i) {
    lua_pushstring(L,names[i]); lua_rawget(L,from);
    lua_setfield(L,to,names[i]);
  }
}
lua_Integer integer(lua_State* L,int index,lua_Integer low,lua_Integer high) {
  if(!lua_isinteger(L,index)) luaL_error(L,"expected integer");
  const lua_Integer value=lua_tointeger(L,index);
  if(value<low||value>high) luaL_error(L,"integer out of range");
  return value;
}
int16_t coord(lua_State* L,int index) { return int16_t(integer(L,index,-1024,1024)); }
int16_t extent(lua_State* L,int index) { return int16_t(integer(L,index,0,512)); }
Color color(lua_State* L,int index) { return Color(integer(L,index,0,65535)); }
uint32_t u32(lua_State* L,int index) { return uint32_t(integer(L,index,0,UINT32_MAX)); }
Rect rect(lua_State* L) { return {coord(L,1),coord(L,2),extent(L,3),extent(L,4)}; }
}

Result LuaGameRuntime::status(int code) const {
  if(code==LUA_OK) return Result::Ok;
  if(vm_.hitInstructionLimit()) return Result::LimitExceeded;
  if(drawError_!=Result::Ok) return drawError_;
  return code==LUA_ERRMEM?Result::OutOfMemory:Result::ScriptError;
}
int LuaGameRuntime::safeToString(lua_State* L) {
  const int type=lua_type(L,1);
  if(type!=LUA_TNIL&&type!=LUA_TBOOLEAN&&type!=LUA_TNUMBER&&type!=LUA_TSTRING)
    return luaL_error(L,"tostring requires a primitive");
  luaL_tolstring(L,1,nullptr); return 1;
}
int LuaGameRuntime::float32(lua_State* L) {
  if(lua_type(L,1)!=LUA_TNUMBER) return luaL_error(L,"expected number");
  const float value=static_cast<float>(lua_tonumber(L,1));
  if(!std::isfinite(value)) return luaL_error(L,"non-finite number");
  lua_pushnumber(L,value); return 1;
}
int LuaGameRuntime::battery(lua_State* L) {
  auto* self=static_cast<LuaGameRuntime*>(lua_touserdata(L,lua_upvalueindex(1)));
  if(!self->graphics_) return luaL_error(L,"battery query outside render");
  bool available=false; uint8_t percent=0;
  self->graphics_->battery(available,percent);
  lua_pushboolean(L,available); lua_pushinteger(L,percent>100?100:percent); return 2;
}
int LuaGameRuntime::audioAvailable(lua_State* L) {
  auto* self=static_cast<LuaGameRuntime*>(lua_touserdata(L,lua_upvalueindex(1)));
  lua_pushboolean(L,self->initialized_&&self->audio_&&self->audio_->available());
  return 1;
}
int LuaGameRuntime::tone(lua_State* L) {
  auto* self=static_cast<LuaGameRuntime*>(lua_touserdata(L,lua_upvalueindex(1)));
  if(!self->soundAllowed_) return luaL_error(L,"tone outside input or tick");
  const auto hz=uint16_t(integer(L,1,100,4000));
  const auto ms=uint16_t(integer(L,2,10,120));
  bool played=false;
  if(!self->toneCooldown_&&self->audio_&&self->audio_->available()) {
    self->toneCooldown_=3; // at most 20 new tones/sec; monophonic
    played=self->audio_->play(hz,ms);
  }
  lua_pushboolean(L,played); return 1;
}
int LuaGameRuntime::sandbox(lua_State* L) {
  auto* self=static_cast<LuaGameRuntime*>(lua_touserdata(L,1));
  // Copy only allowed base functions into a new global environment.
  luaopen_base(L);
  const int original=lua_gettop(L);
  lua_newtable(L);
  const int safe=lua_gettop(L);
  const char* const base[]={"assert","error","ipairs","next","pairs","select","tonumber","type"};
  copyAllowed(L,original,safe,base,sizeof(base)/sizeof(base[0]));
  lua_pushcfunction(L,safeToString); lua_setfield(L,safe,"tostring");
  lua_pushvalue(L,safe); lua_rawseti(L,LUA_REGISTRYINDEX,LUA_RIDX_GLOBALS);
  lua_settop(L,1);

  luaopen_math(L);
  const int math=lua_gettop(L);
  lua_newtable(L);
  const char* const mathNames[]={"abs","ceil","floor","fmod","max","min","modf","sin","cos","sqrt","atan","pi"};
  copyAllowed(L,math,lua_gettop(L),mathNames,sizeof(mathNames)/sizeof(mathNames[0]));
  lua_setglobal(L,"math"); lua_pop(L,1);

  luaopen_string(L);
  const int strings=lua_gettop(L);
  lua_newtable(L);
  const int safeStrings=lua_gettop(L);
  const char* const stringNames[]={"byte","char","len","sub"};
  copyAllowed(L,strings,safeStrings,stringNames,sizeof(stringNames)/sizeof(stringNames[0]));
  // Lua's string metatable otherwise retains the full original library.
  lua_pushliteral(L,"");
  if(lua_getmetatable(L,-1)) {
    lua_pushvalue(L,safeStrings); lua_setfield(L,-2,"__index"); lua_pop(L,1);
  }
  lua_pop(L,1);
  lua_setglobal(L,"string"); lua_pop(L,1);

  lua_newtable(L);
  const char* const names[]={"clear","fill_rect","draw_rect","line","circle","pixel","text"};
  for(unsigned i=0;i<sizeof(names)/sizeof(names[0]);++i) {
    lua_pushlightuserdata(L,self); lua_pushinteger(L,i);
    lua_pushcclosure(L,draw,2); lua_setfield(L,-2,names[i]);
  }
  lua_pushcfunction(L,float32); lua_setfield(L,-2,"f32");
  lua_pushlightuserdata(L,self); lua_pushcclosure(L,battery,1); lua_setfield(L,-2,"battery");
  lua_pushlightuserdata(L,self); lua_pushcclosure(L,tone,1); lua_setfield(L,-2,"tone");
  lua_pushlightuserdata(L,self); lua_pushcclosure(L,audioAvailable,1); lua_setfield(L,-2,"audio_available");
  lua_setglobal(L,"arcade");
  return 0;
}
int LuaGameRuntime::registerModule(lua_State* L) {
  auto* self=static_cast<LuaGameRuntime*>(lua_touserdata(L,1));
  luaL_checktype(L,2,LUA_TTABLE);
  lua_pushliteral(L,"api_version"); lua_rawget(L,2);
  if(!lua_isinteger(L,-1)||lua_tointeger(L,-1)!=ApiVersion)
    return luaL_error(L,"incompatible API version");
  lua_pop(L,1);
  for(const char* name:Methods) {
    lua_pushstring(L,name); lua_rawget(L,2);
    if(!lua_isfunction(L,-1)) return luaL_error(L,"missing game callback: %s",name);
    lua_pop(L,1);
  }
  lua_pushvalue(L,2); self->module_=luaL_ref(L,LUA_REGISTRYINDEX);
  return 0;
}
Result LuaGameRuntime::load(ISource& source) {
  unload();
  if(!vm_.open()) return Result::OutOfMemory;
  auto* L=vm_.state();
  lua_pushcfunction(L,sandbox); lua_pushlightuserdata(L,this);
  Result result=status(vm_.call(1,0,InstructionBudget));
  if(result==Result::Ok) {
    Reader reader{source};
    const int parsed=lua_load(L,readChunk,&reader,"game","t");
    result=reader.error!=Result::Ok?reader.error:status(parsed);
    if(result==Result::Ok) result=status(vm_.call(0,1,InstructionBudget));
  }
  if(result==Result::Ok) {
    // Stack contains the returned module. All string/table/ref operations
    // execute inside the protected registerModule call.
    lua_pushcfunction(L,registerModule); lua_insert(L,-2);
    lua_pushlightuserdata(L,this); lua_insert(L,-2);
    result=status(vm_.call(2,0,InstructionBudget));
  }
  if(result!=Result::Ok) { unload(); return result; }
  healthy_=true; return Result::Ok;
}
Result LuaGameRuntime::invoke(Call& call) {
  if(!healthy_||(!initialized_&&call.op!=Operation::Init)) return Result::InvalidState;
  auto* L=vm_.state();
  drawError_=Result::Ok;
  soundAllowed_=call.op==Operation::Input||call.op==Operation::Tick;
  lua_pushcfunction(L,dispatch); lua_pushlightuserdata(L,&call);
  const Result result=status(vm_.call(1,0,InstructionBudget));
  lua_settop(L,0); soundAllowed_=false;
  if(result!=Result::Ok) { healthy_=false; if(audio_) audio_->stop(); }
  return result;
}
int LuaGameRuntime::dispatch(lua_State* L) {
  const auto& c=*static_cast<Call*>(lua_touserdata(L,1));
  lua_rawgeti(L,LUA_REGISTRYINDEX,c.owner->module_);
  lua_pushstring(L,Methods[static_cast<unsigned>(c.op)]); lua_rawget(L,-2);
  lua_remove(L,-2);
  if(!lua_isfunction(L,-1)) return luaL_error(L,"invalid game callback");
  switch(c.op) {
    case Operation::Init:
      lua_pushstring(L,c.start->world.id); lua_pushinteger(L,c.start->world.variant);
      lua_pushinteger(L,c.start->seed); lua_pushinteger(L,c.start->best);
      lua_pushlstring(L,reinterpret_cast<const char*>(c.start->previous.bytes),c.start->previous.size);
      lua_call(L,5,0); break;
    case Operation::Input:
      lua_pushinteger(L,static_cast<uint8_t>(c.event)); lua_pushinteger(L,c.held);
      lua_call(L,2,0); break;
    case Operation::Tick:
      lua_pushnumber(L,FixedStepSeconds); lua_call(L,1,0); break;
    case Operation::Render: lua_call(L,0,0); break;
    case Operation::Snapshot: {
      lua_call(L,0,3);
      Snapshot result{static_cast<State>(integer(L,-3,0,3)),u32(L,-2),u32(L,-1)};
      *static_cast<Snapshot*>(c.output)=result; break;
    }
    case Operation::Record: {
      lua_call(L,0,1);
      Record result{};
      if(!lua_isnil(L,-1)) { result.dirty=true; result.best=u32(L,-1); }
      *static_cast<Record*>(c.output)=result; break;
    }
    case Operation::Session: {
      lua_call(L,0,1);
      if(lua_type(L,-1)!=LUA_TSTRING) return luaL_error(L,"expected session bytes");
      size_t count=0; const char* data=lua_tolstring(L,-1,&count);
      if(count>MaxSessionBytes) return luaL_error(L,"session too large");
      auto& out=*static_cast<Session*>(c.output);
      out=Session{}; out.size=uint16_t(count); std::memcpy(out.bytes,data,count); break;
    }
  }
  return 0;
}
int LuaGameRuntime::draw(lua_State* L) {
  auto& self=*static_cast<LuaGameRuntime*>(lua_touserdata(L,lua_upvalueindex(1)));
  if(!self.graphics_) return luaL_error(L,"drawing outside render");
  auto& g=*self.graphics_;
  const auto op=static_cast<Draw>(lua_tointeger(L,lua_upvalueindex(2)));
  // Validate arguments and conservatively bound native drawing work before
  // dispatch. Cost units approximate pixels, not a measured timing budget.
  uint32_t work=1;
  Rect r{};
  int16_t radius=0;
  size_t length=0; const char* text=nullptr;
  if(op==Draw::Clear) work=32400;
  if(op==Draw::FillRect||op==Draw::Rect) { r=rect(L); work=uint32_t(r.w)*r.h; }
  if(op==Draw::Line) work=2049;
  if(op==Draw::Circle) { radius=int16_t(integer(L,3,0,256)); work=uint32_t(2*radius+1)*(2*radius+1); }
  if(op==Draw::Text) {
    if(lua_type(L,7)!=LUA_TSTRING) return luaL_error(L,"expected text");
    text=lua_tolstring(L,7,&length);
    if(length>64||std::memchr(text,0,length)) return luaL_error(L,"invalid text");
    work=uint32_t(length)*512;
  }
  if(++self.drawCalls_>MaxDrawCalls||work>MaxDrawWork-self.drawWork_) {
    self.drawError_=Result::LimitExceeded; return luaL_error(L,"drawing quota exceeded");
  }
  self.drawWork_+=work;
  Result result=Result::InvalidArgument;
  switch(op) {
    case Draw::Clear: result=g.clear(color(L,1)); break;
    case Draw::FillRect: result=g.fillRect(r,color(L,5)); break;
    case Draw::Rect: result=g.drawRect(r,color(L,5)); break;
    case Draw::Line: result=g.line(coord(L,1),coord(L,2),coord(L,3),coord(L,4),color(L,5)); break;
    case Draw::Circle:
      luaL_checktype(L,5,LUA_TBOOLEAN);
      result=g.circle(coord(L,1),coord(L,2),radius,color(L,4),lua_toboolean(L,5)); break;
    case Draw::Pixel: result=g.pixel(coord(L,1),coord(L,2),color(L,3)); break;
    case Draw::Text: {
      const auto font=uint8_t(integer(L,3,1,4));
      if(font==3) return luaL_error(L,"unsupported font");
      result=g.text(coord(L,1),coord(L,2),font,uint8_t(integer(L,4,0,2)),color(L,5),color(L,6),text,length);
      break;
    }
  }
  if(result!=Result::Ok) { self.drawError_=result; return luaL_error(L,"graphics failure"); }
  return 0;
}
Result LuaGameRuntime::initialize(const StartContext& context) {
  if(!validWorldId(context.world.id)||!validSession(context.previous)) return Result::InvalidArgument;
  if(audio_) audio_->stop();
  toneCooldown_=0; profile_=context.world.controls;
  Call c{this,Operation::Init}; c.start=&context;
  const Result r=invoke(c); initialized_=r==Result::Ok; return r;
}
Result LuaGameRuntime::input(Event event,uint8_t heldMask) {
  if(!validHeldMask(heldMask)||static_cast<uint8_t>(event)>static_cast<uint8_t>(Event::Buttons)||
     (event==Event::Buttons&&profile_!=ControlProfile::Rhythm)) return Result::InvalidArgument;
  Call c{this,Operation::Input}; c.event=event; c.held=heldMask; return invoke(c);
}
Result LuaGameRuntime::tick() { if(toneCooldown_) --toneCooldown_; Call c{this,Operation::Tick}; return invoke(c); }
Result LuaGameRuntime::render(IGraphics& graphics) {
  graphics_=&graphics; drawWork_=drawCalls_=0;
  Call c{this,Operation::Render}; const auto r=invoke(c); graphics_=nullptr; return r;
}
Result LuaGameRuntime::snapshot(Snapshot& out) { Call c{this,Operation::Snapshot}; c.output=&out; return invoke(c); }
Result LuaGameRuntime::takeRecord(Record& out) { Call c{this,Operation::Record}; c.output=&out; return invoke(c); }
Result LuaGameRuntime::exportSession(Session& out) { Call c{this,Operation::Session}; c.output=&out; return invoke(c); }
void LuaGameRuntime::unload() noexcept {
  if(audio_) audio_->stop();
  toneCooldown_=0; soundAllowed_=false; profile_=ControlProfile::ActionOnly;
  graphics_=nullptr; healthy_=initialized_=false; module_=LUA_NOREF;
  drawError_=Result::Ok; vm_.close();
}
} // namespace arcade::runtime
