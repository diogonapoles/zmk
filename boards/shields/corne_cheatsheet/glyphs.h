/*
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>

/* Icons live in the control-code slots of the font, so strings can mix text and icons. */
#define ICON_CMD "\001"
#define ICON_OPT "\002"
#define ICON_CTRL "\003"
#define ICON_SHIFT "\004"
#define ICON_LEFT "\005"
#define ICON_RIGHT "\006"
#define ICON_UP "\007"
#define ICON_DOWN "\010"
#define ICON_HOME "\011"
#define ICON_END "\012"
#define ICON_PGUP "\013"
#define ICON_PGDN "\014"
#define ICON_BSPC "\015"
#define ICON_DEL "\016"
#define ICON_VOLDN "\017"
#define ICON_VOLUP "\020"
#define ICON_MUTE "\021"

extern const uint8_t glyphs[128][8];
extern const uint8_t moon_art[160][9];
