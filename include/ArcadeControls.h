#pragma once
#include <stdint.h>

// Menu/input policy independent of Arduino or TFT_eSPI.
// - In-game top press is ignored, bottom press is the only gameplay action.
// - Holding BOTH buttons for a full second opens the selection menu.
// - A short dispatch delay on the lower button avoids an accidental game action
//   when the user presses lower just before upper while entering the menu.
// - In the menu, upper cycles, lower starts the highlighted game.
// - Chord and selection presses are consumed until both buttons are released.
namespace control {
enum class Event : uint8_t { None, Action, OpenMenu, Next, Select };
class ArcadeControls {
public:
  static constexpr uint32_t kChordHoldMs = 1000;
  static constexpr uint32_t kActionDelayMs = 60;

  void begin(bool startInMenu, bool ignoreUntilRelease = false) {
    menu_ = startInMenu;
    waitRelease_ = ignoreUntilRelease;
    chord_ = false;
    pending_ = false;
    chordSince_ = actionSince_ = 0;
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
               bool upperDown, bool lowerDown) {
    if (waitRelease_) {
      if (!upperDown && !lowerDown) waitRelease_ = false;
      return Event::None;
    }

    if (menu_) {
      if (upperPress && !lowerDown) return Event::Next;
      if (lowerPress && !upperDown) {
        menu_ = false;
        consumeUntilReleased();
        return Event::Select;
      }
      return Event::None;
    }

    // Detect the chord even if the two presses are not perfectly simultaneous.
    if (upperDown && lowerDown) {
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

    if (chord_) {
      // Too short to open menu. Never turn an aborted chord into a flap,
      // double jump or block drop. Require release before accepting controls.
      consumeUntilReleased();
      return Event::None;
    }

    // The upper button alone is a strict no-op during games.
    if (upperDown) pending_ = false;
    if (lowerPress && !upperDown) {
      pending_ = true;
      actionSince_ = now;
    }
    if (pending_ && uint32_t(now - actionSince_) >= kActionDelayMs) {
      pending_ = false;
      return Event::Action;
    }
    return Event::None;
  }
private:
  bool menu_ = false;
  bool waitRelease_ = false;
  bool chord_ = false;
  bool pending_ = false;
  uint32_t chordSince_ = 0;
  uint32_t actionSince_ = 0;
};
} // namespace control
