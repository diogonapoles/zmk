/*
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

/* Pure drawing: no ZMK or LVGL here, so it can be compiled and tested on a host. */

/* The screen as you look at it, upright. */
#define VIEW_W 68
#define VIEW_H 160

/* The panel itself is landscape, one bit per pixel, MSB first. */
#define PANEL_STRIDE 20
#define PANEL_BYTES (PANEL_STRIDE * VIEW_W)

enum view_link { LINK_USB, LINK_BT, LINK_OPEN, LINK_LOST };

struct central_view {
    uint8_t battery;
    bool charging;
    enum view_link link;
    uint8_t profile; /* 1-based */
    uint8_t layer;
    bool cmd, opt, ctrl, shift;
};

struct peripheral_view {
    uint8_t battery;
    bool charging;
    bool connected;
};

void render_central(uint8_t panel[PANEL_BYTES], const struct central_view *view);
void render_peripheral(uint8_t panel[PANEL_BYTES], const struct peripheral_view *view);
