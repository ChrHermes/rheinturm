#include "rheinturm/led_test.hpp"
#include <iostream>
#include <stdexcept>
using namespace rt::ledtest;

namespace {
void check(bool condition) {
  if (!condition)
    throw std::runtime_error("LED test failed");
}
void pixel(const Pixel &p, unsigned r, unsigned g, unsigned b) {
  check(p.r == r && p.g == g && p.b == b);
}
void tail(const Frame &f, unsigned from) {
  for (unsigned i = from; i < maxLeds; ++i)
    pixel(f[i], 0, 0, 0);
}
} // namespace

int main() {
  Engine engine;
  Frame f;
  engine.render(1000, f);
  tail(f, 0); // Boot is always dark.
  Settings s{3, 100, 500, Pattern::alternating};
  check(engine.apply(s, 100));
  for (uint32_t t : {100U, 599U, 1100U}) {
    engine.render(t, f);
    for (unsigned i = 0; i < 3; ++i)
      pixel(f[i], 255, 0, 0);
    tail(f, 3);
  }
  for (uint32_t t : {600U, 1099U}) {
    engine.render(t, f);
    for (unsigned i = 0; i < 3; ++i)
      pixel(f[i], 0, 255, 0);
    tail(f, 3);
  }
  // Subtraction must survive the 32-bit millis rollover.
  check(engine.apply(s, 0xffffff00U));
  engine.render(0x000000f3U, f);
  pixel(f[0], 255, 0, 0);
  engine.render(0x000000f4U, f);
  pixel(f[0], 0, 255, 0);

  s.pattern = Pattern::chase;
  check(engine.apply(s, 10));
  for (unsigned step = 0; step < 7; ++step) {
    engine.render(10 + step * 500, f);
    for (unsigned i = 0; i < maxLeds; ++i)
      pixel(f[i], i == step % 3 ? 255 : 0, 0, 0);
  }
  for (Pattern pattern : {Pattern::red, Pattern::green, Pattern::blue, Pattern::white}) {
    s = {256, 100, 50, pattern};
    check(engine.apply(s, 0));
    engine.render(9876, f);
    for (const auto &p : f)
      pixel(p, pattern == Pattern::red || pattern == Pattern::white ? 255 : 0,
            pattern == Pattern::green || pattern == Pattern::white ? 255 : 0,
            pattern == Pattern::blue || pattern == Pattern::white ? 255 : 0);
  }
  // A shorter chain must clear previously lit pixels; brightness applied once.
  for (unsigned brightness = 0; brightness <= 100; ++brightness) {
    s = {1, brightness, 5000, Pattern::white};
    check(engine.apply(s, 0));
    engine.render(0, f);
    const unsigned level = (brightness * 255 + 50) / 100;
    pixel(f[0], level, level, level);
    tail(f, 1);
  }
  s.brightness = 5;
  check(engine.apply(s, 0));
  engine.render(0, f);
  pixel(f[0], 13, 13, 13);
  engine.stop();
  engine.render(0, f);
  tail(f, 0);

  for (Settings bad : {Settings{0, 5, 500, Pattern::red}, Settings{257, 5, 500, Pattern::red},
                       Settings{1, 101, 500, Pattern::red}, Settings{1, 5, 0, Pattern::red},
                       Settings{1, 5, 49, Pattern::red}, Settings{1, 5, 5001, Pattern::red},
                       Settings{1, 5, 500, static_cast<Pattern>(7)}}) {
    check(!engine.apply(bad, 0));
    check(engine.settings().pattern == Pattern::off);
    check(engine.settings().count == 1 && engine.settings().brightness == 5);
  }
  for (std::size_t i = 0; i < patternNames.size(); ++i) {
    Pattern p = Pattern::off;
    check(parsePattern(patternNames[i], p));
    check(static_cast<std::size_t>(p) == i);
    check(std::strcmp(name(p), patternNames[i]) == 0);
  }
  Pattern p = Pattern::blue;
  check(!parsePattern("RED", p) && p == Pattern::blue);
  check(!parsePattern("", p));
  std::cout
      << "LED patterns: boundaries, rollover, chase, tail clearing, brightness and validation OK\n";
}
