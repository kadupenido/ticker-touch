#include "quotes.h"

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <cmath>
#include <cstring>

namespace {

constexpr char YAHOO_HOST[] = "query1.finance.yahoo.com";
constexpr char HTTP_USER_AGENT[] = "Mozilla/5.0 (compatible; ESP32-S3/1.0)";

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

}  // namespace

void quotes_configureWatch(QuoteWatch &watch, const char *ticker) {
  memset(&watch, 0, sizeof(watch));
  strncpy(watch.label, ticker, sizeof(watch.label) - 1);

  watch.state.integerPrice = false;
  watch.state.percentOnly = false;

  if (iequals(ticker, "IBOV")) {
    strncpy(watch.yahooPath, "%5EBVSP", sizeof(watch.yahooPath) - 1);
    watch.state.integerPrice = true;
    watch.state.percentOnly = true;
    return;
  }
  if (iequals(ticker, "USD") || iequals(ticker, "DOLAR")) {
    strncpy(watch.label, "USD", sizeof(watch.label) - 1);
    strncpy(watch.yahooPath, "USDBRL=X", sizeof(watch.yahooPath) - 1);
    return;
  }
  if (strchr(ticker, '=') != nullptr) {
    strncpy(watch.yahooPath, ticker, sizeof(watch.yahooPath) - 1);
    return;
  }
  size_t len = strlen(ticker);
  if (len > 4 && iequals(ticker + len - 3, ".SA")) {
    strncpy(watch.yahooPath, ticker, sizeof(watch.yahooPath) - 1);
    watch.state.percentOnly = true;
    return;
  }
  snprintf(watch.yahooPath, sizeof(watch.yahooPath), "%.24s.SA", ticker);
  watch.state.percentOnly = true;
}

void quotes_formatBrPrice(float value, bool integerPrice, char *out, size_t outLen) {
  if (isnan(value) || outLen == 0) {
    if (outLen > 0) {
      strncpy(out, "--", outLen);
      out[outLen - 1] = '\0';
    }
    return;
  }

  if (integerPrice) {
    snprintf(out, outLen, "%.0f", value);
    String s(out);
    int dot = s.indexOf('.');
    if (dot < 0) {
      dot = s.length();
    }
    String grouped;
    int count = 0;
    for (int i = dot - 1; i >= 0; i--) {
      grouped = s.charAt(i) + grouped;
      count++;
      if (count == 3 && i > 0) {
        grouped = '.' + grouped;
        count = 0;
      }
    }
    if (dot < (int)s.length()) {
      grouped += ',' + s.substring(dot + 1);
    }
    strncpy(out, grouped.c_str(), outLen);
    out[outLen - 1] = '\0';
    return;
  }

  snprintf(out, outLen, "%.2f", value);
  char *dot = strchr(out, '.');
  if (dot != nullptr) {
    *dot = ',';
  }
}

void quotes_formatChangePct(float pct, char *out, size_t outLen) {
  if (isnan(pct) || outLen == 0) {
    if (outLen > 0) {
      strncpy(out, "--", outLen);
      out[outLen - 1] = '\0';
    }
    return;
  }
  snprintf(out, outLen, "%+.2f%%", pct);
  char *dot = strchr(out, '.');
  if (dot != nullptr) {
    *dot = ',';
  }
}

bool quotes_fetchOne(QuoteWatch &watch) {
  if (WiFi.status() != WL_CONNECTED) {
    return false;
  }

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  String url = String("https://") + YAHOO_HOST + "/v8/finance/chart/" + watch.yahooPath +
               "?interval=1d&range=1d";

  http.setTimeout(12000);
  http.setUserAgent(HTTP_USER_AGENT);
  if (!http.begin(client, url)) {
    Serial.printf("HTTP begin falhou: %s\n", watch.label);
    return false;
  }

  const int httpCode = http.GET();
  if (httpCode != HTTP_CODE_OK) {
    Serial.printf("%s HTTP %d\n", watch.label, httpCode);
    http.end();
    return false;
  }

  const String payload = http.getString();
  http.end();

  if (payload.length() < 32) {
    return false;
  }

  static JsonDocument doc;
  doc.clear();
  const DeserializationError err = deserializeJson(doc, payload);
  if (err) {
    Serial.printf("%s JSON: %s\n", watch.label, err.c_str());
    return false;
  }

  JsonArray result = doc["chart"]["result"].as<JsonArray>();
  if (result.isNull() || result.size() == 0) {
    return false;
  }

  JsonObject meta = result[0]["meta"];
  if (meta.isNull()) {
    return false;
  }

  watch.state.price = meta["regularMarketPrice"].as<float>();
  if (meta["regularMarketChangePercent"].is<float>()) {
    watch.state.changePct = meta["regularMarketChangePercent"].as<float>();
  } else if (!isnan(watch.state.price) && meta["chartPreviousClose"].is<float>()) {
    const float prev = meta["chartPreviousClose"].as<float>();
    if (prev != 0.0f) {
      watch.state.changePct = ((watch.state.price - prev) / prev) * 100.0f;
    }
  }
  watch.state.hasData = !isnan(watch.state.price);
  return watch.state.hasData;
}