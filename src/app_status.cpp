#include "app_status.h"

#include "quotes.h"
#include "secrets.h"
#include "watchlist.h"

#include <WiFi.h>
#include <time.h>

namespace {

constexpr uint32_t REFRESH_MS = 20000;
constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 20000;

volatile bool g_values_dirty = false;
volatile UiRefreshKind g_ui_pending = UiRefreshKind::None;

bool g_wifi = false;
bool g_ntp = false;
AppConnStatus g_status = AppConnStatus::Starting;

void set_ui_pending(UiRefreshKind kind) {
  if ((uint8_t)kind > (uint8_t)g_ui_pending) {
    g_ui_pending = kind;
  }
}

bool connect_wifi() {
  if (WiFi.status() == WL_CONNECTED) {
    g_wifi = true;
    return true;
  }
  g_wifi = false;
  g_ntp = false;
  g_status = AppConnStatus::Offline;

  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true);
  delay(100);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.printf("Conectando Wi-Fi: %s\n", WIFI_SSID);
  const uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_CONNECT_TIMEOUT_MS) {
    delay(250);
    Serial.print('.');
  }
  Serial.println();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Falha Wi-Fi");
    return false;
  }

  g_wifi = true;
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
  g_status = AppConnStatus::Live;
  return true;
}

bool sync_clock() {
  if (!g_wifi) {
    return false;
  }
  configTzTime("BRT3", "pool.ntp.br", "time.nist.gov");
  struct tm timeinfo;
  for (int attempt = 0; attempt < 15; attempt++) {
    if (getLocalTime(&timeinfo, 1000)) {
      g_ntp = true;
      return true;
    }
    delay(200);
  }
  g_ntp = false;
  return false;
}

bool refresh_quotes_locked() {
  bool any = false;
  for (size_t i = 0; i < g_watch_count; i++) {
    if (quotes_fetchOne(g_watches[i])) {
      any = true;
      Serial.printf("%s %.4f %.2f%%\n", g_watches[i].label, g_watches[i].state.price,
                    g_watches[i].state.changePct);
    }
  }
  g_status = any ? AppConnStatus::Live : AppConnStatus::NoData;
  return any;
}

}  // namespace

void app_status_init() {
  g_status = AppConnStatus::Starting;
  g_wifi = false;
  g_ntp = false;
}

void app_status_network_task(void *param) {
  (void)param;
  uint32_t last_fetch = 0;
  for (;;) {
    if (!connect_wifi()) {
      app_mark_ui_header();
      vTaskDelay(pdMS_TO_TICKS(5000));
      continue;
    }
    if (!g_ntp) {
      sync_clock();
      app_mark_ui_header();
    }

    const uint32_t now = millis();
    if (now - last_fetch >= REFRESH_MS || last_fetch == 0) {
      last_fetch = now;
      if (watchlist_mutex() != nullptr) {
        xSemaphoreTake(watchlist_mutex(), portMAX_DELAY);
      }
      refresh_quotes_locked();
      if (watchlist_mutex() != nullptr) {
        xSemaphoreGive(watchlist_mutex());
      }
      g_values_dirty = true;
      app_mark_ui_values();
    }

    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

bool app_wifi_connected() { return g_wifi; }
bool app_ntp_synced() { return g_ntp; }
AppConnStatus app_conn_status() { return g_status; }

String app_clock_text() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 50)) {
    return "--:--";
  }
  char buf[6];
  snprintf(buf, sizeof(buf), "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
  return String(buf);
}

void app_request_quote_refresh() { g_values_dirty = true; }

bool app_take_values_dirty() {
  if (!g_values_dirty) {
    return false;
  }
  g_values_dirty = false;
  return true;
}

void app_mark_ui_header() { set_ui_pending(UiRefreshKind::Header); }
void app_mark_ui_values() { set_ui_pending(UiRefreshKind::Values); }
void app_mark_ui_structure() { g_ui_pending = UiRefreshKind::Structure; }

UiRefreshKind app_take_ui_refresh() {
  const UiRefreshKind k = g_ui_pending;
  g_ui_pending = UiRefreshKind::None;
  return k;
}