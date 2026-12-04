// The lobby beta's YouGame page, host side (owner's pick NF4, 12-04): the state behind the panel images (yg_panel.h).
// The menu polls it every frame while YouGame's page shows (CMD_YOUGAME_MENU 0x70..0x74, mu_yg_panel.inc); it asks
// the launcher for its lobby every 3 s on a worker, adds the game's own chat, and remakes the images on a change.
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "yg_panel.h"
#include <cstdint>

namespace yg_page {
bool on();                          // the lobby beta (host::lobby_beta) with a launcher to ask
uint32_t poll();                    // once a frame while the page shows: the images' serial (0: none yet)
const yg_panel::Image& image(int which);   // 0 the panel, 1 the players-online line, 2 the party chip (empty: none)
void tab(int to);                   // 0 All, 1 Friends' rooms; -1 the other one
// The cursor in the room list: -1 back on the menu's rows; `step` moves it (clamped). Returns the focus now.
int focus_set(int focus);
int focus_step(int step);
int focus();
int rooms_shown();                  // rooms in the tab
bool join_focus();                  // A on a room: the typed-code route into it (slippi::online::join_friends_typed)
void closed();                      // the page went away: the worker stops asking
}  // namespace yg_page
