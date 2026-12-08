#include "display_lvgl.h"

#include "board_pins.h"

#include <Arduino.h>
#include <esp_heap_caps.h>
#include <LGFX_ES3C35P.hpp>

namespace {

LGFX lcd;
LGFX_Sprite frame(&lcd);

static lv_disp_draw_buf_t draw_buf;
static lv_color_t *lvgl_buf = nullptr;

static void disp_flush(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p) {
  (void)area;
  frame.pushImage(0, 0, SCREEN_W, SCREEN_H, (const uint16_t *)color_p);
  frame.pushSprite(0, 0);
  lv_disp_flush_ready(drv);
}

static void touch_read(lv_indev_drv_t *drv, lv_indev_data_t *data) {
  (void)drv;
  int32_t tx = 0;
  int32_t ty = 0;
  if (lcd.getTouch(&tx, &ty)) {
    data->state = LV_INDEV_STATE_PRESSED;
    data->point.x = (lv_coord_t)tx;
    data->point.y = (lv_coord_t)ty;
  } else {
    data->state = LV_INDEV_STATE_RELEASED;
  }
}

}  // namespace

bool display_lvgl_init() {
  lcd.init();
  lcd.setBrightness(210);
  lcd.touchDriver().hold_ms = 80;

  frame.setPsram(true);
  if (!frame.createSprite(SCREEN_W, SCREEN_H)) {
    Serial.println("Falha ao criar sprite fullscreen");
    return false;
  }

  frame.fillScreen(TFT_WHITE);
  frame.pushSprite(0, 0);
  delay(100);

  const size_t buf_bytes = (size_t)SCREEN_W * (size_t)SCREEN_H * sizeof(lv_color_t);
  lvgl_buf = (lv_color_t *)heap_caps_malloc(buf_bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (lvgl_buf == nullptr) {
    Serial.println("Falha alocar framebuffer LVGL");
    return false;
  }

  lv_init();

  const uint32_t full_pixels = (uint32_t)SCREEN_W * (uint32_t)SCREEN_H;
  lv_disp_draw_buf_init(&draw_buf, lvgl_buf, nullptr, full_pixels);

  static lv_disp_drv_t disp_drv;
  lv_disp_drv_init(&disp_drv);
  disp_drv.hor_res = SCREEN_W;
  disp_drv.ver_res = SCREEN_H;
  disp_drv.flush_cb = disp_flush;
  disp_drv.draw_buf = &draw_buf;
  disp_drv.full_refresh = 1;
  lv_disp_drv_register(&disp_drv);

  static lv_indev_drv_t indev_drv;
  lv_indev_drv_init(&indev_drv);
  indev_drv.type = LV_INDEV_TYPE_POINTER;
  indev_drv.read_cb = touch_read;
  lv_indev_drv_register(&indev_drv);

  Serial.printf("Display: LVGL buf %u KB + pushImage -> sprite\n", (unsigned)(buf_bytes / 1024));
  return true;
}

void display_lvgl_tick(uint32_t ms) { lv_tick_inc(ms); }

LGFX *display_lcd() { return &lcd; }