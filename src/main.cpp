#include <Arduino.h>

#include "app_status.h"
#include "display_lvgl.h"
#include "ui_quotes.h"
#include "ui_theme.h"
#include "watchlist.h"

namespace {

constexpr uint32_t LVGL_LOOP_MS = 5;
uint32_t last_tick = 0;

}  // namespace

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
  delay(300);
  Serial.println();
  Serial.println("=== ticker-touch — ESP32-S3 ===");

  watchlist_init();
  app_status_init();

  if (!display_lvgl_init()) {
    Serial.println("Display/LVGL falhou.");
    return;
  }

  lv_disp_t *disp = lv_disp_get_default();
  ui_theme_apply(disp);
  ui_quotes_create();

  xTaskCreatePinnedToCore(app_status_network_task, "net", 8192, nullptr, 1, nullptr, 1);

  last_tick = millis();
}

void loop() {
  const uint32_t now = millis();
  const uint32_t elapsed = now - last_tick;
  if (elapsed >= LVGL_LOOP_MS) {
    display_lvgl_tick(elapsed);
    last_tick = now;
    lv_timer_handler();
  }

  const UiRefreshKind refresh = app_take_ui_refresh();
  switch (refresh) {
    case UiRefreshKind::Structure:
      ui_quotes_rebuild();
      break;
    case UiRefreshKind::Values:
      ui_quotes_update_values();
      break;
    case UiRefreshKind::Header:
      ui_quotes_sync_header();
      break;
    default:
      if (app_take_values_dirty()) {
        ui_quotes_update_values();
      }
      break;
  }

  static uint32_t last_hdr = 0;
  if (now - last_hdr >= 1000) {
    last_hdr = now;
    ui_quotes_sync_header();
  }

  delay(1);
}