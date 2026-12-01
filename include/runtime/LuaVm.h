#pragma once
#include "BoundedAllocator.h"
#include <limits>
extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

namespace arcade::runtime {
// Internal VM owner, not the public game SDK. Opens no libraries by default.
// All operations must run on the owner task. Only trusted adapter code may
// access the raw state, and allocating C API operations need protection.
class LuaVm {
public:
  explicit LuaVm(size_t bytes) noexcept : memory_(bytes) {}
  ~LuaVm() { close(); }
  LuaVm(const LuaVm&)=delete;
  LuaVm& operator=(const LuaVm&)=delete;

  bool open() noexcept {
    if(state_) return true;
    memory_.resetStatistics();
    state_=lua_newstate(BoundedAllocator::callback,&memory_);
    if(state_) *static_cast<LuaVm**>(lua_getextraspace(state_))=this;
    return state_!=nullptr;
  }
  void close() noexcept {
    if(!state_) return;
    lua_close(state_);
    state_=nullptr;
  }
  lua_State* state() const noexcept { return state_; }
  const BoundedAllocator& memory() const noexcept { return memory_; }

  // Text only. On success pushes a chunk; on Lua error pushes its error object.
  // Input is borrowed only during parsing. Streaming source support belongs
  // in the adapter; this bounded buffer entry point is for the initial spike.
  int loadText(const char* source,size_t bytes,const char* name) {
    if(!state_ || !source || !name || bytes>MaxSourceBytes) return LUA_ERRRUN;
    return luaL_loadbufferx(state_,source,bytes,name,"t");
  }

  // Protected call with a fresh instruction budget. Never expose pcall,
  // coroutine or debug facilities to untrusted code without revisiting this
  // mechanism. C bindings must separately bound their native work.
  int call(int arguments,int results,int instructionBudget) {
    if(!state_ || arguments<0 || results<0 || instructionBudget<=0 ||
       arguments>=lua_gettop(state_)) return LUA_ERRRUN;
    instructionLimit_=false;
    lua_sethook(state_,stopRunaway,LUA_MASKCOUNT,instructionBudget);
    const int status=lua_pcall(state_,arguments,results,0);
    lua_sethook(state_,nullptr,0,0);
    return status;
  }

  bool hitInstructionLimit() const noexcept { return instructionLimit_; }
  static constexpr size_t MaxSourceBytes=32*1024;
private:
  static void stopRunaway(lua_State* state,lua_Debug*) {
    (*static_cast<LuaVm**>(lua_getextraspace(state)))->instructionLimit_=true;
    luaL_error(state,"instruction quota exceeded");
  }
  BoundedAllocator memory_;
  lua_State* state_=nullptr;
  bool instructionLimit_=false;
};
} // namespace arcade::runtime
