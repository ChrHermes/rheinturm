#pragma once
#include "core.hpp"
namespace rt {
struct Reply {
  int status = 200;
  J body;
  std::string cookie;
  Reply(int s, J b, std::string c = "") : status(s), body(std::move(b)), cookie(std::move(c)) {}
};
struct Session {
  std::string token, csrf;
  double expires = 0;
};
class Service {
public:
  Controller engine;
  J credentials = J::object();
  J warnings = J::array();
  std::string setupSecret;
  Session session;
  double blockedUntil = 0;
  int attempts = 0;
  bool simulator = true;
  J update = {{"state", "idle"}};
  std::function<std::string()> random;
  std::function<std::string(std::string, std::string)> kdf;
  std::function<bool(const J &)> saveAuth = [](const J &) { return true; };
  std::function<Reply(std::string, const J &)> platform;
  Reply handle(std::string method, std::string path, J body, std::string cookie, std::string csrf,
               int64_t utc, double mono);
  bool authorized(std::string cookie, double mono) const;
};
} // namespace rt
