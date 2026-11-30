#pragma once
#include "GameTypes.h"
#include <stdint.h>
namespace game {
struct WorldOption { GameId game; uint8_t biome; };
// The full upper-button cycle, centralised for future arcade changes.
constexpr WorldOption Worlds[] = {
  {GameId::Bird,0}, // 1: Overworld Meadow
  {GameId::Bird,1}, // 2: Nether Caverns
  {GameId::Dino,0}, // 3: Fossil Badlands
  {GameId::Dino,1}, // 4: Moonbase Siege
  {GameId::Stack,0}, // 5: Clockwork Foundry
  {GameId::Tetris,0}, // 6: Classic Tetris, portrait
  {GameId::Shooter,0}, // 7: Space Shooter, landscape
  {GameId::Racing,0} // 8: Traffic Racer, portrait
};
constexpr uint8_t WorldCount = sizeof(Worlds) / sizeof(Worlds[0]);
constexpr uint8_t nextWorld(uint8_t index) {return uint8_t((index+1)%WorldCount);}
static_assert(WorldCount==8, "Expected eight selectable games/environments");
}
