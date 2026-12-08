#pragma once

// [docs/pinout.md](docs/pinout.md) — ES3C35P / ST77922 320×480

constexpr int PIN_LCD_CS = 10;
constexpr int PIN_LCD_CLK = 12;
constexpr int PIN_LCD_D0 = 11;
constexpr int PIN_LCD_D1 = 13;
constexpr int PIN_LCD_D2 = 14;
constexpr int PIN_LCD_D3 = 9;
constexpr int PIN_BACKLIGHT = 41;

constexpr int PIN_TOUCH_SDA = 38;
constexpr int PIN_TOUCH_SCL = 39;
constexpr int PIN_TOUCH_INT = 47;
constexpr int PIN_TOUCH_RST = 48;

constexpr int SCREEN_W = 320;
constexpr int SCREEN_H = 480;