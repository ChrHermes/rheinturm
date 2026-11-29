#include "rheinturm/service.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace rt;
int assertions = 0;
void test(bool b) {
  assertions++;
  if (!b)
    throw std::runtime_error("assertion " + std::to_string(assertions));
}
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
  m["positions"][0]["rank"] = 1;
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
  for (int i = 0; i < 44; i++)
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
      i = 43 - i.get<int>();
  auto b = render(rev, 1774780496, 0);
  for (int i = 0; i < 44; i++)
    test(a["pixels"][i] == b["pixels"][43 - i]);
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
    test(mapping["positions"].size() == 44);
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
        i = 43 - i.get<int>();
    auto rf = render(reversed, 1767270896, 42);
    for (int i = 0; i < 44; i++)
      test(f1["pixels"][i] == rf["pixels"][43 - i]);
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
  c["hardware"]["budgetMa"] = 50;
  c["mode"] = "day";
  auto limited = render(c, 1767270896, 0);
  test(limited["limited"] == true);
  test(limited["estimatedMa"].get<double>() <= 50);
  c = defaults();
  c["mapping"]["ledCount"] = 48;
  c["hardware"]["confirmed"] = true;
  validate(c);
  auto extra = render(c, 1767270896, 0);
  for (int i = 44; i < 48; i++)
    test(extra["pixels"][i] == J::array({0, 0, 0}));
  c = defaults();
  c["mapping"]["ledCount"] = 49;
  int next = 44;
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
  std::cout << assertions << " assertions passed\n";
}
