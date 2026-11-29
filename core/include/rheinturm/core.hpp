#pragma once
#include "json.hpp"
#include <array>
#include <cstdint>
#include <ctime>
#include <functional>
#include <string>
#include <vector>
namespace rt {
using J = nlohmann::json;
#include "rheinturm/version.hpp"
inline constexpr std::array<int, 6> sizes{2, 9, 5, 9, 5, 9};
inline constexpr std::array<const char *, 6> groups{"hours_tens",   "hours_ones",   "minutes_tens",
                                                    "minutes_ones", "seconds_tens", "seconds_ones"};
struct Error : std::runtime_error {
  int status;
  Error(int s, std::string m) : runtime_error(m), status(s) {}
};
std::array<int, 6> digits(int h, int m, int s);
J defaultMapping();
J defaults();
J migrate(J);
// PL9823 symbols at 20 MHz (50 ns/tick), high then low, MSB first.
struct LedPulse {
  uint16_t high, low;
};
std::vector<LedPulse> pl9823(const J &pixels, const std::string &order);
void validateMapping(const J &);
void validate(const J &);
std::string timezone(const std::string &);
tm local(int64_t utc, const std::string &zone);
J render(const J &config, int64_t utc, double monotonic, bool valid = true,
         const J &diagnostic = J::object());
class Controller {
public:
  J previousProfile = J::object();
  std::string renderedProfile;
  double transitionStart = 0;
  J config = defaults();
  J diagnostic = J::object();
  uint64_t sequence = 0;
  std::string timeState = "unsynced";
  double diagnosticUntil = 0, leaseUntil = 0;
  int64_t manualOffset = 0, lastSync = 0;
  bool storageFault = false;
  std::function<bool(const J &)> persist = [](const J &) { return true; };
  J apply(J next, uint64_t expected);
  J frame(int64_t utc, double mono);
  J preview(const J &, double mono);
  void startDiagnostic(J d, double mono);
  void stopDiagnostic();
};
} // namespace rt
