#pragma once

#include <cmath>
#include <cstddef>

struct QuoteState {
  float price = NAN;
  float changePct = NAN;
  bool hasData = false;
  bool integerPrice = false;
  bool percentOnly = false;
};

struct QuoteWatch {
  char label[13];
  char yahooPath[32];
  QuoteState state;
};

void quotes_configureWatch(QuoteWatch &watch, const char *ticker);
void quotes_formatBrPrice(float value, bool integerPrice, char *out, size_t outLen);
void quotes_formatChangePct(float pct, char *out, size_t outLen);

bool quotes_fetchOne(QuoteWatch &watch);