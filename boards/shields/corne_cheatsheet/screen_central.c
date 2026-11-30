/*
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>

#include <zmk/battery.h>
#include <zmk/ble.h>
#include <zmk/display.h>
#include <zmk/endpoints.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/keymap.h>
#include <zmk/usb.h>

#include "panel.h"
#include "render.h"

/* Only touched from the display work queue. */
static struct central_view view;

static void redraw(void) {
    render_central(panel_pixels(), &view);
    panel_flush();
}

struct battery_state {
    uint8_t level;
    bool charging;
};

static struct battery_state battery_get(const zmk_event_t *eh) {
    return (struct battery_state){
        .level = zmk_battery_state_of_charge(),
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
        .charging = zmk_usb_is_powered(),
#endif
    };
}

static void battery_update(struct battery_state state) {
    view.battery = state.level;
    view.charging = state.charging;
    redraw();
}

ZMK_DISPLAY_WIDGET_LISTENER(cheatsheet_battery, struct battery_state, battery_update, battery_get)
ZMK_SUBSCRIPTION(cheatsheet_battery, zmk_battery_state_changed);
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(cheatsheet_battery, zmk_usb_conn_state_changed);
#endif

struct output_state {
    enum view_link link;
    uint8_t profile;
};

static struct output_state output_get(const zmk_event_t *eh) {
    struct output_state state = {.link = LINK_USB};

    if (zmk_endpoints_selected().transport == ZMK_TRANSPORT_BLE) {
        state.link = zmk_ble_active_profile_is_open()        ? LINK_OPEN
                     : zmk_ble_active_profile_is_connected() ? LINK_BT
                                                             : LINK_LOST;
        state.profile = zmk_ble_active_profile_index() + 1;
    }
    return state;
}

static void output_update(struct output_state state) {
    view.link = state.link;
    view.profile = state.profile;
    redraw();
}

ZMK_DISPLAY_WIDGET_LISTENER(cheatsheet_output, struct output_state, output_update, output_get)
ZMK_SUBSCRIPTION(cheatsheet_output, zmk_endpoint_changed);
ZMK_SUBSCRIPTION(cheatsheet_output, zmk_ble_active_profile_changed);
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(cheatsheet_output, zmk_usb_conn_state_changed);
#endif

struct layer_state {
    uint8_t index;
};

static struct layer_state layer_get(const zmk_event_t *eh) {
    return (struct layer_state){.index = zmk_keymap_highest_layer_active()};
}

static void layer_update(struct layer_state state) {
    if (view.layer != state.index) {
        view.layer = state.index;
        redraw();
    }
}

ZMK_DISPLAY_WIDGET_LISTENER(cheatsheet_layer, struct layer_state, layer_update, layer_get)
ZMK_SUBSCRIPTION(cheatsheet_layer, zmk_layer_state_changed);

/* Bit n is HID usage 0xE0 + n: LCtrl, LShift, LAlt, LGui, then the right-hand four. */
struct mods_state {
    uint8_t held;
};

#define FIRST_MOD 0xE0

/*
 * Follows the key events instead of asking zmk_hid for its modifiers, because listener order
 * decides whether zmk_hid has seen this event yet.
 */
static struct mods_state mods_get(const zmk_event_t *eh) {
    static uint8_t held;
    const struct zmk_keycode_state_changed *ev = eh ? as_zmk_keycode_state_changed(eh) : NULL;

    if (ev && ev->usage_page == HID_USAGE_KEY && IN_RANGE(ev->keycode, FIRST_MOD, FIRST_MOD + 7)) {
        WRITE_BIT(held, ev->keycode - FIRST_MOD, ev->state);
    }
    return (struct mods_state){.held = held};
}

static void mods_update(struct mods_state state) {
    static uint8_t drawn;

    /* Every keystroke lands here, so only redraw when a modifier actually changed. */
    if (state.held == drawn) {
        return;
    }
    drawn = state.held;
    view.ctrl = drawn & (BIT(0) | BIT(4));
    view.shift = drawn & (BIT(1) | BIT(5));
    view.opt = drawn & (BIT(2) | BIT(6));
    view.cmd = drawn & (BIT(3) | BIT(7));
    redraw();
}

ZMK_DISPLAY_WIDGET_LISTENER(cheatsheet_mods, struct mods_state, mods_update, mods_get)
ZMK_SUBSCRIPTION(cheatsheet_mods, zmk_keycode_state_changed);

void screen_start(void) {
    cheatsheet_battery_init();
    cheatsheet_output_init();
    cheatsheet_layer_init();
    cheatsheet_mods_init();
}
