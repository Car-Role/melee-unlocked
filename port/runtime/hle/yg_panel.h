// The lobby beta's YouGame page in the game (owner's pick NF4, 12-04): the panel beside the YouGame rows (friends with
// where they are, the rooms on two tabs (All | Friends' rooms), the chat with a join card), the players-online line at
// the top left and the party chip at the top right. Each is one image made here, in the game's own font (the DOL's
// text font, menu_label_art) with the disc's stock icons, in the launcher's purple; the menu draws them as quads
// (sourceport/game/shim/mu_yg_panel.inc). The data is the launcher's lobby (muLobbyView), so the game and the launcher
// show the same. Display only.
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace yg_panel {
struct Friend { std::string name, where; int main = -1; bool in_match = false; };
struct Room { std::string name, code, host, line, card_line; int players = 0, size = 2; std::vector<int> members; bool by_friend = false, in_game = false; };
struct ChatLine { std::string tag, name, text; int channel = 0; };   // channel: 0 All, 1 Team, 2 Party, 3 a name
struct Member { std::string name; int main = -1; };
struct Model {
  bool known = false;
  int online = 0;
  std::vector<Friend> friends;
  std::vector<Room> rooms;          // every public room; the panel shows the tab's
  std::vector<ChatLine> chat;       // oldest first
  std::vector<Member> party;        // your room's members (the party until YouGame's parties are live)
  int party_size = 0;
  int tab = 0;                      // 0 All, 1 Friends' rooms
  int focus = -1;                   // the room under the cursor in the tab's list, -1 on the menu's rows
  bool show_cards = true, show_chat = true;   // Settings > Online > Online HUD
};
// A GX RGBA8 image (4x4 texel tiles, 64 bytes: 16 AR pairs then 16 GB pairs).
struct Image { int w = 0, h = 0; std::vector<uint8_t> gx; };
// The rooms the tab shows, in order (indices into model.rooms).
std::vector<int> tab_rooms(const Model& model);
// Empty images when the disc has no font.
Image panel(const Model& model);       // NF4's panel: 492 x 700, drawn over 492 x 636 at (891, 232) of a 1440 x 1080 screen
Image top_line(const Model& model);    // "128 playing . 3 friends online": 448 x 40 at (49, 30)
Image party_chip(const Model& model);  // "Party" with the members and the open places: 372 x 56 at (1012, 26)
// The model from muLobbyView's JSON (the launcher's), keeping tab and focus.
void read_view(const std::string& json, Model* model);
}  // namespace yg_panel
