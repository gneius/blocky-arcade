#pragma once
#include "GameTypes.h"
#include "Config.h"
namespace game {
constexpr int MaxBirdPipes = 5;
// Each obstacle snapshots its opening at spawn, so geometry never changes
// while the player is approaching or flying through it.
struct BirdPipe {
  float x=0;
  int gapY=69;
  bool active=false;
  bool scored=false;
  int opening=0; // 0 only for legacy/preview/test-created pipes
};
struct BirdDifficulty {
  int minimumOpening;
  uint8_t passesPerNarrowing;
  uint8_t narrowingPixels;
  uint8_t passesPerSpeedUp;
  float speedIncrease;
  float maximumSpeed;
};
extern const BirdDifficulty BirdDifficultyLevels[2];
extern const LevelInfo BirdLevels[2];
class BirdGame {
public:
  State state=State::Ready;
  uint8_t biome=0;
  float birdY=69, velocity=0, scroll=0, elapsed=0, deadTime=0, flash=0;
  uint32_t score=0, best[2]={0,0};
  BirdPipe pipes[MaxBirdPipes];
  const LevelInfo& level() const {return BirdLevels[biome];}
  void ready();
  void nextBiome();
  void start();
  void flap();
  // Deterministic difficulty based on successful obstacle passes (score).
  // Phase 1: shrink openings until safe floor; Phase 2: raise travel speed.
  int openingForScore(uint32_t passed) const;
  float speedForScore(uint32_t passed) const;
  int currentOpening() const {return openingForScore(score);}
  float currentSpeed() const {return speedForScore(score);}
  uint32_t scoreAtMinimumOpening() const;
  void update(float dt);
  bool takeRecord(uint8_t &slot, uint32_t &value);
#ifdef ARCADE_NATIVE_TEST
  void injectPipe(float x,int gapY,int slot=1,int opening=0);
  void testSpawn(float x){spawn_(x);}
  void setBird(float y,float v=0);
#endif
private:
  uint32_t rng_=0xA17253u;
  int prevGap_=69;
  bool recordDirty_=false;
  uint8_t recordSlot_=0;
  uint32_t random_();
  int gap_(int opening);
  void spawn_(float x);
  void die_();
};
}
