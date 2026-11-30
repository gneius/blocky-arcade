#pragma once
#include <stdint.h>
namespace game {
enum class GameId : uint8_t { Bird, Dino, Stack, Tetris, Shooter, Racing };
enum class State : uint8_t { Ready, Playing, Dying, GameOver };
struct LevelInfo {
  const char* title;
  const char* shortTitle;
  float speed;
  int width;
  int gapOrHeight;
  int spacing;
};
}
