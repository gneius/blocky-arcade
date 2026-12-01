#pragma once
#include <stddef.h>
#include <stdint.h>

namespace arcade::runtime {
inline constexpr uint16_t ApiVersion = 1;
inline constexpr float FixedStepSeconds = 1.0f / 60.0f;
inline constexpr size_t MaxWorldId = 47;
inline constexpr size_t MaxSessionBytes = 128;

// These are stable SDK values, independent of native enum ordering.
enum class Result : uint8_t { Ok, InvalidArgument, InvalidState, Incompatible,
  OutOfMemory, LimitExceeded, ScriptError, IoError, NotFound, Busy };
enum class State : uint8_t { Ready=0, Playing=1, Dying=2, GameOver=3 };
enum class Event : uint8_t { None=0, Action=1, Left=2, Right=3, Rotate=4, SoftDrop=5, Buttons=6 };
enum class Orientation : uint8_t { Landscape, Portrait };
enum class ControlProfile : uint8_t { ActionOnly, Tetris, Shooter, Racing, Rhythm };
// Event::Buttons is delivered only for Rhythm on debounced mask changes, including release (0).
// Held-button mask passed to input(). Single-button events carry one bit; a
// held two-button chord can also drive game actions (Tetris soft drop) and
// then carries both bits, e.g. UpperHeld|LowerHeld.
inline constexpr uint8_t UpperHeld = 1, LowerHeld = 2;

// Optional, nonblocking, monophonic tone sink. The host owns all hardware.
// stop() must be safe and idempotent. No script-selectable pin or volume.
class IToneOutput {
public:
  virtual ~IToneOutput() = default;
  virtual bool available() const noexcept = 0;
  virtual bool play(uint16_t hz, uint16_t ms) noexcept = 0;
  virtual void stop() noexcept = 0;
};

struct World {
  char id[MaxWorldId+1]{};
  uint8_t variant=0;
  Orientation orientation=Orientation::Landscape;
  ControlProfile controls=ControlProfile::ActionOnly;
};

// Host retains bounded opaque session state per package (not per world).
// The runtime may use it for PRNG continuity between selections. It is not a
// save-game format and is discarded on boot, matching native lifecycle.
struct Session {
  uint8_t bytes[MaxSessionBytes]{};
  uint16_t size=0;
};
struct StartContext {
  World world;
  uint32_t seed=0;
  uint32_t best=0;
  Session previous;
};
struct Snapshot {
  State state=State::Ready;
  uint32_t score=0;
  uint32_t best=0;
};
struct Record {
  bool dirty=false;
  uint32_t best=0;
};

// Read-only source stream; reads are sequential, bounded and may be short.
// Ok with count==0 is EOF; implementations must never exceed capacity.
class ISource {
public:
  virtual ~ISource() = default;
  virtual Result read(uint8_t* destination, size_t capacity, size_t& count)=0;
};

struct Rect { int16_t x,y,w,h; };
using Color = uint16_t;
class IGraphics {
public:
  virtual ~IGraphics() = default;
  // Battery is read-only render context, not a hardware capability.
  virtual void battery(bool& available,uint8_t& percent) const { available=false; percent=0; }
  virtual Result clear(Color)=0;
  virtual Result fillRect(Rect,Color)=0;
  virtual Result drawRect(Rect,Color)=0;
  virtual Result line(int16_t x1,int16_t y1,int16_t x2,int16_t y2,Color)=0;
  virtual Result circle(int16_t x,int16_t y,int16_t radius,Color,bool filled)=0;
  virtual Result pixel(int16_t x,int16_t y,Color)=0;
  // font and alignment IDs are defined by the portable graphics SDK.
  virtual Result text(int16_t x,int16_t y,uint8_t font,uint8_t alignment,
                      Color foreground,Color background,const char* utf8,size_t length)=0;
};

class IGameRuntime {
public:
  virtual ~IGameRuntime() = default;
  // Source is consumed during load; no borrowed pointer survives the call.
  // A failed operation leaves the runtime unloadable; the host must stop
  // dispatching input, ticks and drawing until successful reinitialization.
  virtual Result load(ISource& source)=0;
  virtual Result initialize(const StartContext& context)=0;
  virtual Result input(Event event,uint8_t heldMask)=0;
  virtual Result tick()=0; // exactly one FixedStepSeconds tick
  virtual Result render(IGraphics& graphics)=0;
  virtual Result snapshot(Snapshot& out)=0;
  virtual Result takeRecord(Record& out)=0;
  virtual Result exportSession(Session& out)=0;
  // Idempotent, releases all owned resources, including after partial load.
  virtual void unload() noexcept=0;
};

constexpr bool validHeldMask(uint8_t mask) { return (mask & ~(UpperHeld|LowerHeld)) == 0; }
// Validate untrusted identifiers as length-delimited data; never scan past the input.
constexpr bool validWorldId(const char* id, size_t length) {
  if (!id || length==0 || length>MaxWorldId) return false;
  for (size_t i=0;i<length;++i) {
    const char c=id[i];
    if (!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'||c=='_')) return false;
  }
  return true;
}
// For fixed buffers that must contain a NUL terminator.
template<size_t N>
constexpr bool validWorldId(const char (&id)[N]) {
  for (size_t i=0;i<N && i<=MaxWorldId;++i)
    if (id[i]==0) return validWorldId(id,i);
  return false;
}
constexpr bool validSession(const Session& session) { return session.size<=MaxSessionBytes; }
} // namespace arcade::runtime
