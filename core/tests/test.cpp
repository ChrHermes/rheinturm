#include "rheinturm/service.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace rt;
int assertions = 0;
void testAt(bool b, int line) {
  assertions++;
  if (!b)
    throw std::runtime_error("assertion " + std::to_string(assertions) + " at line " +
                             std::to_string(line));
}
#define test(b) testAt((b), __LINE__)
template <class F> void rejects(F f, int status = 422) {
  try {
    f();
    test(false);
  } catch (const Error &e) {
    test(e.status == status);
  }
}
int main() {
  for (int t = 0; t < 86400; t++) {
    auto d = digits(t / 3600, t / 60 % 60, t % 60);
    char s[7];
    snprintf(s, 7, "%02d%02d%02d", t / 3600, t / 60 % 60, t % 60);
    for (int g = 0; g < 6; g++)
      test(d[g] == s[g] - '0');
  }
  rejects([] { digits(24, 0, 0); });
  rejects([] { digits(0, -1, 0); });
  J c = defaults();
  validate(c);
  auto m = c["mapping"];
  m["positions"][1]["ledIndices"] = m["positions"][0]["ledIndices"];
  rejects([&] { validateMapping(m); });
  m = defaultMapping();
  m["positions"][1]["rank"] = 1;
  rejects([&] { validateMapping(m); });
  m = defaultMapping();
  m["positions"][0]["y"] = 2;
  rejects([&] { validateMapping(m); });
  m = defaultMapping();
  m["positions"][0]["role"] = "invalid";
  rejects([&] { validateMapping(m); });
  Controller e;
  auto old = e.config;
  e.storageFault = true;
  rejects([&] { e.apply(old, 0); }, 503);
  test(e.config == old);
  e.storageFault = false;
  e.apply(old, 0);
  rejects([&] { e.apply(old, 0); }, 409);
  auto before = e.config;
  auto f = e.preview({{"timestampUtc", 1774780496}}, 0);
  test(f["preview"] == true && e.config == before && e.sequence == 0);
  e.startDiagnostic({{"type", "locator"}, {"index", 7}}, 0);
  auto df = e.frame(0, 1);
  for (int i = 0; i < 75; i++)
    test((df["pixels"][i] != J::array({0, 0, 0})) == (i == 7));
  e.frame(0, 11);
  test(e.diagnostic.empty());
  rejects([&] { e.startDiagnostic({{"type", "all"}}, 12); });
  c["hardware"]["confirmed"] = true;
  c["hardware"]["gamma"] = 1;
  c["mode"] = "day";
  auto a = render(c, 1774780496, 0);
  J rev = c;
  for (auto &p : rev["mapping"]["positions"])
    for (auto &i : p["ledIndices"])
      i = 74 - i.get<int>();
  auto b = render(rev, 1774780496, 0);
  for (int i = 0; i < 75; i++)
    test(a["pixels"][i] == b["pixels"][74 - i]);
  test(a["estimatedMa"].get<double>() <= 500);
  c["mode"] = "off";
  a = render(c, 1774780496, 0);
  for (auto &p : a["pixels"])
    test(p == J::array({0, 0, 0}));
  a = render(defaults(), 1774780496, 0, false);
  test(a["localTime"] == "--:--:--");
  for (auto &p : a["pixels"])
    test(p == J::array({0, 0, 0}));
  test(local(1774745999, "Europe/Berlin").tm_hour == 1);
  test(local(1774746000, "Europe/Berlin").tm_hour == 3);
  test(local(1792890000, "Europe/Berlin").tm_hour == 2);
  for (auto z : {"UTC", "Europe/London", "America/New_York", "Asia/Tokyo"})
    test(!rt::timezone(z).empty());
  Service svc;
  svc.random = []() { return "random-token"; };
  svc.kdf = [](std::string a, std::string b) { return a + b; };
  svc.setupSecret = "setup";
  auto call = [&](std::string p, J body = J::object(), std::string cookie = "",
                  std::string csrf = "") {
    return svc.handle("POST", p, body, cookie, csrf, 1774780496, 100);
  };
  test(svc.handle("GET", "/frame", J::object(), "", "", 1774780496, 100).status == 401);
  auto login = call("/auth/setup", {{"secret", "setup"}, {"password", "test-password-123"}});
  test(login.status == 200);
  test(call("/diagnostics/stop", {}, "rt_session=random-token").status == 403);
  test(call("/sim/update", {{"event", "begin"}}, "rt_session=random-token", "random-token")
           .body["state"] == "receiving");
  test(call("/sim/update", {{"event", "complete"}}, "rt_session=random-token", "random-token")
           .body["state"] == "pending_verification");
  test(call("/sim/update", {{"event", "boot_fail"}}, "rt_session=random-token", "random-token")
           .body["state"] == "rolled_back");

  for (auto name : {"reference", "reverse", "rings", "extra"}) {
    std::ifstream input(std::string(SOURCE_ROOT) + "/shared/fixtures/mapping-" + name + ".json");
    J mapping;
    input >> mapping;
    validateMapping(mapping);
    test(mapping["positions"].size() == (std::string(name) == "extra" ? 64 : 63));
  }
  {
    std::ifstream input(std::string(SOURCE_ROOT) + "/shared/fixtures/frame-123456.json");
    J expected;
    input >> expected;
    auto cfg = defaults();
    cfg["hardware"]["confirmed"] = true;
    cfg["timezone"] = "UTC";
    cfg["mode"] = "day";
    test(render(cfg, 1767270896, 42) == expected);
  }
  c = defaults();
  c["timezone"] = "UTC";
  c["hardware"]["confirmed"] = true;
  c["hardware"]["gamma"] = 1;
  c["mode"] = "day";
  for (auto effect : {"solid", "daily_rainbow", "rainbow", "gradient"}) {
    c["profiles"]["day"]["effect"] = effect;
    auto zero = render(c, 1767225600, 42);
    for (auto &pos : c["mapping"]["positions"])
      if (pos["role"] == "clock")
        for (int i : pos["ledIndices"])
          test(zero["pixels"][i] == J::array({0, 0, 0}));
    auto f1 = render(c, 1767270896, 42), f2 = render(c, 1767270896, 42);
    test(f1 == f2);
    auto reversed = c;
    for (auto &pos : reversed["mapping"]["positions"])
      for (auto &i : pos["ledIndices"])
        i = 74 - i.get<int>();
    auto rf = render(reversed, 1767270896, 42);
    for (int i = 0; i < 75; i++)
      test(f1["pixels"][i] == rf["pixels"][74 - i]);
  }
  c["mode"] = "auto";
  for (int minute = 0; minute < 1440; minute++) {
    auto f = render(c, 1767225600 + minute * 60, 0);
    test(f["activeProfile"] == ((minute >= 1320 || minute < 420) ? "night" : "day"));
  }
  c["nightStart"] = 600;
  c["nightEnd"] = 900;
  for (int minute = 0; minute < 1440; minute++) {
    auto f = render(c, 1767225600 + minute * 60, 0);
    test(f["activeProfile"] == ((minute >= 600 && minute < 900) ? "night" : "day"));
  }
  c["nightEnd"] = 600;
  rejects([&] { validate(c); });
  c = defaults();
  c["hardware"]["budgetMa"] = 50;
  c["hardware"]["idleMa"] = 2;
  rejects([&] { validate(c); });
  c = defaults();
  c["hardware"]["confirmed"] = true;
  c["profiles"]["day"]["brightness"] = 100;
  c["hardware"]["budgetMa"] = 80;
  c["mode"] = "day";
  auto limited = render(c, 1767270896, 0);
  test(limited["limited"] == true);
  test(limited["estimatedMa"].get<double>() <= 80);
  c = defaults();
  c["mapping"]["schemaVersion"] = 1;
  c["mapping"]["ledCount"] = 79;
  c["hardware"]["confirmed"] = true;
  validate(c);
  auto extra = render(c, 1767270896, 0);
  for (int i = 75; i < 79; i++)
    test(extra["pixels"][i] == J::array({0, 0, 0}));
  c = defaults();
  c["mapping"]["schemaVersion"] = 1;
  c["mapping"]["ledCount"] = 77;
  int next = 75;
  for (auto &pos : c["mapping"]["positions"])
    if (pos["role"] == "separator")
      pos["ledIndices"].push_back(next++);
  validate(c);
  c["hardware"]["confirmed"] = true;
  auto ring = render(c, 1767270896, 0);
  for (auto &pos : c["mapping"]["positions"])
    if (pos["role"] == "separator")
      test(ring["pixels"][pos["ledIndices"][0].get<int>()] ==
           ring["pixels"][pos["ledIndices"][1].get<int>()]);
  test(local(1792889999, "Europe/Berlin").tm_isdst == 1);
  test(local(1792890000, "Europe/Berlin").tm_isdst == 0);
  Controller transition;
  transition.config = defaults();
  transition.config["timezone"] = "UTC";
  transition.config["hardware"]["confirmed"] = true;
  transition.config["profiles"]["day"]["transitionMs"] = 1000;
  transition.config["profiles"]["night"]["transitionMs"] = 1000;
  transition.timeState = "manual";
  transition.frame(1767250800, 1);
  transition.frame(1767304800, 2);
  auto settled = transition.frame(1767304800, 4);
  auto immediate = render(transition.config, 1767304800, 4);
  test(settled["pixels"] == immediate["pixels"]);
  c = defaults();
  int clocks = 0, reserves = 0, rings = 0, beacons = 0, total = 0;
  for (auto &p : c["mapping"]["positions"]) {
    total += p["ledIndices"].size();
    clocks += p["role"] == "clock";
    reserves += p["role"] == "reserve";
    if (p["role"] == "separator") {
      rings++;
      test(p["ledIndices"].size() == 7);
    }
    beacons += p["role"] == "beacon";
  }
  test(total == 75 && clocks == 39 && reserves == 21 && rings == 2 && beacons == 1);
  test(c["mapping"]["provisional"] == true);
  c["hardware"]["confirmed"] = true;
  c["mode"] = "day";
  c["timezone"] = "UTC";
  auto physical = render(c, 1767225600, 0);
  for (auto &p : c["mapping"]["positions"])
    if (p["role"] == "reserve" || p["role"] == "clock")
      test(physical["pixels"][p["ledIndices"][0].get<int>()] == J::array({0, 0, 0}));
  test(physical["pixels"][0][0] > 0);
  c["mapping"]["positions"][0]["enabled"] = false;
  auto disabled = render(c, 1767225600, 0);
  test(disabled["pixels"][0] == J::array({0, 0, 0}));
  for (int i = 0; i < 75; i++) {
    auto located = render(c, 1767225600, 0, true, {{"type", "locator"}, {"index", i}});
    for (int j = 0; j < 75; j++)
      test((located["pixels"][j] != J::array({0, 0, 0})) == (i == j));
  }
  Controller controls;
  controls.config = c;
  auto toggled = c;
  toggled["mapping"]["positions"][0]["enabled"] = true;
  test(controls.apply(toggled, 0)["hardware"]["confirmed"] == true);
  auto malformed = c["mapping"];
  malformed["positions"][19]["ledIndices"].erase(0);
  rejects([&] { validateMapping(malformed); });
  J controlled = c;
  for (auto &p : controlled["mapping"]["positions"])
    if (p["id"] == "ring_upper") {
      p["enabled"] = false;
    }
  auto independent = render(controlled, 1767225600, 0);
  for (auto &p : controlled["mapping"]["positions"])
    if (p["role"] == "separator")
      for (int i : p["ledIndices"])
        test((independent["pixels"][i][0] > 0) == (p["id"] == "ring_lower"));
  c["mode"] = "off";
  auto dark = render(c, 1767225600, 0, true, {{"type", "all"}});
  for (auto &pixel : dark["pixels"])
    test(pixel == J::array({0, 0, 0}));
  std::ifstream legacyFile(std::string(SOURCE_ROOT) + "/shared/fixtures/config.legacy.json");
  J legacy;
  legacyFile >> legacy;
  auto undersizedBudget = legacy;
  undersizedBudget["hardware"]["budgetMa"] = 50;
  rejects([&] { migrate(undersizedBudget); });
  auto migrated = migrate(legacy);
  test(migrated["mapping"] == defaultMapping() && migrated["hardware"]["confirmed"] == false);
  test(migrated["profiles"] == legacy["profiles"] && migrate(migrated) == migrated);
  std::swap(legacy["mapping"]["positions"][0]["ledIndices"],
            legacy["mapping"]["positions"][1]["ledIndices"]);
  test(migrate(legacy) == legacy);
  for (auto order : {"RGB", "GRB"}) {
    auto wire = pl9823(J::array({J::array({128, 64, 1})}), order);
    test(wire.size() == 24);
    for (int bit = 0; bit < 24; bit++) {
      unsigned expected = std::string(order) == "RGB" ? 0x804001 : 0x408001;
      test(wire[bit].high == ((expected & (1u << (23 - bit))) ? 27 : 7));
      test(wire[bit].high + wire[bit].low == 34);
    }
  }
  test(pl9823(J(std::vector<J>(75, J::array({0, 0, 0}))), "RGB").size() == 1800);
  rejects([] { pl9823(J::array({J::array({256, 0, 0})}), "RGB"); });
  std::cout << assertions << " assertions passed\n";
}
