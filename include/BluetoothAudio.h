#pragma once

#include <stdint.h>

namespace audio {

// One Bluetooth Classic source is supported per process. Call update() often.
struct Device {
  char name[33];
  uint8_t address[6];
};

class BluetoothAudio {
public:
  using Device = audio::Device;
  void begin();
  void update();
  // Inquiry takes 10.24 seconds, plus any controller name-resolution time.
  // At most 12 candidate sinks are retained until the next scan.
  void scan();
  bool scanning() const;
  bool scanFailed() const;
  unsigned deviceCount() const;
  bool device(unsigned index, Device& out) const;
  void connect(unsigned index);
  bool connected() const;
  void setVolume(uint8_t percent);
  uint8_t volume() const;
  void play(uint16_t frequency, uint16_t durationMs);

private:
#ifdef ARCADE_NATIVE_TEST
  uint8_t volume_ = 50;
#endif
};

} // namespace audio
