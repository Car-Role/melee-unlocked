// Thin host adapter for the optional Redesigned UI refresh (ui_sources/redesigned/).
// SPDX-License-Identifier: GPL-2.0-or-later
#include "redesigned_ui.h"
#include "gx_core.h"
#include "render_options.h"
#include "user_texture.h"

#include <algorithm>
#include <atomic>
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
#include "ui_sources/redesigned/menus.inl"

namespace gx::redesigned_ui {
namespace {

std::atomic<uint32_t> g_flags{0};
std::atomic<float> g_replay_bar_h{0.0f};
std::atomic<float> g_widescreen_factor{1.0f};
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

void update_screen_transition(uint8_t screen, float dt) {
  if (screen != g_cur_screen) {
    g_prev_screen = g_cur_screen;
    g_cur_screen = screen;
    g_screen_trans_t = 0.0f;
  } else if (g_screen_trans_t < 1.0f) {
    g_screen_trans_t = std::min(1.0f, g_screen_trans_t + std::clamp(dt, 0.0f, 0.1f) * 5.5f);
  }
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
}

uint32_t flags() {
  return g_flags.load(std::memory_order_relaxed);
}

uint32_t effective_flags(const RenderOptions& options, bool clean_replay_active) {
  if (!options.redesigned_ui || clean_replay_active) return 0u;
  uint32_t mask = MU_RUI_FLAG_ENABLED;
  if (options.redesigned_ui_hud)    mask |= MU_RUI_FLAG_HUD;
  if (options.redesigned_ui_pause)  mask |= MU_RUI_FLAG_PAUSE;
  if (options.redesigned_ui_menus)  mask |= MU_RUI_FLAG_TITLE | MU_RUI_FLAG_MENUS;
  if (options.redesigned_ui_select) mask |= MU_RUI_FLAG_CSS | MU_RUI_FLAG_SSS;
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

uint8_t previous_screen() { return g_prev_screen; }
float screen_transition_t() { return gx::redesigned::theme::ease_out_cubic(g_screen_trans_t); }

void set_fonts(ImFont* display, ImFont* heading, ImFont* body, ImFont* mono) {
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
  g_fonts = f;
  return true;
}

void set_presentation(int hud_layout, int motion_mode, bool delta_chip) {
  g_hud_layout.store(std::clamp(hud_layout, 0, 1), std::memory_order_relaxed);
  g_delta_chip.store(delta_chip, std::memory_order_relaxed);
  gx::redesigned::motion::set_mode((gx::redesigned::motion::Mode)std::clamp(motion_mode, 0, 2));
}

void draw(ImVec2 picture_min, ImVec2 picture_max, float dt) {
  // Tests (MELEE_TEST_RUI_FIXED_DT=1, tools/rui_capture.py): every drawn frame advances the
  // animations by exactly 1/60 s, so hidden --fast captures land on the same animation frame.
  static const bool fixed_dt = [] { const char* v = std::getenv("MELEE_TEST_RUI_FIXED_DT"); return v && *v == '1'; }();
  if (fixed_dt) dt = 1.0f / 60.0f;
  g_assets.pump_retired();
  const uint32_t f = g_flags.load(std::memory_order_relaxed);
  if (!(f & MU_RUI_FLAG_ENABLED)) return;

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
  if (!snap.valid) return;
  snap.active_flags = f;

  g_assets.set_iso(iso);
  g_assets.set_disc_reader(std::move(reader), reader_gen);
  g_clock += std::clamp(dt, 0.0f, 0.1f);
  gx::redesigned::theme::ink_begin_frame(fixed_dt);

  ImDrawList* dl = ImGui::GetBackgroundDrawList();
  render_snapshot_impl(snap, dl, picture_min, picture_max, g_clock, dt, names);
}

void shutdown() {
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

}  // namespace gx::redesigned_ui
