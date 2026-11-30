/*
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/kernel.h>

#include <zmk/battery.h>
#include <zmk/display.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/split_peripheral_status_changed.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/split/bluetooth/peripheral.h>
#include <zmk/usb.h>

#include "panel.h"
#include "render.h"

static struct peripheral_view view_get(const zmk_event_t *eh) {
    return (struct peripheral_view){
        .battery = zmk_battery_state_of_charge(),
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
        .charging = zmk_usb_is_powered(),
#endif
        .connected = zmk_split_bt_peripheral_is_connected(),
    };
}

static void view_update(struct peripheral_view view) {
    render_peripheral(panel_pixels(), &view);
    panel_flush();
}

ZMK_DISPLAY_WIDGET_LISTENER(cheatsheet_peripheral, struct peripheral_view, view_update, view_get)
ZMK_SUBSCRIPTION(cheatsheet_peripheral, zmk_battery_state_changed);
ZMK_SUBSCRIPTION(cheatsheet_peripheral, zmk_split_peripheral_status_changed);
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(cheatsheet_peripheral, zmk_usb_conn_state_changed);
#endif

void screen_start(void) { cheatsheet_peripheral_init(); }
