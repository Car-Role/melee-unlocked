// The lobby beta's YouGame page images (yg_panel.h). Layout measured from the owner's pick NF4 (mockup display pixels
// times 1.613, the panel's 305 display pixels to its 492 texels): Friends (three faces with where they are), Rooms with
// the L / R tabs and up to three room cards (compact rows past three), Chat with the newest lines and a join card.
// SPDX-License-Identifier: GPL-2.0-or-later
#include "yg_panel.h"
#include "menu_label_art.h"
#include "../host/cosmetic_mods.h"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cmath>
#include <map>
#include <mutex>

namespace yg_panel {
namespace {
struct RGBA { float r, g, b, a; };
RGBA rgb(int hex, float a = 1.0f) { return {((hex >> 16) & 255) / 255.0f, ((hex >> 8) & 255) / 255.0f, (hex & 255) / 255.0f, a}; }
// NF4: the launcher's purple (panel #3a2c66 to #241d40, edge #6c5fc0, pills #8a7bff, gold headers).
const RGBA kTop = rgb(0x3A2C66), kBottom = rgb(0x241D40), kEdge = rgb(0x6C5FC0), kPill = rgb(0x8A7BFF), kGold = rgb(0xFFC83C),
           kWhite = rgb(0xFFFFFF), kSoft = rgb(0xD2CBF0), kDim = rgb(0xA49CC8), kRow = rgb(0x45378A), kRowEdge = rgb(0x9C8FF5),
           kGreen = rgb(0x6FD98A), kAmber = rgb(0xFFA94D), kPink = rgb(0xFF7C9C), kBlue = rgb(0x7CB8FF), kRoomName = rgb(0xF2C77A);

struct Canvas {
  int w, h; std::vector<RGBA> px;
  Canvas(int w_, int h_) : w(w_), h(h_), px((size_t)w_ * h_, RGBA{0, 0, 0, 0}) {}
  void blend(int x, int y, RGBA c, float cover) {
    if (x < 0 || y < 0 || x >= w || y >= h || cover <= 0) return;
    const float a = std::min(1.0f, c.a * cover);
    RGBA& d = px[(size_t)y * w + x];
    const float out = a + d.a * (1 - a);
    if (out <= 0) return;
    d.r = (c.r * a + d.r * d.a * (1 - a)) / out; d.g = (c.g * a + d.g * d.a * (1 - a)) / out; d.b = (c.b * a + d.b * d.a * (1 - a)) / out;
    d.a = out;
  }
};
// Coverage of a rounded box at a pixel (1 inside, a soft edge of one pixel).
float rbox(float x, float y, float bx, float by, float bw, float bh, float r) {
  const float cx = std::clamp(x, bx + r, bx + bw - r), cy = std::clamp(y, by + r, by + bh - r);
  const float d = std::hypot(x - cx, y - cy) - r;
  return std::clamp(0.5f - d, 0.0f, 1.0f);
}
void fill_box(Canvas& c, float bx, float by, float bw, float bh, float r, RGBA top, RGBA bottom) {
  for (int y = std::max(0, (int)by); y < std::min(c.h, (int)std::ceil(by + bh)); ++y) {
    const float t = bh > 1 ? std::clamp((y + 0.5f - by) / bh, 0.0f, 1.0f) : 0.0f;
    const RGBA col{top.r + (bottom.r - top.r) * t, top.g + (bottom.g - top.g) * t, top.b + (bottom.b - top.b) * t, top.a + (bottom.a - top.a) * t};
    for (int x = std::max(0, (int)bx); x < std::min(c.w, (int)std::ceil(bx + bw)); ++x) c.blend(x, y, col, rbox(x + 0.5f, y + 0.5f, bx, by, bw, bh, r));
  }
}
void fill_box(Canvas& c, float bx, float by, float bw, float bh, float r, RGBA col) { fill_box(c, bx, by, bw, bh, r, col, col); }
void line_box(Canvas& c, float bx, float by, float bw, float bh, float r, float t, RGBA col) {
  for (int y = std::max(0, (int)by - 1); y < std::min(c.h, (int)std::ceil(by + bh) + 1); ++y)
    for (int x = std::max(0, (int)bx - 1); x < std::min(c.w, (int)std::ceil(bx + bw) + 1); ++x) {
      const float outer = rbox(x + 0.5f, y + 0.5f, bx, by, bw, bh, r), inner = rbox(x + 0.5f, y + 0.5f, bx + t, by + t, bw - 2 * t, bh - 2 * t, std::max(0.0f, r - t));
      c.blend(x, y, col, outer - inner);
    }
}
void hline(Canvas& c, float x, float y, float w, RGBA col) { for (int i = (int)x; i < (int)(x + w); ++i) c.blend(i, (int)y, col, 1.0f); }
void disc(Canvas& c, float cx, float cy, float d, RGBA col) { fill_box(c, cx - d / 2, cy - d / 2, d, d, d / 2, col); }

// ---- text in the game's font: `cell` pixels a 32-texel cell, from its top-left, a soft dark shadow under it
std::string ascii(const std::string& s) { std::string o; for (unsigned char ch : s) o += ch >= 32 && ch < 127 ? (char)ch : ' '; return o; }
float text_w(const std::string& s0, float cell) { float w = 0; for (char ch : ascii(s0)) w += menu_label_art::advance_of(ch); return w * cell / 32.0f; }
std::string fit(const std::string& s0, float cell, float maxw) {
  std::string s = ascii(s0);
  if (maxw <= 0 || text_w(s, cell) <= maxw) return s;
  while (!s.empty() && text_w(s + "..", cell) > maxw) s.pop_back();
  return s + "..";
}
float text(Canvas& c, const std::string& s0, float x, float y, float cell, RGBA col, float maxw = 0, bool right = false) {
  const std::string s = fit(s0, cell, maxw);
  const float k = cell / 32.0f, w = text_w(s, cell);
  if (right) x -= w;
  for (int pass = 0; pass < 2; ++pass) {   // the shadow, then the letters
    const float ox = pass == 0 ? std::max(1.0f, cell / 22.0f) : 0, oy = ox;
    const RGBA ink = pass == 0 ? RGBA{0.05f, 0.03f, 0.12f, 0.55f * col.a} : col;
    float pen = x;
    for (char ch : s) {
      if (ch != ' ') {
        const float gx0 = pen - menu_label_art::left_of(ch) * k + ox, gy0 = y + oy;
        for (int py = std::max(0, (int)gy0); py < std::min(c.h, (int)(gy0 + cell) + 1); ++py)
          for (int qx = std::max(0, (int)gx0); qx < std::min(c.w, (int)(gx0 + cell) + 1); ++qx) {
            float a = 0;
            for (int sy = 0; sy < 2; ++sy) for (int sx = 0; sx < 2; ++sx)
              a += menu_label_art::coverage(ch, (qx + 0.25f + 0.5f * sx - gx0) / k, (py + 0.25f + 0.5f * sy - gy0) / k);
            c.blend(qx, py, ink, std::min(1.0f, a / 4.0f * 1.15f));
          }
      }
      pen += menu_label_art::advance_of(ch) * k;
    }
  }
  return w;
}

// ---- stock icons from the disc (24 x 24), scaled into a square
std::mutex g_icon_mutex;
std::map<int, std::vector<uint8_t>> g_icons;   // empty: none on this disc
const std::vector<uint8_t>& icon_of(int main) {
  std::lock_guard<std::mutex> lock(g_icon_mutex);
  auto it = g_icons.find(main);
  if (it != g_icons.end()) return it->second;
  std::vector<uint8_t> rgba; int w = 0, h = 0;
  if (main < 0 || main > 25 || !host::cosmetics::standard_stock_icon(main, 0, &rgba, &w, &h) || w != 24 || h != 24 || rgba.size() < 24u * 24u * 4u) rgba.clear();
  return g_icons[main] = rgba;
}
void stock(Canvas& c, int main, float x, float y, float side, const std::string& name) {
  const std::vector<uint8_t>& p = main >= 0 ? icon_of(main) : std::vector<uint8_t>();
  if (p.empty()) {   // no icon: the name's first letter on a disc, as the launcher draws it
    disc(c, x + side / 2, y + side / 2, side, kPill);
    const std::string l = name.empty() ? std::string("?") : std::string(1, (char)std::toupper((unsigned char)name[0]));
    const float cell = side * 0.72f;
    text(c, l, x + (side - text_w(l, cell)) / 2, y + side * 0.16f, cell, kWhite);
    return;
  }
  for (int py = std::max(0, (int)y); py < std::min(c.h, (int)(y + side)); ++py)
    for (int qx = std::max(0, (int)x); qx < std::min(c.w, (int)(x + side)); ++qx) {
      const float u = (qx + 0.5f - x) / side * 24 - 0.5f, v = (py + 0.5f - y) / side * 24 - 0.5f;
      const int u0 = std::clamp((int)std::floor(u), 0, 23), v0 = std::clamp((int)std::floor(v), 0, 23), u1 = std::min(23, u0 + 1), v1 = std::min(23, v0 + 1);
      const float fu = std::clamp(u - u0, 0.0f, 1.0f), fv = std::clamp(v - v0, 0.0f, 1.0f);
      float ch[4];
      for (int k = 0; k < 4; ++k) {
        auto at = [&](int a, int b) { return p[((size_t)b * 24 + a) * 4 + k] / 255.0f; };
        ch[k] = at(u0, v0) * (1 - fu) * (1 - fv) + at(u1, v0) * fu * (1 - fv) + at(u0, v1) * (1 - fu) * fv + at(u1, v1) * fu * fv;
      }
      c.blend(qx, py, RGBA{ch[0], ch[1], ch[2], 1.0f}, ch[3]);
    }
}

Image to_gx(const Canvas& c) {
  Image out; out.w = c.w; out.h = c.h; out.gx.assign((size_t)c.w * c.h * 4, 0);
  const int tiles_x = c.w / 4;
  for (int y = 0; y < c.h; ++y)
    for (int x = 0; x < c.w; ++x) {
      const RGBA& p = c.px[(size_t)y * c.w + x];
      auto b = [](float v) { return (uint8_t)std::lround(std::clamp(v, 0.0f, 1.0f) * 255.0f); };
      uint8_t* t = &out.gx[((size_t)(y / 4) * tiles_x + x / 4) * 64];
      const int at = (y % 4) * 4 + x % 4;
      t[at * 2] = b(p.a); t[at * 2 + 1] = b(p.r); t[32 + at * 2] = b(p.g); t[32 + at * 2 + 1] = b(p.b);
    }
  return out;
}
RGBA channel_colour(int channel) { return channel == 2 ? kGreen : channel == 1 ? kBlue : channel == 3 ? kAmber : kSoft; }
}  // namespace

std::vector<int> tab_rooms(const Model& m) {
  std::vector<int> out;
  for (int i = 0; i < (int)m.rooms.size(); ++i) if (m.tab == 0 || m.rooms[i].by_friend) out.push_back(i);
  return out;
}

Image panel(const Model& m) {
  if (!menu_label_art::font_ready()) return {};
  Canvas c(492, 700);
  fill_box(c, 0, 0, 492, 700, 10, kTop, kBottom);
  line_box(c, 0, 0, 492, 700, 10, 2.5f, kEdge);
  const float L = 14, R = 478;
  // Friends: three faces, each with its name and where they are
  text(c, "Friends", L, 14, 27, kGold);
  int online_friends = (int)m.friends.size();
  text(c, std::to_string(online_friends) + " online", R, 20, 17, kWhite, 0, true);
  if (!m.known) text(c, "Connecting to YouGame...", L + 4, 74, 19, kDim);
  else if (m.friends.empty()) text(c, "No friends online right now.", L + 4, 74, 19, kDim);
  const float cols[3] = {88, 242, 396};
  for (int i = 0; i < (int)m.friends.size() && i < 3; ++i) {
    const Friend& f = m.friends[i];
    const float cx = cols[i], side = 56;
    fill_box(c, cx - side / 2 - 3, 48, side + 6, side + 6, 6, rgb(0x1A1433));
    line_box(c, cx - side / 2 - 3, 48, side + 6, side + 6, 6, 2, f.in_match ? kAmber : kGold);
    stock(c, f.main, cx - side / 2, 51, side, f.name);
    const std::string n = fit(f.name, 19, 140), w = fit(f.where, 14, 148);
    text(c, n, cx - text_w(n, 19) / 2, 115, 19, kWhite);
    text(c, w, cx - text_w(w, 14) / 2, 136, 14, f.in_match ? kAmber : f.where == "Menus" ? kSoft : kRoomName);
  }
  hline(c, L, 158, R - L, rgb(0x6C5FC0, 0.7f));
  // Rooms: L [All] [Friends'] R, then the tab's rooms
  text(c, "Rooms", L, 168, 27, kGold);
  {
    float x = 160;
    x += text(c, "L", x, 175, 17, kDim) + 8;
    const char* tabs[2] = {"All", "Friends'"};
    for (int t = 0; t < 2; ++t) {
      const float w = text_w(tabs[t], 17) + 22;
      if (m.tab == t) fill_box(c, x, 170, w, 27, 13.5f, kPill); else line_box(c, x, 170, w, 27, 13.5f, 2, kPill);
      text(c, tabs[t], x + 11, 175, 17, kWhite);
      x += w + 8;
    }
    text(c, "R", x, 175, 17, kDim);
  }
  const std::vector<int> list = tab_rooms(m);
  int open = 0; for (int i : list) open += !m.rooms[i].in_game && m.rooms[i].players < m.rooms[i].size;
  text(c, std::to_string(open) + " open", R, 176, 17, kWhite, 0, true);
  const bool compact = list.size() > 3;   // NR5: past three (four with the compact rows), one line a room
  const float row_h = compact ? 34 : 52, gap = compact ? 5 : 7;
  const int shown = std::min<int>((int)list.size(), compact ? 5 : 3);
  float y = 206;
  if (list.empty()) text(c, m.tab == 1 ? "No rooms from friends right now." : m.known ? "No rooms open right now." : "Connecting to YouGame...", L + 4, y + 16, 19, kDim);
  // The focus scrolls the list so the room under the cursor is shown.
  const int first = m.focus >= shown ? m.focus - shown + 1 : 0;
  for (int k = 0; k < shown && first + k < (int)list.size(); ++k) {
    const Room& r = m.rooms[list[first + k]];
    const bool hot = first + k == m.focus;
    fill_box(c, L, y, R - L, row_h, 7, hot ? rgb(0x5A49B0) : kRow);
    line_box(c, L, y, R - L, row_h, 7, hot ? 3.0f : 2.0f, hot ? kGold : kRowEdge);
    const float icon = compact ? 24 : 32;
    float ix = L + 8;
    for (int n = 0; n < (int)r.members.size() && n < 2; ++n, ix += icon + 3) stock(c, r.members[n], ix, y + (row_h - icon) / 2, icon, r.host);
    if (r.members.empty()) { stock(c, -1, ix, y + (row_h - icon) / 2, icon, r.host); ix += icon + 3; }
    const float nx = L + 8 + 2 * (icon + 3) + 6;   // every name at one x, as NF4's
    const std::string count = std::to_string(r.players) + "/" + std::to_string(r.size);
    text(c, count, R - 12, y + (row_h - 21) / 2, 21, r.in_game ? kAmber : kWhite, 0, true);
    if (compact) text(c, r.name, nx, y + (row_h - 20) / 2, 20, kWhite, R - 70 - nx);
    else {
      text(c, r.name, nx, y + 7, 21, kWhite, R - 70 - nx);
      text(c, r.line, nx, y + 30, 15, kSoft, R - 70 - nx);
    }
    y += row_h + gap;
  }
  if ((int)list.size() > shown) text(c, "+" + std::to_string(list.size() - shown) + " more", R - 4, y - 2, 15, kDim, 0, true);
  // Chat: the join card (the newest room a friend opened, else the newest open room) and the last lines
  const float chat_top = 398;
  text(c, "Chat", L, chat_top, 27, kGold);
  const int card_room = !m.show_cards ? -1 : [&] {
    for (int i = (int)m.rooms.size() - 1; i >= 0; --i) if (m.rooms[i].by_friend && !m.rooms[i].in_game && m.rooms[i].players < m.rooms[i].size) return i;
    for (int i = (int)m.rooms.size() - 1; i >= 0; --i) if (!m.rooms[i].in_game && m.rooms[i].players < m.rooms[i].size) return i;
    return -1;
  }();
  float ly = chat_top + 34;
  const int line_room = 6;   // lines of chat that fit with the card (one more without it)
  const int max_lines = card_room >= 0 ? line_room - 2 : line_room;
  const int from = !m.show_chat ? (int)m.chat.size() : std::max(0, (int)m.chat.size() - max_lines);
  auto chat_line = [&](const ChatLine& l) {
    float x = L;
    x += text(c, "[" + l.tag + "] ", x, ly, 16, l.channel == 0 ? kWhite : channel_colour(l.channel));
    if (!l.name.empty()) x += text(c, l.name + ": ", x, ly, 16, l.channel == 0 ? kPink : channel_colour(l.channel));
    text(c, l.text, x, ly, 16, kWhite, R - x);
    ly += 27;
  };
  // the first line, then the card, then the rest (as NF4 shows a line above its card)
  int k = from;
  if (k < (int)m.chat.size()) chat_line(m.chat[k++]);
  if (card_room >= 0) {
    const Room& r = m.rooms[card_room];
    const float cy = ly - 2, ch = 62;
    fill_box(c, L, cy, R - L, ch, 7, kRow);
    line_box(c, L, cy, R - L, ch, 7, 2, kRowEdge);
    float x = L + 10;
    x += text(c, r.host.empty() ? r.name : r.host, x, cy + 7, 18, kAmber, 160);
    x += text(c, " is hosting ", x, cy + 7, 18, kWhite);
    text(c, r.name, x, cy + 7, 18, kWhite, R - 10 - x);
    text(c, r.line, L + 10, cy + 33, 14, kSoft, 250);
    float dx = R - 110;
    for (int s = 0; s < std::min(r.size, 6); ++s, dx += 10) disc(c, dx, cy + 41, 6, s < r.players ? kGreen : rgb(0x6C5FC0));
    const float bw = text_w("A Join", 15) + 18;
    fill_box(c, R - 10 - bw, cy + 30, bw, 24, 7, kPill);
    text(c, "A Join", R - 10 - bw + 9, cy + 35, 15, kWhite);
    ly = cy + ch + 9;
  }
  for (; k < (int)m.chat.size(); ++k) chat_line(m.chat[k]);
  if (m.show_chat && m.chat.empty() && card_room < 0) text(c, "Say hi: Y or Enter opens the chat.", L, ly, 16, kDim);
  hline(c, L, 660, R - L, rgb(0x6C5FC0, 0.7f));
  text(c, m.focus >= 0 ? "A: join. B: back to the menu." : "Y / Enter: chat", L, 670, 16, kSoft);
  return to_gx(c);
}

Image top_line(const Model& m) {
  if (!menu_label_art::font_ready() || !m.known) return {};
  Canvas c(448, 40);
  disc(c, 10, 20, 11, kGreen);
  int friends = (int)m.friends.size();
  float x = 24;
  x += text(c, std::to_string(m.online) + " playing", x, 9, 22, kWhite);
  if (friends > 0) { x += text(c, " . ", x, 9, 22, kSoft); text(c, std::to_string(friends) + (friends == 1 ? " friend online" : " friends online"), x, 9, 22, kWhite, 448 - x); }
  return to_gx(c);
}

Image party_chip(const Model& m) {
  if (!menu_label_art::font_ready() || !m.known) return {};
  Canvas c(372, 56);
  const int members = (int)m.party.size(), open = std::max(0, std::min(2, (m.party_size > 0 ? m.party_size : 4) - members));
  const float side = 38, step = side + 8, w = 22 + text_w("Party", 25) + 14 + std::min(members, 4) * step + std::max(open, 1) * step + 6;
  const float x0 = 372 - w;
  fill_box(c, x0, 2, w, 52, 8, rgb(0x1A1433, 0.85f));
  line_box(c, x0, 2, w, 52, 8, 2.5f, kGold);
  float x = x0 + 14 + text(c, "Party", x0 + 14, 15, 25, kGold) + 12;
  for (int i = 0; i < members && i < 4; ++i, x += step) {
    fill_box(c, x, 9, side, side, 4, rgb(0x241D40));
    stock(c, m.party[i].main, x + 2, 11, side - 4, m.party[i].name);
    line_box(c, x, 9, side, side, 4, 1.5f, kSoft);
  }
  for (int i = 0; i < std::max(open, 1); ++i, x += step) {   // the open places: "+", the menu's gold
    line_box(c, x, 9, side, side, 6, 2, kGold);
    text(c, "+", x + (side - text_w("+", 28)) / 2, 14, 28, kGold);
  }
  return to_gx(c);
}

void read_view(const std::string& text_json, Model* m) {
  const nlohmann::json j = nlohmann::json::parse(text_json, nullptr, false);
  if (!j.is_object() || !m) return;
  m->known = j.value("known", false);
  m->online = j.value("online", 0);
  m->friends.clear(); m->rooms.clear(); m->party.clear();
  for (const auto& f : j.value("friends", nlohmann::json::array()))
    if (f.is_object()) m->friends.push_back({f.value("name", std::string()), f.value("where", std::string()), f.value("main", -1), f.value("in_match", false)});
  for (const auto& r : j.value("rooms", nlohmann::json::array())) {
    if (!r.is_object()) continue;
    Room room;
    room.name = r.value("name", std::string()); room.code = r.value("code", std::string()); room.host = r.value("host", std::string());
    room.players = r.value("players", 0); room.size = r.value("size", 2); room.in_game = r.value("in_game", false); room.by_friend = r.value("friend", false);
    if (r.count("members") && r["members"].is_array()) for (const auto& x : r["members"]) if (x.is_number_integer()) room.members.push_back(x.get<int>());
    room.line = r.value("mode", std::string());
    const std::string rules = r.value("rules", std::string());
    if (!rules.empty() && rules != "Standard") room.line += " . " + rules;
    m->rooms.push_back(room);
  }
  // A party member's main: from the friends the launcher lists (you and strangers show their letter).
  for (const auto& p : j.value("party", nlohmann::json::array())) {
    if (!p.is_object()) continue;
    Member mem{p.value("name", std::string()), -1};
    for (const auto& f : m->friends) if (f.name == mem.name) mem.main = f.main;
    m->party.push_back(mem);
  }
  m->party_size = j.value("party_size", 0);
  // Chat lines in the view (a hidden run's sample; the launcher's public chat once YouGame has one). The game's own
  // chat lines replace them as soon as there are any (yg_page.cpp).
  if (j.count("chat") && j["chat"].is_array()) {
    m->chat.clear();
    for (const auto& l : j["chat"]) if (l.is_object())
      m->chat.push_back({l.value("tag", std::string("All")), l.value("name", std::string()), l.value("text", std::string()), l.value("channel", 0)});
  }
  const int count = (int)tab_rooms(*m).size();
  if (m->focus >= count) m->focus = count - 1;
}
}  // namespace yg_panel
