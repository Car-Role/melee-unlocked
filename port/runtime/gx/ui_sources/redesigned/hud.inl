// Match HUD, Match Callouts, Floating Over-Fighter Tags, Off-Screen Edge Indicators, and
// Centered Twin-Rail Pause Overlay for the optional Redesigned UI refresh.
// Clean-room ImGui implementation inspired by Dave Abarra's "Melee Redesigned"
// (XbPBV71g1_s & ZC3DofH1h7Q) with 2026 modern studio polish.
// Pure presentation — reads read-only MuRedesignedUiSnapshot and never mutates game state.
// SPDX-License-Identifier: GPL-2.0-or-later

namespace gx::redesigned::hud {

struct HudAnimState {
  bool seen_present[4] = {false, false, false, false};
  uint8_t prev_char_kind[4] = {0xFF, 0xFF, 0xFF, 0xFF};
  int prev_int_damage[4] = {0, 0, 0, 0};
  int roll_from_damage[4] = {0, 0, 0, 0};
  float roll_timer[4] = {1.0f, 1.0f, 1.0f, 1.0f};
  float prev_damage[4] = {0.0f, 0.0f, 0.0f, 0.0f};
  float shake_timer[4] = {0.0f, 0.0f, 0.0f, 0.0f};
  float flash_timer[4] = {0.0f, 0.0f, 0.0f, 0.0f};
  float bar_glow_timer[4] = {0.0f, 0.0f, 0.0f, 0.0f};
  uint8_t prev_stocks[4] = {0, 0, 0, 0};
  int burst_stock_idx[4] = {-1, -1, -1, -1};
  float stock_burst_timer[4] = {0.0f, 0.0f, 0.0f, 0.0f};
  float ko_pct_alpha[4] = {1.0f, 1.0f, 1.0f, 1.0f};
  float hud_fade_alpha = 1.0f;
  float replay_lift_px = 0.0f;
  float pause_alpha = 0.0f;
  uint32_t last_frame = 0;
};

inline void reset_hud_anim_state(HudAnimState& anim) {
  anim = HudAnimState{};
}

// Maps Melee's 640x480 screen coordinates (or normalized [0..1] test coordinates) into
// viewport [0..1]^2, accurately accounting for True Widescreen horizontal scaling around 0.5f.
// Matches pc_settings.cpp:549: under True 16:9, ws_factor = true_widescreen_factor() (219/320),
// pulling 4:3 X coordinates inward around center 0.5f so tags sit dead-center over fighters.
inline void map_screen_coord(float raw_x, float raw_y, float ws_factor, float& out_nx, float& out_ny) {
  const bool pixel_space = (raw_x > 1.5f || raw_y > 1.5f);
  float nx = pixel_space ? (raw_x / 640.0f) : raw_x;
  const float ny = pixel_space ? (raw_y / 480.0f) : raw_y;
  if (pixel_space && ws_factor > 0.1f && std::fabs(ws_factor - 1.0f) > 0.001f) {
    nx = 0.5f + (nx - 0.5f) * ws_factor;
  }
  out_nx = nx;
  out_ny = ny;
}

// Crisp dark-ink outline pass for fixed-width tabular damage digits at 100%+ crimson percents.
inline void draw_tabular_outline_pass(ImDrawList* dl, ImFont* font, float size, ImVec2 pos,
                                      ImU32 outline_col, const char* text, float tracking, float radius_px) {
  const float r = std::max(1.0f, radius_px);
  const float d = r * 0.7071f;
  static constexpr float kDx[8] = {-1, 1, 0, 0, -1, 1, -1, 1};
  static constexpr float kDy[8] = {0, 0, -1, 1, -1, -1, 1, 1};
  for (int i = 0; i < 8; ++i) {
    const float sc = (i < 4) ? r : d;
    theme::draw_text_tabular(dl, font, size, ImVec2(pos.x + kDx[i] * sc, pos.y + kDy[i] * sc),
                             outline_col, text, tracking, false);
  }
}

inline void format_upper_ascii(char* dst, size_t dst_sz, const char* src) {
  if (!dst || dst_sz == 0) return;
  size_t n = 0;
  if (src) {
    for (; src[n] && n + 1 < dst_sz; ++n) {
      const unsigned char c = (unsigned char)src[n];
      dst[n] = (c < 0x80u) ? (char)std::toupper(c) : (char)c;
    }
  }
  dst[n] = '\0';
}

// Resolves a fighter's display label for the bottom HUD strip (hp.name -> online_names -> PLAYER/CPU N).
inline void resolve_player_label(char* out, size_t out_sz, int port, const MuRuiHudPlayer& hp,
                                 const std::string (&online_names)[4]) {
  if (hp.name[0] != '\0') {
    format_upper_ascii(out, out_sz, hp.name);
    return;
  }
  if (!online_names[port].empty()) {
    format_upper_ascii(out, out_sz, online_names[port].c_str());
    return;
  }
  if (hp.is_cpu) {
    std::snprintf(out, out_sz, "CPU %d", port + 1);
  } else {
    std::snprintf(out, out_sz, "PLAYER %d", port + 1);
  }
}

// Boxless Top-Center Tabular Timer (14_hud_ready.png, 15_hud_match_0pct.png, 18_hud_match_57pct.png).
// Zero dark pill box — uses invisible-edge draw_soft_feather behind pure white tabular digits
// "08:00" (38u) + baseline-aligned centiseconds "00" (22u, no decimal dot).
inline void draw_timer(ImDrawList* dl, const theme::Fonts& fonts, const MuRedesignedUiSnapshot& snap,
                       const theme::SwissGrid& g, float t) {
  if (snap.timer_hidden || !snap.timer_enabled) return;

  const float u = g.u;
  const uint32_t total_sec = (uint32_t)std::max(0, snap.timer_seconds);
  const uint32_t hrs = total_sec / 3600u;
  const uint32_t mins = (total_sec % 3600u) / 60u;
  const uint32_t secs = total_sec % 60u;
  const uint32_t cs = (uint32_t)std::max(0, snap.timer_centiseconds) % 100u;

  char main_buf[24];
  char cs_buf[8];
  if (snap.timer_shows_hours && hrs > 0u) {
    std::snprintf(main_buf, sizeof main_buf, "%u:%02u:%02u", hrs, mins, secs);
  } else {
    std::snprintf(main_buf, sizeof main_buf, "%02u:%02u", mins, secs);
  }
  std::snprintf(cs_buf, sizeof cs_buf, "%02u", cs);

  const bool urgent = !snap.timer_counts_up && total_sec <= 10u && (total_sec > 0u || cs > 0u);
  // Rhythmic 1 Hz pulse (1.00 -> 1.07) + vivid #FF455E tint under 10 seconds remaining.
  const float wave = 0.5f + 0.5f * std::sin(t * 6.2831853f);
  const float pulse = urgent ? (wave * wave) : 0.0f;
  const float scale_bump = 1.0f + 0.07f * pulse;

  ImFont* f_disp = theme::pick_font(fonts.mono ? fonts.mono : (fonts.display ? fonts.display : fonts.heading));
  const float main_sz = 38.0f * u * scale_bump;
  const float cs_sz = 22.0f * u * scale_bump;
  const float main_trk = 2.0f * u * scale_bump;
  const float cs_trk = 1.0f * u * scale_bump;
  const float cs_gap = 4.5f * u * scale_bump;

  const float main_w = theme::measure_tabular(f_disp, main_sz, main_buf, main_trk);
  const float cs_w = theme::measure_tabular(f_disp, cs_sz, cs_buf, cs_trk);
  const float total_w = main_w + cs_gap + cs_w;
  const float main_h = f_disp->CalcTextSizeA(main_sz, FLT_MAX, 0.0f, "0").y;
  const float cs_h = f_disp->CalcTextSizeA(cs_sz, FLT_MAX, 0.0f, "0").y;

  const float cx = g.x(0.50f);
  const float top_y = g.y(0.048f) - main_h * 0.14f;

  // Invisible-edge soft radial dark feather so pure white digits read effortlessly over bright skies
  theme::draw_soft_feather(dl, ImVec2(cx, top_y + main_h * 0.50f),
                           total_w * 0.68f + 32.0f * u, main_h * 0.80f + 16.0f * u, 0.30f);

  const ImU32 urgent_col = theme::rgba(255, 69, 94, 1.0f);  // #FF455E
  const ImU32 main_col = urgent ? theme::lerp_color(urgent_col, theme::ink_primary(1.0f), 0.16f * (1.0f - pulse))
                                : theme::ink_primary(0.99f);
  const ImU32 cs_col = urgent ? theme::with_alpha(urgent_col, 0.94f)
                              : theme::ink_primary(0.92f);

  const float x0 = cx - total_w * 0.5f;
  const float drawn_w = theme::draw_text_tabular(dl, f_disp, main_sz, ImVec2(x0, top_y),
                                                 main_col, main_buf, main_trk, true);
  const float cs_y = top_y + (main_h - cs_h) * 0.80f;
  theme::draw_text_tabular(dl, f_disp, cs_sz, ImVec2(x0 + drawn_w + cs_gap, cs_y),
                           cs_col, cs_buf, cs_trk, true);
}

// Airy Floating Match Callouts (14_hud_ready.png, 33_hud_go_check.png).
// Zero heavy cartoon banners blocking gameplay. Respects MU_RUI_HUD_PREF_NO_GO_TEXT.
inline void draw_match_banner(ImDrawList* dl, const theme::Fonts& fonts, const MuRedesignedUiSnapshot& snap,
                              const theme::SwissGrid& g) {
  if (snap.match_banner == MU_RUI_BANNER_NONE) return;
  const bool no_go_text = (snap.hud_pref_flags & MU_RUI_HUD_PREF_NO_GO_TEXT) != 0;
  if (no_go_text && (snap.match_banner == MU_RUI_BANNER_READY || snap.match_banner == MU_RUI_BANNER_GO)) {
    return;
  }

  const float u = g.u;
  const float cx = g.x(0.50f);
  const float cy = g.y(0.475f);
  ImFont* f_disp = theme::pick_font(fonts.display ? fonts.display : fonts.heading);
  ImFont* f_body = theme::pick_font(fonts.body ? fonts.body : fonts.heading);

  if (snap.match_banner == MU_RUI_BANNER_READY) {
    // 14_hud_ready.png: floating white READY (76u, +10u) + expanding thin pure white centered underline (160u).
    const float prog = theme::ease_out_cubic(std::clamp((float)snap.match_banner_frame / 9.0f, 0.15f, 1.0f));
    const float sz = 76.0f * u;
    const float trk = 10.0f * u;
    const char* txt = "READY";
    const float tw = theme::measure_tracked(f_disp, sz, txt, trk);
    const float th = f_disp->CalcTextSizeA(sz, FLT_MAX, 0.0f, txt).y;
    const float ty = cy - th * 0.56f;

    theme::draw_soft_feather(dl, ImVec2(cx, cy), tw * 0.68f + 42.0f * u, th * 0.72f + 22.0f * u, 0.24f * prog);
    theme::draw_text_tracked(dl, f_disp, sz, ImVec2(cx - tw * 0.5f, ty),
                             theme::ink_primary(prog), txt, trk, true);

    const float line_w = 160.0f * u * prog;
    const float line_y = ty + th + 6.0f * u;
    dl->AddLine(ImVec2(cx - line_w * 0.5f, line_y), ImVec2(cx + line_w * 0.5f, line_y),
                theme::ink_primary(0.95f * prog), std::max(1.4f, 1.8f * u));
    return;
  }

  if (snap.match_banner == MU_RUI_BANNER_GO) {
    // 33_hud_go_check.png: giant bold white GO! (108u) with crisp 2.5u black outline, punching in 1.22x -> 1.00x.
    const float punch_t = theme::ease_out_cubic(std::clamp((float)snap.match_banner_frame / 7.0f, 0.0f, 1.0f));
    const float scale = 1.22f - 0.22f * punch_t;
    const float alpha = std::clamp((float)(snap.match_banner_frame + 2) / 5.0f, 0.35f, 1.0f);
    const float sz = 108.0f * u * scale;
    const float trk = 4.0f * u * scale;
    const char* txt = "GO!";
    const float tw = theme::measure_tracked(f_disp, sz, txt, trk);
    const float th = f_disp->CalcTextSizeA(sz, FLT_MAX, 0.0f, txt).y;

    theme::draw_text_outlined(dl, f_disp, sz, ImVec2(cx - tw * 0.5f, cy - th * 0.52f),
                              theme::ink_primary(alpha), theme::rgba(4, 6, 12, 0.96f * alpha),
                              txt, trk, std::max(1.8f, 2.5f * u));
    return;
  }

  // GAME! / TIME! / SUDDEN DEATH / COMPLETE / FAILURE:
  // Clean typographic impact with subtle low-alpha (<= 0.38) atmospheric sweep strictly behind text.
  const char* title = nullptr;
  const char* sub = nullptr;
  ImU32 sweep_rgb = theme::rgba(176, 18, 44, 1.0f);
  switch (snap.match_banner) {
    case MU_RUI_BANNER_GAME:         title = "GAME!";        sweep_rgb = theme::rgba(176, 18, 44, 1.0f); break;
    case MU_RUI_BANNER_TIME:         title = "TIME!";        sweep_rgb = theme::rgba(176, 18, 44, 1.0f); break;
    case MU_RUI_BANNER_SUDDEN_DEATH: title = "SUDDEN DEATH"; sub = "300% DAMAGE"; sweep_rgb = theme::rgba(196, 22, 52, 1.0f); break;
    case MU_RUI_BANNER_COMPLETE:     title = "COMPLETE";     sweep_rgb = theme::rgba(24, 133, 216, 1.0f); break;
    case MU_RUI_BANNER_FAILURE:      title = "FAILURE";      sweep_rgb = theme::rgba(176, 18, 44, 1.0f); break;
    default: return;
  }

  const float prog = theme::ease_out_cubic(std::clamp((float)snap.match_banner_frame / 10.0f, 0.15f, 1.0f));
  const float sz = (snap.match_banner == MU_RUI_BANNER_SUDDEN_DEATH ? 74.0f : 86.0f) * u * (1.12f - 0.12f * prog);
  const float trk = (12.0f - 4.0f * prog) * u;
  const float tw = theme::measure_tracked(f_disp, sz, title, trk);
  const float th = f_disp->CalcTextSizeA(sz, FLT_MAX, 0.0f, title).y;

  // Low-alpha atmospheric horizontal sweep behind text ONLY (max alpha <= 0.36 so final KO stays clear)
  const float band_h = th * (sub ? 1.55f : 1.30f);
  const float sweep_half_w = std::min(g.W * 0.48f, tw * 0.85f + 180.0f * u);
  const ImU32 mid_col = theme::with_alpha(sweep_rgb, 0.34f * prog);
  const ImU32 dark_edge = theme::rgba(5, 8, 15, 0.0f);
  const float by0 = cy - band_h * 0.5f;
  const float by1 = cy + band_h * 0.5f;
  dl->AddRectFilledMultiColor(ImVec2(cx - sweep_half_w, by0), ImVec2(cx, by1),
                              dark_edge, mid_col, mid_col, dark_edge);
  dl->AddRectFilledMultiColor(ImVec2(cx, by0), ImVec2(cx + sweep_half_w, by1),
                              mid_col, dark_edge, dark_edge, mid_col);

  const float ty = sub ? (cy - th * 0.62f) : (cy - th * 0.52f);
  theme::draw_text_outlined(dl, f_disp, sz, ImVec2(cx - tw * 0.5f, ty),
                            theme::ink_primary(prog), theme::rgba(4, 6, 12, 0.90f * prog),
                            title, trk, std::max(1.5f, 2.2f * u));

  const float line_w = std::min(tw * 0.72f, 220.0f * u) * prog;
  const float line_y = ty + th + 6.0f * u;
  dl->AddLine(ImVec2(cx - line_w * 0.5f, line_y), ImVec2(cx + line_w * 0.5f, line_y),
              theme::ink_primary(0.88f * prog), std::max(1.3f, 1.6f * u));

  if (sub) {
    const float sub_sz = 15.0f * u;
    const float sub_trk = 4.5f * u;
    const float sw = theme::measure_tracked(f_body, sub_sz, sub, sub_trk);
    theme::draw_text_tracked(dl, f_body, sub_sz, ImVec2(cx - sw * 0.5f, line_y + 8.0f * u),
                             theme::ink_primary(0.90f * prog), sub, sub_trk, true);
  }
}

// Floating Over-Fighter Tags & Off-Screen Edge Indicators (14_hud_ready.png, 18_hud_match_57pct.png).
// Zero heavy dark pill boxes: crisp floating white text + soft shadow + tiny port-colored chevron.
inline void draw_fighter_tags(ImDrawList* dl, const theme::Fonts& fonts, const MuRedesignedUiSnapshot& snap,
                              const std::string (&online_names)[4], const theme::SwissGrid& g) {
  const float u = g.u;
  const float pw = g.W, ph = g.H;
  const float ws = gx::redesigned_ui::widescreen_factor();
  const bool pref_nicknames = (snap.hud_pref_flags & MU_RUI_HUD_PREF_PLAYER_NICKNAMES) != 0;
  ImFont* f_head = theme::pick_font(fonts.heading ? fonts.heading : fonts.body);
  const ImU32 tag_outline = theme::rgba(4, 6, 12, 0.92f);
  const float tag_outline_px = std::max(1.0f, 1.2f * u);

  for (int i = 0; i < 4; ++i) {
    const auto& hp = snap.hud_players[i];
    if (!hp.present || !hp.alive || hp.is_ko_respawning) continue;

    const ImU32 pcol = theme::port_color(i, snap.match_is_teams ? hp.team : -1, hp.is_cpu != 0, 1.0f);
    char label[32];
    if (hp.name[0] != '\0') {
      format_upper_ascii(label, sizeof label, hp.name);
    } else if (!online_names[i].empty() && (pref_nicknames || snap.is_online)) {
      format_upper_ascii(label, sizeof label, online_names[i].c_str());
    } else if (hp.is_cpu) {
      std::snprintf(label, sizeof label, "CPU");
    } else {
      std::snprintf(label, sizeof label, "P%d", i + 1);
    }

    const float sz = 16.0f * u;
    const float trk = 1.0f * u;
    const float tw = theme::measure_tracked(f_head, sz, label, trk);
    const float th = f_head->CalcTextSizeA(sz, FLT_MAX, 0.0f, label).y;

    // 1. Off-screen edge indicator (18_hud_match_57pct.png: crisp edge-docked "P2▸" along viewport edge)
    if (hp.offscreen_edge != MU_RUI_EDGE_NONE) {
      float nx = 0.5f, ny = 0.5f;
      if (std::isfinite(hp.offscreen_x) && std::isfinite(hp.offscreen_y)) {
        map_screen_coord(hp.offscreen_x, hp.offscreen_y, ws, nx, ny);
      }
      nx = std::clamp(nx, 0.02f, 0.98f);
      ny = std::clamp(ny, 0.08f, 0.84f);

      const float pad_x = 22.0f * u;
      const float pad_y = 24.0f * u;
      const float tri_w = 6.5f * u;
      const float tri_h = 8.0f * u;
      const float gap = 6.0f * u;

      if (hp.offscreen_edge == MU_RUI_EDGE_RIGHT) {
        const float ex = g.pic_max.x - pad_x;
        const float cy = std::clamp(g.pic_min.y + ny * ph, g.pic_min.y + 72.0f * u, g.pic_max.y - 120.0f * u);
        const float tx = ex - tri_w - gap - tw;
        theme::draw_text_outlined(dl, f_head, sz, ImVec2(tx, cy - th * 0.5f),
                                  theme::ink_primary(0.99f), tag_outline, label, trk, tag_outline_px);
        const ImVec2 a(ex - tri_w, cy - tri_h * 0.5f), b(ex - tri_w, cy + tri_h * 0.5f), c(ex, cy);
        dl->AddTriangleFilled(a, b, c, pcol);
        dl->AddTriangle(a, b, c, tag_outline, std::max(1.0f, 1.2f * u));
      } else if (hp.offscreen_edge == MU_RUI_EDGE_LEFT) {
        const float ex = g.pic_min.x + pad_x;
        const float cy = std::clamp(g.pic_min.y + ny * ph, g.pic_min.y + 72.0f * u, g.pic_max.y - 120.0f * u);
        const ImVec2 a(ex + tri_w, cy - tri_h * 0.5f), b(ex + tri_w, cy + tri_h * 0.5f), c(ex, cy);
        dl->AddTriangleFilled(a, b, c, pcol);
        dl->AddTriangle(a, b, c, tag_outline, std::max(1.0f, 1.2f * u));
        theme::draw_text_outlined(dl, f_head, sz, ImVec2(ex + tri_w + gap, cy - th * 0.5f),
                                  theme::ink_primary(0.99f), tag_outline, label, trk, tag_outline_px);
      } else if (hp.offscreen_edge == MU_RUI_EDGE_TOP) {
        const float cx = std::clamp(g.pic_min.x + nx * pw, g.pic_min.x + 60.0f * u, g.pic_max.x - 60.0f * u);
        const float ey = g.pic_min.y + pad_y;
        const ImVec2 a(cx - tri_h * 0.5f, ey + tri_w), b(cx + tri_h * 0.5f, ey + tri_w), c(cx, ey);
        dl->AddTriangleFilled(a, b, c, pcol);
        dl->AddTriangle(a, b, c, tag_outline, std::max(1.0f, 1.2f * u));
        theme::draw_text_outlined(dl, f_head, sz, ImVec2(cx - tw * 0.5f, ey + tri_w + 4.0f * u),
                                  theme::ink_primary(0.99f), tag_outline, label, trk, tag_outline_px);
      } else if (hp.offscreen_edge == MU_RUI_EDGE_BOTTOM) {
        const float cx = std::clamp(g.pic_min.x + nx * pw, g.pic_min.x + 60.0f * u, g.pic_max.x - 60.0f * u);
        const float ey = g.pic_max.y - pad_y;
        theme::draw_text_outlined(dl, f_head, sz, ImVec2(cx - tw * 0.5f, ey - tri_w - 4.0f * u - th),
                                  theme::ink_primary(0.99f), tag_outline, label, trk, tag_outline_px);
        const ImVec2 a(cx - tri_h * 0.5f, ey - tri_w), b(cx + tri_h * 0.5f, ey - tri_w), c(cx, ey);
        dl->AddTriangleFilled(a, b, c, pcol);
        dl->AddTriangle(a, b, c, tag_outline, std::max(1.0f, 1.2f * u));
      }
      continue;
    }

    // 2. On-screen floating tag (14_hud_ready.png: crisp outlined white P1/P2 + tiny port downward triangle)
    const bool show_tag = (hp.tag_visible != 0) ||
                          (pref_nicknames && (hp.name[0] != '\0' || !online_names[i].empty()));
    if (!show_tag || !std::isfinite(hp.tag_x) || !std::isfinite(hp.tag_y)) continue;

    float nx = 0.0f, ny = 0.0f;
    map_screen_coord(hp.tag_x, hp.tag_y, ws, nx, ny);
    if (nx < 0.0f || nx > 1.0f || ny < 0.0f || ny > 1.0f) continue;

    const float sx = g.pic_min.x + nx * pw;
    const float sy = g.pic_min.y + ny * ph - 16.0f * u;
    const float chev_w = 8.0f * u;
    const float chev_h = 5.0f * u;

    theme::draw_text_outlined(dl, f_head, sz, ImVec2(sx - tw * 0.5f, sy - th - chev_h - 4.0f * u),
                              theme::ink_primary(0.99f), tag_outline, label, trk, tag_outline_px);
    const ImVec2 ca(sx - chev_w * 0.5f, sy - chev_h);
    const ImVec2 cb(sx + chev_w * 0.5f, sy - chev_h);
    const ImVec2 cc(sx, sy);
    dl->AddTriangleFilled(ca, cb, cc, pcol);
    dl->AddTriangle(ca, cb, cc, tag_outline, std::max(1.0f, 1.2f * u));
  }
}

// Boxless 4-Slot Symmetrical Bottom Player Strip (14..18, 25..27, 34).
// - 2P: active players centered in inner Slots 1 & 2, quiet 1px white hairlines in outer Slots 0 & 3.
// - 1P: active player in Slot 1, quiet hairlines in Slots 0, 2, 3.
// - 3P/4P: slots 0..3 by port index (absent port gets quiet hairline).
// - Zero opaque background rectangles; architectural offset portrait frame; vertical odometer
//   digit roll; 160ms stock-loss burst ring; clean KO % hide; Nana pill; Stamina HP bar;
//   replay scrubber clearance; respects every MU_RUI_HUD_PREF_* & scale preference.
inline void draw_player_cards(ImDrawList* dl, const theme::Fonts& fonts, assets::DiscAssetBank& bank,
                              HudAnimState& anim, const MuRedesignedUiSnapshot& snap,
                              const std::string (&online_names)[4],
                              const theme::SwissGrid& g, float t, float dt) {
  int active_ports[4] = {-1, -1, -1, -1};
  int count = 0;
  for (int i = 0; i < 4; ++i) {
    if (snap.hud_players[i].present) active_ports[count++] = i;
  }
  if (count == 0) return;

  const bool pref_hide_percents = (snap.hud_pref_flags & MU_RUI_HUD_PREF_HIDE_PERCENTS) != 0;
  const bool pref_hide_emblems  = (snap.hud_pref_flags & MU_RUI_HUD_PREF_HIDE_EMBLEMS) != 0;
  const bool pref_hud_fade      = (snap.hud_pref_flags & MU_RUI_HUD_PREF_HUD_FADE) != 0;
  const bool pref_nana_percent  = (snap.hud_pref_flags & MU_RUI_HUD_PREF_NANA_PERCENT) != 0;
  const float stock_scale = (snap.hud_stock_scale > 0.05f) ? std::clamp(snap.hud_stock_scale, 0.50f, 1.80f) : 1.0f;
  const float dmg_scale   = (snap.hud_damage_scale > 0.05f) ? std::clamp(snap.hud_damage_scale, 0.50f, 1.60f) : 1.0f;

  // Reset animation state cleanly when entering Match from another screen or restarting a match/fixture.
  const bool entered_match =
      (gx::redesigned_ui::previous_screen() != MU_RUI_SCREEN_MATCH &&
       gx::redesigned_ui::screen_transition_t() <= 0.001f);
  if (entered_match || snap.frame_counter < anim.last_frame) {
    reset_hud_anim_state(anim);
  }

  // Update per-player animation state (odometer roll, hit-shake, 90ms flash, 220ms bar glow,
  // 160ms stock-loss burst ring, smooth KO % hide/fade-in).
  const bool instant_step = (dt >= 0.45f);
  const float safe_dt = std::clamp(dt, 0.0f, 0.1f);
  anim.last_frame = snap.frame_counter;

  bool any_near_bottom = false;
  for (int i = 0; i < 4; ++i) {
    const auto& hp = snap.hud_players[i];
    if (!hp.present) {
      anim.seen_present[i] = false;
      anim.prev_char_kind[i] = 0xFF;
      anim.prev_int_damage[i] = 0;
      anim.roll_from_damage[i] = 0;
      anim.roll_timer[i] = 1.0f;
      anim.prev_damage[i] = 0.0f;
      anim.shake_timer[i] = 0.0f;
      anim.flash_timer[i] = 0.0f;
      anim.bar_glow_timer[i] = 0.0f;
      anim.prev_stocks[i] = 0;
      anim.burst_stock_idx[i] = -1;
      anim.stock_burst_timer[i] = 0.0f;
      anim.ko_pct_alpha[i] = 1.0f;
      continue;
    }

    // Reset per-slot state if fighter changed mid-session (preserving Zelda <-> Sheik transforms!).
    const bool zelda_sheik_swap =
        (anim.prev_char_kind[i] == 18u && hp.char_kind == 19u) ||
        (anim.prev_char_kind[i] == 19u && hp.char_kind == 18u);
    if (anim.seen_present[i] && hp.char_kind != anim.prev_char_kind[i] && !zelda_sheik_swap) {
      anim.seen_present[i] = false;
    }

    const bool is_ko = (hp.is_ko_respawning != 0) || (snap.match_is_stock && hp.stocks == 0 && !hp.alive);
    const int cur_dmg = std::max(0, (int)hp.damage);

    if (pref_hud_fade && hp.alive && !is_ko && std::isfinite(hp.tag_y)) {
      const float ny = (hp.tag_x > 1.5f || hp.tag_y > 1.5f) ? (hp.tag_y / 480.0f) : hp.tag_y;
      if (ny > 0.72f) any_near_bottom = true;
    }

    if (!anim.seen_present[i]) {
      anim.seen_present[i] = true;
      anim.prev_char_kind[i] = hp.char_kind;
      anim.prev_int_damage[i] = cur_dmg;
      anim.roll_from_damage[i] = cur_dmg;
      anim.roll_timer[i] = 1.0f;
      anim.prev_damage[i] = hp.damage_exact;
      anim.shake_timer[i] = 0.0f;
      anim.flash_timer[i] = 0.0f;
      anim.bar_glow_timer[i] = 0.0f;
      anim.prev_stocks[i] = hp.stocks;
      anim.burst_stock_idx[i] = -1;
      anim.stock_burst_timer[i] = 0.0f;
      anim.ko_pct_alpha[i] = is_ko ? 0.0f : 1.0f;
    } else {
      anim.prev_char_kind[i] = hp.char_kind;
      if (cur_dmg != anim.prev_int_damage[i]) {
        if (!is_ko && cur_dmg > anim.prev_int_damage[i]) {
          const int delta = cur_dmg - anim.prev_int_damage[i];
          anim.roll_from_damage[i] = anim.prev_int_damage[i];
          anim.roll_timer[i] = 0.0f;
          anim.shake_timer[i] = std::clamp(0.11f + (float)delta * 0.006f, 0.11f, 0.28f);
          anim.flash_timer[i] = 0.090f;
          anim.bar_glow_timer[i] = 0.220f;
        } else {
          anim.roll_from_damage[i] = cur_dmg;
          anim.roll_timer[i] = 1.0f;
        }
        anim.prev_int_damage[i] = cur_dmg;
      } else if (!is_ko && hp.damage_exact > anim.prev_damage[i] + 0.4f) {
        const float delta = hp.damage_exact - anim.prev_damage[i];
        anim.shake_timer[i] = std::clamp(0.10f + delta * 0.006f, 0.10f, 0.26f);
        anim.flash_timer[i] = 0.090f;
        anim.bar_glow_timer[i] = 0.200f;
      }
      anim.prev_damage[i] = hp.damage_exact;

      if (snap.match_is_stock && hp.stocks < anim.prev_stocks[i]) {
        anim.burst_stock_idx[i] = std::min((int)hp.stocks, 4);
        anim.stock_burst_timer[i] = 0.160f;
      }
      anim.prev_stocks[i] = hp.stocks;

      anim.roll_timer[i] = instant_step ? 1.0f : std::min(1.0f, anim.roll_timer[i] + safe_dt / 0.115f);
      anim.shake_timer[i] = std::max(0.0f, anim.shake_timer[i] - safe_dt);
      anim.flash_timer[i] = std::max(0.0f, anim.flash_timer[i] - safe_dt);
      anim.bar_glow_timer[i] = std::max(0.0f, anim.bar_glow_timer[i] - safe_dt);
      anim.stock_burst_timer[i] = std::max(0.0f, anim.stock_burst_timer[i] - safe_dt);
      anim.ko_pct_alpha[i] = instant_step
                                 ? (is_ko ? 0.0f : 1.0f)
                                 : theme::smooth_damp(anim.ko_pct_alpha[i], is_ko ? 0.0f : 1.0f,
                                                      is_ko ? 24.0f : 14.0f, safe_dt);
    }
  }

  const float fade_target = (pref_hud_fade && any_near_bottom) ? 0.38f : 1.0f;
  anim.hud_fade_alpha = instant_step ? fade_target : theme::smooth_damp(anim.hud_fade_alpha, fade_target, 12.0f, safe_dt);

  const float target_lift = std::clamp(gx::redesigned_ui::replay_bar_height(), 0.0f, g.H * 0.24f);
  anim.replay_lift_px = instant_step ? target_lift : theme::smooth_damp(anim.replay_lift_px, target_lift, 18.0f, safe_dt);

  // Map active players into the 4 symmetrical bottom slots (matching 14_hud_ready.png & 18_hud_match_57pct.png).
  int slot_port[4] = {-1, -1, -1, -1};
  if (count == 2) {
    slot_port[1] = active_ports[0];
    slot_port[2] = active_ports[1];
  } else if (count == 1) {
    slot_port[1] = active_ports[0];
  } else {
    for (int i = 0; i < 4; ++i) {
      if (snap.hud_players[i].present) slot_port[i] = i;
    }
  }

  // Exact 16:9 normalized slot centers (414.5, 778.0, 1140.0, 1504.5 at 1920w), widening smoothly on 4:3.
  static constexpr float kWideCenters[4] = {0.2159f, 0.4052f, 0.5938f, 0.7836f};
  static constexpr float kNarrowCenters[4] = {0.1380f, 0.3790f, 0.6210f, 0.8620f};
  const float narrow_t = g.is_narrow ? std::clamp((1.55f - g.aspect) / (1.55f - 1.3333f), 0.0f, 1.0f) : 0.0f;
  const float slot_scale = g.is_narrow ? (1.0f - 0.12f * narrow_t) : 1.0f;  // graceful 0.88x on 4:3
  const float su = g.u * slot_scale;
  const float slot_w = 201.0f * su;
  const float y_rail = g.y(0.930f) - anim.replay_lift_px;
  const float rail_h = std::max(2.0f, 2.5f * su);

  ImFont* f_disp = theme::pick_font(fonts.display ? fonts.display : fonts.heading);
  ImFont* f_head = theme::pick_font(fonts.heading ? fonts.heading : fonts.body);
  ImFont* f_body = theme::pick_font(fonts.body ? fonts.body : fonts.heading);

  for (int slot = 0; slot < 4; ++slot) {
    const float cx_norm = kWideCenters[slot] + (kNarrowCenters[slot] - kWideCenters[slot]) * narrow_t;
    const float slot_cx = g.x(cx_norm);
    const float x0 = slot_cx - slot_w * 0.5f;
    const float x1 = slot_cx + slot_w * 0.5f;
    const int port = slot_port[slot];

    // Empty slot: quiet 1px muted white hairline (exact match to outer slots in 14_hud_ready.png!)
    if (port < 0) {
      dl->AddLine(ImVec2(x0, y_rail + rail_h * 0.5f), ImVec2(x1, y_rail + rail_h * 0.5f),
                  theme::rgba(255, 255, 255, 0.30f * anim.hud_fade_alpha), std::max(1.0f, 1.2f * su));
      continue;
    }

    const auto& hp = snap.hud_players[port];
    const ImU32 pcol = theme::port_color(port, snap.match_is_teams ? hp.team : -1, hp.is_cpu != 0, 1.0f);
    const ImU32 pglow = theme::port_glow(port, snap.match_is_teams ? hp.team : -1, hp.is_cpu != 0, 1.0f);
    const bool defeated = (snap.match_is_stock && hp.stocks == 0 && !hp.alive);
    const float card_alpha = (defeated ? 0.42f : 1.0f) * anim.hud_fade_alpha;

    // Invisible-edge legibility feather behind portrait & digits ONLY (zero visible background box!)
    theme::draw_soft_feather(dl, ImVec2(slot_cx, y_rail - 48.0f * su),
                             slot_w * 0.68f, 58.0f * su, 0.28f * card_alpha);

    // Architectural Offset Portrait Frame (25_reel_hud_p1_macro.png): 80u x 80u at x0, y ≈ 0.835H
    const float port_sz = 80.0f * su;
    const ImVec2 pa(x0, y_rail - 22.0f * su - port_sz);
    const ImVec2 pb(pa.x + port_sz, pa.y + port_sz);

    if (!pref_hide_emblems) {
      // Subtle 1px secondary offset hairline (+3u, -3u at 22% white) for architectural studio depth
      dl->AddRect(ImVec2(pa.x + 3.0f * su, pa.y - 3.0f * su),
                  ImVec2(pb.x + 3.0f * su, pb.y - 3.0f * su),
                  theme::rgba(255, 255, 255, 0.22f * card_alpha), 0.0f, 0, std::max(1.0f, 1.1f * su));

      // Crisp portrait via hud_portrait (Sheik renders her real costume-matched face!)
      ImTextureData* ptex = bank.hud_portrait(hp.char_kind, hp.costume);
      assets::draw_fighter_portrait_card(dl, f_head, pa, pb, hp.char_kind, hp.costume, ptex,
                                         (hp.alive && !defeated ? 1.0f : 0.48f) * card_alpha, false);

      // Crisp 2px pure white outer frame
      dl->AddRect(pa, pb, theme::ink_primary(0.95f * card_alpha), 0.0f, 0, std::max(1.5f, 2.0f * su));

      // Subtle 1px port-colored inner bottom edge
      const float inset = std::max(1.5f, 2.0f * su);
      dl->AddLine(ImVec2(pa.x + inset, pb.y - inset * 0.5f),
                  ImVec2(pb.x - inset, pb.y - inset * 0.5f),
                  theme::with_alpha(pcol, 0.78f * card_alpha), std::max(1.0f, 1.2f * su));
    }

    // Ice Climbers Nana Pill: compact smoked-glass frost-blue pill tucked cleanly above portrait top-left
    const bool show_nana = (hp.nana_damage >= 0) && !pref_hide_percents &&
                           (pref_nana_percent || snap.snapshot_version < 2u);
    if (show_nana) {
      char nbuf[20];
      std::snprintf(nbuf, sizeof nbuf, "%d%%", (int)hp.nana_damage);
      const float nsz = 12.0f * su;
      const float lbl_w = theme::measure_tracked(f_body, nsz, "NANA", 1.0f * su);
      const float val_w = theme::measure_tabular(f_head, nsz, nbuf, 0.2f * su);
      const float pill_w = lbl_w + val_w + 18.0f * su;
      const float pill_h = 20.0f * su;
      const ImVec2 na(x0, pa.y - pill_h - 6.0f * su);
      const ImVec2 nb(na.x + pill_w, na.y + pill_h);
      dl->AddRectFilled(na, nb, theme::rgba(9, 20, 36, 0.84f * card_alpha), 3.0f * su);
      dl->AddRect(na, nb, theme::frozen_cyan(0.55f * card_alpha), 3.0f * su, 0, std::max(1.0f, 1.1f * su));
      const float ny = na.y + (pill_h - nsz) * 0.5f - 0.5f * su;
      theme::draw_text_tracked(dl, f_body, nsz, ImVec2(na.x + 6.0f * su, ny),
                               theme::frozen_cyan(0.95f * card_alpha), "NANA", 1.0f * su, false);
      theme::draw_text_tabular(dl, f_head, nsz, ImVec2(na.x + 11.0f * su + lbl_w, ny),
                               theme::damage_color((float)hp.nana_damage, card_alpha), nbuf, 0.2f * su, false);
    }

    // Right column: Stock Icons (or Stamina HP bar) + Odometer Damage %
    const float rx = pref_hide_emblems ? (x0 + 8.0f * su) : (x0 + 92.0f * su);
    const float col_w = std::max(40.0f * su, x1 - rx);

    if (snap.match_is_stamina) {
      // Sleek 4u-tall port-colored HP bar directly above the HP readout
      const float frac = std::clamp((float)hp.damage / 150.0f, 0.0f, 1.0f);
      const float bh = std::max(3.0f, 4.0f * su);
      const ImVec2 h0(rx, pa.y + 8.0f * su);
      const ImVec2 h1(x1, h0.y + bh);
      dl->AddRectFilled(h0, h1, theme::rgba(255, 255, 255, 0.16f * card_alpha), 1.5f * su);
      if (frac > 0.005f) {
        const float fill_x = h0.x + (h1.x - h0.x) * frac;
        dl->AddRectFilled(h0, ImVec2(fill_x, h1.y), theme::with_alpha(pcol, 0.96f * card_alpha), 1.5f * su);
        dl->AddRectFilled(ImVec2(std::max(h0.x, fill_x - 2.0f * su), h0.y), ImVec2(fill_x, h1.y),
                          theme::ink_primary(0.85f * card_alpha));
      }
    } else if (snap.match_is_stock) {
      // Stock Icons Row (18u icons, 3u spacing; icon x N if > 5)
      const float icon_sz = 18.0f * su * stock_scale;
      const float pip_r = icon_sz * 0.5f;
      const float pip_step = icon_sz + 3.0f * su * stock_scale;
      const float pip_y = pa.y + pip_r;
      ImTextureData* stex = bank.stock_icon(hp.char_kind, hp.costume);

      if (hp.stocks <= 5) {
        for (int s = 0; s < (int)hp.stocks; ++s) {
          assets::draw_stock_pip(dl, ImVec2(rx + pip_r + (float)s * pip_step, pip_y), pip_r,
                                 hp.char_kind, hp.costume, pcol, stex, card_alpha);
        }
      } else {
        assets::draw_stock_pip(dl, ImVec2(rx + pip_r, pip_y), pip_r,
                               hp.char_kind, hp.costume, pcol, stex, card_alpha);
        char sbuf[16];
        std::snprintf(sbuf, sizeof sbuf, "x %u", (unsigned)hp.stocks);
        const float ssz = 15.0f * su * std::clamp(stock_scale, 0.8f, 1.3f);
        theme::draw_text_tracked(dl, f_head, ssz,
                                 ImVec2(rx + icon_sz + 6.0f * su, pip_y - ssz * 0.52f),
                                 theme::ink_primary(0.95f * card_alpha), sbuf, 0.6f * su, true);
      }

      // 160ms expanding translucent port-colored burst ring where the lost stock vanished
      if (anim.stock_burst_timer[port] > 0.0f && anim.burst_stock_idx[port] >= 0) {
        const float bt = 1.0f - std::clamp(anim.stock_burst_timer[port] / 0.160f, 0.0f, 1.0f);
        const float eased = theme::ease_out_cubic(bt);
        const float ring_a = (1.0f - eased) * card_alpha;
        const ImVec2 bc(rx + pip_r + (float)anim.burst_stock_idx[port] * pip_step, pip_y);
        const float ring_r = pip_r * (0.85f + 1.65f * eased);
        dl->AddCircle(bc, ring_r, theme::with_alpha(pglow, 0.88f * ring_a), 24,
                      std::max(1.2f, 2.6f * su * (1.0f - 0.55f * eased)));
        dl->AddCircle(bc, ring_r * 0.65f, theme::ink_primary(0.55f * ring_a), 20,
                      std::max(1.0f, 1.4f * su * (1.0f - eased)));
      }
    }

    // Vertical Odometer Damage Readout (26_reel_hud_p2_roll_macro.png, 34_hud_stock_lost.png)
    if (!pref_hide_percents && anim.ko_pct_alpha[port] > 0.02f) {
      const float pct_a = card_alpha * anim.ko_pct_alpha[port];
      const int cur_dmg = std::max(0, (int)hp.damage);
      const char* unit = snap.match_is_stamina ? "HP" : "%";

      // Auto-tighten 3-digit percents gently so "124%" fits crisply inside the 109u right column
      const float digit_fit = (cur_dmg >= 100) ? 0.86f : 1.0f;
      const float dmg_sz = 62.0f * su * dmg_scale * digit_fit;
      const float unit_sz = 26.0f * su * dmg_scale * digit_fit;
      const float dmg_trk = -1.0f * su;

      // Decaying directional hit-shake on impact or active hitstun
      float ox = 0.0f, oy = 0.0f;
      const float shake_amp = (anim.shake_timer[port] > 0.0f ? (anim.shake_timer[port] * 32.0f) : 0.0f) +
                              (hp.hitstun ? 2.4f : 0.0f);
      if (shake_amp > 0.1f) {
        const uint32_t h = (snap.frame_counter * 2654435761u) ^ ((uint32_t)port * 0x9E3779B9u);
        const float sx = ((float)(h & 0xFFu) / 127.5f) - 1.0f;
        const float sy = ((float)((h >> 8) & 0xFFu) / 127.5f) - 1.0f;
        ox = sx * std::min(7.5f, shake_amp) * su;
        oy = sy * std::min(5.5f, shake_amp * 0.7f) * su;
      }

      ImU32 dmg_col = snap.match_is_stamina ? theme::ink_primary(pct_a)
                                            : theme::damage_color(hp.damage_exact, pct_a);
      // 90ms crisp white impact flash
      if (anim.flash_timer[port] > 0.0f) {
        const float fl = std::clamp(anim.flash_timer[port] / 0.090f, 0.0f, 1.0f);
        dmg_col = theme::lerp_color(dmg_col, theme::ink_primary(pct_a), fl * 0.92f);
      }

      char num_buf[16];
      std::snprintf(num_buf, sizeof num_buf, "%d", cur_dmg);
      const float num_w = theme::measure_tabular(f_disp, dmg_sz, num_buf, dmg_trk);
      const float unit_w = f_disp->CalcTextSizeA(unit_sz, FLT_MAX, 0.0f, unit).x;
      const float num_h = f_disp->CalcTextSizeA(dmg_sz, FLT_MAX, 0.0f, "0").y;
      const float unit_h = f_disp->CalcTextSizeA(unit_sz, FLT_MAX, 0.0f, unit).y;
      const float total_w = num_w + 2.0f * su + unit_w;

      // Center cleanly under stocks for 1-digit (0%) and fill cleanly left-to-right for 2-3 digits (57% / 124%)
      const float dmg_x = rx + std::max(0.0f, (col_w - total_w) * 0.44f);
      const float dmg_y = pb.y - num_h * 0.89f;

      // Smooth GPU vertex-alpha ruby glow at 160%+ damage (zero flat oval edge!)
      if (!snap.match_is_stamina && hp.damage_exact >= 160.0f) {
        const float crit_p = 0.5f + 0.5f * std::sin(t * 6.0f + (float)port);
        theme::draw_radial_glow(dl, ImVec2(dmg_x + total_w * 0.48f, dmg_y + num_h * 0.52f),
                                total_w * 0.80f, num_h * 0.72f,
                                theme::rgba(204, 18, 52, 1.0f), (0.22f + 0.14f * crit_p) * pct_a, 36, 8);
      }

      // Crisp 1.2u dark ink outline on 100%+ crimson digits so high-percent red stays sharp on bright/red stages
      const bool high_pct_outline = !snap.match_is_stamina && hp.damage_exact >= 100.0f;
      const ImU32 dmg_outline_col = theme::rgba(4, 6, 12, 0.92f * pct_a);
      const float dmg_outline_px = std::max(1.0f, 1.2f * su);
      if (high_pct_outline && (anim.roll_timer[port] >= 0.999f || anim.roll_from_damage[port] == cur_dmg)) {
        draw_tabular_outline_pass(dl, f_disp, dmg_sz, ImVec2(dmg_x + ox, dmg_y + oy),
                                  dmg_outline_col, num_buf, dmg_trk, dmg_outline_px);
      }

      const float drawn_w = theme::draw_odometer_digits(dl, f_disp, dmg_sz, ImVec2(dmg_x + ox, dmg_y + oy),
                                                        dmg_col, anim.roll_from_damage[port], cur_dmg,
                                                        anim.roll_timer[port], dmg_trk, !high_pct_outline);
      const float unit_y = dmg_y + (num_h - unit_h) * 0.80f + oy;
      if (high_pct_outline) {
        theme::draw_text_outlined(dl, f_disp, unit_sz, ImVec2(dmg_x + ox + drawn_w + 2.0f * su, unit_y),
                                  theme::with_alpha(dmg_col, 0.95f * pct_a), dmg_outline_col, unit, 0.0f, dmg_outline_px);
      } else {
        theme::draw_text_tracked(dl, f_disp, unit_sz, ImVec2(dmg_x + ox + drawn_w + 2.0f * su, unit_y),
                                 theme::with_alpha(dmg_col, 0.90f * pct_a), unit, 0.0f, true);
      }
    }

    // Port Accent Underline (y = 0.930H, 2.5u tall, 201u wide) + subtle 6u glow bloom on hit
    if (anim.bar_glow_timer[port] > 0.0f) {
      const float gt = std::clamp(anim.bar_glow_timer[port] / 0.220f, 0.0f, 1.0f);
      const float bloom = 6.0f * su * gt;
      dl->AddRectFilled(ImVec2(x0 - 2.0f * su, y_rail - bloom),
                        ImVec2(x1 + 2.0f * su, y_rail + rail_h + bloom),
                        theme::with_alpha(pglow, 0.28f * gt * card_alpha), 2.0f * su);
    }
    dl->AddRectFilled(ImVec2(x0, y_rail + 1.0f), ImVec2(x1, y_rail + rail_h + 1.2f),
                      theme::rgba(4, 6, 12, 0.55f * card_alpha));
    dl->AddRectFilled(ImVec2(x0, y_rail), ImVec2(x1, y_rail + rail_h),
                      theme::with_alpha(pcol, 0.98f * card_alpha));

    // Centered Player Label (y = 0.940H, 13u uppercase) with crisp 1.2u dark outline for bright stages
    char plabel[32];
    resolve_player_label(plabel, sizeof plabel, port, hp, online_names);
    const float lbl_sz = 13.0f * su;
    const float lbl_trk = 1.5f * su;
    float lbl_w = theme::measure_tracked(f_body, lbl_sz, plabel, lbl_trk);
    if (lbl_w > slot_w) {
      // Trim gracefully if an online nickname is unusually wide
      size_t len = std::strlen(plabel);
      while (len > 3 && lbl_w > slot_w) {
        plabel[--len] = '\0';
        lbl_w = theme::measure_tracked(f_body, lbl_sz, plabel, lbl_trk);
      }
    }
    const float lbl_y = y_rail + rail_h + 7.5f * su;
    theme::draw_text_outlined(dl, f_body, lbl_sz, ImVec2(slot_cx - lbl_w * 0.5f, lbl_y),
                              theme::ink_primary(0.96f * card_alpha),
                              theme::rgba(4, 6, 12, 0.88f * card_alpha),
                              plabel, lbl_trk, std::max(1.0f, 1.2f * su));
  }
}

// Centered Twin-Rail Pause Overlay (19_pause_full.png, 28_reel_pause_macro.png, 29_reel_pause_quit_chord.png).
// P0-4 & P1-8: Suppressed completely during Training Pause Menu (match_is_training_pause != 0)
// and when holding Z in VS pause to hide HUD (match_pause_hud_hidden != 0).
inline void draw_pause_overlay(ImDrawList* dl, const theme::Fonts& fonts, HudAnimState& anim,
                               const MuRedesignedUiSnapshot& snap, const theme::SwissGrid& g, float dt) {
  if (snap.match_is_training_pause != 0 || snap.match_pause_hud_hidden != 0) {
    anim.pause_alpha = 0.0f;
    return;
  }

  const bool want = (snap.match_paused != 0) && ((snap.active_flags & MU_RUI_FLAG_PAUSE) != 0);
  if (dt >= 0.45f) {
    anim.pause_alpha = want ? 1.0f : 0.0f;
  } else {
    const float step = std::clamp(dt, 0.0f, 0.1f) / 0.120f;  // smooth 120ms fade-in/out
    anim.pause_alpha = want ? std::min(1.0f, anim.pause_alpha + step)
                            : std::max(0.0f, anim.pause_alpha - step * 1.4f);
  }
  if (anim.pause_alpha < 0.02f) return;

  const float a = theme::ease_out_cubic(anim.pause_alpha);
  const float u = g.u;

  // Deepened obsidian dim (0.64) + smooth centered radial vignette behind twin-rail stack (zero opaque box!)
  dl->AddRectFilled(g.pic_min, g.pic_max, theme::rgba(4, 7, 14, 0.64f * a));

  // Centered twin-rail container (0.374W..0.625W, width 481u at 1080p)
  const float box_w = std::min(g.safe_w * 0.82f, 481.0f * u);
  const float x0 = g.x(0.50f) - box_w * 0.5f;
  const float x1 = x0 + box_w;
  const float slide_y = (1.0f - a) * 10.0f * u;

  theme::draw_radial_glow(dl, ImVec2(g.x(0.50f), g.y(0.495f) + slide_y),
                          box_w * 0.96f, 250.0f * u, theme::rgba(3, 5, 11, 1.0f), 0.36f * a, 48, 10);

  ImFont* f_disp = theme::pick_font(fonts.display ? fonts.display : fonts.heading);
  ImFont* f_head = theme::pick_font(fonts.heading ? fonts.heading : fonts.body);
  ImFont* f_body = theme::pick_font(fonts.body ? fonts.body : fonts.heading);

  // PLAYER N eyebrow (y = 0.340H, 14u, +2.5u) with subtle port vertical tick
  const int pslot = std::clamp((int)snap.match_pauser, 0, 3);
  const ImU32 pcol = theme::port_color(pslot, -1, false, a);
  char peye[24];
  std::snprintf(peye, sizeof peye, "PLAYER %d", pslot + 1);
  const float eye_y = g.y(0.340f) + slide_y;
  dl->AddRectFilled(ImVec2(x0, eye_y + 1.5f * u), ImVec2(x0 + 3.0f * u, eye_y + 13.5f * u), pcol);
  theme::draw_text_tracked(dl, f_head, 14.0f * u, ImVec2(x0 + 10.0f * u, eye_y),
                           theme::ink_secondary(0.95f * a), peye, 2.5f * u, true);

  // PAUSE heading (y = 0.362H, 58u, +7u, pure white)
  const float title_y = g.y(0.362f) + slide_y;
  theme::draw_text_tracked(dl, f_disp, 58.0f * u, ImVec2(x0 - 1.5f * u, title_y),
                           theme::ink_primary(a), "PAUSE", 7.0f * u, true);

  // Crisp 1.5px pure white top hairline (y = 0.426H)
  const float top_hl_y = g.y(0.426f) + slide_y;
  const float hl_thick = std::max(1.2f, 1.5f * u);
  theme::draw_hairline(dl, ImVec2(x0, top_hl_y), ImVec2(x1, top_hl_y), 0.92f * a, hl_thick);

  // Action rows (y = 0.452H.., 38u pitch) with FIXED Melee pause bitmask:
  //   bit 1 (0x01) = LRAS Quit, bit 2 (0x02) = Z (Retry in 1P/Event/HRC, Hide HUD in VS), bit 4 (0x04) = Free Camera!
  const bool lras_allowed = (snap.match_pause_flags & 1u) != 0;
  const bool z_allowed    = (snap.match_pause_flags & 2u) != 0;
  const bool cam_allowed  = (snap.match_pause_flags & 4u) != 0;
  const bool z_is_retry   = (snap.match_pause_z_is_retry != 0);

  struct PauseRow {
    const char* title;
    const char* hint;
    bool primary;
    bool enabled;
  };
  PauseRow rows[4];
  int row_count = 0;
  rows[row_count++] = {"CONTINUE", "START", true, true};
  rows[row_count++] = {cam_allowed ? "FREE CAMERA" : "CAMERA LOCKED",
                       cam_allowed ? "STICK" : "LOCKED", false, cam_allowed};
  if (z_allowed) {
    rows[row_count++] = {z_is_retry ? "RETRY" : "HIDE HUD",
                         z_is_retry ? "Z" : "HOLD Z", false, true};
  }
  if (lras_allowed) {
    rows[row_count++] = {"QUIT GAME", "L+R+A+START", false, true};
  }

  float ry = g.y(0.452f) + slide_y;
  const float pitch = 38.0f * u;
  const float row_sz = 21.0f * u;
  const float hint_sz = 13.5f * u;
  float last_row_bottom = ry;
  for (int i = 0; i < row_count; ++i) {
    const auto& row = rows[i];
    const float row_h = f_head->CalcTextSizeA(row_sz, FLT_MAX, 0.0f, row.title).y;
    if (row.primary) {
      theme::draw_cursor_tri(dl, ImVec2(x0 + 2.0f * u, ry + row_h * 0.50f), 9.0f * u, theme::ink_primary(a));
    }
    const float tx = x0 + (row.primary ? 20.0f * u : 16.0f * u);
    const ImU32 title_col = row.primary ? theme::ink_primary(a)
                                        : (row.enabled ? theme::ink_secondary(0.88f * a)
                                                       : theme::ink_muted(0.52f * a));
    theme::draw_text_tracked(dl, f_head, row_sz, ImVec2(tx, ry), title_col, row.title, 2.2f * u, true);

    if (row.hint && *row.hint) {
      const float hw = theme::measure_tracked(f_body, hint_sz, row.hint, 1.4f * u);
      const float hh = f_body->CalcTextSizeA(hint_sz, FLT_MAX, 0.0f, row.hint).y;
      theme::draw_text_tracked(dl, f_body, hint_sz,
                               ImVec2(x1 - hw, ry + (row_h - hh) * 0.54f),
                               row.enabled ? theme::ink_secondary(0.86f * a) : theme::ink_muted(0.50f * a),
                               row.hint, 1.4f * u, true);
    }
    last_row_bottom = ry + row_h;
    ry += pitch;
  }

  // Dynamic crisp 1.5px pure white bottom hairline hugging actual row_count (zero dead gap!)
  const float bot_hl_y = last_row_bottom + 24.0f * u;
  theme::draw_hairline(dl, ImVec2(x0, bot_hl_y), ImVec2(x1, bot_hl_y), 0.92f * a, hl_thick);

  // Inline outlined prompts cleanly seated below the dynamic bottom hairline
  const float prompt_cy = bot_hl_y + 22.0f * u + 10.5f * u;
  float px = x0;
  px += theme::draw_gc_prompt_1080(dl, f_body, ImVec2(px, prompt_cy), u, theme::GcButton::Start, "Resume", a);
  if (z_allowed) {
    theme::draw_gc_prompt_1080(dl, f_body, ImVec2(px, prompt_cy), u, theme::GcButton::Z,
                               z_is_retry ? "Retry" : "Hide HUD", a);
  }

  // Bottom-right iconic Quit Chord (29_reel_pause_quit_chord.png: x = 0.785..0.885W, y = 0.885..0.935H)
  if (lras_allowed) {
    const float ring_d = 21.0f * u;
    const float ring_gap = 10.0f * u;
    const float start_w = 10.5f * u * 0.64f + theme::measure_tracked(f_body, 12.0f * u, "START", 0.6f * u);
    const float chord_w = ring_d * 3.0f + ring_gap * 3.0f + start_w;
    const float qx0 = g.x(0.885f) - chord_w;
    const float lbl_y = g.y(0.885f);
    const float ring_cy = g.y(0.916f);

    theme::draw_text_tracked(dl, f_head, 11.5f * u, ImVec2(qx0, lbl_y),
                             theme::ink_secondary(0.78f * a), "QUIT GAME", 2.0f * u, true);

    float qx = qx0;
    qx += theme::draw_gc_ring_1080(dl, f_body, ImVec2(qx, ring_cy), u, theme::GcButton::L, a) + ring_gap;
    qx += theme::draw_gc_ring_1080(dl, f_body, ImVec2(qx, ring_cy), u, theme::GcButton::R, a) + ring_gap;
    qx += theme::draw_gc_ring_1080(dl, f_body, ImVec2(qx, ring_cy), u, theme::GcButton::A, a) + ring_gap;
    theme::draw_gc_ring_1080(dl, f_body, ImVec2(qx, ring_cy), u, theme::GcButton::Start, a);
  }
}

inline void draw_match_screen(ImDrawList* dl, const theme::Fonts& fonts, assets::DiscAssetBank& bank,
                              HudAnimState& anim, const MuRedesignedUiSnapshot& snap,
                              const std::string (&online_names)[4],
                              ImVec2 pic_min, ImVec2 pic_max, float u, float t, float dt) {
  (void)u;
  const theme::SwissGrid g = theme::compute_swiss_grid(pic_min, pic_max);
  const bool hud_on = (snap.active_flags & MU_RUI_FLAG_HUD) != 0;
  const bool training_pause = (snap.match_is_training_pause != 0);
  const bool z_hidden = (snap.match_paused != 0 && snap.match_pause_hud_hidden != 0);
  const bool pause_owned = (snap.match_paused != 0) && ((snap.active_flags & MU_RUI_FLAG_PAUSE) != 0) &&
                           !training_pause && !z_hidden;

  if (hud_on && !z_hidden) {
    if (!training_pause) {
      draw_timer(dl, fonts, snap, g, t);
    }
    if (!pause_owned && !training_pause) {
      draw_fighter_tags(dl, fonts, snap, online_names, g);
      draw_player_cards(dl, fonts, bank, anim, snap, online_names, g, t, dt);
      draw_match_banner(dl, fonts, snap, g);
    }
  }
  draw_pause_overlay(dl, fonts, anim, snap, g, dt);
}

}  // namespace gx::redesigned::hud
