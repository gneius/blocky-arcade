#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <limits>
#include <new>
#if defined(ARDUINO_ARCH_ESP32) && defined(ARCADE_LUA_ARCADE)
#include <esp_heap_caps.h>
#endif

namespace arcade::runtime {
// Lua-compatible allocator. Charge actual retained payload and our header,
// not Lua's osize argument (which is a type tag when ptr is null).
// This is a live-allocation quota, not a bound on libc metadata or transient
// realloc overhead. Measure those separately on the target.
class BoundedAllocator {
  struct alignas(max_align_t) Header { size_t capacity; };
  size_t limit_, used_=0, peak_=0, denials_=0;
public:
  explicit BoundedAllocator(size_t limit) noexcept : limit_(limit) {}
  BoundedAllocator(const BoundedAllocator&)=delete;
  BoundedAllocator& operator=(const BoundedAllocator&)=delete;
  size_t limit() const noexcept { return limit_; }
  size_t used() const noexcept { return used_; }
  size_t peak() const noexcept { return peak_; }
  size_t denials() const noexcept { return denials_; }
  void resetStatistics() noexcept { if(used_==0) { peak_=0; denials_=0; } }
  static constexpr size_t headerBytes() noexcept { return sizeof(Header); }

  // Context and allocations must remain on the runtime's owner task.
  // All allocations must be released (lua_close) before destroying context.
  static void* callback(void* context,void* ptr,size_t /*osize*/,size_t nsize) noexcept {
    if (!context) return nullptr;
    return static_cast<BoundedAllocator*>(context)->resize(ptr,nsize);
  }
  void* resize(void* ptr,size_t nsize) noexcept {
    auto* old=ptr ? static_cast<Header*>(ptr)-1 : nullptr;
    const size_t oldTotal=old ? sizeof(Header)+old->capacity : 0;
    if (!nsize) {
      if (old) { used_-=oldTotal; free(old); }
      return nullptr;
    }
    // Lua requires shrinking allocations not to fail. If libc refuses a
    // shrink, retain the block and its full charge until freed or resized.
    if (old && nsize==old->capacity) return ptr;
    if (nsize>std::numeric_limits<size_t>::max()-sizeof(Header)) {
      ++denials_; return nullptr;
    }
    const size_t total=sizeof(Header)+nsize;
    const size_t retained=used_-oldTotal;
    if (total>limit_-retained) { ++denials_; return nullptr; }
#if defined(ARDUINO_ARCH_ESP32) && defined(ARCADE_LUA_ARCADE)
    // Preserve internal heap for the display, firmware and radio. Charge the
    // whole new block conservatively because realloc may temporarily copy it.
    if(total>oldTotal) {
      constexpr size_t reserve=20*1024;
      const size_t freeHeap=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
      if(freeHeap<reserve||total>freeHeap-reserve) { ++denials_; return nullptr; }
    }
#endif
    auto* next=static_cast<Header*>(realloc(old,total));
    if (!next) {
      if (old && nsize<old->capacity) return ptr;
      ++denials_; return nullptr;
    }
    // Explicitly begin the trivial header object's lifetime in C++17.
    ::new (static_cast<void*>(next)) Header{nsize};
    used_=retained+total;
    if (used_>peak_) peak_=used_;
    return next+1;
  }
};
} // namespace arcade::runtime
