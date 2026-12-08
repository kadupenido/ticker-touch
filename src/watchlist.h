#pragma once

#include "quotes.h"

#include <cstddef>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

constexpr size_t WATCHLIST_MAX = 16;

extern QuoteWatch g_watches[WATCHLIST_MAX];
extern size_t g_watch_count;

void watchlist_init();
SemaphoreHandle_t watchlist_mutex();

size_t watchlist_count();
bool watchlist_get(size_t index, QuoteWatch &out);
bool watchlist_add(const char *ticker);
bool watchlist_remove_at(size_t index);
bool watchlist_remove_ticker(const char *ticker);

bool watchlist_load();
bool watchlist_save();