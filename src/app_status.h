#pragma once

#include <Arduino.h>

enum class AppConnStatus : uint8_t { Starting, Live, Offline, NoData };

enum class UiRefreshKind : uint8_t { None = 0, Header = 1, Values = 2, Structure = 3 };

void app_status_init();
void app_status_network_task(void *param);

bool app_wifi_connected();
bool app_ntp_synced();
AppConnStatus app_conn_status();
String app_clock_text();

void app_request_quote_refresh();
bool app_take_values_dirty();
void app_mark_ui_header();
void app_mark_ui_values();
void app_mark_ui_structure();

UiRefreshKind app_take_ui_refresh();