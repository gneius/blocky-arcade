// Feasibility probe only: no firmware integration or game SDK yet.
#include "runtime/BoundedAllocator.h"
#include <cassert>
#include <cstring>
#include <cstdio>
extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

namespace {
using arcade::runtime::BoundedAllocator;
void stopRunaway(lua_State* state,lua_Debug*) {
  luaL_error(state,"instruction quota exceeded");
}

void check(const char* name,const char* source,size_t length,int expected,
           lua_Integer expectedValue=0) {
  BoundedAllocator memory(32*1024);
  lua_State* state=lua_newstate(BoundedAllocator::callback,&memory);
  assert(state);
  // No standard libraries in this probe: no I/O, dynamic loaders, protected
  // calls, coroutines, or metatable setters. Production SDK is a separate gate.
  int result=luaL_loadbufferx(state,source,length,name,"t");
  if(result==LUA_OK) {
    lua_sethook(state,stopRunaway,LUA_MASKCOUNT,1000);
    result=lua_pcall(state,0,1,0);
    lua_sethook(state,nullptr,0,0);
  }
  assert(result==expected);
  if(result==LUA_OK) {
    int valid=0;
    const auto value=lua_tointegerx(state,-1,&valid);
    assert(valid && value==expectedValue);
  }
  std::printf("%s: status=%d peak=%zu bytes denials=%zu\n",
              name,result,memory.peak(),memory.denials());
  lua_close(state);
  assert(memory.used()==0);
}
void check(const char* name,const char* source,int expected,lua_Integer value=0) {
  check(name,source,std::strlen(source),expected,value);
}
}

int main() {
  check("arithmetic","return 6*7",LUA_OK,42);
  check("restricted environment","return io==nil and os==nil and debug==nil and pcall==nil and 1 or 0",LUA_OK,1);
  check("binary rejection","\x1bLua",4,LUA_ERRSYNTAX,0);
  check("syntax rejection","return +",LUA_ERRSYNTAX);
  check("instruction limit","while true do end",LUA_ERRRUN);
  check("memory limit","local s='x'; for i=1,30 do s=s..s end; return 1",LUA_ERRMEM);
  for(int i=0;i<10;++i) check("reload","return 1",LUA_OK,1);
}
