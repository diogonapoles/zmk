/*
 * SPDX-License-Identifier: MIT
 */

#include "panel.h"

#include <zmk/display/status_screen.h>

#include "render.h"

#define PALETTE_BYTES (2 * sizeof(lv_color32_t))

static uint8_t buffer[PALETTE_BYTES + PANEL_BYTES] __aligned(4);
static lv_obj_t *canvas;

void panel_init(lv_obj_t *parent) {
    static const uint8_t palette[PALETTE_BYTES] = {
        0xff, 0xff, 0xff, 0xff, /* 0: white background */
        0x00, 0x00, 0x00, 0xff, /* 1: black ink */
    };
    memcpy(buffer, palette, sizeof(palette));

    canvas = lv_canvas_create(parent);
    lv_canvas_set_buffer(canvas, buffer, VIEW_H, VIEW_W, LV_IMG_CF_INDEXED_1BIT);
    lv_obj_align(canvas, LV_ALIGN_TOP_LEFT, 0, 0);
}

uint8_t *panel_pixels(void) { return buffer + PALETTE_BYTES; }

void panel_flush(void) { lv_obj_invalidate(canvas); }

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);

    panel_init(screen);
    screen_start();
    return screen;
}
