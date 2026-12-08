#pragma once

#include <lvgl.h>
#include <LGFX_ES3C35P.hpp>

bool display_lvgl_init();
void display_lvgl_tick(uint32_t ms);
LGFX *display_lcd();