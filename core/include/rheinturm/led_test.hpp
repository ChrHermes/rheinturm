#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace rt::ledtest {
inline constexpr std::size_t maxLeds = 256;
enum class Pattern { off, alternating, red, green, blue, white, chase };
inline constexpr std::array<const char *, 7> patternNames{"off",  "alternating", "red",  "green",
                                                          "blue", "white",       "chase"};

inline const char *name(Pattern pattern) { return patternNames[static_cast<std::size_t>(pattern)]; }
inline bool parsePattern(const char *text, Pattern &result) {
  for (std::size_t i = 0; i < patternNames.size(); ++i) {
    if (std::strcmp(text, patternNames[i]) == 0) {
      result = static_cast<Pattern>(i);
      return true;
    }
  }
  return false;
}

struct Settings {
  unsigned count = 1;
  unsigned brightness = 5; // Percent, applied exactly once in the renderer.
  unsigned periodMs = 500;
  Pattern pattern = Pattern::off;
};
inline bool valid(const Settings &s) {
  return s.count >= 1 && s.count <= maxLeds && s.brightness <= 100 && s.periodMs >= 50 &&
         s.periodMs <= 5000 && static_cast<unsigned>(s.pattern) < patternNames.size();
}

struct Pixel {
  uint8_t r = 0, g = 0, b = 0;
};
using Frame = std::array<Pixel, maxLeds>;

// Nonblocking, independent of browser, networking and the full clock engine.
class Engine {
  Settings settings_;
  uint32_t started_ = 0;

public:
  const Settings &settings() const { return settings_; }
  bool apply(const Settings &next, uint32_t now) {
    if (!valid(next))
      return false;
    settings_ = next;
    started_ = now;
    return true;
  }
  void stop() { settings_.pattern = Pattern::off; }
  void render(uint32_t now, Frame &frame) const {
    frame.fill({}); // Includes the tail after reducing the LED count.
    const uint32_t step = uint32_t(now - started_) / settings_.periodMs;
    const auto level = static_cast<uint8_t>((settings_.brightness * 255 + 50) / 100);
    Pixel color;
    switch (settings_.pattern) {
    case Pattern::off:
      return;
    case Pattern::alternating:
      color = step % 2 ? Pixel{0, level, 0} : Pixel{level, 0, 0};
      break;
    case Pattern::red:
    case Pattern::chase:
      color = {level, 0, 0};
      break;
    case Pattern::green:
      color = {0, level, 0};
      break;
    case Pattern::blue:
      color = {0, 0, level};
      break;
    case Pattern::white:
      color = {level, level, level};
      break;
    }
    if (settings_.pattern == Pattern::chase)
      frame[step % settings_.count] = color;
    else
      for (unsigned i = 0; i < settings_.count; ++i)
        frame[i] = color;
  }
};
} // namespace rt::ledtest
