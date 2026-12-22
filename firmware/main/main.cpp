#include "assets.hpp"
#include "driver/rmt_encoder.h"
#include "driver/rmt_tx.h"
#include "esp_app_desc.h"
#include "esp_app_format.h"
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esp_random.h"
#include "esp_rom_crc.h"
#include "esp_sntp.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "mbedtls/pkcs5.h"
#include "mdns.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "reference.hpp"
#include "rheinturm/service.hpp"
#include <algorithm>
#include <atomic>
#include <cstring>
using namespace rt;
static Service service;
static SemaphoreHandle_t lock;
static nvs_handle_t nvs;
static rmt_channel_handle_t ledChannel = nullptr;
static rmt_encoder_handle_t ledEncoder = nullptr;
static bool updating = false, networkUp = false;
static double apUntil = 0, retryAt = 0;
static int retries = 0;
static std::string deviceIp = "192.168.4.1";
static bool ledHealthy = true;
static J submitted = J::object();
static J scanResults = J::array();
static bool scanning = false;
static uint64_t renderTicks = 0;
static SemaphoreHandle_t applyDone;
static J hardwareRequest = J::object();
static bool hardwarePending = false, hardwareWaiting = false, hardwareOK = false;
static bool futureSchema = false;
static double restartAt = 0;
static double mono() { return esp_timer_get_time() / 1e6; }
struct Guard {
  Guard() { xSemaphoreTake(lock, portMAX_DELAY); }
  ~Guard() { xSemaphoreGive(lock); }
};
static std::string randomToken() {
  unsigned char b[32];
  esp_fill_random(b, sizeof b);
  char out[65];
  for (int i = 0; i < 32; i++)
    sprintf(out + i * 2, "%02x", b[i]);
  return out;
}
static std::string kdf(std::string password, std::string salt) {
  // API request owns the state lock. KDF uses only copied inputs and releases
  // it so the sole LED owner can continue rendering while authentication runs.
  xSemaphoreGive(lock);
  unsigned char b[32];
  mbedtls_md_context_t ctx;
  mbedtls_md_init(&ctx);
  mbedtls_md_setup(&ctx, mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), 1);
  int err = mbedtls_pkcs5_pbkdf2_hmac_ext(MBEDTLS_MD_SHA256, (const unsigned char *)password.data(),
                                          password.size(), (const unsigned char *)salt.data(),
                                          salt.size(), 100000, 32, b);
  mbedtls_md_free(&ctx);
  xSemaphoreTake(lock, portMAX_DELAY);
  if (err)
    throw Error(503, "KDF");
  char out[65];
  for (int i = 0; i < 32; i++)
    sprintf(out + i * 2, "%02x", b[i]);
  return out;
}
static J read(const char *key) {
  size_t n = 0;
  if (nvs_get_blob(nvs, key, nullptr, &n) != ESP_OK || n > 65536)
    return J::object();
  std::string s(n, '\0');
  if (nvs_get_blob(nvs, key, s.data(), &n) != ESP_OK)
    return J::object();
  try {
    return J::parse(s);
  } catch (...) {
    return J::object();
  }
}
static bool write(const char *key, const J &j) {
  auto s = j.dump();
  return nvs_set_blob(nvs, key, s.data(), s.size()) == ESP_OK && nvs_commit(nvs) == ESP_OK;
}
static void syncCallback(struct timeval *) {
  Guard g;
  service.engine.timeState = "synced";
  service.engine.lastSync = time(nullptr);
  service.engine.manualOffset = 0;
}
static void startSntp() {
  if (esp_sntp_enabled())
    esp_sntp_stop();
  esp_sntp_setoperatingmode(SNTP_OPMODE_POLL);
  static std::string servers[2];
  for (int i = 0; i < 2; i++) {
    servers[i] = service.engine.config["ntp"][i];
    esp_sntp_setservername(i, servers[i].data());
  }
  esp_sntp_set_time_sync_notification_cb(syncCallback);
  esp_sntp_set_sync_interval(3600000);
  esp_sntp_init();
}
struct WifiPair {
  char magic[4];
  struct {
    uint8_t ssid[32], password[64];
  } profiles[2];
  uint32_t crc;
};
static_assert(sizeof(WifiPair) == 200);
static const esp_partition_t *wifiPartition;
static WifiPair pairData{};
static bool paired = false;

static bool loadPair() {
  if (!wifiPartition ||
      esp_partition_read(wifiPartition, 0, &pairData, sizeof pairData) != ESP_OK ||
      memcmp(pairData.magic, "RTW1", 4) ||
      pairData.crc != esp_rom_crc32_le(0, reinterpret_cast<const uint8_t *>(&pairData),
                                       offsetof(WifiPair, crc)))
    return false;
  for (const auto &profile : pairData.profiles) {
    auto length = strnlen(reinterpret_cast<const char *>(profile.password), 64);
    if (!profile.ssid[0] || length < 8 || length > 63)
      return false;
  }
  return true;
}

static esp_err_t selectProfile() {
  const auto &profile = pairData.profiles[retries % 2];
  wifi_config_t cfg{};
  memcpy(cfg.sta.ssid, profile.ssid, sizeof profile.ssid);
  memcpy(cfg.sta.password, profile.password, sizeof profile.password);
  cfg.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
  return esp_wifi_set_config(WIFI_IF_STA, &cfg);
}

static void wifiEvent(void *, esp_event_base_t base, int32_t id, void *data) {
  Guard g;
  if (base == WIFI_EVENT && id == WIFI_EVENT_SCAN_DONE) {
    uint16_t count = 16;
    wifi_ap_record_t aps[16];
    esp_wifi_scan_get_ap_records(&count, aps);
    scanResults = J::array();
    for (int i = 0; i < count; i++)
      scanResults.push_back({{"ssid", (char *)aps[i].ssid}, {"rssi", aps[i].rssi}});
    scanning = false;
  }
  if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
    retries = networkUp ? 0 : retries + 1;
    networkUp = false;
    if (service.engine.timeState == "synced")
      service.engine.timeState = "holdover";
    retryAt = mono() + std::min(60, 1 << std::min(retries, 6));
  }
  if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
    auto e = (ip_event_got_ip_t *)data;
    char ip[16];
    snprintf(ip, sizeof ip, IPSTR, IP2STR(&e->ip_info.ip));
    deviceIp = ip;
    networkUp = true;
    retries = 0;
    retryAt = 0;
    startSntp();
  }
}
static void setupAP() {
  auto token = randomToken();
  std::string ssid = "Rheinturm-" + token.substr(0, 4), password = token.substr(4, 16);
  wifi_config_t ap{};
  strncpy((char *)ap.ap.ssid, ssid.c_str(), 32);
  strncpy((char *)ap.ap.password, password.c_str(), 63);
  ap.ap.ssid_len = ssid.size();
  ap.ap.channel = 1;
  ap.ap.max_connection = 2;
  ap.ap.authmode = WIFI_AUTH_WPA2_PSK;
  ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_APSTA));
  ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &ap));
  apUntil = mono() + 900;
  printf("Setup AP: %s, temporary password: %s\n", ssid.c_str(), password.c_str());
}
static esp_err_t output(const J &cfg, const J &f) {
  if (!ledChannel) {
    rmt_tx_channel_config_t tx{};
    tx.gpio_num = gpio_num_t(LED_GPIO);
    tx.clk_src = RMT_CLK_SRC_DEFAULT;
    tx.resolution_hz = 20000000;
    tx.mem_block_symbols = RMT_DMA ? 1024 : 256;
    tx.trans_queue_depth = 1;
    tx.flags.with_dma = RMT_DMA;
    auto error = rmt_new_tx_channel(&tx, &ledChannel);
    if (error != ESP_OK)
      return error;
    rmt_copy_encoder_config_t copy{};
    error = rmt_new_copy_encoder(&copy, &ledEncoder);
    if (error == ESP_OK)
      error = rmt_enable(ledChannel);
    if (error != ESP_OK) {
      if (ledEncoder)
        rmt_del_encoder(ledEncoder);
      rmt_del_channel(ledChannel);
      ledEncoder = nullptr;
      ledChannel = nullptr;
      return error;
    }
  }
  // Explicit PL9823 timing, rather than the shorter WS2812 bit period.
  // Clear the tail of a previously longer chain when an older/custom profile is loaded.
  static size_t longestChain = 0;
  J wirePixels = f["pixels"];
  longestChain = std::max(longestChain, wirePixels.size());
  while (wirePixels.size() < longestChain)
    wirePixels.push_back(J::array({0, 0, 0}));
  auto pulses = pl9823(wirePixels, cfg["hardware"]["order"]);
  static std::vector<rmt_symbol_word_t> symbols;
  symbols.resize(pulses.size() + 1);
  for (size_t i = 0; i < pulses.size(); i++) {
    symbols[i].level0 = 1;
    symbols[i].duration0 = pulses[i].high;
    symbols[i].level1 = 0;
    symbols[i].duration1 = pulses[i].low;
  }
  // 200 us low latch interval; both halves are low.
  symbols.back().level0 = symbols.back().level1 = 0;
  symbols.back().duration0 = symbols.back().duration1 = 2000;
  rmt_transmit_config_t transmit{};
  auto error = rmt_transmit(ledChannel, ledEncoder, symbols.data(),
                            symbols.size() * sizeof(rmt_symbol_word_t), &transmit);
  if (error != ESP_OK)
    return error;
  return rmt_tx_wait_all_done(ledChannel, -1);
}
static void renderTask(void *) {
  TickType_t last = xTaskGetTickCount();
  for (;;) {
    {
      Guard g;
      auto f = service.engine.frame(time(nullptr), mono());
      if (hardwarePending) {
        auto off = hardwareRequest;
        off["mode"] = "off";
        auto blank = render(off, time(nullptr), mono(), false);
        hardwareOK = output(off, blank) == ESP_OK;
        if (hardwareOK)
          submitted = blank;
        if (hardwareWaiting) {
          hardwareWaiting = false;
          xSemaphoreGive(applyDone);
        }
      } else if (updating) {
        auto off = service.engine.config;
        off["mode"] = "off";
        ledHealthy = output(off, render(off, time(nullptr), mono(), false)) == ESP_OK;
      } else
        ledHealthy = output(service.engine.config, f) == ESP_OK;
      if (ledHealthy && !updating && !hardwarePending)
        submitted = f;
      if (service.engine.timeState == "synced" && time(nullptr) - service.engine.lastSync > 7200)
        service.engine.timeState = "holdover";
      renderTicks++;
      if (!networkUp && retryAt > 0 && mono() > retryAt) {
        if ((!paired || selectProfile() == ESP_OK) && esp_wifi_connect() == ESP_OK)
          retryAt = mono() + 60;
        else
          retryAt = mono() + 5;
      }
      if (apUntil > 0 && mono() > apUntil) {
        esp_wifi_set_mode(WIFI_MODE_STA);
        apUntil = 0;
      }
      if (restartAt > 0 && mono() > restartAt)
        esp_restart();
    }
    vTaskDelayUntil(&last, pdMS_TO_TICKS(33));
  }
}
static std::string header(httpd_req_t *r, const char *name) {
  size_t n = httpd_req_get_hdr_value_len(r, name);
  if (n > 1024)
    return "";
  std::string s(n + 1, '\0');
  if (httpd_req_get_hdr_value_str(r, name, s.data(), s.size()) != ESP_OK)
    return "";
  s.resize(n);
  return s;
}
static esp_err_t send(httpd_req_t *r, Reply result) {
  auto body = result.body.dump();
  std::string code = std::to_string(result.status) + " " + (result.status == 200 ? "OK" : "Error");
  httpd_resp_set_status(r, code.c_str());
  httpd_resp_set_type(r, "application/json");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  if (!result.cookie.empty())
    httpd_resp_set_hdr(r, "Set-Cookie", result.cookie.c_str());
  return httpd_resp_send(r, body.data(), body.size());
}
static esp_err_t upload(httpd_req_t *r) {
  const esp_partition_t *target = esp_ota_get_next_update_partition(nullptr);
  if (!target ||
      r->content_len < sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t) +
                           sizeof(esp_app_desc_t) ||
      r->content_len > target->size)
    return send(r, {422, {{"error", "image size"}}});
  if (header(r, "X-Update-Confirm") != "yes")
    return send(r, {400, {{"error", "confirmation required"}}});
  esp_ota_handle_t handle = 0;
  {
    Guard g;
    if (updating)
      return send(r, {409, {{"error", "busy"}}});
    updating = true;
    service.engine.stopDiagnostic();
    service.update = {{"state", "receiving"}};
  }
  char buf[4096];
  size_t remaining = r->content_len;
  esp_err_t err = esp_ota_begin(target, r->content_len, &handle);
  bool first = true;
  while (err == ESP_OK && remaining) {
    int got = 0;
    if (first) {
      const size_t headerBytes =
          sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t) + sizeof(esp_app_desc_t);
      while (size_t(got) < headerBytes) {
        int n = httpd_req_recv(r, buf + got, headerBytes - got);
        if (n <= 0) {
          got = -1;
          break;
        }
        got += n;
      }
    } else
      got = httpd_req_recv(r, buf, std::min(remaining, sizeof buf));
    if (got <= 0) {
      err = ESP_FAIL;
      break;
    }
    if (first) {
      if (got < int(sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t) +
                    sizeof(esp_app_desc_t))) {
        err = ESP_FAIL;
        break;
      }
      auto image = (esp_image_header_t *)buf;
      auto desc =
          (esp_app_desc_t *)(buf + sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t));
      if (image->magic != ESP_IMAGE_HEADER_MAGIC || image->chip_id != CONFIG_IDF_FIRMWARE_CHIP_ID ||
          strncmp(desc->project_name, "rheinturm", 32) != 0) {
        err = ESP_FAIL;
        break;
      }
      first = false;
    }
    err = esp_ota_write(handle, buf, got);
    remaining -= got;
  }
  if (err == ESP_OK)
    err = esp_ota_end(handle);
  else if (handle)
    esp_ota_abort(handle);
  if (err == ESP_OK)
    err = esp_ota_set_boot_partition(target);
  {
    Guard g;
    updating = false;
    service.update = {{"state", err == ESP_OK ? "pending_verification" : "failed"}};
    if (err == ESP_OK)
      restartAt = mono() + 2;
  }
  return send(r, {err == ESP_OK ? 200 : 422,
                  {{"state", err == ESP_OK ? "pending_verification" : "failed"}}});
}
static std::atomic<int> sseClients{0};
struct Stream {
  httpd_req_t *request;
  std::string cookie;
};
static void streamTask(void *arg) {
  auto stream = static_cast<Stream *>(arg);
  auto req = stream->request;
  httpd_resp_set_type(req, "text/event-stream");
  httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
  while (true) {
    J frame;
    {
      Guard g;
      if (!service.authorized(stream->cookie, mono()))
        break;
      frame = service.engine.frame(time(nullptr), mono());
      frame["outputKind"] = "computed";
      frame["driverHealthy"] = ledHealthy;
      frame["submittedFrame"] = submitted;
    }
    auto message =
        "id: " + frame["sequence"].dump() + "\nevent: frame\ndata: " + frame.dump() + "\n\n";
    if (httpd_resp_send_chunk(req, message.data(), message.size()) != ESP_OK)
      break;
    vTaskDelay(pdMS_TO_TICKS(250));
  }
  httpd_resp_send_chunk(req, nullptr, 0);
  httpd_req_async_handler_complete(req);
  delete stream;
  sseClients--;
  vTaskDelete(nullptr);
}
static esp_err_t route(httpd_req_t *r) {
  std::string path = r->uri;
  auto q = path.find('?');
  if (q != std::string::npos)
    path.resize(q);
  auto host = header(r, "Host"), origin = header(r, "Origin");
  bool hostOK = host == deviceIp || host == "192.168.4.1" ||
                host == service.engine.config["hostname"].get<std::string>() + ".local";
  if (!hostOK || (!origin.empty() && origin != "http://" + host))
    return send(r, {403, {{"error", "host/origin rejected"}}});
  httpd_resp_set_hdr(r, "X-Content-Type-Options", "nosniff");
  httpd_resp_set_hdr(r, "Content-Security-Policy",
                     "default-src 'self'; style-src 'self' 'unsafe-inline'; "
                     "img-src 'self' data:; connect-src 'self'");
  if (path.rfind("/api/v1/", 0) != 0) {
    if (path == "/")
      path = "/index.html";
    for (auto &a : assets)
      if (path == a.path) {
        httpd_resp_set_type(r, a.mime);
        httpd_resp_set_hdr(r, "Content-Encoding", "gzip");
        httpd_resp_set_hdr(r, "Cache-Control",
                           path == "/index.html" ? "no-store"
                                                 : "public,max-age=31536000,immutable");
        return httpd_resp_send(r, (const char *)a.data, a.size);
      }
    return httpd_resp_send_err(r, HTTPD_404_NOT_FOUND, "not found");
  }
  auto cookie = header(r, "Cookie"), csrf = header(r, "X-CSRF-Token");
  if (path == "/api/v1/events") {
    {
      Guard g;
      if (!service.authorized(cookie, mono()))
        return send(r, {401, {{"error", "authentication required"}}});
    }
    if (sseClients.fetch_add(1) >= 2) {
      sseClients--;
      return send(r, {503, {{"error", "SSE capacity"}}});
    }
    httpd_req_t *async = nullptr;
    if (httpd_req_async_handler_begin(r, &async) != ESP_OK) {
      sseClients--;
      return ESP_FAIL;
    }
    auto context = new Stream{async, cookie};
    if (xTaskCreate(streamTask, "sse", 12288, context, 2, nullptr) != pdPASS) {
      delete context;
      sseClients--;
      httpd_req_async_handler_complete(async);
      return ESP_FAIL;
    }
    return ESP_OK;
  }
  if (path == "/api/v1/update") {
    bool auth;
    {
      Guard g;
      auth = service.authorized(cookie, mono()) && csrf == service.session.csrf;
    }
    if (!auth)
      return send(r, {403, {{"error", "auth/CSRF"}}});
    return upload(r);
  }
  if (r->content_len > 65536)
    return send(r, {413, {{"error", "payload limit"}}});
  std::string data(r->content_len, '\0');
  size_t n = 0;
  while (n < data.size()) {
    int got = httpd_req_recv(r, data.data() + n, data.size() - n);
    if (got <= 0)
      return ESP_FAIL;
    n += got;
  }
  J body = J::object();
  try {
    if (!data.empty())
      body = J::parse(data);
  } catch (...) {
    return send(r, {400, {{"error", "JSON"}}});
  }
  Guard g;
  if (updating && r->method != HTTP_GET)
    return send(r, {409, {{"error", "update busy"}}});
  auto result = service.handle(r->method == HTTP_GET   ? "GET"
                               : r->method == HTTP_PUT ? "PUT"
                                                       : "POST",
                               path.substr(7), body, cookie, csrf, time(nullptr), mono());
  if ((path == "/api/v1/config" || path == "/api/v1/restore") && r->method != HTTP_GET &&
      result.status == 200) {
    mdns_hostname_set(service.engine.config["hostname"].get<std::string>().c_str());
    if (networkUp)
      startSntp();
  }
  if (path == "/api/v1/status" && result.status == 200) {
    result.body["board"] = {{"chip", CONFIG_IDF_TARGET},
                            {"flashMiB", FLASH_MIB},
                            {"ledGpio", LED_GPIO},
                            {"dma", RMT_DMA}};
  }
  if (path == "/api/v1/frame" && result.status == 200) {
    result.body["outputKind"] = "computed";
    result.body["submittedFrame"] = submitted;
    result.body["driverHealthy"] = ledHealthy;
  }
  return send(r, result);
}
extern "C" void app_main() {
  lock = xSemaphoreCreateMutex();
  applyDone = xSemaphoreCreateBinary();
  ESP_ERROR_CHECK(nvs_flash_init());
  ESP_ERROR_CHECK(nvs_open("rheinturm", NVS_READWRITE, &nvs));
  service.simulator = false;
  service.random = randomToken;
  service.kdf = kdf;
  service.setupSecret = randomToken();
  service.credentials = read("auth");
  if (service.credentials.empty())
    printf("Setup secret (USB only): %s\n", service.setupSecret.c_str());
  auto a = read("configA"), b = read("configB");
  futureSchema = (a.value("schemaVersion", 0) > 1 || b.value("schemaVersion", 0) > 1);
  if (futureSchema)
    service.warnings.push_back(
        "Future config schema preserved; writes disabled until explicit recovery");
  bool va = false, vb = false;
  try {
    a = migrate(a);
    va = true;
  } catch (...) {
  }
  try {
    b = migrate(b);
    vb = true;
  } catch (...) {
  }
  if (!va && !vb && (!a.empty() || !b.empty()))
    service.warnings.push_back("Configuration invalid; safe defaults active");
  if (va || vb)
    service.engine.config = va && (!vb || a["revision"] >= b["revision"]) ? a : b;
  service.saveAuth = [](const J &j) { return write("auth", j); };
  service.engine.persist = [](const J &j) {
    if (futureSchema)
      return false;
    hardwareRequest = j;
    hardwarePending = true;
    hardwareWaiting = true;
    xSemaphoreGive(lock);
    bool ready = xSemaphoreTake(applyDone, pdMS_TO_TICKS(2000)) == pdTRUE;
    xSemaphoreTake(lock, portMAX_DELAY);
    if (!ready || !hardwareOK) {
      hardwarePending = false;
      hardwareWaiting = false;
      return false;
    }
    xSemaphoreGive(lock);
    bool ok = write(j["revision"].get<uint64_t>() % 2 ? "configB" : "configA", j);
    xSemaphoreTake(lock, portMAX_DELAY);
    hardwarePending = false;

    return ok;
  };
  ESP_ERROR_CHECK(esp_netif_init());
  ESP_ERROR_CHECK(esp_event_loop_create_default());
  esp_netif_create_default_wifi_sta();
  esp_netif_create_default_wifi_ap();
  wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
  ESP_ERROR_CHECK(esp_wifi_init(&init));
  ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifiEvent, nullptr));
  ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, wifiEvent, nullptr));
  ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_FLASH));
  wifi_config_t saved{};
  ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
  ESP_ERROR_CHECK(esp_wifi_get_config(WIFI_IF_STA, &saved));
  wifiPartition =
      esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, "wifi_pair");
  paired = !saved.sta.ssid[0] && loadPair();
  if (paired) {
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(selectProfile());
  } else if (!saved.sta.ssid[0])
    setupAP();
  ESP_ERROR_CHECK(esp_wifi_start());
  if ((paired || saved.sta.ssid[0]) && esp_wifi_connect() != ESP_OK)
    retryAt = mono() + 1;
  ESP_ERROR_CHECK(mdns_init());
  mdns_hostname_set(service.engine.config["hostname"].get<std::string>().c_str());
  mdns_service_add(nullptr, "_http", "_tcp", 80, nullptr, 0);
  service.platform = [](std::string path, const J &b) -> Reply {
    if (path == "/time/sync") {
      startSntp();
      return {200, {{"requested", true}}};
    }
    if (path == "/network/configure") {
      std::string ssid = b.at("ssid"), pw = b.at("password");
      if (ssid.empty() || ssid.size() > 32 || pw.size() > 63)
        throw Error(422, "Wi-Fi credentials");
      wifi_config_t cfg{};
      memcpy(cfg.sta.ssid, ssid.data(), ssid.size());
      memcpy(cfg.sta.password, pw.data(), pw.size());
      esp_wifi_disconnect();
      if (esp_wifi_set_storage(WIFI_STORAGE_FLASH) != ESP_OK ||
          esp_wifi_set_config(WIFI_IF_STA, &cfg) != ESP_OK)
        throw Error(503, "Wi-Fi config");
      paired = false;
      retryAt = mono() + 1;
      return {200, {{"state", "connecting"}}};
    }
    if (path == "/network/status")
      return {200,
              {{"connected", networkUp},
               {"ip", deviceIp},
               {"scanning", scanning},
               {"networks", scanResults}}};
    if (path == "/network/scan") {
      if (!scanning) {
        wifi_scan_config_t scan{};
        if (esp_wifi_scan_start(&scan, false) != ESP_OK)
          throw Error(503, "scan failed");
        scanning = true;
      }
      return {200, {{"scanning", scanning}, {"networks", scanResults}}};
    }
    if (path == "/system/restart" || path == "/network/reset" || path == "/system/factory-reset") {
      if (!b.value("confirmed", false) ||
          kdf(b.value("password", std::string()), service.credentials["salt"]) !=
              service.credentials["hash"].get<std::string>())
        throw Error(403, "password confirmation");
      if (path != "/system/restart") {
        wifi_config_t empty{};
        if ((wifiPartition &&
             esp_partition_erase_range(wifiPartition, 0, wifiPartition->size) != ESP_OK) ||
            esp_wifi_set_storage(WIFI_STORAGE_FLASH) != ESP_OK ||
            esp_wifi_set_config(WIFI_IF_STA, &empty) != ESP_OK)
          throw Error(503, "Wi-Fi reset");
        paired = false;
      }
      if (path == "/system/factory-reset") {
        nvs_erase_all(nvs);
        nvs_commit(nvs);
      }
      restartAt = mono() + 2;
      return {200, {{"restartScheduled", true}}};
    }
    if (path == "/update/rollback") {
      if (!b.value("confirmed", false) ||
          kdf(b.value("password", std::string()), service.credentials["salt"]) !=
              service.credentials["hash"].get<std::string>())
        throw Error(403, "password confirmation");
      auto running = esp_ota_get_running_partition();
      auto other = esp_ota_get_next_update_partition(running);
      esp_ota_img_states_t state;
      if (!other || esp_ota_get_state_partition(other, &state) != ESP_OK ||
          state != ESP_OTA_IMG_VALID)
        throw Error(409, "No verified previous image");
      esp_app_desc_t desc{};
      if (esp_ota_get_partition_description(other, &desc) != ESP_OK ||
          strncmp(desc.project_name, "rheinturm", 32) != 0 || strncmp(desc.version, "1.", 2) != 0)
        throw Error(409, "Previous image/config compatibility unknown");
      if (esp_ota_set_boot_partition(other) != ESP_OK)
        throw Error(503, "rollback selection failed");
      restartAt = mono() + 2;
      return {200, {{"state", "rollback_scheduled"}}};
    }
    throw Error(503, "unsupported");
  };
  httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
  cfg.uri_match_fn = httpd_uri_match_wildcard;
  cfg.stack_size = 24576;
  cfg.max_uri_handlers = 4;
  cfg.recv_wait_timeout = 5;
  cfg.send_wait_timeout = 2;
  httpd_handle_t server = nullptr;
  ESP_ERROR_CHECK(httpd_start(&server, &cfg));
  for (auto method : {HTTP_GET, HTTP_POST, HTTP_PUT}) {
    httpd_uri_t uri{};
    uri.uri = "/*";
    uri.method = method;
    uri.handler = route;
    ESP_ERROR_CHECK(httpd_register_uri_handler(server, &uri));
  }
  xTaskCreate(renderTask, "led-owner", 16384, nullptr, 5, nullptr);
  vTaskDelay(pdMS_TO_TICKS(5000));
  {
    Guard g;
    bool healthy = renderTicks > 30 && ledHealthy;
    try {
      validate(service.engine.config);
    } catch (...) {
      healthy = false;
    }
    esp_ota_img_states_t state;
    if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) == ESP_OK &&
        state == ESP_OTA_IMG_PENDING_VERIFY) {
      if (healthy)
        esp_ota_mark_app_valid_cancel_rollback();
      else
        esp_ota_mark_app_invalid_rollback_and_reboot();
    }
    service.update = {{"state", healthy ? "valid" : "health_failed"}};
  }
}
