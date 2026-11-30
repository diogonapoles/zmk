/*
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <lvgl.h>
#include <stdint.h>

/* Creates the full-screen canvas. Call once, before panel_pixels() or panel_flush(). */
void panel_init(lv_obj_t *parent);

/* Buffer to render into, then push to the display with panel_flush(). */
uint8_t *panel_pixels(void);
void panel_flush(void);

/* Implemented per half: start listening for state and draw it. */
void screen_start(void);
