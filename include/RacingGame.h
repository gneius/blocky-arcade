#pragma once
#include <stdint.h>
#include "GameTypes.h"

namespace game {
// Three-lane portrait endless traffic dodger. Two steering buttons; acceleration
// is automatic. Bounded stack storage, no allocation or external assets.
class RacingGame {
 public:
  static constexpr uint8_t LaneCount=3;
  static constexpr uint8_t MaxCars=6;
  static constexpr int PlayerTop=196;
  static constexpr int CarHeight=21;
  struct TrafficCar {
   float y=-30;
   uint8_t lane=0;
   uint8_t paint=0;
   bool active=false;
  };
  State state=State::Ready;
  uint8_t lane=1;
  uint32_t score=0,best=0,passed=0;
  float elapsed=0,travel=0,flash=0;
  TrafficCar cars[MaxCars]{};
  void seed(uint32_t value);
  void ready();
  void start();
  void steer(int direction);
  void update(float dt);
  float roadSpeed() const;
  bool takeRecord(uint32_t& bestValue);
#ifdef ARCADE_NATIVE_TEST
  void testAddCar(uint8_t inLane,float y);
  void testSetTravel(float meters){travel=meters;score=uint32_t(meters)+passed*25;}
#endif
 private:
  uint32_t rng_=0xDA175EEDu;
  float spawnCountdown_=0;
  bool recordDirty_=false;
  uint32_t random_();
  void spawn_();
  void crash_();
};
}
