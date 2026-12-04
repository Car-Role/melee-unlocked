// SPDX-License-Identifier: GPL-2.0-or-later
#include "yg_page.h"
#include "chat.h"
#include "slippi_online.h"
#include "yougame_link.h"
#include "../host/host.h"
#include "../host/lobby_beta.h"
#include "../host/test_env.h"
#include <fstream>
#include <iterator>
#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>

namespace yg_page {
namespace {
std::mutex g_mx;
yg_panel::Model g_model;
yg_panel::Image g_img[3];
uint32_t g_serial = 0;
std::string g_view;                 // the last muLobbyView answer
std::string g_chat_key;             // what the chat lines were when the images were made
bool g_dirty = true;
std::atomic<bool> g_worker{false};
std::atomic<int64_t> g_asked_ms{0};
int64_t now_ms() { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

void worker() {
  int last_log = -1;
  while (now_ms() - g_asked_ms.load() < 5000) {
    // Hidden runs: MELEE_TEST_LOBBY_VIEW=<file> answers in the launcher's place (the same JSON muLobbyView gives).
    std::string view;
    if (const char* f = host::test_env::getenv("MELEE_TEST_LOBBY_VIEW"); f && *f) {
      std::ifstream in(f); view.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    } else view = yougame::lobby_view_json();
    {
      std::lock_guard<std::mutex> lock(g_mx);
      if (!view.empty() && view != g_view) { g_view = view; yg_panel::read_view(view, &g_model); g_dirty = true; }
      const int rooms = (int)g_model.rooms.size();
      if (rooms != last_log) { host::log("yougame page (beta): the launcher's lobby: %d online, %zu friends, %d rooms", g_model.online, g_model.friends.size(), rooms); last_log = rooms; }
    }
    for (int i = 0; i < 30 && now_ms() - g_asked_ms.load() < 5000; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }
  g_worker = false;
}
// The game's chat lines (oldest first) as the panel shows them, and a key that changes when they do.
std::vector<yg_panel::ChatLine> chat_lines(std::string* key) {
  std::vector<yg_panel::ChatLine> out;
  const chat::View v = chat::view();
  for (const auto& l : v.lines) {
    yg_panel::ChatLine c;
    c.tag = l.system ? "Note" : l.team ? "Team" : "All";
    c.channel = l.system ? 0 : l.team ? 1 : 0;
    c.name = l.system ? std::string() : l.name;
    c.text = l.text;
    out.push_back(c);
    *key += c.tag + c.name + ":" + c.text + "\n";
  }
  return out;
}
}  // namespace

bool on() { return host::lobby_beta(); }

uint32_t poll() {
  if (!on()) return 0;
  g_asked_ms = now_ms();
  if (!g_worker.exchange(true)) std::thread(worker).detach();
  std::string key;
  std::vector<yg_panel::ChatLine> lines = chat_lines(&key);
  std::lock_guard<std::mutex> lock(g_mx);
  if (key != g_chat_key) { g_chat_key = key; g_model.chat = std::move(lines); g_dirty = true; }
  {   // a HUD switch changed in Settings: the pictures again
    const int hud = (chat::hud_shows(chat::kHudPanel) ? 1 : 0) | (chat::hud_shows(chat::kHudPlayers) ? 2 : 0) | (chat::hud_shows(chat::kHudParty) ? 4 : 0) |
                    (chat::hud_shows(chat::kHudCards) ? 8 : 0) | (chat::hud_shows(chat::kHudChat) ? 16 : 0);
    static int last = -1;
    if (hud != last) { last = hud; g_dirty = true; }
  }
  if (g_dirty) {
    g_dirty = false;
    // Settings > Online > Online HUD: a hidden piece is no picture (the page then shows as without the beta)
    g_model.show_cards = chat::hud_shows(chat::kHudCards);
    g_model.show_chat = chat::hud_shows(chat::kHudChat);
    g_img[0] = chat::hud_shows(chat::kHudPanel) ? yg_panel::panel(g_model) : yg_panel::Image{};
    g_img[1] = chat::hud_shows(chat::kHudPlayers) ? yg_panel::top_line(g_model) : yg_panel::Image{};
    g_img[2] = g_model.party.empty() || !chat::hud_shows(chat::kHudParty) ? yg_panel::Image{} : yg_panel::party_chip(g_model);
    if (++g_serial == 0) g_serial = 1;
  }
  return g_serial;
}
const yg_panel::Image& image(int which) { static const yg_panel::Image none; return which >= 0 && which < 3 ? g_img[which] : none; }
void tab(int to) {
  std::lock_guard<std::mutex> lock(g_mx);
  const int t = to < 0 ? 1 - g_model.tab : (to ? 1 : 0);
  if (t != g_model.tab) { g_model.tab = t; g_model.focus = -1; g_dirty = true; }
}
int focus_set(int f) {
  std::lock_guard<std::mutex> lock(g_mx);
  const int n = (int)yg_panel::tab_rooms(g_model).size();
  const int v = n == 0 ? -1 : std::max(-1, std::min(f, n - 1));
  if (v != g_model.focus) { g_model.focus = v; g_dirty = true; }
  return g_model.focus;
}
int focus_step(int step) { int f; { std::lock_guard<std::mutex> lock(g_mx); f = g_model.focus; } return focus_set(std::max(0, f + step)); }
int focus() { std::lock_guard<std::mutex> lock(g_mx); return g_model.focus; }
int rooms_shown() { std::lock_guard<std::mutex> lock(g_mx); return (int)yg_panel::tab_rooms(g_model).size(); }
bool join_focus() {
  std::string code, name;
  {
    std::lock_guard<std::mutex> lock(g_mx);
    const std::vector<int> list = yg_panel::tab_rooms(g_model);
    if (g_model.focus < 0 || g_model.focus >= (int)list.size()) return false;
    const yg_panel::Room& r = g_model.rooms[list[g_model.focus]];
    code = r.code.empty() ? r.host : r.code; name = r.name;
  }
  if (code.empty()) return false;
  host::log("yougame page (beta): joining \"%s\" (%s)", name.c_str(), code.c_str());
  return slippi::online::join_friends_typed(code);
}
void closed() { g_asked_ms = 0; std::lock_guard<std::mutex> lock(g_mx); g_model.focus = -1; g_dirty = true; }
}  // namespace yg_page
