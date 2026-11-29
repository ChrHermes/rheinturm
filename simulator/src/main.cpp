#include "httplib.h"
#include "rheinturm/service.hpp"
#include <atomic>
#include <chrono>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <sys/stat.h>
#include <unistd.h>
using namespace rt;
static std::string hex(const unsigned char *p, size_t n) {
  static char h[] = "0123456789abcdef";
  std::string s;
  for (size_t i = 0; i < n; i++) {
    s += h[p[i] >> 4];
    s += h[p[i] & 15];
  }
  return s;
}
static std::string digest(const J &j) {
  auto input = j.dump();
  unsigned char output[32];
  unsigned n = 0;
  if (EVP_Digest(input.data(), input.size(), output, &n, EVP_sha256(), nullptr) != 1)
    throw Error(503, "digest");
  return hex(output, n);
}
static bool store(std::string path, const J &j) {
  try {
    auto tmp = path + ".tmp";
    {
      std::ofstream f(tmp);
      J document = j;
      if (j.contains("mapping"))
        document = {{"payload", j}, {"sha256", digest(j)}};
      f << document.dump();
      f.flush();
      if (!f)
        return false;
    }
    chmod(tmp.c_str(), 0600);
    int fd = open(tmp.c_str(), O_RDONLY);
    if (fd < 0)
      return false;
    fsync(fd);
    close(fd);
    if (std::filesystem::exists(path))
      std::filesystem::copy_file(path, path + ".previous",
                                 std::filesystem::copy_options::overwrite_existing);
    std::filesystem::rename(tmp, path);
    auto parent = std::filesystem::path(path).parent_path();
    int dirfd = open(parent.empty() ? "." : parent.c_str(), O_RDONLY);
    if (dirfd >= 0) {
      fsync(dirfd);
      close(dirfd);
    }
    return true;
  } catch (...) {
    return false;
  }
}
int main(int argc, char **argv) {
  if (argc > 1 && std::string(argv[1]) == "--defaults") {
    std::cout << defaults().dump(2) << std::endl;
    return 0;
  }
  if (argc > 1 && std::string(argv[1]) == "--golden") {
    auto c = defaults();
    c["hardware"]["confirmed"] = true;
    c["timezone"] = "UTC";
    c["mode"] = "day";
    std::cout << render(c, 1767270896, 42).dump(2) << std::endl;
    return 0;
  }
  umask(0077);
  int port = argc > 1 ? std::stoi(argv[1]) : 8080;
  std::string file = argc > 2 ? argv[2] : "simulator.store";
  Service s;
  std::mutex mu;
  auto began = std::chrono::steady_clock::now();
  auto mono = [&] {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count();
  };
  s.random = []() {
    unsigned char b[32];
    if (RAND_bytes(b, 32) != 1)
      throw std::runtime_error("random");
    return hex(b, 32);
  };
  s.kdf = [](std::string p, std::string salt) {
    unsigned char out[32];
    if (!PKCS5_PBKDF2_HMAC(p.data(), p.size(), (const unsigned char *)salt.data(), salt.size(),
                           100000, EVP_sha256(), 32, out))
      throw std::runtime_error("KDF");
    return hex(out, 32);
  };
  s.setupSecret = s.random();
  bool futureSchema = false;
  auto load = [&](std::string p) {
    std::ifstream f(p);
    J c;
    f >> c;
    if (c.contains("payload")) {
      if (c.at("sha256").get<std::string>() != digest(c.at("payload")))
        throw Error(422, "config integrity");
      c = c.at("payload").get<J>();
    }
    if (c.value("schemaVersion", 0) > 1)
      futureSchema = true;
    c = migrate(c);
    s.engine.config = c;
  };
  if (std::filesystem::exists(file)) {
    try {
      load(file);
    } catch (...) {
      std::cerr << "Config corrupt: recovering previous generation\n";
      s.warnings.push_back("Config corrupt; recovered previous generation or safe defaults");
      try {
        load(file + ".previous");
      } catch (...) {
        std::cerr << "Recovery failed; safe defaults\n";
      }
    }
  }
  if (std::filesystem::exists(file + ".auth")) {
    std::ifstream f(file + ".auth");
    f >> s.credentials;
  }
  s.engine.persist = [&](const J &c) { return !futureSchema && store(file, c); };
  s.saveAuth = [&](const J &c) { return store(file + ".auth", c); };
  s.engine.timeState = "manual";
  J virtualNetwork = {
      {"simulation", true}, {"state", "offline"}, {"ssid", nullptr}, {"rssi", nullptr}};
  bool ntpAvailable = true;
  s.platform = [&](std::string path, const J &b) -> Reply {
    if (path == "/time/sync") {
      if (!ntpAvailable || virtualNetwork["state"] != "connected")
        throw Error(503, "Virtual NTP/network unavailable");
      s.engine.timeState = "synced";
      s.engine.lastSync = time(nullptr);
      s.engine.manualOffset = 0;
      return {200, {{"simulation", true}, {"state", "synced"}}};
    }
    if (path == "/network/scan")
      return {200,
              {{"simulation", true},
               {"networks", J::array({{{"ssid", "Virtuelles Testnetz"}, {"rssi", nullptr}}})}}};
    if (path == "/network/configure") {
      auto ssid = b.at("ssid").get<std::string>();
      auto pw = b.at("password").get<std::string>();
      if (ssid.empty() || ssid.size() > 32 || pw.size() > 63)
        throw Error(422, "Wi-Fi credentials");
      virtualNetwork["state"] = "connected";
      virtualNetwork["ssid"] = ssid;
      return {200, virtualNetwork};
    }
    if (path == "/network/reset") {
      virtualNetwork["state"] = "offline";
      virtualNetwork["ssid"] = nullptr;
      if (s.engine.timeState == "synced")
        s.engine.timeState = "holdover";
      return {200, virtualNetwork};
    }
    if (path == "/network/status")
      return {200, virtualNetwork};
    if (path == "/sim/time") {
      int64_t t = b.at("timestampUtc");
      if (t < 1577836800 || t > 4102444800LL)
        throw Error(422, "UTC range");
      s.engine.manualOffset = t - time(nullptr);
      s.engine.timeState = "manual";
      return {200, {{"simulation", true}}};
    }
    if (path == "/sim/ntp") {
      ntpAvailable = b.at("available");
      if (!ntpAvailable && s.engine.timeState == "synced")
        s.engine.timeState = "holdover";
      return {200, {{"simulation", true}, {"available", ntpAvailable}}};
    }
    if (path == "/system/restart") {
      s.engine.stopDiagnostic();
      s.engine.timeState = "unsynced";
      s.engine.manualOffset = 0;
      s.session = {};
      return {200, {{"simulation", true}, {"restarted", true}}};
    }
    return {503, {{"error", "Hardware capability unavailable in simulator"}, {"path", path}}};
  };
  if (s.credentials.empty())
    std::cout << "Setup secret (local terminal only): " << s.setupSecret << std::endl;
  httplib::Server server;
  server.set_payload_max_length(65536);
  server.set_read_timeout(5);
  server.set_write_timeout(2);
  server.new_task_queue = []() { return new httplib::ThreadPool(8); };
  server.set_pre_routing_handler([&](const httplib::Request &req, httplib::Response &res) {
    std::string host = req.get_header_value("Host");
    auto origin = req.get_header_value("Origin");
    bool goodHost = host == "127.0.0.1:" + std::to_string(port) ||
                    host == "localhost:" + std::to_string(port) || host == "localhost:5173" ||
                    host == "127.0.0.1:5173";
    if (!goodHost || (!origin.empty() && origin != "http://" + host)) {
      res.status = 403;
      res.set_content("{\"error\":\"origin/host\"}", "application/json");
      return httplib::Server::HandlerResponse::Handled;
    }
    res.set_header("X-Content-Type-Options", "nosniff");
    res.set_header("Cache-Control", "no-store");
    res.set_header("Content-Security-Policy",
                   "default-src 'self'; style-src 'self' 'unsafe-inline'; "
                   "img-src 'self' data:; connect-src 'self'");
    return httplib::Server::HandlerResponse::Unhandled;
  });
  auto api = [&](const httplib::Request &req, httplib::Response &res) {
    std::lock_guard<std::mutex> l(mu);
    J b = J::object();
    try {
      if (!req.body.empty())
        b = J::parse(req.body);
    } catch (...) {
      res.status = 400;
      res.set_content("{\"error\":\"JSON\"}", "application/json");
      return;
    }
    auto r = s.handle(req.method, req.path.substr(7), b, req.get_header_value("Cookie"),
                      req.get_header_value("X-CSRF-Token"), time(nullptr), mono());
    res.status = r.status;
    if (!r.cookie.empty())
      res.set_header("Set-Cookie", r.cookie);
    res.set_content(r.body.dump(), "application/json");
  };
  std::atomic<int> clients{0};
  server.Get("/api/v1/events", [&](const httplib::Request &req, httplib::Response &res) {
    std::string cookie = req.get_header_value("Cookie");
    {
      std::lock_guard<std::mutex> l(mu);
      if (!s.authorized(cookie, mono())) {
        res.status = 401;
        return;
      }
    }
    if (clients.fetch_add(1) >= 3) {
      clients--;
      res.status = 503;
      return;
    }
    res.set_header("Cache-Control", "no-cache");
    res.set_chunked_content_provider(
        "text/event-stream",
        [&, cookie](size_t, httplib::DataSink &sink) {
          J f;
          {
            std::lock_guard<std::mutex> l(mu);
            if (!s.authorized(cookie, mono()))
              return false;
            f = s.engine.frame(time(nullptr), mono());
          }
          auto msg = "id: " + f["sequence"].dump() + "\nevent: frame\ndata: " + f.dump() + "\n\n";
          bool ok = sink.write(msg.data(), msg.size());
          std::this_thread::sleep_for(std::chrono::milliseconds(250));
          return ok;
        },
        [&](bool) { clients--; });
  });
  server.Get("/api/v1/.*", api);
  server.Post("/api/v1/.*", api);
  server.Put("/api/v1/.*", api);
  server.set_mount_point("/", "frontend/dist");
  std::cout << "Simulator: http://127.0.0.1:" << port << " (virtual output, host clock manual)"
            << std::endl;
  return server.listen("127.0.0.1", port) ? 0 : 1;
}
