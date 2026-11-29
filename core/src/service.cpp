#include "rheinturm/service.hpp"
namespace rt {
static void check(bool ok, int code, const char *message) {
  if (!ok)
    throw Error(code, message);
}
bool Service::authorized(std::string cookie, double mono) const {
  return !session.token.empty() && mono < session.expires &&
         cookie == "rt_session=" + session.token;
}
Reply Service::handle(std::string method, std::string path, J b, std::string cookie,
                      std::string csrf, int64_t utc, double mono) {
  try {
    bool write = method != "GET";
    static const std::map<std::string, std::string> methods = {{"/auth/state", "GET"},
                                                               {"/auth/setup", "POST"},
                                                               {"/auth/login", "POST"},
                                                               {"/auth/session", "GET"},
                                                               {"/auth/logout", "POST"},
                                                               {"/auth/password", "POST"},
                                                               {"/status", "GET"},
                                                               {"/capabilities", "GET"},
                                                               {"/frame", "GET"},
                                                               {"/preview", "POST"},
                                                               {"/backup", "GET"},
                                                               {"/config/validate", "POST"},
                                                               {"/restore/validate", "POST"},
                                                               {"/restore", "POST"},
                                                               {"/time/manual", "POST"},
                                                               {"/time/sync", "POST"},
                                                               {"/diagnostics/start", "POST"},
                                                               {"/diagnostics/heartbeat", "POST"},
                                                               {"/diagnostics/stop", "POST"},
                                                               {"/network/scan", "POST"},
                                                               {"/network/configure", "POST"},
                                                               {"/network/reset", "POST"},
                                                               {"/system/restart", "POST"},
                                                               {"/system/factory-reset", "POST"},
                                                               {"/sim/fault", "POST"},
                                                               {"/sim/update", "POST"},
                                                               {"/update/status", "GET"}};
    auto rule = methods.find(path);
    if (rule != methods.end())
      check(method == rule->second, 405, "method not allowed");
    if (path == "/config" || path == "/mapping")
      check(method == "GET" || method == "PUT", 405, "method not allowed");
    if (path == "/auth/state")
      return {200, {{"setupRequired", credentials.empty()}, {"simulator", simulator}}};
    if (path == "/auth/setup" || path == "/auth/login") {
      check(mono >= blockedUntil, 429, "login backoff");
      check(b.contains("password") && b["password"].is_string(), 400, "password required");
      std::string password = b["password"];
      check(password.size() >= 12 && password.size() <= 128, 422, "password length 12..128");
      bool setup = path == "/auth/setup";
      bool ok = setup ? credentials.empty() && b.value("secret", std::string()) == setupSecret
                      : !credentials.empty() && kdf(password, credentials["salt"]) ==
                                                    credentials["hash"].get<std::string>();
      if (!ok) {
        attempts++;
        blockedUntil = mono + std::min(60, 1 << std::min(attempts, 6));
        throw Error(401, "credentials rejected");
      }
      if (setup) {
        auto salt = random();
        J next = {{"salt", salt}, {"hash", kdf(password, salt)}};
        check(saveAuth(next), 503, "auth persistence");
        credentials = next;
        setupSecret.clear();
      }
      attempts = 0;
      session = {random(), random(), mono + 3600};
      return {200,
              {{"csrf", session.csrf}},
              "rt_session=" + session.token + "; HttpOnly; SameSite=Strict; Path=/; Max-Age=3600"};
    }
    check(authorized(cookie, mono), 401, "authentication required");
    if (write)
      check(csrf == session.csrf, 403, "CSRF token");
    if (path == "/system/config-reset") {
      check(method == "POST", 405, "method not allowed");
      check(b.value("confirmed", false) &&
                kdf(b.value("password", std::string()), credentials["salt"]) ==
                    credentials["hash"].get<std::string>(),
            403, "password confirmation");
      auto next = defaults();
      next["revision"] = engine.config["revision"];
      return {200, engine.apply(next, engine.config["revision"])};
    }
    if (path == "/auth/session")
      return {200, {{"csrf", session.csrf}}};
    if (path == "/auth/logout") {
      session = {};
      engine.stopDiagnostic();
      return {200, {{"ok", true}}, "rt_session=; HttpOnly; SameSite=Strict; Path=/; Max-Age=0"};
    }
    if (path == "/auth/password") {
      check(!credentials.empty() && kdf(b.at("currentPassword"), credentials["salt"]) ==
                                        credentials["hash"].get<std::string>(),
            403, "password confirmation");
      std::string pw = b.at("password");
      check(pw.size() >= 12 && pw.size() <= 128, 422, "password length");
      auto salt = random();
      J n = {{"salt", salt}, {"hash", kdf(pw, salt)}};
      check(saveAuth(n), 503, "storage");
      credentials = n;
      session = {};
      return {200, {{"ok", true}}};
    }
    if (path == "/capabilities")
      return {200,
              {{"simulator", simulator},
               {"maxLeds", 256},
               {"effects", J::array({"solid", "daily_rainbow", "rainbow", "gradient"})},
               {"hardwareFeedback", false},
               {"otaSimulation", simulator}}};
    if (path == "/status")
      return {200,
              {{"version", version},
               {"simulator", simulator},
               {"uptime", mono},
               {"warnings", warnings},
               {"timeState", engine.timeState},
               {"lastSync", engine.lastSync},
               {"hardwareFeedback", false},
               {"update", update}}};
    if (path == "/frame")
      return {200, engine.frame(utc, mono)};
    if (path == "/preview")
      return {200, engine.preview(b, mono)};
    if (path == "/config" && method == "GET")
      return {200, engine.config};
    if (path == "/mapping/reference" && method == "GET")
      return {200, defaultMapping()};
    if (path == "/mapping" && method == "GET")
      return {200, engine.config["mapping"]};
    if (path == "/backup")
      return {200,
              {{"schemaVersion", 1},
               {"firmwareVersion", version},
               {"exportedUtc", engine.timeState == "unsynced" ? J(nullptr) : J(utc)},
               {"config", engine.config},
               {"credentialsIncluded", false}}};
    if (path == "/restore" || path == "/restore/validate") {
      check(b.value("schemaVersion", 0) == 1, 422, "unsupported backup schema");
      for (auto it = b.begin(); it != b.end(); ++it)
        check(it.key() == "schemaVersion" || it.key() == "firmwareVersion" ||
                  it.key() == "exportedUtc" || it.key() == "config" ||
                  it.key() == "credentialsIncluded" || it.key() == "confirmed",
              422, "unknown backup field");
    }
    if (path == "/config/validate" || path == "/restore/validate") {
      J c = path == "/restore/validate" ? b.at("config") : b;
      c = migrate(c);
      return {200,
              {{"valid", true},
               {"hardwareReconfirmation", c["mapping"] != engine.config["mapping"] ||
                                              c["hardware"] != engine.config["hardware"]},
               {"beforeRevision", engine.config["revision"]},
               {"after", c}}};
    }
    if ((path == "/config" && method == "PUT") || path == "/restore" ||
        (path == "/mapping" && method == "PUT")) {
      check(update["state"] != "receiving" && update["state"] != "pending_verification", 409,
            "update busy");
      J c = path == "/restore" ? b.at("config") : b;
      if (path == "/restore") {
        check(b.value("confirmed", false), 400, "restore confirmation");
        c["hardware"]["confirmed"] = false;
      }
      if (path == "/mapping") {
        c = engine.config;
        c["mapping"] = b.at("mapping");
        c["revision"] = b.at("revision");
      }
      uint64_t rev = c.at("revision");
      return {200, engine.apply(c, rev)};
    }
    if (path == "/diagnostics/start") {
      engine.startDiagnostic(b, mono);
      return {200, {{"expiresIn", 30}}};
    }
    if (path == "/diagnostics/heartbeat") {
      check(!engine.diagnostic.empty(), 409, "no diagnostic");
      engine.leaseUntil = mono + 10;
      return {200, {{"ok", true}}};
    }
    if (path == "/diagnostics/stop") {
      engine.stopDiagnostic();
      return {200, {{"ok", true}}};
    }
    if (path == "/time/manual") {
      int64_t t = b.at("timestampUtc");
      check(t >= 1577836800 && t <= 4102444800LL, 422, "UTC range");
      engine.manualOffset = t - utc;
      engine.timeState = "manual";
      return {200, {{"timeState", "manual"}}};
    }
    if (path == "/update/status")
      return {200, update};
    if (path == "/sim/fault") {
      check(simulator, 404, "not simulator");
      engine.storageFault = b.value("storage", false);
      if (b.contains("timeState")) {
        auto s = b["timeState"];
        check(s == "synced" || s == "holdover" || s == "unsynced" || s == "manual", 422,
              "timeState");
        engine.timeState = s;
      }
      return {200, {{"ok", true}}};
    }
    if (path == "/sim/update") {
      check(simulator, 404, "not simulator");
      std::string event = b.at("event");
      std::string state = update["state"];
      if (event == "begin") {
        check(state == "idle" || state == "failed" || state == "valid" || state == "rolled_back",
              409, "busy");
        engine.stopDiagnostic();
        update = {{"state", "receiving"}, {"simulation", true}};
      } else if (event == "abort" || event == "invalid")
        update["state"] = "failed";
      else if (event == "complete" && state == "receiving")
        update["state"] = "pending_verification";
      else if (event == "healthy" && state == "pending_verification")
        update["state"] = "valid";
      else if (event == "boot_fail" && state == "pending_verification")
        update["state"] = "rolled_back";
      else
        throw Error(409, "invalid update transition");
      return {200, update};
    }
    if (platform)
      return platform(path, b);
    throw Error(503, "unsupported capability");
  } catch (const Error &e) {
    return {e.status, {{"error", e.what()}, {"code", e.status}}};
  } catch (const std::exception &) {
    return {400, {{"error", "invalid payload"}, {"code", 400}}};
  }
}
} // namespace rt
