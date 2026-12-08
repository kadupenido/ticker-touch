#include "watchlist.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <cstring>

extern QuoteWatch g_watches[WATCHLIST_MAX];
extern size_t g_watch_count;

namespace {

constexpr char NVS_NS[] = "ticker-touch";
constexpr char NVS_KEY[] = "watchlist";

}  // namespace

bool watchlist_save() {
  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();
  for (size_t i = 0; i < g_watch_count; i++) {
    arr.add(g_watches[i].label);
  }

  String json;
  serializeJson(doc, json);

  Preferences prefs;
  if (!prefs.begin(NVS_NS, false)) {
    return false;
  }
  const bool ok = prefs.putString(NVS_KEY, json) > 0;
  prefs.end();
  return ok;
}

bool watchlist_load() {
  Preferences prefs;
  if (!prefs.begin(NVS_NS, true)) {
    return false;
  }
  const String json = prefs.getString(NVS_KEY, "");
  prefs.end();

  if (json.isEmpty()) {
    return false;
  }

  JsonDocument doc;
  if (deserializeJson(doc, json)) {
    return false;
  }

  JsonArray arr = doc.as<JsonArray>();
  if (arr.isNull()) {
    return false;
  }

  g_watch_count = 0;
  for (JsonVariant v : arr) {
    if (g_watch_count >= WATCHLIST_MAX) {
      break;
    }
    const char *ticker = v.as<const char *>();
    if (ticker == nullptr || ticker[0] == '\0') {
      continue;
    }
    quotes_configureWatch(g_watches[g_watch_count], ticker);
    g_watch_count++;
  }
  return g_watch_count > 0;
}