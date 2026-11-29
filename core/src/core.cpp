#include "rheinturm/core.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
namespace rt {
static void require(bool b, const std::string &e) {
  if (!b)
    throw Error(422, e);
}
static void keys(const J &j, std::initializer_list<const char *> allowed) {
  require(j.is_object(), "object required");
  for (auto it = j.begin(); it != j.end(); ++it) {
    bool ok = false;
    for (auto k : allowed)
      if (it.key() == k)
        ok = true;
    require(ok, "unknown field: " + it.key());
  }
}
static void number(const J &j, double lo, double hi) {
  require(j.is_number() && std::isfinite(j.get<double>()) && j >= lo && j <= hi,
          "number out of range");
}
static bool color(const J &j) {
  if (!j.is_string())
    return false;
  auto s = j.get<std::string>();
  return s.size() == 7 && s[0] == '#' &&
         s.find_first_not_of("0123456789abcdefABCDEF", 1) == std::string::npos;
}
std::array<int, 6> digits(int h, int m, int s) {
  require(h >= 0 && h < 24 && m >= 0 && m < 60 && s >= 0 && s < 60, "invalid time");
  return {h / 10, h % 10, m / 10, m % 10, s / 10, s % 10};
}
static J legacyMapping() {
  J ps = J::array();
  int i = 0;
  for (int g = 0; g < 6; g++) {
    for (int r = 0; r < sizes[g]; r++) {
      ps.push_back({{"id", std::string(groups[g]) + "_" + std::to_string(r)},
                    {"role", "clock"},
                    {"group", groups[g]},
                    {"rank", r},
                    {"ledIndices", J::array({i})},
                    {"y", i / 43.0}});
      i++;
    }
    if (g < 5) {
      ps.push_back({{"id", std::string("separator_") + groups[g]},
                    {"role", "separator"},
                    {"boundary", groups[g]},
                    {"signal", "none"},
                    {"ledIndices", J::array({i})},
                    {"y", i / 43.0}});
      i++;
    }
  }
  return {{"schemaVersion", 1}, {"ledCount", 44}, {"positions", ps}};
}
J defaultMapping() {
  J ps = J::array();
  int index = 1, row = 0;
  ps.push_back({{"id", "antenna"},
                {"role", "beacon"},
                {"ledIndices", J::array({0})},
                {"y", 0},
                {"color", "#FF0000"},
                {"enabled", true},
                {"brightness", 25}});
  for (int section = 0; section < 3; section++) {
    int physical = section == 0 ? 18 : section == 1 ? 15 : 27;
    int used = 0;
    for (int g = section * 2; g < section * 2 + 2; g++)
      for (int rank = 0; rank < sizes[g]; rank++) {
        ps.push_back({{"id", std::string(groups[g]) + "_" + std::to_string(rank)},
                      {"role", "clock"},
                      {"group", groups[g]},
                      {"rank", rank},
                      {"ledIndices", J::array({index++})},
                      {"y", row++ / 61.0}});
        used++;
      }
    for (; used < physical; used++)
      ps.push_back({{"id", "reserve_" + std::to_string(section) + "_" + std::to_string(used)},
                    {"role", "reserve"},
                    {"ledIndices", J::array({index++})},
                    {"y", row++ / 61.0}});
    if (section < 2) {
      J indices = J::array();
      for (int i = 0; i < 7; i++)
        indices.push_back(index++);
      ps.push_back({{"id", section == 0 ? "ring_upper" : "ring_lower"},
                    {"role", "separator"},
                    {"boundary", section == 0 ? "hours" : "minutes"},
                    {"signal", "both"},
                    {"ledIndices", indices},
                    {"y", row++ / 61.0},
                    {"enabled", true},
                    {"color", "#FF0000"},
                    {"brightness", 25}});
    }
  }
  return {{"schemaVersion", 2}, {"provisional", true}, {"ledCount", 75}, {"positions", ps}};
}
J migrate(J c) {
  // Validate the original first: migration must never turn invalid input into valid input.
  validate(c);
  if (c["mapping"] == legacyMapping()) {
    c["mapping"] = defaultMapping();
    c["hardware"]["confirmed"] = false;
    validate(c);
  }
  return c;
}
J defaults() {
  J p = {{"color", "#FFF2DC"},
         {"separatorColor", "#FF0000"},
         {"endColor", "#176B99"},
         {"brightness", 35},
         {"separatorBrightness", 70},
         {"effect", "solid"},
         {"speed", 0.02},
         {"direction", 1},
         {"saturation", 0.85},
         {"hue", 0},
         {"dailyStep", 7},
         {"spread", 0.3},
         {"transitionMs", 0},
         {"off", false}};
  J n = p;
  n["brightness"] = 8;
  n["color"] = "#FFBD78";
  return {{"schemaVersion", 1},
          {"revision", 0},
          {"mode", "auto"},
          {"timezone", "Europe/Berlin"},
          {"ntp", J::array({"pool.ntp.org", "time.cloudflare.com"})},
          {"nightStart", 1320},
          {"nightEnd", 420},
          {"minuteSignal", false},
          {"hourSignal", false},
          {"hostname", "rheinturm"},
          {"profiles", {{"day", p}, {"night", n}}},
          {"presets", J::array()},
          {"mapping", defaultMapping()},
          {"hardware",
           {{"board", "esp32-s3-devkit-8mb"},
            {"order", "RGB"},
            {"confirmed", false},
            {"budgetMa", 500},
            {"idleMa", 1},
            {"channelMa", 20},
            {"gamma", 2.2}}}};
}
void validateMapping(const J &m) {
  keys(m, {"schemaVersion", "ledCount", "positions", "provisional"});
  require((m.at("schemaVersion") == 1 || m.at("schemaVersion") == 2), "mapping schema");
  require(m.at("ledCount").is_number_integer(), "ledCount integer");
  int count = m.at("ledCount");
  require(count > 0 && count <= 256, "ledCount 1..256");
  require(m.at("positions").is_array() && m["positions"].size() <= 256, "positions");
  if (m.contains("provisional"))
    require(m["provisional"].is_boolean(), "provisional boolean");
  std::set<int> indices;
  std::set<std::string> ids;
  std::array<std::set<int>, 6> ranks;
  for (auto &p : m["positions"]) {
    keys(p, {"id", "role", "group", "rank", "ledIndices", "y", "boundary", "signal", "color",
             "enabled", "brightness"});
    auto id = p.at("id").get<std::string>();
    require(!id.empty() && id.size() <= 64 && ids.insert(id).second, "duplicate/invalid id");
    number(p.at("y"), 0, 1);
    auto role = p.at("role").get<std::string>();
    require(role == "clock" || role == "separator" || role == "auxiliary" || role == "reserve" ||
                role == "beacon",
            "role");
    if (role == "clock") {
      auto it = std::find(groups.begin(), groups.end(), p.at("group").get<std::string>());
      require(it != groups.end(), "group");
      int g = it - groups.begin();
      require(p.at("rank").is_number_integer(), "rank integer");
      int r = p["rank"];
      require(r >= 0 && r < sizes[g] && ranks[g].insert(r).second, "rank duplicate/bounds");
    } else {
      require(!p.contains("rank") && !p.contains("group"), "non-clock fields");
      if (role == "separator") {
        require(p.contains("boundary") && p["boundary"].is_string(), "boundary");
        auto s = p.value("signal", "none");
        require(s == "none" || s == "minute" || s == "hour" || s == "both", "signal");
      }
    }
    if (p.contains("enabled"))
      require(p["enabled"].is_boolean(), "enabled boolean");
    if (p.contains("brightness"))
      number(p["brightness"], 0, 100);
    if (p.contains("color"))
      require(color(p["color"]), "position color");
    require(p.at("ledIndices").is_array() && !p["ledIndices"].empty(), "indices empty");
    for (auto &v : p["ledIndices"]) {
      require(v.is_number_integer(), "index integer");
      int i = v;
      require(i >= 0 && i < count && indices.insert(i).second, "duplicate/index bounds");
    }
  }
  for (int g = 0; g < 6; g++)
    require(ranks[g].size() == size_t(sizes[g]), "missing clock ranks");
  if (m["schemaVersion"] == 2) {
    require(m.contains("provisional"), "mapping assembly status required");
    int clocks = 0, reserves = 0, rings = 0, beacons = 0;
    for (auto &p : m["positions"]) {
      auto role = p["role"];
      if (role == "clock") {
        clocks++;
        require(p["ledIndices"].size() == 1, "single clock LED");
      }
      if (role == "reserve") {
        reserves++;
        require(p["ledIndices"].size() == 1, "single reserve LED");
      }
      if (role == "separator") {
        rings++;
        require(p["ledIndices"].size() == 7, "seven ring LEDs");
      }
      if (role == "beacon") {
        beacons++;
        require(p["ledIndices"].size() == 1, "single beacon LED");
      }
    }
    require(clocks == 39 && reserves == 21 && rings == 2 && beacons == 1,
            "physical model cardinalities");
    require(indices.size() == size_t(count), "all physical LEDs must be assigned");
  }
}
std::string timezone(const std::string &z) {
  if (z == "Europe/Berlin")
    return "CET-1CEST,M3.5.0,M10.5.0/3";
  if (z == "Europe/London")
    return "GMT0BST,M3.5.0/1,M10.5.0/2";
  if (z == "America/New_York")
    return "EST5EDT,M3.2.0,M11.1.0";
  if (z == "Asia/Tokyo")
    return "JST-9";
  if (z == "UTC")
    return "UTC0";
  throw Error(422, "timezone");
}
tm local(int64_t utc, const std::string &z) {
  auto tz = timezone(z);
  setenv("TZ", tz.c_str(), 1);
  tzset();
  time_t t = utc;
  tm out{};
  localtime_r(&t, &out);
  return out;
}
static void profile(const J &p) {
  keys(p,
       {"color", "separatorColor", "endColor", "brightness", "separatorBrightness", "effect",
        "speed", "direction", "saturation", "hue", "dailyStep", "spread", "transitionMs", "off"});
  for (auto k : {"color", "separatorColor", "endColor"})
    require(color(p.at(k)), "RGB color");
  for (auto k : {"brightness", "separatorBrightness"})
    number(p.at(k), 0, 100);
  for (auto k : {"saturation", "spread"})
    number(p.at(k), 0, 1);
  number(p.at("speed"), 0, 1);
  number(p.at("direction"), -1, 1);
  number(p.at("hue"), 0, 360);
  number(p.at("dailyStep"), 0, 360);
  number(p.at("transitionMs"), 0, 5000);
  require(p.at("off").is_boolean(), "off boolean");
  auto e = p.at("effect");
  require(e == "solid" || e == "daily_rainbow" || e == "rainbow" || e == "gradient", "effect");
}
void validate(const J &c) {
  keys(c, {"schemaVersion", "revision", "mode", "timezone", "ntp", "nightStart", "nightEnd",
           "minuteSignal", "hourSignal", "hostname", "profiles", "presets", "mapping", "hardware"});
  require(c.at("schemaVersion") == 1, "unsupported schema");
  require(c.at("revision").is_number_unsigned() || c.at("revision").is_number_integer(),
          "revision");
  require(c["revision"] >= 0, "revision");
  auto mode = c.at("mode");
  require(mode == "auto" || mode == "day" || mode == "night" || mode == "off", "mode");
  timezone(c.at("timezone"));
  for (auto k : {"nightStart", "nightEnd"}) {
    require(c.at(k).is_number_integer(), "minute integer");
    number(c[k], 0, 1439);
  }
  require(c["nightStart"] != c["nightEnd"], "empty night interval");
  for (auto k : {"minuteSignal", "hourSignal"})
    require(c.at(k).is_boolean(), "signal boolean");
  auto host = c.at("hostname").get<std::string>();
  require(!host.empty() && host.size() < 33 &&
              host.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") == std::string::npos,
          "hostname");
  require(c.at("ntp").is_array() && c["ntp"].size() == 2, "two NTP servers");
  for (auto &s : c["ntp"]) {
    require(s.is_string(), "NTP string");
    auto v = s.get<std::string>();
    require(!v.empty() && v.size() < 128 &&
                v.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOP"
                                    "QRSTUVWXYZ0123456789.-") == std::string::npos,
            "NTP server");
  }
  keys(c.at("profiles"), {"day", "night"});
  profile(c["profiles"].at("day"));
  profile(c["profiles"].at("night"));
  require(c.at("presets").is_array() && c["presets"].size() <= 32, "presets limit");
  std::set<std::string> ids;
  for (auto &p : c["presets"]) {
    keys(p, {"id", "name", "profile"});
    auto id = p.at("id").get<std::string>();
    require(!id.empty() && id.size() <= 64 && ids.insert(id).second, "preset id");
    auto name = p.at("name").get<std::string>();
    require(!name.empty() && name.size() <= 64, "preset name");
    profile(p.at("profile"));
  }
  validateMapping(c.at("mapping"));
  auto &h = c.at("hardware");
  keys(h, {"board", "order", "confirmed", "budgetMa", "idleMa", "channelMa", "gamma"});
  require(h.at("board") == "esp32-s3-devkit-8mb", "board");
  require(h.at("order") == "GRB" || h.at("order") == "RGB", "order");
  require(h.at("confirmed").is_boolean(), "confirmed boolean");
  number(h.at("budgetMa"), 50, 10000);
  number(h.at("idleMa"), 0, 5);
  number(h.at("channelMa"), 1, 30);
  number(h.at("gamma"), 1, 3);
  require(h["budgetMa"].get<double>() >=
              h["idleMa"].get<double>() * c["mapping"]["ledCount"].get<int>(),
          "idle current exceeds budget");
}
using RGB = std::array<double, 3>;
static RGB rgb(std::string s) {
  return {double(std::stoi(s.substr(1, 2), 0, 16)), double(std::stoi(s.substr(3, 2), 0, 16)),
          double(std::stoi(s.substr(5, 2), 0, 16))};
}
static RGB hsv(double h, double sat) {
  h = h - std::floor(h);
  double x = h * 6;
  int i = int(x);
  double f = x - i, p = 255 * (1 - sat), q = 255 * (1 - sat * f), t = 255 * (1 - sat * (1 - f));
  switch (i % 6) {
  case 0:
    return {255, t, p};
  case 1:
    return {q, 255, p};
  case 2:
    return {p, 255, t};
  case 3:
    return {p, q, 255};
  case 4:
    return {t, p, 255};
  default:
    return {255, p, q};
  }
}
J render(const J &c, int64_t utc, double mono, bool valid, const J &d) {
  auto tm = local(utc, c["timezone"]);
  auto ds = digits(tm.tm_hour, tm.tm_min, tm.tm_sec);
  int minute = tm.tm_hour * 60 + tm.tm_min, start = c["nightStart"], end = c["nightEnd"];
  bool night = !valid || (start < end ? (minute >= start && minute < end)
                                      : (minute >= start || minute < end));
  std::string mode = c["mode"],
              active = (mode == "day" || mode == "night") ? mode : (night ? "night" : "day");
  auto p = c["profiles"][active];
  auto h = c["hardware"];
  bool enabled = mode != "off" && !p["off"].get<bool>();
  int count = c["mapping"]["ledCount"];
  std::vector<RGB> px(count, {0, 0, 0});
  auto base = rgb(p["color"]), sep = rgb(p["separatorColor"]), endc = rgb(p["endColor"]);
  std::string effect = p["effect"];
  bool diag = !d.empty();
  if (diag && d.value("type", std::string()) == "time") {
    J safe = c;
    safe["profiles"]["day"]["brightness"] = 8;
    safe["profiles"]["night"]["brightness"] = 8;
    auto timed = render(safe, d.at("timestampUtc"), mono, true, J::object());
    timed["diagnosticState"] = d;
    return timed;
  }
  for (auto &pos : c["mapping"]["positions"]) {
    std::string role = pos["role"];
    bool on = role == "separator";
    RGB col = sep;
    double b = p["brightness"].get<double>() / 100;
    if (role == "clock") {
      int g =
          std::find(groups.begin(), groups.end(), pos["group"].get<std::string>()) - groups.begin();
      on = valid && int(pos["rank"]) < ds[g];
      col = base;
      double y = pos["y"];
      if (effect == "gradient")
        for (int k = 0; k < 3; k++)
          col[k] = base[k] * (1 - y) + endc[k] * y;
      if (effect == "rainbow")
        col = hsv(p["hue"].get<double>() / 360 +
                      mono * p["speed"].get<double>() * p["direction"].get<double>() +
                      y * p["spread"].get<double>(),
                  p["saturation"]);
      if (effect == "daily_rainbow" && valid) {
        int year = tm.tm_year + 1900, month = tm.tm_mon + 1;
        year -= month <= 2;
        int era = (year >= 0 ? year : year - 399) / 400;
        unsigned yoe = unsigned(year - era * 400),
                 doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + tm.tm_mday - 1;
        double days = era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
        col = hsv((p["hue"].get<double>() + days * p["dailyStep"].get<double>()) / 360,
                  p["saturation"]);
      }
    } else if (role == "separator") {
      if (pos.contains("color"))
        col = rgb(pos["color"]);
      b *= p["separatorBrightness"].get<double>() / 100;
      auto signal = pos.value("signal", "none");
      if (valid && c["hourSignal"] == true && tm.tm_min == 0 &&
          (signal == "hour" || signal == "both"))
        col = {255, 80, 0};
      else if (valid && c["minuteSignal"] == true && tm.tm_sec == 0 &&
               (signal == "minute" || signal == "both"))
        col = {255, 220, 30};
    } else {
      on = pos.contains("color");
      if (on)
        col = rgb(pos["color"]);
    }
    if (role != "clock") {
      on = on && pos.value("enabled", true);
      if (pos.contains("brightness"))
        b = pos["brightness"].get<double>() / 100;
    }
    if (on && enabled)
      for (int i : pos["ledIndices"])
        for (int k = 0; k < 3; k++)
          px[i][k] = std::floor(std::pow(col[k] / 255, h["gamma"].get<double>()) * 255 * b);
  }
  if (diag) {
    for (auto &x : px)
      x = {0, 0, 0};
    std::string type = d.value("type", "locator");
    int selected = d.value("index", 0);
    if (type == "chase")
      selected = ((int((mono - d.value("startedMono", 0.0)) * d.value("speed", 2.0)) *
                   d.value("direction", 1)) %
                      count +
                  count) %
                 count;
    RGB col = rgb(d.value("color", std::string("#FF3000")));
    for (int i = 0; i < count; i++) {
      bool on = (type == "locator" || type == "chase")
                    ? i == selected
                    : type == "all" || type == "rgb" || type == "load";
      if (type == "group")
        for (auto &pos : c["mapping"]["positions"])
          if (pos.value("group", std::string("")) == d.value("group", std::string("")) ||
              pos["id"] == d.value("group", std::string("")) ||
              pos["role"] == d.value("group", std::string("")) ||
              (!d.value("group", std::string()).empty() &&
               pos.value("group", std::string()).rfind(d.value("group", std::string()) + "_", 0) ==
                   0))
            for (int x : pos["ledIndices"])
              if (x == i)
                on = true;
      if (on)
        for (int k = 0; k < 3; k++)
          px[i][k] = std::floor(col[k] * 0.08);
    }
  }
  if ((!h["confirmed"].get<bool>() && !diag) || mode == "off")
    for (auto &x : px)
      x = {0, 0, 0};
  double idle = count * h["idleMa"].get<double>(), dynamic = 0;
  for (auto &x : px)
    for (double v : x)
      dynamic += v / 255 * h["channelMa"].get<double>();
  double budget = h["budgetMa"];
  if (!h["confirmed"].get<bool>())
    budget = std::min(budget, 100.0);
  double scale = dynamic > 0 ? std::min(1.0, std::max(0.0, budget - idle) / dynamic) : 1;
  J pixels = J::array();
  double current = idle;
  for (auto &x : px) {
    J a = J::array();
    for (double v : x) {
      int n = int(std::floor(v * scale));
      a.push_back(n);
      current += n / 255.0 * h["channelMa"].get<double>();
    }
    pixels.push_back(a);
  }
  char clock[16];
  std::snprintf(clock, sizeof clock, "%02d:%02d:%02d", tm.tm_hour, tm.tm_min, tm.tm_sec);
  return {{"mappingRevision", c["revision"]},
          {"configRevision", c["revision"]},
          {"timestampUtc", valid ? J(utc) : J(nullptr)},
          {"localTime", valid ? clock : "--:--:--"},
          {"digits", valid ? J(ds) : J::array({0, 0, 0, 0, 0, 0})},
          {"operatingMode", mode},
          {"activeProfile", active},
          {"outputEnabled", enabled && (h["confirmed"] == true || diag)},
          {"diagnosticState", diag ? d : J(nullptr)},
          {"pixels", pixels},
          {"estimatedMa", current},
          {"limited", scale < 1},
          {"outputKind", "computed"}};
}
std::vector<LedPulse> pl9823(const J &pixels, const std::string &order) {
  require(order == "RGB" || order == "GRB", "wire color order");
  require(pixels.is_array() && pixels.size() <= 256, "wire pixel count");
  std::vector<LedPulse> pulses;
  pulses.reserve(pixels.size() * 24);
  for (auto &pixel : pixels) {
    require(pixel.is_array() && pixel.size() == 3, "wire pixel RGB");
    for (int channel :
         (order == "RGB" ? std::array<int, 3>{0, 1, 2} : std::array<int, 3>{1, 0, 2})) {
      require(pixel[channel].is_number_integer(), "wire channel integer");
      int value = pixel[channel];
      require(value >= 0 && value <= 255, "wire channel bounds");
      for (int bit = 7; bit >= 0; bit--)
        pulses.push_back(value & (1 << bit) ? LedPulse{27, 7} : LedPulse{7, 27});
    }
  }
  return pulses;
}
J Controller::apply(J next, uint64_t expected) {
  if (expected != config["revision"].get<uint64_t>())
    throw Error(409, "revision conflict");
  next = migrate(next);
  auto physicalMapping = [](J mapping) {
    for (auto &position : mapping["positions"])
      for (auto key : {"color", "brightness", "enabled"})
        position.erase(key);
    return mapping;
  };
  if (physicalMapping(next["mapping"]) != physicalMapping(config["mapping"]) || ([&] {
        auto a = next["hardware"], b = config["hardware"];
        a.erase("confirmed");
        b.erase("confirmed");
        return a != b;
      })())
    next["hardware"]["confirmed"] = false;
  next["revision"] = expected + 1;
  if (storageFault || !persist(next))
    throw Error(503, "storage commit failed");
  config = next;
  stopDiagnostic();
  return config;
}
J Controller::frame(int64_t utc, double mono) {
  if (!diagnostic.empty() && (mono >= diagnosticUntil || mono >= leaseUntil))
    stopDiagnostic();
  auto target = render(config, utc + manualOffset, mono, timeState != "unsynced", diagnostic);
  std::string active = target["activeProfile"];
  J effective = config;
  auto p = config["profiles"][active];
  if (renderedProfile.empty()) {
    renderedProfile = active;
    previousProfile = p;
  }
  if (active != renderedProfile) {
    previousProfile = config["profiles"][renderedProfile];
    renderedProfile = active;
    transitionStart = mono;
  }
  double duration = p["transitionMs"].get<double>() / 1000.0;
  if (duration > 0 && mono - transitionStart < duration && !previousProfile.empty()) {
    double t = std::clamp((mono - transitionStart) / duration, 0.0, 1.0);
    for (auto key : {"brightness", "separatorBrightness"})
      p[key] = previousProfile[key].get<double>() * (1 - t) + p[key].get<double>() * t;
    for (auto key : {"color", "separatorColor", "endColor"}) {
      auto a = rgb(previousProfile[key]), b = rgb(p[key]);
      char text[8];
      snprintf(text, sizeof text, "#%02X%02X%02X", int(a[0] * (1 - t) + b[0] * t),
               int(a[1] * (1 - t) + b[1] * t), int(a[2] * (1 - t) + b[2] * t));
      p[key] = text;
    }
    effective["profiles"][active] = p;
  }
  auto f = render(effective, utc + manualOffset, mono, timeState != "unsynced", diagnostic);
  f["sequence"] = ++sequence;
  f["timeState"] = timeState;
  return f;
}
J Controller::preview(const J &req, double mono) {
  int64_t utc = req.at("timestampUtc");
  require(utc >= 1577836800 && utc <= 4102444800LL, "UTC range");
  J c = req.value("config", config);
  validate(c);
  c["hardware"]["confirmed"] = true;
  auto f = render(c, utc, mono, true);
  f["preview"] = true;
  f["timeState"] = "preview";
  f["sequence"] = 0;
  return f;
}
void Controller::startDiagnostic(J d, double mono) {
  if (!diagnostic.empty())
    throw Error(409, "diagnostic busy");
  auto type = d.value("type", std::string("locator"));
  require(type == "locator" || type == "chase" || type == "all" || type == "rgb" ||
              type == "group" || type == "time" || type == "load",
          "diagnostic type");
  int i = d.value("index", 0);
  require(i >= 0 && i < config["mapping"]["ledCount"].get<int>(), "locator index");
  require(color(d.value("color", J("#FF3000"))), "diagnostic color");
  if (config["hardware"]["confirmed"] == false)
    require(type == "locator", "unconfirmed: single locator only");
  double duration = d.value("duration", 30.0);
  require(duration > 0 && duration <= (type == "load" ? 15 : 60), "duration");
  if (type == "time") {
    int64_t t = d.at("timestampUtc");
    require(t >= 1577836800 && t <= 4102444800LL, "UTC range");
  }
  if (type == "group") {
    auto group = d.at("group").get<std::string>();
    bool found = group == "hours" || group == "minutes" || group == "seconds" ||
                 group == "separator" || group == "auxiliary" || group == "reserve" ||
                 group == "beacon";
    for (auto &p : config["mapping"]["positions"])
      if (p["id"] == group || p.value("group", std::string()) == group)
        found = true;
    require(found, "diagnostic group");
  }
  number(d.value("speed", J(2.0)), 0.1, 20);
  require(d.value("direction", 1) == 1 || d.value("direction", 1) == -1, "diagnostic direction");
  d["startedMono"] = mono;
  diagnostic = d;
  diagnosticUntil = mono + duration;
  leaseUntil = mono + 10;
}
void Controller::stopDiagnostic() {
  diagnostic = J::object();
  diagnosticUntil = leaseUntil = 0;
}
} // namespace rt
