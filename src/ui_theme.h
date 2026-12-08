#pragma once

#include <lvgl.h>

struct UiTheme {
  lv_color_t bg_app;
  lv_color_t bg_surface;
  lv_color_t bg_header_row;
  lv_color_t text_primary;
  lv_color_t text_secondary;
  lv_color_t text_hdr;
  lv_color_t border;
  lv_color_t accent;
  lv_color_t positive;
  lv_color_t negative;
  lv_color_t backdrop;
  lv_color_t input_bg;
  lv_color_t live_dot;
  lv_color_t offline_dot;
  lv_style_t style_scr;
  lv_style_t style_title;
  lv_style_t style_caption;
  lv_style_t style_table;
  lv_style_t style_table_cell;
  lv_style_t style_fab;
  lv_style_t style_sheet;
  lv_style_t style_sheet_btn;
  lv_style_t style_input;
};

UiTheme &ui_theme_get();
void ui_theme_apply(lv_disp_t *disp);
void ui_theme_scr(lv_obj_t *obj);
void ui_theme_table(lv_obj_t *obj);
void ui_theme_fab(lv_obj_t *obj);
void ui_theme_sheet(lv_obj_t *obj);
void ui_theme_input(lv_obj_t *obj);