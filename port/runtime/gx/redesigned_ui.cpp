// Thin host adapter for the optional Redesigned UI refresh (ui_sources/redesigned/).
// SPDX-License-Identifier: GPL-2.0-or-later
#include "redesigned_ui.h"
#include "gx_core.h"
#include "live_view.h"
#include "render_options.h"
#include "user_texture.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "ui_sources/redesigned/theme.h"
#include "ui_sources/redesigned/assets.inl"
#include "ui_sources/redesigned/hud.inl"
#include "ui_sources/redesigned/banners.inl"
#include "ui_sources/redesigned/pause.inl"
#include "ui_sources/redesigned/match.inl"
#include "ui_sources/redesigned/prewarm.inl"
#include "ui_sources/redesigned/menus.inl"

namespace gx::redesigned_ui {
namespace {

std::atomic<uint32_t> g_flags{0};
std::atomic<float> g_replay_bar_h{0.0f};
std::atomic<float> g_widescreen_factor{1.0f};
std::atomic<uint64_t> g_frame_sequence{0};   // the simulation frame being presented (test log)
std::mutex g_mutex;
MuRedesignedUiSnapshot g_live_snap{};
bool g_has_source_snap = false;
uint64_t g_snap_generation = 0;
std::string g_iso_path;
std::string g_online_names[4];
DiscFileReader g_disc_reader;
uint64_t g_disc_reader_gen = 0;

gx::redesigned::theme::Fonts g_fonts{};
gx::redesigned::assets::DiscAssetBank g_assets;
gx::redesigned::match::MatchState g_match;
std::atomic<int> g_hud_layout{0};
std::atomic<bool> g_delta_chip{true};
std::atomic<bool> g_lens_missing{false};     // set_lens_picture_missing
std::atomic<bool> g_pause_on_screen{false};   // the match pause is drawn (pause_on_screen)
gx::redesigned::menus::MenuAnimState g_menu_anim;
float g_clock = 0.0f;
uint8_t g_cur_screen = MU_RUI_SCREEN_NONE;
uint8_t g_prev_screen = MU_RUI_SCREEN_NONE;
float g_screen_trans_t = 1.0f;

// Line height over em of a TrueType face (hhea ascent - descent, over head.unitsPerEm): the factor
// between ImGui's pixel size and the em size the design names. 1 when the file cannot be read.
float ttf_em_scale(const std::string& path) {
  std::ifstream in(std::filesystem::u8path(path), std::ios::binary);
  std::vector<unsigned char> d((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  auto u16 = [&](size_t o) { return o + 2 <= d.size() ? (int)((d[o] << 8) | d[o + 1]) : 0; };
  auto s16 = [&](size_t o) { const int v = u16(o); return v >= 0x8000 ? v - 0x10000 : v; };
  auto u32 = [&](size_t o) { return o + 4 <= d.size() ? ((size_t)d[o] << 24) | ((size_t)d[o + 1] << 16) | ((size_t)d[o + 2] << 8) | d[o + 3] : 0; };
  if (d.size() < 12) return 1.0f;
  const int tables = u16(4);
  size_t head = 0, hhea = 0;
  for (int i = 0; i < tables; ++i) {
    const size_t rec = 12 + (size_t)i * 16;
    if (rec + 16 > d.size()) break;
    if (std::memcmp(&d[rec], "head", 4) == 0) head = u32(rec + 8);
    if (std::memcmp(&d[rec], "hhea", 4) == 0) hhea = u32(rec + 8);
  }
  if (!head || !hhea) return 1.0f;
  const int upem = u16(head + 18);
  const int asc = s16(hhea + 4), desc = s16(hhea + 6);
  if (upem <= 0 || asc - desc <= 0) return 1.0f;
  return (float)(asc - desc) / (float)upem;
}

// ---- Test hooks (tools/rui_capture.py) ----
// MELEE_TEST_RUI_SNAP: forces display-only snapshot fields so the capture harness can show states a
// scripted match cannot reach on demand (the 0/60/120/180 legibility matrix, three-digit damage,
// stamina, a set score, every banner). Semicolon-separated `key=value`; lists are per port, comma
// separated, with "-" keeping the game's value. Only the overlay's copy of the snapshot changes.
//   dmg=0,60,120,180  stocks=4,4,1,0  cpu=0,0,1,1  teams=0,1,0,1  names=A,B,-,-  nana=37
//   stamina=150  timer=3725  hours=1  up=1  hide_pct=1  banner=game|time|sudden|complete|failure
//   winner=0  wteam=1  set=1,1,3  pauser=-1  pflags=7  zretry=1  nick=1  fade=1
//   banner_at=300   (the forced banner starts on the 300th match frame drawn; default the first)
//   hits=1:3@300,1:24@420   (port 1 takes +3 on the 300th match frame drawn, +24 on the 420th)
struct TestHit { int port = 0, delta = 0; uint32_t at = 0; };
struct TestSnapOverride {
  bool any = false;
  int dmg[4] = {-1, -1, -1, -1}, stocks[4] = {-1, -1, -1, -1}, cpu[4] = {-1, -1, -1, -1}, teams[4] = {-9, -9, -9, -9};
  std::string names[4];
  int nana = -1, stamina = 0, timer = -1, hours = -1, up = -1, hide_pct = -1, banner = -1, winner = -9, wteam = -9;
  int set_won[2] = {-1, -1}, set_best_of = -1, pauser = -9, pflags = -1, zretry = -1;
  int nick = -1, fade = -1;
  std::vector<TestHit> hits;
  uint32_t banner_start = 0, banner_at = 0;
  bool banner_seen = false;
  uint32_t match_frames = 0;   // match frames drawn since the override first applied
};

void split_list(const std::string& v, std::string (&out)[4]) {
  size_t i = 0, p = 0;
  while (i < 4) {
    const size_t c = v.find(',', p);
    out[i++] = v.substr(p, c == std::string::npos ? std::string::npos : c - p);
    if (c == std::string::npos) break;
    p = c + 1;
  }
}

void int_list(const std::string& v, int (&out)[4]) {
  std::string items[4];
  split_list(v, items);
  for (int i = 0; i < 4; ++i)
    if (!items[i].empty() && items[i] != "-") out[i] = std::atoi(items[i].c_str());
}

TestSnapOverride parse_test_override() {
  TestSnapOverride o;
  const char* env = std::getenv("MELEE_TEST_RUI_SNAP");
  if (!env || !*env) return o;
  o.any = true;
  const std::string all(env);
  size_t pos = 0;
  while (pos < all.size()) {
    const size_t end = all.find(';', pos);
    const std::string kv = all.substr(pos, end == std::string::npos ? std::string::npos : end - pos);
    pos = end == std::string::npos ? all.size() : end + 1;
    const size_t eq = kv.find('=');
    if (eq == std::string::npos) continue;
    const std::string k = kv.substr(0, eq), v = kv.substr(eq + 1);
    const int iv = std::atoi(v.c_str());
    if (k == "dmg") int_list(v, o.dmg);
    else if (k == "stocks") int_list(v, o.stocks);
    else if (k == "cpu") int_list(v, o.cpu);
    else if (k == "teams") int_list(v, o.teams);
    else if (k == "names") {
      std::string items[4];
      split_list(v, items);
      for (int i = 0; i < 4; ++i) if (items[i] != "-") o.names[i] = items[i];
    } else if (k == "nana") o.nana = iv;
    else if (k == "stamina") o.stamina = iv;
    else if (k == "timer") o.timer = iv;
    else if (k == "hours") o.hours = iv;
    else if (k == "up") o.up = iv;
    else if (k == "hide_pct") o.hide_pct = iv;
    else if (k == "winner") o.winner = iv;
    else if (k == "wteam") o.wteam = iv;
    else if (k == "pauser") o.pauser = iv;
    else if (k == "pflags") o.pflags = iv;
    else if (k == "zretry") o.zretry = iv;
    else if (k == "nick") o.nick = iv;
    else if (k == "fade") o.fade = iv;
    else if (k == "banner_at") o.banner_at = (uint32_t)std::max(0, iv);
    else if (k == "hits") {
      size_t p = 0;
      while (p < v.size()) {
        const size_t c = v.find(',', p);
        const std::string item = v.substr(p, c == std::string::npos ? std::string::npos : c - p);
        TestHit h;
        if (std::sscanf(item.c_str(), "%d:%d@%u", &h.port, &h.delta, &h.at) == 3 && h.port >= 0 && h.port < 4) o.hits.push_back(h);
        if (c == std::string::npos) break;
        p = c + 1;
      }
    }
    else if (k == "set") {
      int t[4] = {-1, -1, -1, -1};
      int_list(v, t);
      o.set_won[0] = t[0];
      o.set_won[1] = t[1];
      o.set_best_of = t[2];
    } else if (k == "banner") {
      o.banner = v == "time" ? MU_RUI_BANNER_TIME : v == "sudden" ? MU_RUI_BANNER_SUDDEN_DEATH : v == "ready" ? MU_RUI_BANNER_READY
               : v == "go" ? MU_RUI_BANNER_GO : v == "game" ? MU_RUI_BANNER_GAME : v == "complete" ? MU_RUI_BANNER_COMPLETE
               : v == "failure" ? MU_RUI_BANNER_FAILURE : -1;
    }
  }
  return o;
}

void apply_test_override(TestSnapOverride& o, MuRedesignedUiSnapshot& s) {
  if (!o.any || s.screen != MU_RUI_SCREEN_MATCH) return;
  ++o.match_frames;
  for (int i = 0; i < 4; ++i) {
    auto& hp = s.hud_players[i];
    if (!hp.present) continue;
    if (o.dmg[i] >= 0) { hp.damage = (int16_t)o.dmg[i]; hp.damage_exact = (float)o.dmg[i]; hp.is_ko_respawning = 0; }
    for (const TestHit& h : o.hits)
      if (h.port == i && o.match_frames >= h.at) hp.damage = (int16_t)std::min(999, hp.damage + h.delta);
    if (o.stocks[i] >= 0) hp.stocks = (uint8_t)o.stocks[i];
    if (o.cpu[i] >= 0) { hp.is_cpu = (uint8_t)(o.cpu[i] ? 1 : 0); hp.cpu_level = o.cpu[i] ? 9 : 0; }
    if (o.teams[i] != -9) { hp.team = (int8_t)o.teams[i]; s.match_is_teams = 1; }
    if (!o.names[i].empty()) std::snprintf(hp.name, sizeof hp.name, "%s", o.names[i].c_str());
    if (o.stamina > 0) {
      s.hud_ext[i].hp_max = (int16_t)o.stamina;
      s.hud_ext[i].hp = (int16_t)std::max(0, o.stamina - (o.dmg[i] >= 0 ? o.dmg[i] : (int)hp.damage));
      hp.damage = s.hud_ext[i].hp;
    }
  }
  if (o.stamina > 0) { s.match_is_stamina = 1; s.match_is_stock = 0; }
  if (o.nana >= 0) { s.hud_players[0].nana_damage = (int16_t)o.nana; s.hud_pref_flags |= MU_RUI_HUD_PREF_NANA_PERCENT; }
  if (o.timer >= 0) { s.timer_seconds = o.timer; s.timer_enabled = 1; s.timer_hidden = 0; }
  if (o.hours >= 0) s.timer_shows_hours = (uint8_t)o.hours;
  if (o.up >= 0) s.timer_counts_up = (uint8_t)o.up;
  if (o.hide_pct > 0) s.hud_pref_flags |= MU_RUI_HUD_PREF_HIDE_PERCENTS;
  if (o.nick > 0) s.hud_pref_flags |= MU_RUI_HUD_PREF_PLAYER_NICKNAMES;
  if (o.fade > 0) s.hud_pref_flags |= MU_RUI_HUD_PREF_HUD_FADE;
  if (o.set_best_of >= 0) {
    s.set_best_of = (uint8_t)o.set_best_of;
    s.hud_ext[0].set_games_won = (uint8_t)std::max(0, o.set_won[0]);
    s.hud_ext[1].set_games_won = (uint8_t)std::max(0, o.set_won[1]);
  }
  if (s.match_paused) {
    if (o.pauser != -9) s.match_pauser = (int8_t)o.pauser;
    if (o.pflags >= 0) s.match_pause_flags = (uint8_t)o.pflags;
    if (o.zretry >= 0) s.match_pause_z_is_retry = (uint8_t)o.zretry;
  }
  if (o.banner >= 0 && o.match_frames >= o.banner_at) {
    // The forced banner counts its own frames from the first frame it is drawn.
    if (!o.banner_seen) { o.banner_seen = true; o.banner_start = s.frame_counter; }
    s.match_banner = (uint8_t)o.banner;
    s.match_banner_frame = (uint8_t)std::min<uint32_t>(255u, s.frame_counter - o.banner_start);
    if (o.winner != -9) s.match_winner_port = (int8_t)o.winner;
    if (o.wteam != -9) { s.match_winner_team = (int8_t)o.wteam; s.match_winner_port = -1; }
  }
}

void update_screen_transition(uint8_t screen, float dt) {
  if (screen != g_cur_screen) {
    g_prev_screen = g_cur_screen;
    g_cur_screen = screen;
    g_screen_trans_t = 0.0f;
  } else if (g_screen_trans_t < 1.0f) {
    g_screen_trans_t = std::min(1.0f, g_screen_trans_t + std::clamp(dt, 0.0f, 0.1f) * 5.5f);
  }
}

void prewarm_frame(const MuRedesignedUiSnapshot& snap, ImVec2 pic_min, ImVec2 pic_max) {
  gx::redesigned::hud::Presentation pres;
  pres.layout = (gx::redesigned::hud::Layout)std::clamp(g_hud_layout.load(std::memory_order_relaxed), 0, 1);
  pres.delta_chip = g_delta_chip.load(std::memory_order_relaxed);
  gx::redesigned::prewarm::frame(g_fonts, g_assets, snap, pic_min, pic_max, pres,
                                 g_replay_bar_h.load(std::memory_order_relaxed),
                                 g_widescreen_factor.load(std::memory_order_relaxed));
}

void render_snapshot_impl(const MuRedesignedUiSnapshot& snap, ImDrawList* dl,
                          ImVec2 pic_min, ImVec2 pic_max, float clock_t, float dt,
                          const std::string (&names)[4]) {
  if (!dl || !snap.valid) return;
  const float w = pic_max.x - pic_min.x;
  const float h = pic_max.y - pic_min.y;
  if (w < 64.0f || h < 64.0f) return;

  update_screen_transition(snap.screen, dt);
  if (snap.screen != MU_RUI_SCREEN_MATCH) g_match.active = false;   // the next match starts fresh

  // Responsive unit scale anchored to 720p height (legacy callers); new v2 screens also use
  // theme::compute_swiss_grid(pic_min, pic_max) with 1080p scale unit `g.u`.
  const float u = std::clamp(std::min(h / 720.0f, w / 960.0f), 0.45f, 3.0f);

  dl->PushClipRect(pic_min, pic_max, true);
  switch (snap.screen) {
    case MU_RUI_SCREEN_TITLE:
      if (snap.active_flags & MU_RUI_FLAG_TITLE) {
        gx::redesigned::menus::draw_title(dl, g_fonts, snap, pic_min, pic_max, u, clock_t);
      }
      break;
    case MU_RUI_SCREEN_MAIN_MENU:
      if (snap.active_flags & MU_RUI_FLAG_MENUS) {
        gx::redesigned::menus::draw_main_menu(dl, g_fonts, g_menu_anim, snap, pic_min, pic_max, u, clock_t, dt);
      }
      break;
    case MU_RUI_SCREEN_CSS:
      if (snap.active_flags & MU_RUI_FLAG_CSS) {
        gx::redesigned::menus::draw_css(dl, g_fonts, g_assets, g_menu_anim, snap, pic_min, pic_max, u, clock_t, dt);
      }
      break;
    case MU_RUI_SCREEN_SSS:
      if (snap.active_flags & MU_RUI_FLAG_SSS) {
        gx::redesigned::menus::draw_sss(dl, g_fonts, g_assets, g_menu_anim, snap, pic_min, pic_max, u, clock_t, dt);
      }
      break;
    case MU_RUI_SCREEN_MATCH:
      if (snap.active_flags & (MU_RUI_FLAG_HUD | MU_RUI_FLAG_PAUSE)) {
        gx::redesigned::hud::Presentation pres;
        pres.layout = (gx::redesigned::hud::Layout)std::clamp(g_hud_layout.load(std::memory_order_relaxed), 0, 1);
        pres.delta_chip = g_delta_chip.load(std::memory_order_relaxed);
        pres.lens_stand_in = g_lens_missing.load(std::memory_order_relaxed);
        gx::redesigned::match::draw_match_screen(dl, g_fonts, g_assets, g_match, snap, names, pic_min, pic_max, dt, pres,
                                                 g_replay_bar_h.load(std::memory_order_relaxed),
                                                 g_widescreen_factor.load(std::memory_order_relaxed));
      }
      break;
    default:
      break;
  }
  dl->PopClipRect();
}

}  // namespace

void set_flags(uint32_t mask) {
  g_flags.store(mask, std::memory_order_relaxed);
  gx::live_view::set_host_flags(mask);   // and the game's word (game_flags)
}

uint32_t flags() {
  return g_flags.load(std::memory_order_relaxed);
}

uint32_t screen_flags(const MuRedesignedUiSnapshot& snap, uint32_t host_flags) {
  // Whole screens (DIRECTION principle 8; live-3d L-A review X1): when the game runs the vanilla select
  // or stage select (MEX, the lobby, Squad Strike, the ranked animation, a console session, a join),
  // the overlay draws none of its own over it, whatever this seat's setting says.
  if ((snap.screen == MU_RUI_SCREEN_CSS || snap.screen == MU_RUI_SCREEN_SSS) && !snap.vanilla_suppressed)
    return host_flags & ~(MU_RUI_FLAG_CSS | MU_RUI_FLAG_SSS | MU_RUI_FLAG_LIVE3D | MU_RUI_FLAG_LIVE3D_STILL);
  return host_flags;
}

void live_door_rect_px(float ax, float ay, float bx, float by, float fb, int px[4]) {
  ImVec2 a, b;
  gx::redesigned::menus::live_rect(ImVec2(ax, ay), ImVec2(bx, by), fb, &a, &b, px);
}

bool live_door_current(bool locked, const MuRuiCssLive& live, int char_kind, int costume, int slot) {
  gx::live_view::View view;
  const bool have = gx::live_view::get(slot, &view);
  return gx::redesigned::menus::live_view_current(locked, live, char_kind, costume, view, have);
}

// The game's read, on the simulation thread at every mu_rui_*_active() call, in matches too: one atomic
// load (live-3d.md rule 5.13). The word is the seat's flags with the redraw bits and the give-up folded
// in by the live views wherever they change (live_view.h).
uint32_t game_flags() {
  return gx::live_view::game_flags();
}

uint32_t effective_flags(const RenderOptions& options, bool clean_replay_active) {
  if (!options.redesigned_ui || clean_replay_active) return 0u;
  uint32_t mask = MU_RUI_FLAG_ENABLED;
  if (options.redesigned_ui_hud)    mask |= MU_RUI_FLAG_HUD;
  if (options.redesigned_ui_pause)  mask |= MU_RUI_FLAG_PAUSE;
  if (options.redesigned_ui_menus)  mask |= MU_RUI_FLAG_TITLE | MU_RUI_FLAG_MENUS;
  if (options.redesigned_ui_select) mask |= MU_RUI_FLAG_CSS | MU_RUI_FLAG_SSS;
  // The live 3D fighter (live-3d.md 7.1, 7.3): with the select, on a backend that resolves its copy,
  // unless switched off (ini, or MELEE_TEST_RUI_NO_LIVE3D=1 for the reference runs). The game adds the
  // session rules. Motion Reduced or Off holds the idle pose's first frame (DIRECTION 4.5).
  static const bool no_live3d = [] { const char* v = std::getenv("MELEE_TEST_RUI_NO_LIVE3D"); return v && *v == '1'; }();
  if (options.redesigned_ui_select && options.redesigned_ui_live3d && !no_live3d && gx::live_view::supported()) {
    mask |= MU_RUI_FLAG_LIVE3D;
    if (options.redesigned_ui_motion != 0) mask |= MU_RUI_FLAG_LIVE3D_STILL;
  }
  return mask;
}

void publish_snapshot(const MuRedesignedUiSnapshot* snapshot) {
  std::lock_guard<std::mutex> lock(g_mutex);
  if (!snapshot) {
    g_live_snap.valid = 0;
    g_has_source_snap = false;
    return;
  }
  g_live_snap = *snapshot;
  g_has_source_snap = true;
  ++g_snap_generation;
}

void reset_source_snapshot() {
  std::lock_guard<std::mutex> lock(g_mutex);
  g_live_snap = {};
  g_has_source_snap = false;
}

void publish_fallback_frame(const Frame& frame) {
  g_frame_sequence.store(frame.sequence, std::memory_order_relaxed);
  // Fallback path for Static Recomp (which does not push MuRedesignedUiSnapshot directly).
  const uint32_t f = g_flags.load(std::memory_order_relaxed);
  if (!(f & MU_RUI_FLAG_ENABLED)) return;
  std::lock_guard<std::mutex> lock(g_mutex);
  if (g_has_source_snap) return;

  MuRedesignedUiSnapshot snap{};
  snap.snapshot_version = MU_RUI_SNAPSHOT_VERSION;
  snap.active_flags = f;
  snap.frame_counter = (uint32_t)frame.sequence;
  snap.scene_major = frame.scene_major;
  snap.scene_minor = frame.scene_minor;
  snap.match_pauser = -1;
  snap.match_winner_port = -1;
  snap.match_winner_team = -1;
  snap.hud_stock_scale = 1.0f;
  snap.hud_damage_scale = 1.0f;

  bool any_player = false;
  for (int i = 0; i < 4; ++i) {
    const auto& hp = frame.hud_players[i];
    if (!hp.present) continue;
    any_player = true;
    auto& dst = snap.hud_players[i];
    dst.present = 1;
    dst.alive = 1;
    dst.char_kind = 0xFF;
    dst.team = (int8_t)hp.team;
    dst.stocks = (uint8_t)std::clamp(hp.stocks, 0, 99);
    dst.damage = (int16_t)std::max(0, hp.damage);
    dst.damage_exact = hp.percent > 0.0f ? hp.percent : (float)dst.damage;
    dst.hitstun = hp.stunned ? 1 : 0;
    dst.nana_damage = (int16_t)hp.nana_damage;
    dst.tag_x = hp.tag_x;
    dst.tag_y = hp.tag_y;
    dst.tag_visible = (hp.tag_visible && std::isfinite(hp.tag_x) && std::isfinite(hp.tag_y)) ? 1 : 0;
  }
  if (any_player) {
    snap.valid = 1;
    snap.screen = MU_RUI_SCREEN_MATCH;
    snap.match_active = 1;
    snap.match_is_stock = 1;
    snap.match_is_teams = (frame.hud_players[0].team >= 0) ? 1 : 0;
    snap.timer_hidden = 1;
  }
  g_live_snap = snap;
}

void set_online_names(const std::string names[4]) {
  std::lock_guard<std::mutex> lock(g_mutex);
  for (int i = 0; i < 4; ++i) {
    g_online_names[i] = names ? names[i] : std::string();
  }
}

void set_iso_path(const std::string& iso_path) {
  std::lock_guard<std::mutex> lock(g_mutex);
  g_iso_path = iso_path;
}

void set_disc_reader(DiscFileReader reader) {
  std::lock_guard<std::mutex> lock(g_mutex);
  g_disc_reader = std::move(reader);
  ++g_disc_reader_gen;
}

void set_replay_bar_height(float height_px) {
  g_replay_bar_h.store(std::max(0.0f, height_px), std::memory_order_relaxed);
}

float replay_bar_height() {
  return g_replay_bar_h.load(std::memory_order_relaxed);
}

void set_widescreen_factor(float factor) {
  g_widescreen_factor.store(std::clamp(factor, 0.5f, 4.0f), std::memory_order_relaxed);
}

float widescreen_factor() {
  return g_widescreen_factor.load(std::memory_order_relaxed);
}

bool pause_on_screen() { return g_pause_on_screen.load(std::memory_order_relaxed); }
uint8_t previous_screen() { return g_prev_screen; }
float screen_transition_t() { return gx::redesigned::theme::ease_out_cubic(g_screen_trans_t); }

void set_fonts(ImFont* display, ImFont* heading, ImFont* body, ImFont* mono) {
  gx::redesigned::prewarm::forget();
  gx::redesigned::theme::ink_reset(false);
  gx::redesigned::theme::Fonts f{};
  f.display = display;
  f.heading = heading;
  f.body = body;
  f.mono = mono;
  // Without the bundled faces every role falls back to these.
  f.bc600 = f.bc700 = heading ? heading : display;
  f.bc800 = f.bc900 = display;
  f.b500 = f.b600 = f.b700 = body;
  f.jb500 = f.jb700 = mono ? mono : body;
  g_fonts = f;
}

bool load_fonts(ImFontAtlas* atlas, const std::function<std::string(const char* file)>& resolve) {
  if (!atlas || !resolve) return false;
  auto add = [&](const char* file, bool display) -> ImFont* {
    const std::string path = resolve(file);
    if (path.empty() || !std::filesystem::exists(std::filesystem::u8path(path))) return nullptr;
    ImFontConfig cfg;
    // Display faces are drawn large and sheared: one sample per pixel keeps every glyph bitmap
    // 1:1 with its quad (the ink cache dilates those bitmaps).
    if (display) { cfg.OversampleH = 1; cfg.OversampleV = 1; }
    std::snprintf(cfg.Name, sizeof cfg.Name, "%s", file);
    ImFont* font = atlas->AddFontFromFileTTF(path.c_str(), 20.0f, &cfg);
    if (font) gx::redesigned::theme::set_em_scale(font, ttf_em_scale(path));
    return font;
  };
  gx::redesigned::theme::Fonts f{};
  f.bc600 = add("BarlowCondensed-SemiBold.ttf", true);
  f.bc700 = add("BarlowCondensed-Bold.ttf", true);
  f.bc800 = add("BarlowCondensed-ExtraBold.ttf", true);
  f.bc900 = add("BarlowCondensed-Black.ttf", true);
  f.b500 = add("Barlow-Medium.ttf", false);
  f.b600 = add("Barlow-SemiBold.ttf", false);
  f.b700 = add("Barlow-Bold.ttf", false);
  f.jb500 = add("JetBrainsMono-Medium.ttf", false);
  f.jb700 = add("JetBrainsMono-Bold.ttf", false);
  if (!f.bc700 || !f.bc800 || !f.b500 || !f.jb500) return false;
  if (!f.bc600) f.bc600 = f.bc700;
  if (!f.bc900) f.bc900 = f.bc800;
  if (!f.b600) f.b600 = f.b500;
  if (!f.b700) f.b700 = f.b600;
  if (!f.jb700) f.jb700 = f.jb500;
  // The pre-Main-Stage screens (menus.inl, until P2/P3) use the same faces.
  f.display = f.bc800;
  f.heading = f.bc700;
  f.body = f.b500;
  f.mono = f.jb500;
  gx::redesigned::theme::ink_reset(false);
  gx::redesigned::prewarm::forget();
  g_fonts = f;
  return true;
}

void set_presentation(int hud_layout, int motion_mode, bool delta_chip) {
  g_hud_layout.store(std::clamp(hud_layout, 0, 1), std::memory_order_relaxed);
  g_delta_chip.store(delta_chip, std::memory_order_relaxed);
  gx::redesigned::motion::set_mode((gx::redesigned::motion::Mode)std::clamp(motion_mode, 0, 2));
}

void set_lens_picture_missing(bool missing) { g_lens_missing.store(missing, std::memory_order_relaxed); }

size_t mask_table_churn_for_test(int count, uint64_t* evicted) {
  for (int i = 0; i < count; ++i) gx::redesigned::theme::ring_warm(5.0f + 0.5f * (float)i, 9.0f + 0.5f * (float)i, 0);
  if (evicted) *evicted = gx::redesigned::theme::ink_detail::ring_tiles().evicted();
  return gx::redesigned::theme::ink_detail::ring_tiles().size();
}

void draw(ImVec2 picture_min, ImVec2 picture_max, float dt) {
  // Tests (MELEE_TEST_RUI_FIXED_DT=1, tools/rui_capture.py): every drawn frame advances the
  // animations by exactly 1/60 s, so hidden --fast captures land on the same animation frame.
  static const bool fixed_dt = [] { const char* v = std::getenv("MELEE_TEST_RUI_FIXED_DT"); return v && *v == '1'; }();
  if (fixed_dt) dt = 1.0f / 60.0f;
  g_assets.pump_retired();
  const uint32_t f = g_flags.load(std::memory_order_relaxed);
  if (!(f & MU_RUI_FLAG_ENABLED)) { g_pause_on_screen.store(false, std::memory_order_relaxed); return; }

  MuRedesignedUiSnapshot snap{};
  std::string iso;
  std::string names[4];
  DiscFileReader reader;
  uint64_t reader_gen = 0;
  {
    std::lock_guard<std::mutex> lock(g_mutex);
    snap = g_live_snap;
    iso = g_iso_path;
    reader = g_disc_reader;
    reader_gen = g_disc_reader_gen;
    for (int i = 0; i < 4; ++i) names[i] = g_online_names[i];
  }
  if (!snap.valid) { g_pause_on_screen.store(false, std::memory_order_relaxed); return; }
  snap.active_flags = screen_flags(snap, f);
  static TestSnapOverride test_override = parse_test_override();
  apply_test_override(test_override, snap);
  g_pause_on_screen.store(snap.screen == MU_RUI_SCREEN_MATCH && (f & MU_RUI_FLAG_PAUSE) &&
                              (snap.match_paused || snap.match_is_training_pause),
                          std::memory_order_relaxed);

  g_assets.set_iso(iso);
  g_assets.set_disc_reader(std::move(reader), reader_gen);
  g_clock += std::clamp(dt, 0.0f, 0.1f);

  ImDrawList* dl = ImGui::GetBackgroundDrawList();
  // The live fighter's view is wanted only while the select shows it (draw_css asks for its size);
  // anywhere else the backend lets the texture go.
  if (snap.screen != MU_RUI_SCREEN_CSS || !(snap.active_flags & MU_RUI_FLAG_LIVE3D)) gx::live_view::request(0, 0, 0);
  // MELEE_TEST_RUI_BUDGET=1: the overlay's CPU time and vertex count for every drawn frame
  // (DIRECTION.md section 5), read back by tools/rui_capture.py.
  static const bool budget = [] { const char* v = std::getenv("MELEE_TEST_RUI_BUDGET"); return v && *v == '1'; }();
  const int vtx0 = dl->VtxBuffer.Size;
  const auto t0 = std::chrono::steady_clock::now();
  // The ink pass (outline dilation) is inside the measured time (review round 4, F18).
  gx::redesigned::theme::ink_begin_frame(fixed_dt);
  const auto t_ink = std::chrono::steady_clock::now();
  gx::redesigned::menus::live_door_debug() = {};   // draw_css fills it; a frame without the select shows nothing
  render_snapshot_impl(snap, dl, picture_min, picture_max, g_clock, dt, names);
  // Match glyphs are rasterised while the overlay is on another screen (DIRECTION.md 3.2, round 3);
  // inside the measured time, so its cost shows on the frames that pay it.
  prewarm_frame(snap, picture_min, picture_max);
  if (budget) {
    const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count();
    const double ink_us = std::chrono::duration<double, std::micro>(t_ink - t0).count();
    // One line per drawn frame: the simulation frame, what the overlay showed (the harness anchors
    // bursts on these events) and what it cost.
    const auto& h = snap.hud_players;
    int off_mask = 0;   // ports whose off-screen mark is up
    for (int i = 0; i < 4; ++i)
      if (h[i].present && (h[i].offscreen_edge != 0 || snap.hud_ext[i].lens_r > 0.0f)) off_mask |= 1 << i;
    int fade_mask = 0;   // plates lowered by HUD fade (review round 2, F13)
    for (int i = 0; i < 4; ++i)
      if (h[i].present && g_match.hud.plate[i].fade < 0.999f) fade_mask |= 1 << i;
    // The live fighter's lines (live-3d.md 6): its time on the simulation thread, the views resolved
    // this frame and their recording time, and what door 1 showed (tests read l3show and l3rect).
    // L-B step 0 adds the draw: l3draw (simulation thread, the camera callback with the decode of its
    // commands), l3rt (render thread, the commands between the slot's two tagged copies and the
    // resolve, last recorded frame), l3gpu (timestamps over the same spans, a few frames late; -1 none),
    // l3tok (tagged copies in this frame), l3seq (the view's sequence byte) and l3anim (playing).
    // The L-B0 review (M2) adds the frame's whole cost, so on minus off can be read from the line:
    // l3simf (the simulation thread's own work, without the hand-over), l3sub (the hand-over: the
    // frame queue's push, or the whole render when the renderer runs on the simulation thread), l3dec
    // (its GX decode outside the hand-over; inside l3simf) and l3rtf (the backend's
    // whole frame, overlay included), each the last completed frame's.
    int l3n = 0, l3tok = 0, l3rtd = 0;
    double l3res = 0.0, l3rt = 0.0, l3gpu = -1.0;
    gx::live_view::budget(&l3n, &l3res, &l3rt, &l3gpu, &l3tok, &l3rtd);
    const gx::live_view::FrameCost l3cost = gx::live_view::frame_cost();
    const auto& l3 = gx::redesigned::menus::live_door_debug();
    const bool l3css = snap.screen == MU_RUI_SCREEN_CSS;
    char line[640];
    std::snprintf(line, sizeof line,
                 "rui-budget seq=%llu screen=%u banner=%u bf=%u paused=%u tp=%u t=%d off=%d dmg=%d,%d,%d,%d stk=%d,%d,%d,%d us=%.1f vtx=%d fd=%d pw=%d pwg=%d ink=%.1f inkq=%d lsi=%d"
                 " l3sim=%u l3n=%d l3res=%.1f l3show=%d l3kind=%d l3st=%d l3age=%d l3rect=%.0f,%.0f,%.0f,%.0f l3vk=%d"
                 " l3draw=%u l3rt=%.1f l3gpu=%.1f l3tok=%d l3seq=%d l3anim=%d l3rtd=%d"
                 " l3simf=%.1f l3sub=%.1f l3dec=%.1f l3rtf=%.1f\n",
                 (unsigned long long)g_frame_sequence.load(std::memory_order_relaxed), (unsigned)snap.screen,
                 (unsigned)snap.match_banner, (unsigned)snap.match_banner_frame, (unsigned)snap.match_paused,
                 (unsigned)snap.match_is_training_pause, (int)snap.timer_seconds, off_mask,
                 h[0].present ? (int)h[0].damage : -1, h[1].present ? (int)h[1].damage : -1,
                 h[2].present ? (int)h[2].damage : -1, h[3].present ? (int)h[3].damage : -1,
                 h[0].present ? (int)h[0].stocks : -1, h[1].present ? (int)h[1].stocks : -1,
                 h[2].present ? (int)h[2].stocks : -1, h[3].present ? (int)h[3].stocks : -1, us,
                 dl->VtxBuffer.Size - vtx0, fade_mask, gx::redesigned::prewarm::stats().done ? 1 : 0,
                 gx::redesigned::prewarm::stats().glyphs, ink_us, (int)gx::redesigned::theme::ink_pending(),
                 snap.screen == MU_RUI_SCREEN_MATCH && g_lens_missing.load(std::memory_order_relaxed) ? 1 : 0,
                 (unsigned)snap.live3d_sim_us, l3n, l3res,
                 l3css && l3.shown ? 1 : 0, l3css ? l3.kind : -1, l3css ? l3.state : 0,
                 l3css && l3.age != ~0u ? (int)std::min<uint32_t>(l3.age, 9999u) : -1, l3.x0, l3.y0, l3.x1, l3.y1,
                 l3css ? l3.view_kind : -1, (unsigned)snap.live3d_draw_us, l3rt, l3gpu, l3tok,
                 l3css ? l3.view_seq : -1, l3css ? l3.anim : -1, l3rtd, l3cost.sim_own_us, l3cost.sim_handover_us,
                 l3cost.sim_decode_us, l3cost.render_us);
    std::fputs(line, stderr);
    std::fflush(stderr);
  }
}

void shutdown() {
  gx::redesigned::prewarm::forget();
  g_assets.clear(true);
  gx::redesigned::theme::ink_reset(true);
  gx::redesigned::match::reset(g_match);
  g_widescreen_factor.store(1.0f, std::memory_order_relaxed);
  std::lock_guard<std::mutex> lock(g_mutex);
  g_live_snap = {};
  g_has_source_snap = false;
  g_fonts = {};
  g_cur_screen = MU_RUI_SCREEN_NONE;
  g_prev_screen = MU_RUI_SCREEN_NONE;
  g_screen_trans_t = 1.0f;
}

void draw_snapshot_for_test(const MuRedesignedUiSnapshot& snapshot, ImDrawList* draw_list,
                            ImVec2 picture_min, ImVec2 picture_max, float time_sec, float dt) {
  g_assets.pump_retired();
  std::string iso;
  DiscFileReader reader;
  uint64_t reader_gen = 0;
  {
    std::lock_guard<std::mutex> lock(g_mutex);
    iso = g_iso_path;
    reader = g_disc_reader;
    reader_gen = g_disc_reader_gen;
  }
  g_assets.set_iso(iso);
  g_assets.set_disc_reader(std::move(reader), reader_gen);
  gx::redesigned::theme::ink_begin_frame(true);
  std::string empty_names[4];
  render_snapshot_impl(snapshot, draw_list, picture_min, picture_max, time_sec, dt, empty_names);
}

bool prewarm_step_for_test(const MuRedesignedUiSnapshot& snapshot, ImVec2 picture_min, ImVec2 picture_max) {
  gx::redesigned::theme::ink_begin_frame(true);
  prewarm_frame(snapshot, picture_min, picture_max);
  return gx::redesigned::prewarm::stats().done;
}

}  // namespace gx::redesigned_ui
