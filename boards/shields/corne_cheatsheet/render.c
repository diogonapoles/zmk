/*
 * SPDX-License-Identifier: MIT
 */

#include "render.h"

#include <string.h>

#include "glyphs.h"

/* Layer order in config/corne_choc_pro.keymap. Keep the legends below in step with it. */
enum { LAYER_BASE, LAYER_NUM, LAYER_FN, LAYER_ADJUST };

/* The top of the upright view is the right edge of the landscape panel. */
static void set_px(uint8_t *panel, int x, int y, bool on) {
    if (x < 0 || x >= VIEW_W || y < 0 || y >= VIEW_H) {
        return;
    }
    const int px = VIEW_H - 1 - y;
    uint8_t *byte = &panel[x * PANEL_STRIDE + (px >> 3)];
    const uint8_t mask = 0x80 >> (px & 7);
    *byte = on ? (*byte | mask) : (*byte & ~mask);
}

static void fill(uint8_t *panel, int x, int y, int w, int h, bool on) {
    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++) {
            set_px(panel, x + i, y + j, on);
        }
    }
}

static void character(uint8_t *panel, char c, int x, int y, bool on) {
    const uint8_t *rows = glyphs[(uint8_t)c & 0x7f];
    for (int j = 0; j < 8; j++) {
        for (int i = 0; i < 8; i++) {
            if (rows[j] & (0x80 >> i)) {
                set_px(panel, x + i, y + j, on);
            }
        }
    }
}

static void text(uint8_t *panel, const char *str, int x, int y, bool on) {
    for (; *str; str++, x += 8) {
        character(panel, *str, x, y, on);
    }
}

static void centered(uint8_t *panel, const char *str, int y, bool on) {
    text(panel, str, (VIEW_W - (int)strlen(str) * 8) / 2, y, on);
}

static void battery(uint8_t *panel, uint8_t level, bool charging) {
    fill(panel, 1, 1, 16, 8, true);
    fill(panel, 2, 2, 14, 6, false);
    fill(panel, 17, 3, 2, 4, true);
    fill(panel, 3, 3, (12 * (level > 100 ? 100 : level) + 50) / 100, 4, true);

    if (charging) {
        static const uint8_t bolt[][2] = {{10, 2}, {9, 3}, {8, 4}, {7, 5}, {8, 5},
                                          {9, 5},  {10, 5}, {9, 6}, {8, 6}, {7, 7}};
        fill(panel, 7, 2, 4, 6, false);
        for (int i = 0; i < (int)(sizeof(bolt) / sizeof(bolt[0])); i++) {
            set_px(panel, bolt[i][0], bolt[i][1], true);
        }
    }
}

static void link_status(uint8_t *panel, const struct central_view *view) {
    if (view->link == LINK_USB) {
        text(panel, "USB", 43, 1, true);
        return;
    }
    character(panel, view->link == LINK_BT ? 'B' : view->link == LINK_OPEN ? '?' : 'x', 51, 1,
              true);
    character(panel, '0' + view->profile, 59, 1, true);
}

static void modifiers(uint8_t *panel, const struct central_view *view) {
    const bool held[] = {view->cmd, view->opt, view->ctrl, view->shift};
    const char *icons = ICON_CMD ICON_OPT ICON_CTRL ICON_SHIFT;

    for (int i = 0; i < 4; i++) {
        const int x = 2 + i * 17;
        if (held[i]) {
            fill(panel, x, 143, 13, 13, true);
        }
        character(panel, icons[i], x + 2, 146, !held[i]);
    }
}

static void base_page(uint8_t *panel, const struct central_view *view) {
    static const char *const hints[][2] = {
        {"NUM", "123 {}"},
        {"FN", ICON_LEFT ICON_DOWN ICON_UP ICON_RIGHT},
        {"both", "F1 BT"},
    };

    centered(panel, "hold", 36, true);
    for (int i = 0; i < 3; i++) {
        centered(panel, hints[i][0], 52 + i * 28, true);
        centered(panel, hints[i][1], 62 + i * 28, true);
        fill(panel, 14, 73 + i * 28, 40, 1, true);
    }

    if (view->cmd || view->opt || view->ctrl || view->shift) {
        modifiers(panel, view);
    } else {
        centered(panel, "JK=Esc", 146, true);
    }
}

static void adjust_page(uint8_t *panel) {
    static const char *const safe[] = {"1-0 F1+", "HJ F11+", "ASDFG BT", "V unlock"};
    static const char *const careful[] = {"C lights", "X rstart", "Z boot L", ICON_LEFT "H boot",
                                          "B clear!"};

    for (int i = 0; i < 4; i++) {
        text(panel, safe[i], 2, 36 + i * 14, true);
    }
    fill(panel, 0, 96, VIEW_W, 1, true);
    for (int i = 0; i < 5; i++) {
        text(panel, careful[i], 2, 102 + i * 11, true);
    }
}

/* Each key gets a dot, and a legend if the layer gives it something to do. */
static void keys(uint8_t *panel, const char *const rows[3], int cols, int x0, int pitch, int inset,
                 int y0) {
    for (int j = 0; j < 3; j++) {
        for (int i = 0; i < cols; i++) {
            const int x = x0 + i * pitch, y = y0 + j * 14;
            set_px(panel, x + 5, y + 11, true);
            character(panel, rows[j][i], x + inset, y, true);
        }
    }
}

static void grid_page(uint8_t *panel, const struct central_view *view) {
    static const char *const num_left[] = {"12345", "     ", "     "};
    static const char *const num_right[] = {("67890" ICON_BSPC), "-=[]\\`", "_+{}| "};
    /* What Shift turns the number layer into. The bottom row is already shifted symbols. */
    static const char *const sym_left[] = {"!@#$%", "     ", "     "};
    static const char *const sym_right[] = {("^&*()" ICON_BSPC), "_+{}|~", "_+{}| "};
    static const char *const fn_left[] = {"     ", (ICON_VOLDN ICON_VOLUP ICON_MUTE "  "), "     "};
    static const char *const fn_right[] = {
        ICON_HOME ICON_PGDN ICON_PGUP ICON_END ICON_UP ICON_DEL,
        ICON_LEFT ICON_DOWN ICON_UP ICON_RIGHT ICON_LEFT ICON_RIGHT,
        "    " ICON_DOWN " ",
    };
    const bool num = view->layer == LAYER_NUM;

    const char *const *left = !num ? fn_left : view->shift ? sym_left : num_left;
    const char *const *right = !num ? fn_right : view->shift ? sym_right : num_right;

    keys(panel, left, 5, 2, 13, 2, 34);
    fill(panel, 8, 80, 52, 1, true);
    keys(panel, right, 6, 1, 11, 1, 88);
    modifiers(panel, view);
}

void render_central(uint8_t panel[PANEL_BYTES], const struct central_view *view) {
    static const char *const titles[] = {"BASE", "NUM", "FN", "ADJUST"};
    const bool known = view->layer <= LAYER_ADJUST;

    memset(panel, 0, PANEL_BYTES);
    battery(panel, view->battery, view->charging);
    link_status(panel, view);
    fill(panel, 0, 12, VIEW_W, 15, true);
    centered(panel, known ? titles[view->layer] : "EXTRA", 16, false);

    switch (view->layer) {
    case LAYER_NUM:
    case LAYER_FN:
        grid_page(panel, view);
        break;
    case LAYER_ADJUST:
        adjust_page(panel);
        break;
    default:
        base_page(panel, view);
        break;
    }
}

void render_peripheral(uint8_t panel[PANEL_BYTES], const struct peripheral_view *view) {
    memset(panel, 0, PANEL_BYTES);
    for (int y = 12; y < VIEW_H; y++) {
        for (int x = 0; x < VIEW_W; x++) {
            set_px(panel, x, y, moon_art[y][x >> 3] & (0x80 >> (x & 7)));
        }
    }
    battery(panel, view->battery, view->charging);
    if (view->connected) {
        text(panel, "ok", 50, 1, true);
    }
}
