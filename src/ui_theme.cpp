#include "ui_theme.h"

namespace {

UiTheme theme;

lv_color_t hex(uint32_t rgb) {
  return lv_color_make((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF);
}

}  // namespace

UiTheme &ui_theme_get() { return theme; }

void ui_theme_apply(lv_disp_t *disp) {
  theme.bg_app = hex(0xF8FAFC);
  theme.bg_surface = hex(0xFFFFFF);
  theme.bg_header_row = hex(0xF1F5F9);
  theme.text_primary = hex(0x0F172A);
  theme.text_secondary = hex(0x64748B);
  theme.text_hdr = hex(0x475569);
  theme.border = hex(0xE2E8F0);
  theme.accent = hex(0x4F46E5);
  theme.positive = hex(0x059669);
  theme.negative = hex(0xDC2626);
  theme.backdrop = hex(0x0F172A);
  theme.input_bg = hex(0xF1F5F9);
  theme.live_dot = hex(0x10B981);
  theme.offline_dot = hex(0x94A3B8);

  lv_theme_t *th = lv_theme_default_init(disp, theme.accent, theme.accent, false, &lv_font_montserrat_14);
  lv_disp_set_theme(disp, th);

  lv_style_init(&theme.style_scr);
  lv_style_set_bg_color(&theme.style_scr, theme.bg_app);
  lv_style_set_bg_opa(&theme.style_scr, LV_OPA_COVER);
  lv_style_set_pad_all(&theme.style_scr, 12);
  lv_style_set_pad_row(&theme.style_scr, 10);

  lv_style_init(&theme.style_title);
  lv_style_set_text_font(&theme.style_title, &lv_font_montserrat_18);
  lv_style_set_text_color(&theme.style_title, theme.text_primary);

  lv_style_init(&theme.style_caption);
  lv_style_set_text_font(&theme.style_caption, &lv_font_montserrat_12);
  lv_style_set_text_color(&theme.style_caption, theme.text_secondary);

  lv_style_init(&theme.style_table);
  lv_style_set_bg_color(&theme.style_table, theme.bg_surface);
  lv_style_set_bg_opa(&theme.style_table, LV_OPA_COVER);
  lv_style_set_border_color(&theme.style_table, theme.border);
  lv_style_set_border_width(&theme.style_table, 1);
  lv_style_set_radius(&theme.style_table, 12);
  lv_style_set_pad_all(&theme.style_table, 0);
  lv_style_set_text_color(&theme.style_table, theme.text_primary);
  lv_style_set_text_font(&theme.style_table, &lv_font_montserrat_14);

  lv_style_init(&theme.style_table_cell);
  lv_style_set_border_side(&theme.style_table_cell, LV_BORDER_SIDE_BOTTOM);
  lv_style_set_border_color(&theme.style_table_cell, theme.border);
  lv_style_set_border_width(&theme.style_table_cell, 1);
  lv_style_set_pad_hor(&theme.style_table_cell, 8);
  lv_style_set_pad_ver(&theme.style_table_cell, 10);

  lv_style_init(&theme.style_fab);
  lv_style_set_bg_color(&theme.style_fab, theme.accent);
  lv_style_set_bg_opa(&theme.style_fab, LV_OPA_COVER);
  lv_style_set_radius(&theme.style_fab, 12);
  lv_style_set_shadow_width(&theme.style_fab, 0);
  lv_style_set_text_color(&theme.style_fab, lv_color_white());
  lv_style_set_pad_ver(&theme.style_fab, 12);

  lv_style_init(&theme.style_sheet);
  lv_style_set_bg_color(&theme.style_sheet, theme.bg_surface);
  lv_style_set_bg_opa(&theme.style_sheet, LV_OPA_COVER);
  lv_style_set_radius(&theme.style_sheet, 16);
  lv_style_set_pad_all(&theme.style_sheet, 16);
  lv_style_set_pad_row(&theme.style_sheet, 10);

  lv_style_init(&theme.style_sheet_btn);
  lv_style_set_radius(&theme.style_sheet_btn, 10);
  lv_style_set_pad_hor(&theme.style_sheet_btn, 16);
  lv_style_set_pad_ver(&theme.style_sheet_btn, 10);

  lv_style_init(&theme.style_input);
  lv_style_set_bg_color(&theme.style_input, theme.input_bg);
  lv_style_set_bg_opa(&theme.style_input, LV_OPA_COVER);
  lv_style_set_radius(&theme.style_input, 10);
  lv_style_set_border_color(&theme.style_input, theme.border);
  lv_style_set_border_width(&theme.style_input, 1);
  lv_style_set_pad_all(&theme.style_input, 10);
  lv_style_set_text_color(&theme.style_input, theme.text_primary);
}

void ui_theme_scr(lv_obj_t *obj) { lv_obj_add_style(obj, &theme.style_scr, 0); }
void ui_theme_table(lv_obj_t *obj) {
  lv_obj_add_style(obj, &theme.style_table, 0);
  lv_obj_add_style(obj, &theme.style_table_cell, LV_PART_ITEMS);
}
void ui_theme_fab(lv_obj_t *obj) { lv_obj_add_style(obj, &theme.style_fab, 0); }
void ui_theme_sheet(lv_obj_t *obj) { lv_obj_add_style(obj, &theme.style_sheet, 0); }
void ui_theme_input(lv_obj_t *obj) { lv_obj_add_style(obj, &theme.style_input, 0); }