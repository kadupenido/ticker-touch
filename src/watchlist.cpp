#include "watchlist.h"

#include <Arduino.h>
#include <cstring>
#include <ctype.h>

QuoteWatch g_watches[WATCHLIST_MAX];
size_t g_watch_count = 0;

namespace {

SemaphoreHandle_t g_mutex = nullptr;

static const char *kDefaults[] = {"USD", "RENT3", "IBOV"};

bool is_valid_ticker(const char *ticker) {
  if (ticker == nullptr || ticker[0] == '\0') {
    return false;
  }
  size_t len = strlen(ticker);
  if (len > 12) {
    return false;
  }
  for (size_t i = 0; i < len; i++) {
    const char c = ticker[i];
    if (c == '.' || c == '=' || c == '^') {
      continue;
    }
    if (!isalnum((unsigned char)c)) {
      return false;
    }
  }
  return true;
}

bool iequals(const char *a, const char *b) {
  if (a == nullptr || b == nullptr) {
    return false;
  }
  while (*a && *b) {
    if (toupper((unsigned char)*a) != toupper((unsigned char)*b)) {
      return false;
    }
    a++;
    b++;
  }
  return *a == *b;
}

void normalize_ticker(char *dst, size_t dstLen, const char *src) {
  size_t j = 0;
  for (size_t i = 0; src[i] != '\0' && j + 1 < dstLen; i++) {
    const char c = (char)toupper((unsigned char)src[i]);
    if (c == ' ') {
      continue;
    }
    dst[j++] = c;
  }
  dst[j] = '\0';
}

void load_defaults() {
  g_watch_count = 0;
  for (const char *t : kDefaults) {
    quotes_configureWatch(g_watches[g_watch_count], t);
    g_watch_count++;
  }
}

}  // namespace

void watchlist_init() {
  if (g_mutex == nullptr) {
    g_mutex = xSemaphoreCreateMutex();
  }
  if (!watchlist_load()) {
    load_defaults();
    watchlist_save();
  }
}

SemaphoreHandle_t watchlist_mutex() { return g_mutex; }

size_t watchlist_count() { return g_watch_count; }

bool watchlist_get(size_t index, QuoteWatch &out) {
  if (index >= g_watch_count) {
    return false;
  }
  out = g_watches[index];
  return true;
}

bool watchlist_add(const char *ticker) {
  char norm[13];
  normalize_ticker(norm, sizeof(norm), ticker);
  if (!is_valid_ticker(norm)) {
    return false;
  }

  for (size_t i = 0; i < g_watch_count; i++) {
    if (iequals(g_watches[i].label, norm)) {
      return false;
    }
  }
  if (g_watch_count >= WATCHLIST_MAX) {
    return false;
  }

  quotes_configureWatch(g_watches[g_watch_count], norm);
  g_watch_count++;
  watchlist_save();
  return true;
}

bool watchlist_remove_at(size_t index) {
  if (index >= g_watch_count) {
    return false;
  }
  for (size_t i = index + 1; i < g_watch_count; i++) {
    g_watches[i - 1] = g_watches[i];
  }
  g_watch_count--;
  watchlist_save();
  return true;
}

bool watchlist_remove_ticker(const char *ticker) {
  char norm[13];
  normalize_ticker(norm, sizeof(norm), ticker);
  for (size_t i = 0; i < g_watch_count; i++) {
    if (iequals(g_watches[i].label, norm)) {
      return watchlist_remove_at(i);
    }
  }
  return false;
}