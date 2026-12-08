#include "ui_quotes.h"

#include "app_status.h"
#include "board_pins.h"
#include "quotes.h"
#include "ui_theme.h"
#include "watchlist.h"

#include <Arduino.h>
#include <cmath>
#include <cstring>

namespace {

constexpr uint16_t COL_CNT = 4;
constexpr uint16_t COL_W_TICKER = 72;
constexpr uint16_t COL_W_PRICE = 110;
constexpr uint16_t COL_W_VAR = 72;
constexpr uint16_t COL_W_ACT = 40;

lv_obj_t *root = nullptr;
lv_obj_t *lbl_clock = nullptr;
lv_obj_t *conn_dot = nullptr;
lv_obj_t *table = nullptr;
lv_obj_t *empty_lbl = nullptr;
lv_obj_t *btn_fab = nullptr;
lv_obj_t *backdrop = nullptr;
lv_obj_t *sheet = nullptr;
lv_obj_t *ta_symbol = nullptr;
lv_obj_t *kb = nullptr;

size_t data_row_count = 0;
int8_t var_sign[WATCHLIST_MAX]; /* -1 neg, 0 neutro, 1 pos */
size_t pending_remove = SIZE_MAX;

static void open_sheet(bool open);
static void fill_table_rows();
static void update_table_values();
static void style_table_draw(lv_event_t *e);
static void table_click(lv_event_t *e);

static bool is_usd_label(const char *label) {
  return label != nullptr && (strcasecmp(label, "USD") == 0 || strcasecmp(label, "DOLAR") == 0);
}

static void format_display_price(const QuoteWatch &w, char *out, size_t outLen) {
  char inner[20];
  quotes_formatBrPrice(w.state.price, w.state.integerPrice, inner, sizeof(inner));
  if (strcasecmp(w.label, "IBOV") == 0) {
    snprintf(out, outLen, "%s", inner);
  } else {
    snprintf(out, outLen, "R$ %s", inner);
  }
}

static void set_conn_dot() {
  UiTheme &t = ui_theme_get();
  const bool live = app_conn_status() == AppConnStatus::Live;
  lv_obj_set_style_bg_color(conn_dot, live ? t.live_dot : t.offline_dot, 0);
}

static void msgbox_event(lv_event_t *e) {
  lv_obj_t *mbox = lv_event_get_current_target(e);
  const char *txt = lv_msgbox_get_active_btn_text(mbox);
  if (txt != nullptr && strcmp(txt, "Remover") == 0 && pending_remove < g_watch_count) {
    if (watchlist_mutex() != nullptr) {
      xSemaphoreTake(watchlist_mutex(), portMAX_DELAY);
    }
    watchlist_remove_at(pending_remove);
    if (watchlist_mutex() != nullptr) {
      xSemaphoreGive(watchlist_mutex());
    }
    app_request_quote_refresh();
    ui_quotes_rebuild();
  }
  pending_remove = SIZE_MAX;
  lv_msgbox_close(mbox);
}

static void confirm_remove(size_t index) {
  if (index >= g_watch_count) {
    return;
  }
  pending_remove = index;
  char buf[40];
  snprintf(buf, sizeof(buf), "Remover %s?", g_watches[index].label);
  static const char *btns[] = {"Cancelar", "Remover", ""};
  lv_obj_t *mbox = lv_msgbox_create(nullptr, nullptr, buf, btns, true);
  lv_obj_set_style_bg_color(mbox, ui_theme_get().bg_surface, 0);
  lv_obj_add_event_cb(mbox, msgbox_event, LV_EVENT_VALUE_CHANGED, nullptr);
  lv_obj_center(mbox);
}

static void style_table_draw(lv_event_t *e) {
  lv_obj_draw_part_dsc_t *dsc = lv_event_get_draw_part_dsc(e);
  if (dsc == nullptr || dsc->part != LV_PART_ITEMS) {
    return;
  }
  if (!lv_obj_draw_part_check_type(dsc, &lv_table_class, LV_TABLE_DRAW_PART_CELL)) {
    return;
  }

  const uint16_t row = (uint16_t)(dsc->id / COL_CNT);
  const uint16_t col = (uint16_t)(dsc->id % COL_CNT);
  UiTheme &t = ui_theme_get();

  if (row == 0) {
    dsc->rect_dsc->bg_color = t.bg_header_row;
    dsc->label_dsc->color = t.text_hdr;
    dsc->label_dsc->font = &lv_font_montserrat_12;
    return;
  }

  if (col == 2) {
    const size_t di = row - 1;
    if (di < data_row_count) {
      if (var_sign[di] > 0) {
        dsc->label_dsc->color = t.positive;
      } else if (var_sign[di] < 0) {
        dsc->label_dsc->color = t.negative;
      } else {
        dsc->label_dsc->color = t.text_secondary;
      }
    }
  }
  if (col == 3) {
    dsc->label_dsc->color = t.text_secondary;
  }
}

static void table_click(lv_event_t *e) {
  if (lv_event_get_code(e) != LV_EVENT_VALUE_CHANGED) {
    return;
  }
  uint16_t row = 0;
  uint16_t col = 0;
  lv_table_get_selected_cell(table, &row, &col);
  if (row == 0) {
    return;
  }
  if (col == 3) {
    confirm_remove(row - 1);
  }
}

static void set_row_cells(size_t data_index, uint16_t table_row) {
  QuoteWatch w;
  if (watchlist_mutex() != nullptr) {
    xSemaphoreTake(watchlist_mutex(), portMAX_DELAY);
  }
  if (data_index >= g_watch_count) {
    if (watchlist_mutex() != nullptr) {
      xSemaphoreGive(watchlist_mutex());
    }
    return;
  }
  w = g_watches[data_index];
  if (watchlist_mutex() != nullptr) {
    xSemaphoreGive(watchlist_mutex());
  }

  char priceBuf[24];
  char chgBuf[16];
  format_display_price(w, priceBuf, sizeof(priceBuf));
  quotes_formatChangePct(w.state.changePct, chgBuf, sizeof(chgBuf));

  if (isnan(w.state.changePct)) {
    var_sign[data_index] = 0;
  } else if (w.state.changePct < 0.0f) {
    var_sign[data_index] = -1;
  } else if (w.state.changePct > 0.0f) {
    var_sign[data_index] = 1;
  } else {
    var_sign[data_index] = 0;
  }

  lv_table_set_cell_value(table, table_row, 0, w.label);
  lv_table_set_cell_value(table, table_row, 1, priceBuf);
  lv_table_set_cell_value(table, table_row, 2, chgBuf);
  lv_table_set_cell_value(table, table_row, 3, LV_SYMBOL_CLOSE);
}

static void fill_table_rows() {
  if (watchlist_mutex() != nullptr) {
    xSemaphoreTake(watchlist_mutex(), portMAX_DELAY);
  }
  data_row_count = g_watch_count;
  if (watchlist_mutex() != nullptr) {
    xSemaphoreGive(watchlist_mutex());
  }

  lv_table_set_row_cnt(table, (uint16_t)(data_row_count + 1));

  lv_table_set_cell_value(table, 0, 0, "Papel");
  lv_table_set_cell_value(table, 0, 1, "Cotacao");
  lv_table_set_cell_value(table, 0, 2, "Var.");
  lv_table_set_cell_value(table, 0, 3, "");

  for (size_t i = 0; i < data_row_count; i++) {
    set_row_cells(i, (uint16_t)(i + 1));
  }

  if (data_row_count == 0) {
    lv_obj_clear_flag(empty_lbl, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(table, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(empty_lbl, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(table, LV_OBJ_FLAG_HIDDEN);
  }
}

static void update_table_values() {
  if (watchlist_mutex() != nullptr) {
    xSemaphoreTake(watchlist_mutex(), portMAX_DELAY);
  }
  const size_t n = g_watch_count;
  if (watchlist_mutex() != nullptr) {
    xSemaphoreGive(watchlist_mutex());
  }
  if (n != data_row_count) {
    fill_table_rows();
    return;
  }
  for (size_t i = 0; i < n; i++) {
    set_row_cells(i, (uint16_t)(i + 1));
  }
  lv_obj_invalidate(table);
}

static void open_sheet(bool open) {
  if (open) {
    lv_obj_clear_flag(backdrop, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(sheet, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(backdrop);
    lv_obj_move_foreground(sheet);
    lv_textarea_set_text(ta_symbol, "");
    lv_keyboard_set_textarea(kb, ta_symbol);
  } else {
    lv_obj_add_flag(backdrop, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(sheet, LV_OBJ_FLAG_HIDDEN);
    lv_keyboard_set_textarea(kb, nullptr);
  }
}

static void backdrop_event(lv_event_t *e) {
  if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
    open_sheet(false);
  }
}

static void sheet_cancel_event(lv_event_t *e) {
  if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
    open_sheet(false);
  }
}

static void fetch_one_immediate(const char *ticker) {
  if (watchlist_mutex() != nullptr) {
    xSemaphoreTake(watchlist_mutex(), portMAX_DELAY);
  }
  for (size_t i = 0; i < g_watch_count; i++) {
    if (strcasecmp(g_watches[i].label, ticker) == 0) {
      quotes_fetchOne(g_watches[i]);
      break;
    }
  }
  if (watchlist_mutex() != nullptr) {
    xSemaphoreGive(watchlist_mutex());
  }
}

static void sheet_include_event(lv_event_t *e) {
  if (lv_event_get_code(e) != LV_EVENT_CLICKED) {
    return;
  }
  const char *txt = lv_textarea_get_text(ta_symbol);
  if (txt == nullptr || txt[0] == '\0') {
    return;
  }
  if (watchlist_mutex() != nullptr) {
    xSemaphoreTake(watchlist_mutex(), portMAX_DELAY);
  }
  const bool added = watchlist_add(txt);
  if (watchlist_mutex() != nullptr) {
    xSemaphoreGive(watchlist_mutex());
  }
  if (!added) {
    return;
  }
  open_sheet(false);

  char norm[13];
  strncpy(norm, txt, sizeof(norm) - 1);
  norm[sizeof(norm) - 1] = '\0';
  for (char *p = norm; *p; p++) {
    *p = (char)toupper((unsigned char)*p);
  }

  fetch_one_immediate(norm);
  ui_quotes_rebuild();
  app_request_quote_refresh();
}

static void fab_event(lv_event_t *e) {
  if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
    open_sheet(true);
  }
}

}  // namespace

void ui_quotes_create() {
  UiTheme &t = ui_theme_get();

  root = lv_scr_act();
  ui_theme_scr(root);
  lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(root, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
  lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *header = lv_obj_create(root);
  lv_obj_set_size(header, lv_pct(100), 48);
  lv_obj_set_style_bg_opa(header, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(header, 0, 0);
  lv_obj_set_style_pad_all(header, 0, 0);
  lv_obj_set_flex_flow(header, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(header, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_clear_flag(header, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *title = lv_label_create(header);
  lv_label_set_text(title, "Carteira");
  lv_obj_add_style(title, &t.style_title, 0);

  lv_obj_t *hdr_right = lv_obj_create(header);
  lv_obj_set_style_bg_opa(hdr_right, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(hdr_right, 0, 0);
  lv_obj_set_style_pad_column(hdr_right, 8, 0);
  lv_obj_set_flex_flow(hdr_right, LV_FLEX_FLOW_ROW);
  lv_obj_clear_flag(hdr_right, LV_OBJ_FLAG_SCROLLABLE);

  lbl_clock = lv_label_create(hdr_right);
  lv_obj_add_style(lbl_clock, &t.style_caption, 0);
  lv_label_set_text(lbl_clock, "--:--");

  conn_dot = lv_obj_create(hdr_right);
  lv_obj_set_size(conn_dot, 10, 10);
  lv_obj_set_style_radius(conn_dot, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_border_width(conn_dot, 0, 0);
  lv_obj_clear_flag(conn_dot, LV_OBJ_FLAG_SCROLLABLE);

  table = lv_table_create(root);
  ui_theme_table(table);
  lv_obj_set_width(table, lv_pct(100));
  lv_obj_set_flex_grow(table, 1);
  lv_table_set_col_cnt(table, COL_CNT);
  lv_table_set_col_width(table, 0, COL_W_TICKER);
  lv_table_set_col_width(table, 1, COL_W_PRICE);
  lv_table_set_col_width(table, 2, COL_W_VAR);
  lv_table_set_col_width(table, 3, COL_W_ACT);
  lv_obj_add_event_cb(table, style_table_draw, LV_EVENT_DRAW_PART_BEGIN, nullptr);
  lv_obj_add_event_cb(table, table_click, LV_EVENT_VALUE_CHANGED, nullptr);

  empty_lbl = lv_label_create(root);
  lv_label_set_text(empty_lbl, "Nenhum papel. Toque em Adicionar.");
  lv_obj_add_style(empty_lbl, &t.style_caption, 0);
  lv_obj_set_flex_grow(empty_lbl, 1);
  lv_obj_add_flag(empty_lbl, LV_OBJ_FLAG_HIDDEN);

  btn_fab = lv_btn_create(root);
  lv_obj_set_width(btn_fab, lv_pct(100));
  ui_theme_fab(btn_fab);
  lv_obj_add_event_cb(btn_fab, fab_event, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *fab_l = lv_label_create(btn_fab);
  lv_label_set_text(fab_l, LV_SYMBOL_PLUS "  Adicionar papel");
  lv_obj_center(fab_l);

  backdrop = lv_obj_create(lv_layer_top());
  lv_obj_set_size(backdrop, SCREEN_W, SCREEN_H);
  lv_obj_set_style_bg_color(backdrop, t.backdrop, 0);
  lv_obj_set_style_bg_opa(backdrop, LV_OPA_50, 0);
  lv_obj_set_style_border_width(backdrop, 0, 0);
  lv_obj_add_flag(backdrop, LV_OBJ_FLAG_HIDDEN);
  lv_obj_add_flag(backdrop, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(backdrop, backdrop_event, LV_EVENT_CLICKED, nullptr);

  sheet = lv_obj_create(lv_layer_top());
  ui_theme_sheet(sheet);
  lv_obj_set_width(sheet, SCREEN_W - 24);
  lv_obj_set_height(sheet, (lv_coord_t)(SCREEN_H * 52 / 100));
  lv_obj_align(sheet, LV_ALIGN_BOTTOM_MID, 0, -8);
  lv_obj_set_flex_flow(sheet, LV_FLEX_FLOW_COLUMN);
  lv_obj_add_flag(sheet, LV_OBJ_FLAG_HIDDEN);

  lv_obj_t *sh_title = lv_label_create(sheet);
  lv_label_set_text(sh_title, "Novo papel");
  lv_obj_add_style(sh_title, &t.style_title, 0);

  ta_symbol = lv_textarea_create(sheet);
  ui_theme_input(ta_symbol);
  lv_obj_set_width(ta_symbol, lv_pct(100));
  lv_textarea_set_one_line(ta_symbol, true);
  lv_textarea_set_placeholder_text(ta_symbol, "Ex: PETR4");
  lv_textarea_set_max_length(ta_symbol, 12);

  kb = lv_keyboard_create(sheet);
  lv_obj_set_width(kb, lv_pct(100));
  lv_obj_set_height(kb, 110);

  lv_obj_t *sh_actions = lv_obj_create(sheet);
  lv_obj_set_width(sh_actions, lv_pct(100));
  lv_obj_set_style_bg_opa(sh_actions, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(sh_actions, 0, 0);
  lv_obj_set_style_pad_all(sh_actions, 0, 0);
  lv_obj_set_flex_flow(sh_actions, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(sh_actions, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

  lv_obj_t *btn_cancel = lv_btn_create(sh_actions);
  lv_obj_add_style(btn_cancel, &t.style_sheet_btn, 0);
  lv_obj_set_style_bg_color(btn_cancel, t.input_bg, 0);
  lv_obj_add_event_cb(btn_cancel, sheet_cancel_event, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *lc = lv_label_create(btn_cancel);
  lv_label_set_text(lc, "Cancelar");
  lv_obj_center(lc);

  lv_obj_t *btn_ok = lv_btn_create(sh_actions);
  lv_obj_add_style(btn_ok, &t.style_sheet_btn, 0);
  lv_obj_set_style_bg_color(btn_ok, t.accent, 0);
  lv_obj_add_event_cb(btn_ok, sheet_include_event, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *lo = lv_label_create(btn_ok);
  lv_label_set_text(lo, "Incluir");
  lv_obj_set_style_text_color(lo, lv_color_white(), 0);
  lv_obj_center(lo);

  fill_table_rows();
  ui_quotes_sync_header();
}

void ui_quotes_sync_header() {
  lv_label_set_text(lbl_clock, app_clock_text().c_str());
  set_conn_dot();
}

void ui_quotes_update_values() {
  update_table_values();
  ui_quotes_sync_header();
}

void ui_quotes_rebuild() {
  fill_table_rows();
  ui_quotes_sync_header();
}