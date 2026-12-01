#pragma once
#include "GameRuntime.h"
#ifdef ARCADE_LUA_ARCADE
#include <Arduino.h>
namespace arcade::runtime {
// Default build is silent: the original T-Display has no configured speaker.
// Only enable after verifying an external passive piezo and board pinout.
class ToneOutput final : public IToneOutput {
public:
  void begin() noexcept {
#ifdef ARCADE_BUZZER_PIN
    static_assert(ARCADE_BUZZER_PIN==25 || ARCADE_BUZZER_PIN==26 ||
                  ARCADE_BUZZER_PIN==27 || ARCADE_BUZZER_PIN==32 ||
                  ARCADE_BUZZER_PIN==33, "Choose an unused output pin on the actual board");
    ready_=ledcSetup(Channel,1000,10)>0;
    if(ready_) { ledcAttachPin(ARCADE_BUZZER_PIN,Channel); ledcWrite(Channel,0); }
#endif
  }
  bool available() const noexcept override { return ready_; }
  bool play(uint16_t hz,uint16_t ms) noexcept override {
    if(!ready_) return false;
    if(!ledcWriteTone(Channel,hz)) { stop(); return false; }
    until_=millis()+ms; active_=true; return true;
  }
  void stop() noexcept override {
    if(ready_&&active_) ledcWrite(Channel,0);
    active_=false;
  }
  void poll(uint32_t now) noexcept {
    if(active_&&int32_t(now-until_)>=0) stop();
  }
private:
  static constexpr uint8_t Channel=7;
  bool ready_=false,active_=false;
  uint32_t until_=0;
};
}
#endif
