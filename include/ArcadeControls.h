#pragma once
#include <stdint.h>

// Menu/input policy independent of Arduino or TFT_eSPI.
// - In Bird/Dino/Stack, top is ignored and bottom is the only action.
// - In Tetris/Shooter/Racing, both buttons are directional controls.
// - Holding BOTH buttons for a full second opens the selection menu.
// - A short dispatch delay on the lower button avoids an accidental game action
//   when the user presses lower just before upper while entering the menu.
// - In the menu, upper cycles, lower starts the highlighted game.
// - Chord and selection presses are consumed until both buttons are released.
namespace control {
enum class Event : uint8_t { None, Action, OpenMenu, Next, Select, Left, Right, Rotate, SoftDrop };
class ArcadeControls {
public:
  static constexpr uint32_t kChordHoldMs = 1000;
  static constexpr uint32_t kActionDelayMs = 60;
  static constexpr uint32_t kSoftDropStartMs = 350;
  static constexpr uint32_t kSoftDropRepeatMs = 90;
  static constexpr uint32_t kShooterRepeatMs = 42;
  static constexpr uint32_t kRacingRepeatMs = 220;

  void begin(bool startInMenu, bool ignoreUntilRelease = false) {
    menu_ = startInMenu;
    waitRelease_ = ignoreUntilRelease;
    chord_ = false;
    pending_ = false;
    chordSince_ = actionSince_ = 0;
    bottomSince_ = lastSoftDrop_ = lastMove_ = 0;
    pendingUpper_ = false;
    bottomTracking_ = false;
  }
  bool menuOpen() const { return menu_; }
  bool chordInProgress() const { return chord_; }
  bool gameplayPaused() const { return menu_ || chord_ || waitRelease_; }
  void consumeUntilReleased() {
    waitRelease_ = true;
    chord_ = false;
    pending_ = false;
  }

  Event update(uint32_t now, bool upperPress, bool lowerPress,
               bool upperDown, bool lowerDown, bool tetris = false, bool shooter = false, bool racing = false) {
    if (waitRelease_) {
      if (!upperDown && !lowerDown) waitRelease_ = false;
      return Event::None;
    }

    if (menu_) return updateMenu(upperPress, lowerPress, upperDown, lowerDown);

    // Detect the chord even if the two presses are not perfectly simultaneous.
    if ((upperDown && lowerDown) || chord_) return updateChord(now, upperDown && lowerDown, tetris);

    const bool directional = tetris || shooter || racing;
    // Upper is a strict no-op in Bird/Dino/Stack, but LEFT in the other games.
    if (upperDown && !directional) pending_ = false;
    if (directional && upperPress && !lowerDown) {
      pending_ = true;
      pendingUpper_ = true;
      actionSince_ = now;
      lastMove_ = now;
    }
    if (lowerPress && !upperDown) {
      pending_ = true;
      pendingUpper_ = false;
      actionSince_ = now;
      bottomTracking_ = true;
      bottomSince_ = now;
      lastSoftDrop_ = now;
      lastMove_ = now;
    }
    if (!lowerDown) bottomTracking_ = false;
    if (pending_ && uint32_t(now - actionSince_) >= kActionDelayMs) {
      pending_ = false;
      lastMove_ = now;
      return directional ? (pendingUpper_ ? Event::Left : Event::Right) : Event::Action;
    }
    // Space shooter: hold either direction to move repeatedly; weapon fires itself.
    // The pending 60ms chord window ensures an intended menu hold cannot steer.
    if ((shooter || racing) && !pending_ && (upperDown != lowerDown) &&
        uint32_t(now - lastMove_) >= (racing ? kRacingRepeatMs : kShooterRepeatMs)) {
      lastMove_ = now;
      return upperDown ? Event::Left : Event::Right;
    }
    // B short tap moves right; continued holding accelerates gravity.
    if (tetris && lowerDown && !upperDown && bottomTracking_ &&
        uint32_t(now - bottomSince_) >= kSoftDropStartMs &&
        uint32_t(now - lastSoftDrop_) >= kSoftDropRepeatMs) {
      lastSoftDrop_ = now;
      lastMove_ = now;
      return Event::SoftDrop;
    }
    return Event::None;
  }
private:
  Event updateMenu(bool upperPress, bool lowerPress, bool upperDown, bool lowerDown) {
    if (upperPress && !lowerDown) return Event::Next;
    if (lowerPress && !upperDown) {
      menu_ = false;
      consumeUntilReleased();
      return Event::Select;
    }
    return Event::None;
  }

  Event updateChord(uint32_t now, bool bothDown, bool tetris) {
    if (!bothDown) {
      // A short chord rotates in Tetris and is consumed in every other game.
      consumeUntilReleased();
      return tetris ? Event::Rotate : Event::None;
    }

    pending_ = false; // cancel an undelivered action
    if (!chord_) {
      chord_ = true;
      chordSince_ = now;
    }
    if (uint32_t(now - chordSince_) >= kChordHoldMs) {
      menu_ = true;
      consumeUntilReleased();
      return Event::OpenMenu;
    }
    return Event::None;
  }

  bool menu_ = false;
  bool waitRelease_ = false;
  bool chord_ = false;
  bool pending_ = false;
  uint32_t chordSince_ = 0;
  uint32_t actionSince_ = 0;
  uint32_t bottomSince_ = 0;
  uint32_t lastSoftDrop_ = 0;
  uint32_t lastMove_ = 0;
  bool pendingUpper_ = false;
  bool bottomTracking_ = false;
};
} // namespace control
