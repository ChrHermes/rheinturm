#include "web_ui.hpp"
#include <Arduino.h>
#include <ESP8266WebServer.h>
#include <ESP8266WiFi.h>
#include <FastLED.h>
#include <algorithm>
#include <rheinturm/led_test.hpp>

#if defined(LED_TEST_BUILD_CHECK)
// Build-only environment: never includes credentials, never connects to Wi-Fi.
inline constexpr char wifiSsid[] = "";
inline constexpr char wifiPassword[] = "";
#elif __has_include("wifi.local.hpp")
#include "wifi.local.hpp"
#else
#error "Copy include/wifi.example.hpp to include/wifi.local.hpp and set Wi-Fi credentials locally."
#endif

namespace {
using namespace rt::ledtest;
constexpr uint8_t dataPin = 4; // NodeMCU D2, not the board-label number 2.
Engine engine;
Frame frame;
CRGB pixels[maxLeds];
CLEDController *leds;
ESP8266WebServer server(80);
unsigned lastCount = 1;
uint32_t lastFrame = 0, lastReconnect = 0;
bool dirty = true, wasConnected = false;

void output(uint32_t now) {
  engine.render(now, frame);
  bool changed = dirty;
  for (std::size_t i = 0; i < maxLeds; ++i) {
    const auto &p = frame[i];
    changed |= pixels[i].r != p.r || pixels[i].g != p.g || pixels[i].b != p.b;
    pixels[i] = CRGB(p.r, p.g, p.b);
  }
  if (changed) {
    // Send black to the formerly active tail before shortening future transfers.
    leds->setLeds(pixels, std::max(lastCount, engine.settings().count));
    FastLED.show();
    lastCount = engine.settings().count;
    dirty = false;
  }
}

bool localRequest(bool write = false) {
  const String ip = WiFi.localIP().toString();
  const String host = server.hostHeader();
  if (host != ip && host != ip + ":80") {
    server.send(403, "text/plain", "Bitte die IP-Adresse des Controllers verwenden.");
    return false;
  }
  // Cross-origin HTML forms cannot send this header. No CORS is enabled.
  if (write && server.header("X-Led-Test") != "1") {
    server.send(403, "text/plain", "Anfrage nicht erlaubt.");
    return false;
  }
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("X-Content-Type-Options", "nosniff");
  server.sendHeader("X-Frame-Options", "DENY");
  return true;
}

void state() {
  const auto &s = engine.settings();
  String json;
  json.reserve(128);
  json = "{\"count\":";
  json += s.count;
  json += ",\"brightness\":";
  json += s.brightness;
  json += ",\"period\":";
  json += s.periodMs;
  json += ",\"pattern\":\"";
  json += name(s.pattern);
  json += "\"}";
  server.send(200, "application/json", json);
}

bool number(const char *key, unsigned &value) {
  if (!server.hasArg(key))
    return false;
  const String text = server.arg(key);
  if (text.isEmpty() || text.length() > 5)
    return false;
  value = 0;
  for (std::size_t i = 0; i < text.length(); ++i) {
    if (text[i] < '0' || text[i] > '9')
      return false;
    value = value * 10 + unsigned(text[i] - '0');
  }
  return true;
}

void configureServer() {
  server.collectHeaders("X-Led-Test");
  server.on("/", HTTP_GET, [] {
    if (localRequest())
      server.send_P(200, "text/html; charset=utf-8", webUi);
  });
  server.on("/api/state", HTTP_GET, [] {
    if (localRequest())
      state();
  });
  server.on("/api/settings", HTTP_POST, [] {
    if (!localRequest(true))
      return;
    Settings next;
    if (server.args() != 4 || !number("count", next.count) ||
        !number("brightness", next.brightness) || !number("period", next.periodMs) ||
        !parsePattern(server.arg("pattern").c_str(), next.pattern) || !valid(next)) {
      server.send(422, "text/plain", "Ungueltige LED-Einstellungen.");
      return;
    }
    engine.apply(next, millis());
    dirty = true;
    output(millis());
    state();
  });
  server.on("/api/stop", HTTP_POST, [] {
    if (!localRequest(true))
      return;
    engine.stop();
    dirty = true;
    output(millis());
    state();
  });
  server.onNotFound([] { server.send(404, "text/plain", "Nicht gefunden."); });
  server.begin();
}
} // namespace

void setup() {
  Serial.begin(115200);
  leds = &FastLED.addLeds<PL9823, dataPin, RGB>(pixels, maxLeds);
  FastLED.setBrightness(255); // Brightness already applied by core.
  FastLED.setDither(0);
  FastLED.clear(true);    // Clear up to 256 attached LEDs even after a previous longer run.
  WiFi.persistent(false); // Credentials never written to the SDK Wi-Fi config area.
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.hostname("rheinturm-test");
  if (wifiSsid[0]) {
    WiFi.begin(wifiSsid, wifiPassword);
    Serial.println("\nLED-Test: WLAN-Verbindung wird aufgebaut.");
  } else {
    Serial.println("\nLED-Test: Build-Pruefung ohne WLAN-Zugangsdaten.");
  }
  configureServer();
}

void loop() {
  const uint32_t now = millis();
  const bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !wasConnected) {
    Serial.print("LED-Test: http://");
    Serial.println(WiFi.localIP());
  }
  if (!connected && wasConnected)
    Serial.println("LED-Test: WLAN getrennt, Muster laeuft weiter.");
  wasConnected = connected;
  if (!connected && wifiSsid[0] && uint32_t(now - lastReconnect) >= 30000) {
    lastReconnect = now;
    WiFi.reconnect();
  }
  server.handleClient();
  if (uint32_t(now - lastFrame) >= 20) {
    lastFrame = now;
    output(millis());
  }
  delay(1); // Let Wi-Fi and watchdog run; never wait for the pattern period.
}
