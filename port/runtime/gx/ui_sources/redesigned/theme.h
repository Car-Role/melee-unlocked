// Design system, Swiss Grid, palette, typography helpers (UTF-8 tracked, outlined, tabular,
// odometer digit roll), outlined vector GameCube button rings, living procedural backdrops,
// smoked-glass surfaces, legibility feathers, and canonical Melee fighter/stage/menu tables
// for the optional Redesigned UI refresh.
// Clean-room implementation inspired by Dave Abarra's "Melee Redesigned" (XbPBV71g1_s & ZC3DofH1h7Q).
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "imgui.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace gx::redesigned::theme {

// ---- Core color helpers & tokens (design_spec.md Section 3.2) ----
inline ImU32 rgba(int r, int g, int b, float a = 1.0f) {
  return IM_COL32(std::clamp(r, 0, 255), std::clamp(g, 0, 255), std::clamp(b, 0, 255),
                  (int)(255.0f * std::clamp(a, 0.0f, 1.0f)));
}

inline ImU32 with_alpha(ImU32 col, float a) {
  const int r = (int)((col >> 0) & 0xFFu);
  const int g = (int)((col >> 8) & 0xFFu);
  const int b = (int)((col >> 16) & 0xFFu);
  return rgba(r, g, b, a);
}

inline ImU32 mul_alpha(ImU32 col, float mul) {
  const float orig_a = (float)((col >> 24) & 0xFFu) / 255.0f;
  return with_alpha(col, orig_a * mul);
}

inline ImU32 lerp_color(ImU32 a, ImU32 b, float t) {
  t = std::clamp(t, 0.0f, 1.0f);
  const float ar = (float)((a >> 0) & 0xFFu), ag = (float)((a >> 8) & 0xFFu),
              ab = (float)((a >> 16) & 0xFFu), aa = (float)((a >> 24) & 0xFFu);
  const float br = (float)((b >> 0) & 0xFFu), bg = (float)((b >> 8) & 0xFFu),
              bb = (float)((b >> 16) & 0xFFu), ba = (float)((b >> 24) & 0xFFu);
  return IM_COL32((int)(ar + (br - ar) * t + 0.5f),
                  (int)(ag + (bg - ag) * t + 0.5f),
                  (int)(ab + (bb - ab) * t + 0.5f),
                  (int)(aa + (ba - aa) * t + 0.5f));
}

// Base surfaces & neutrals (v2 design_spec.md tokens)
inline ImU32 obsidian_void(float a = 1.0f)   { return rgba(5, 8, 15, a); }       // #05080F
inline ImU32 cosmos_slate(float a = 1.0f)    { return rgba(11, 18, 32, a); }     // #0B1220
inline ImU32 abyssal_teal(float a = 1.0f)    { return rgba(13, 35, 50, a); }     // #0D2332
inline ImU32 indigo_bloom(float a = 1.0f)    { return rgba(28, 24, 56, a); }     // #1C1838
inline ImU32 glass_scrim(float a = 0.54f)    { return rgba(7, 11, 19, a); }
inline ImU32 glass_card(float a = 0.74f)     { return rgba(12, 18, 30, a); }
inline ImU32 glass_edge(float a = 0.16f)     { return rgba(255, 255, 255, a); }
inline ImU32 ink_primary(float a = 1.0f)     { return rgba(246, 249, 252, a); }  // #F6F9FC
inline ImU32 ink_secondary(float a = 0.72f)  { return rgba(232, 240, 250, a); }
inline ImU32 ink_muted(float a = 0.48f)      { return rgba(170, 186, 206, a); }
inline ImU32 hairline_strong(float a = 0.86f){ return rgba(246, 249, 252, a); }
inline ImU32 hairline_soft(float a = 0.28f)  { return rgba(246, 249, 252, a); }

// Semantic & interactive accents (v2 design_spec.md tokens)
inline ImU32 ready_crimson(float a = 0.80f)  { return rgba(176, 18, 44, a); }
inline ImU32 gc_btn_a(float a = 1.0f)        { return rgba(25, 211, 162, a); }   // #19D3A2
inline ImU32 gc_btn_b(float a = 1.0f)        { return rgba(229, 37, 59, a); }    // #E5253B
inline ImU32 gc_btn_neutral(float a = 0.90f) { return rgba(232, 238, 246, a); }  // #E8EEF6
inline ImU32 online_emerald(float a = 1.0f)  { return rgba(34, 211, 153, a); }   // #22D399
inline ImU32 frozen_cyan(float a = 1.0f)     { return rgba(77, 212, 247, a); }   // #4DD4F7

// Legacy compat palette aliases (keep existing menus.inl / hud.inl / settings_theme.inl compiling)
inline ImU32 bg_deep(float a = 1.0f)    { return obsidian_void(a); }
inline ImU32 bg_mid(float a = 1.0f)     { return cosmos_slate(a); }
inline ImU32 bg_glow(float a = 1.0f)    { return rgba(26, 44, 72, a); }
inline ImU32 glass(float a = 0.78f)     { return glass_card(a); }
inline ImU32 glass_hi(float a = 0.90f)  { return rgba(22, 31, 46, a); }
inline ImU32 white(float a = 1.0f)      { return ink_primary(a); }
inline ImU32 silver(float a = 1.0f)     { return rgba(186, 198, 216, a); }
inline ImU32 muted(float a = 1.0f)      { return rgba(126, 142, 164, a); }
inline ImU32 hairline(float a = 0.45f)  { return rgba(246, 249, 252, a); }
inline ImU32 crimson(float a = 0.84f)   { return ready_crimson(a); }
inline ImU32 crimson_hi(float a = 1.0f) { return rgba(229, 37, 59, a); }
inline ImU32 emerald(float a = 1.0f)    { return online_emerald(a); }

// Calibrated Player Port & Team Accents (design_spec.md Section 3.2B)
inline ImU32 port_color(int port, int team = -1, bool is_cpu = false, float a = 1.0f) {
  if (team >= 0) {
    switch (team) {
      case 0: return rgba(217, 27, 58, a);   // Red team (#D91B3A)
      case 1: return rgba(24, 133, 216, a);  // Blue team (#1885D8)
      case 2: return rgba(29, 201, 122, a);  // Green team (#1DC97A)
      default: break;
    }
  }
  if (is_cpu) return rgba(138, 150, 168, a); // CPU (#8A96A8)
  switch (port) {
    case 0: return rgba(217, 27, 58, a);     // P1 Crimson (#D91B3A)
    case 1: return rgba(24, 133, 216, a);    // P2 Cobalt (#1885D8)
    case 2: return rgba(234, 179, 8, a);     // P3 Amber (#EAB308)
    case 3: return rgba(29, 201, 122, a);    // P4 Emerald (#1DC97A)
    default: return rgba(180, 192, 210, a);
  }
}

inline ImU32 port_glow(int port, int team = -1, bool is_cpu = false, float a = 1.0f) {
  if (team >= 0) {
    switch (team) {
      case 0: return rgba(255, 59, 92, a);   // #FF3B5C
      case 1: return rgba(69, 176, 255, a);  // #45B0FF
      case 2: return rgba(74, 222, 128, a);  // #4ADE80
      default: break;
    }
  }
  if (is_cpu) return rgba(203, 213, 225, a); // #CBD5E1
  switch (port) {
    case 0: return rgba(255, 59, 92, a);     // #FF3B5C
    case 1: return rgba(69, 176, 255, a);    // #45B0FF
    case 2: return rgba(253, 224, 71, a);    // #FDE047
    case 3: return rgba(74, 222, 128, a);    // #4ADE80
    default: return rgba(203, 213, 225, a);
  }
}

inline ImU32 port_tint_fill(int port, int team = -1, bool is_cpu = false, float a = 0.22f) {
  if (team >= 0) {
    switch (team) {
      case 0: return rgba(184, 8, 43, a);
      case 1: return rgba(17, 107, 149, a);
      case 2: return rgba(29, 201, 122, a);
      default: break;
    }
  }
  if (is_cpu) return rgba(138, 150, 168, a * 0.85f);
  switch (port) {
    case 0: return rgba(184, 8, 43, a);
    case 1: return rgba(17, 107, 149, a);
    case 2: return rgba(234, 179, 8, a * 0.90f);
    case 3: return rgba(29, 201, 122, a * 0.90f);
    default: return rgba(138, 150, 168, a * 0.85f);
  }
}

// Exact Dave Abarra fiery HUD damage color ramp (design_spec.md Section 3.2D):
// 0% #F8FAFD -> 34% #F8B66D -> 57% #E87143 -> 100% #E22D38 -> 160%+ #B80D2C
inline ImU32 damage_color(float percent, float a = 1.0f) {
  const float p = std::clamp(percent, 0.0f, 220.0f);
  auto mix = [&](float t, float r0, float g0, float b0, float r1, float g1, float b1) -> ImU32 {
    t = std::clamp(t, 0.0f, 1.0f);
    return rgba((int)(r0 + (r1 - r0) * t + 0.5f),
                (int)(g0 + (g1 - g0) * t + 0.5f),
                (int)(b0 + (b1 - b0) * t + 0.5f), a);
  };
  if (p < 34.0f)  return mix(p / 34.0f,            248, 250, 253, 248, 182, 109);
  if (p < 57.0f)  return mix((p - 34.0f) / 23.0f,  248, 182, 109, 232, 113,  67);
  if (p < 100.0f) return mix((p - 57.0f) / 43.0f,  232, 113,  67, 226,  45,  56);
  return                 mix((p - 100.0f) / 60.0f, 226,  45,  56, 184,  13,  44);
}

// ---- Motion & Easing (design_spec.md Section 3.5) ----
inline float ease_out_cubic(float t) {
  t = std::clamp(t, 0.0f, 1.0f);
  const float inv = 1.0f - t;
  return 1.0f - inv * inv * inv;
}

inline float ease_out_expo(float t) {
  t = std::clamp(t, 0.0f, 1.0f);
  return t >= 1.0f ? 1.0f : (1.0f - std::pow(2.0f, -10.0f * t));
}

inline float ease_in_out_cubic(float t) {
  t = std::clamp(t, 0.0f, 1.0f);
  return t < 0.5f ? (4.0f * t * t * t) : (1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) * 0.5f);
}

inline float smooth_damp(float cur, float target, float speed, float dt) {
  const float k = 1.0f - std::exp(-speed * std::clamp(dt, 0.0005f, 0.1f));
  return cur + (target - cur) * k;
}

// ---- Universal Architectural Swiss Grid (design_spec.md Sections 3.1 & 6.6) ----
// Locks core rails to a centered 16:9 safe box on ultrawide (>16:9) while gracefully
// tightening margins on 4:3 displays so zero elements ever clip or overlap.
struct SwissGrid {
  ImVec2 pic_min{};
  ImVec2 pic_max{};
  float W = 1280.0f;
  float H = 720.0f;
  float safe_x0 = 0.0f;
  float safe_x1 = 1280.0f;
  float safe_w = 1280.0f;
  float u = 1.0f;           // 1080p scale unit (H / 1080.0f)
  float aspect = 16.0f / 9.0f;
  bool is_narrow = false;   // true on 4:3 / < 1.55 aspect
  bool is_ultrawide = false;// true on > 1.85 aspect (21:9 / 32:9)
  float rail_left = 0.0f;
  float rail_right = 0.0f;
  float rail_w = 0.0f;
  float top_rail_y = 0.0f;
  float bot_rail_y = 0.0f;
  float footer_y = 0.0f;

  // Maps normalized [0..1] x [0..1] inside the centered 16:9 safe container to screen pixels.
  ImVec2 pt(float nx, float ny) const {
    return ImVec2(safe_x0 + nx * safe_w, pic_min.y + ny * H);
  }
  float x(float nx) const { return safe_x0 + nx * safe_w; }
  float y(float ny) const { return pic_min.y + ny * H; }
};

inline SwissGrid compute_swiss_grid(ImVec2 pic_min, ImVec2 pic_max) {
  SwissGrid g{};
  g.pic_min = pic_min;
  g.pic_max = pic_max;
  g.W = std::max(1.0f, pic_max.x - pic_min.x);
  g.H = std::max(1.0f, pic_max.y - pic_min.y);
  g.aspect = g.W / g.H;
  g.is_ultrawide = (g.aspect > 1.85f);
  g.is_narrow = (g.aspect < 1.55f);

  const float max_16_9_w = g.H * (16.0f / 9.0f);
  g.safe_w = std::min(g.W, max_16_9_w);
  g.safe_x0 = pic_min.x + (g.W - g.safe_w) * 0.5f;
  g.safe_x1 = g.safe_x0 + g.safe_w;

  // Scale unit anchored to 1080p height (and gently scaled down on 4:3 narrow widths)
  const float u_h = g.H / 1080.0f;
  const float u_w = g.safe_w / 1920.0f;
  g.u = std::clamp(std::min(u_h, u_w * (g.is_narrow ? 1.12f : 1.0f)), 0.30f, 3.5f);

  // Margin tightening on 4:3: smoothly shifts from 12.35% (16:9) down to 6.0% (4:3)
  float margin = 0.1235f;
  if (g.aspect < 1.70f) {
    const float t = std::clamp((1.70f - g.aspect) / (1.70f - 1.3333f), 0.0f, 1.0f);
    margin = 0.1235f + (0.0600f - 0.1235f) * t;
  }
  g.rail_left = g.safe_x0 + margin * g.safe_w;
  g.rail_right = g.safe_x0 + (1.0f - margin) * g.safe_w;
  g.rail_w = g.rail_right - g.rail_left;
  g.top_rail_y = pic_min.y + 0.110f * g.H;
  g.bot_rail_y = pic_min.y + 0.891f * g.H;
  g.footer_y = pic_min.y + 0.916f * g.H;
  return g;
}

// ---- Typography helpers (UTF-8 safe tracked, outlined, tabular, odometer roll) ----
struct Fonts {
  ImFont* display = nullptr;  // large condensed display (titles, MELEE, MAIN MENU, percents)
  ImFont* heading = nullptr;  // uppercase section & menu rows
  ImFont* body = nullptr;     // clean descriptions, prompts, tags
  ImFont* mono = nullptr;     // tabular numbers / timer
};

inline ImFont* pick_font(ImFont* preferred) {
  return preferred ? preferred : ImGui::GetFont();
}

// Advances one UTF-8 codepoint safely (returns byte length 1..4).
inline int utf8_char_len(const char* p) {
  if (!p || !*p) return 0;
  const unsigned char c = (unsigned char)*p;
  if (c < 0x80u) return 1;
  if ((c & 0xE0u) == 0xC0u && p[1]) return 2;
  if ((c & 0xF0u) == 0xE0u && p[1] && p[2]) return 3;
  if ((c & 0xF8u) == 0xF0u && p[1] && p[2] && p[3]) return 4;
  return 1;
}

inline float measure_tracked(ImFont* font, float size, const char* text, float tracking) {
  font = pick_font(font);
  if (!text || !*text) return 0.0f;
  if (std::fabs(tracking) <= 0.01f) return font->CalcTextSizeA(size, FLT_MAX, 0.0f, text).x;
  float total = 0.0f;
  for (const char* p = text; *p; ) {
    const int len = utf8_char_len(p);
    total += font->CalcTextSizeA(size, FLT_MAX, 0.0f, p, p + len).x;
    p += len;
    if (*p) total += tracking;
  }
  return total;
}

inline void draw_text_tracked(ImDrawList* dl, ImFont* font, float size, ImVec2 pos,
                              ImU32 color, const char* text, float tracking = 0.0f,
                              bool shadow = true) {
  font = pick_font(font);
  if (!text || !*text) return;
  const float alpha = (float)((color >> 24) & 0xFFu) / 255.0f;
  const ImU32 sh_soft = rgba(0, 3, 8, 0.36f * alpha);
  const ImU32 sh_core = rgba(0, 3, 8, 0.70f * alpha);
  const float off_y = std::max(1.0f, size * 0.045f);

  if (std::fabs(tracking) <= 0.01f) {
    if (shadow) {
      dl->AddText(font, size, ImVec2(pos.x, pos.y + off_y * 1.45f), sh_soft, text);
      dl->AddText(font, size, ImVec2(pos.x + 0.6f, pos.y + off_y), sh_core, text);
    }
    dl->AddText(font, size, pos, color, text);
    return;
  }
  float x = pos.x;
  for (const char* p = text; *p; ) {
    const int len = utf8_char_len(p);
    if (shadow) {
      dl->AddText(font, size, ImVec2(x, pos.y + off_y * 1.45f), sh_soft, p, p + len);
      dl->AddText(font, size, ImVec2(x + 0.6f, pos.y + off_y), sh_core, p, p + len);
    }
    dl->AddText(font, size, ImVec2(x, pos.y), color, p, p + len);
    x += font->CalcTextSizeA(size, FLT_MAX, 0.0f, p, p + len).x + tracking;
    p += len;
  }
}

// Crisp dark-ink outlined text for CSS floating hero names & match GO! callouts
// (remains 100% readable over white costumes or bright Dream Land / Yoshi's Story skies).
inline void draw_text_outlined(ImDrawList* dl, ImFont* font, float size, ImVec2 pos,
                               ImU32 fill_col, ImU32 outline_col, const char* text,
                               float tracking = 0.0f, float outline_px = 1.8f) {
  font = pick_font(font);
  if (!text || !*text) return;
  const float r = std::max(1.0f, outline_px);
  const float d = r * 0.7071f;
  static const float kDx[8] = { -1, 1, 0, 0, -1, 1, -1, 1 };
  static const float kDy[8] = { 0, 0, -1, 1, -1, -1, 1, 1 };

  auto emit_pass = [&](float ox, float oy, ImU32 col) {
    if (std::fabs(tracking) <= 0.01f) {
      dl->AddText(font, size, ImVec2(pos.x + ox, pos.y + oy), col, text);
      return;
    }
    float x = pos.x + ox;
    for (const char* p = text; *p; ) {
      const int len = utf8_char_len(p);
      dl->AddText(font, size, ImVec2(x, pos.y + oy), col, p, p + len);
      x += font->CalcTextSizeA(size, FLT_MAX, 0.0f, p, p + len).x + tracking;
      p += len;
    }
  };

  // Soft outer drop shadow beneath outline
  const float alpha = (float)((fill_col >> 24) & 0xFFu) / 255.0f;
  emit_pass(0.0f, r * 1.45f, rgba(0, 3, 8, 0.42f * alpha));
  for (int i = 0; i < 8; ++i) {
    const float sc = (i < 4) ? r : d;
    emit_pass(kDx[i] * sc, kDy[i] * sc, outline_col);
  }
  emit_pass(0.0f, 0.0f, fill_col);
}

// Fixed-width tabular digit advance so match timer & damage counters NEVER jitter horizontally.
inline float tabular_digit_width(ImFont* font, float size) {
  font = pick_font(font);
  float max_w = 0.0f;
  for (char c = '0'; c <= '9'; ++c) {
    char s[2] = {c, 0};
    const float w = font->CalcTextSizeA(size, FLT_MAX, 0.0f, s, s + 1).x;
    if (w > max_w) max_w = w;
  }
  return max_w;
}

inline float measure_tabular(ImFont* font, float size, const char* text, float tracking = 0.0f) {
  font = pick_font(font);
  if (!text || !*text) return 0.0f;
  const float dw = tabular_digit_width(font, size);
  float total = 0.0f;
  for (const char* p = text; *p; ) {
    const int len = utf8_char_len(p);
    if (len == 1 && *p >= '0' && *p <= '9') {
      total += dw;
    } else {
      total += font->CalcTextSizeA(size, FLT_MAX, 0.0f, p, p + len).x;
    }
    p += len;
    if (*p) total += tracking;
  }
  return total;
}

inline float draw_text_tabular(ImDrawList* dl, ImFont* font, float size, ImVec2 pos,
                               ImU32 color, const char* text, float tracking = 0.0f,
                               bool shadow = true) {
  font = pick_font(font);
  if (!text || !*text) return 0.0f;
  const float dw = tabular_digit_width(font, size);
  const float alpha = (float)((color >> 24) & 0xFFu) / 255.0f;
  const ImU32 sh_soft = rgba(0, 3, 8, 0.40f * alpha);
  const ImU32 sh_core = rgba(0, 3, 8, 0.76f * alpha);
  const float off_y = std::max(1.0f, size * 0.045f);
  float x = pos.x;
  for (const char* p = text; *p; ) {
    const int len = utf8_char_len(p);
    const bool is_dig = (len == 1 && *p >= '0' && *p <= '9');
    const float gw = font->CalcTextSizeA(size, FLT_MAX, 0.0f, p, p + len).x;
    const float cell_w = is_dig ? dw : gw;
    const float gx = x + (cell_w - gw) * 0.5f;
    if (shadow) {
      dl->AddText(font, size, ImVec2(gx, pos.y + off_y * 1.45f), sh_soft, p, p + len);
      dl->AddText(font, size, ImVec2(gx + 0.8f, pos.y + off_y), sh_core, p, p + len);
    }
    dl->AddText(font, size, ImVec2(gx, pos.y), color, p, p + len);
    x += cell_w;
    p += len;
    if (*p) x += tracking;
  }
  return x - pos.x;
}

// Dave's signature vertical odometer digit roll (26_reel_hud_p2_roll_macro.png).
// Clips each changed digit to the vertical digit box and rolls old -> new upward over roll_progress [0..1].
// Returns total drawn width so '%' aligns directly to the right edge.
inline float draw_odometer_digits(ImDrawList* dl, ImFont* font, float size, ImVec2 pos,
                                  ImU32 color, int old_val, int new_val, float roll_progress,
                                  float tracking = 0.0f, bool shadow = true) {
  font = pick_font(font);
  old_val = std::clamp(old_val, 0, 999);
  new_val = std::clamp(new_val, 0, 999);
  char new_s[8], old_s[8];
  std::snprintf(new_s, sizeof new_s, "%d", new_val);
  std::snprintf(old_s, sizeof old_s, "%d", old_val);
  const int new_len = (int)std::strlen(new_s);
  const int old_len = (int)std::strlen(old_s);
  const float p = ease_out_cubic(std::clamp(roll_progress, 0.0f, 1.0f));
  if (old_val == new_val || p >= 0.999f) {
    return draw_text_tabular(dl, font, size, pos, color, new_s, tracking, shadow);
  }

  const float dw = tabular_digit_width(font, size);
  const float alpha = (float)((color >> 24) & 0xFFu) / 255.0f;
  const float off_y = std::max(1.0f, size * 0.045f);
  const float scroll_h = size * 0.72f;
  const float dir = (new_val >= old_val) ? 1.0f : -1.0f;

  // Clip vertically to the digit line so exiting/entering digits roll cleanly inside the slot
  dl->PushClipRect(ImVec2(pos.x - size * 0.25f, pos.y - size * 0.10f),
                   ImVec2(pos.x + (float)new_len * (dw + std::max(0.0f, tracking)) + size * 0.5f,
                          pos.y + size * 1.08f),
                   true);

  float x = pos.x;
  for (int i = 0; i < new_len; ++i) {
    const char nc = new_s[i];
    // Right-align old digits to compare ones/tens/hundreds accurately
    const int oi = old_len - (new_len - i);
    const char oc = (oi >= 0 && oi < old_len) ? old_s[oi] : '\0';

    auto draw_single = [&](char ch, float y_offset, float ch_alpha) {
      if (!ch || ch_alpha <= 0.01f) return;
      char buf[2] = {ch, 0};
      const float gw = font->CalcTextSizeA(size, FLT_MAX, 0.0f, buf, buf + 1).x;
      const float gx = x + (dw - gw) * 0.5f;
      const float gy = pos.y + y_offset;
      if (shadow) {
        dl->AddText(font, size, ImVec2(gx + 0.8f, gy + off_y), rgba(0, 3, 8, 0.72f * ch_alpha), buf, buf + 1);
      }
      dl->AddText(font, size, ImVec2(gx, gy), with_alpha(color, ch_alpha), buf, buf + 1);
    };

    if (oc == nc) {
      draw_single(nc, 0.0f, alpha);
    } else {
      // Old digit slides out opposite direction, new digit slides smoothly into place
      if (oc != '\0') draw_single(oc, -dir * p * scroll_h, alpha * (1.0f - p));
      draw_single(nc, dir * (1.0f - p) * scroll_h, alpha * (0.25f + 0.75f * p));
    }
    x += dw;
    if (i + 1 < new_len) x += tracking;
  }

  dl->PopClipRect();
  return x - pos.x;
}

// ---- Architectural Hairlines, Carets, Glass Panels & Legibility Feathers ----
inline void draw_hairline(ImDrawList* dl, ImVec2 a, ImVec2 b, float alpha = 0.86f, float thickness = 1.3f) {
  dl->AddLine(a, b, hairline_strong(alpha), std::max(1.0f, thickness));
}

// Tiny white upward caret seated on the CSS top hairline under SINGLES / DOUBLES (21_reel_css_header_melee.png).
inline void draw_caret_up(ImDrawList* dl, ImVec2 base_center, float width, float height, ImU32 col) {
  dl->AddTriangleFilled(ImVec2(base_center.x - width * 0.5f, base_center.y),
                        ImVec2(base_center.x + width * 0.5f, base_center.y),
                        ImVec2(base_center.x, base_center.y - height),
                        col);
}

// Crisp white menu selection triangle cursor (`▸`).
inline void draw_cursor_tri(ImDrawList* dl, ImVec2 left_mid, float size, ImU32 col) {
  const float half_h = size * 0.52f;
  dl->AddTriangleFilled(ImVec2(left_mid.x, left_mid.y - half_h),
                        ImVec2(left_mid.x, left_mid.y + half_h),
                        ImVec2(left_mid.x + size * 0.85f, left_mid.y),
                        col);
}

// Smoked-glass architectural surface with subtle specular top highlight and 1px rim (design_spec.md 6.2).
inline void draw_glass_panel(ImDrawList* dl, ImVec2 p0, ImVec2 p1, float rounding = 3.0f,
                             float fill_alpha = 0.78f, ImU32 top_accent = 0, float top_accent_h = 0.0f) {
  const float alpha = std::clamp(fill_alpha, 0.0f, 1.0f);
  // Soft ambient drop shadow
  dl->AddRectFilled(ImVec2(p0.x + 2.0f, p0.y + 4.0f), ImVec2(p1.x + 2.0f, p1.y + 6.0f),
                    rgba(0, 3, 8, 0.36f * alpha), rounding + 2.0f);
  // Deep smoked obsidian glass base
  dl->AddRectFilled(p0, p1, glass_card(alpha), rounding);
  // Subtle top vertical glass sheen
  const float sheen_h = std::min(56.0f, (p1.y - p0.y) * 0.35f);
  dl->AddRectFilledMultiColor(p0, ImVec2(p1.x, p0.y + sheen_h),
                              rgba(255, 255, 255, 0.055f * alpha), rgba(255, 255, 255, 0.045f * alpha),
                              rgba(255, 255, 255, 0.0f), rgba(255, 255, 255, 0.0f));
  // Crisp 1px outer specular rim + brighter top edge highlight
  dl->AddRect(p0, p1, glass_edge(0.18f * alpha), rounding, 0, 1.0f);
  dl->AddLine(ImVec2(p0.x + rounding, p0.y + 0.5f), ImVec2(p1.x - rounding, p0.y + 0.5f),
              rgba(255, 255, 255, 0.24f * alpha), 1.0f);
  if (top_accent != 0 && top_accent_h > 0.5f) {
    dl->AddRectFilled(p0, ImVec2(p1.x, p0.y + top_accent_h), top_accent, rounding, ImDrawFlags_RoundCornersTop);
  }
}

// Smooth zero-banding GPU vertex-alpha radial glow (center fan + concentric triangle strips).
// RGB comes from col_rgb; alpha decays smoothly via Gaussian (1-t)^2 * exp(-2.2*t^2) to exact 0 at t=1.
// Safe across D3D12, D3D11, Vulkan, OpenGL3, and headless software rasterizer.
inline void draw_radial_glow(ImDrawList* dl, ImVec2 center, float rx, float ry,
                             ImU32 col_rgb, float peak_alpha,
                             int segments = 48, int rings = 10) {
  if (!dl || rx <= 0.5f || ry <= 0.5f || peak_alpha <= 0.002f) return;
  segments = std::clamp(segments, 12, 96);
  rings = std::clamp(rings, 2, 24);
  const float pk = std::clamp(peak_alpha, 0.0f, 1.0f);
  const int r_ch = (int)((col_rgb >> 0) & 0xFFu);
  const int g_ch = (int)((col_rgb >> 8) & 0xFFu);
  const int b_ch = (int)((col_rgb >> 16) & 0xFFu);
  const ImVec2 uv = ImGui::GetFontTexUvWhitePixel();

  float cos_a[96], sin_a[96];
  const float step = 6.28318530718f / (float)segments;
  for (int s = 0; s < segments; ++s) {
    const float ang = (float)s * step;
    cos_a[s] = std::cos(ang);
    sin_a[s] = std::sin(ang);
  }

  const int vtx_count = 1 + rings * segments;
  const int idx_count = segments * 3 + (rings - 1) * segments * 6;
  dl->PrimReserve(idx_count, vtx_count);
  const ImDrawIdx base_vtx = (ImDrawIdx)dl->_VtxCurrentIdx;

  // Center vertex at full peak alpha
  dl->PrimWriteVtx(center, uv, rgba(r_ch, g_ch, b_ch, pk));

  // Concentric rings smoothly decaying to exact zero at outer boundary (t = 1.0)
  for (int ri = 0; ri < rings; ++ri) {
    const float t = (float)(ri + 1) / (float)rings;
    const float falloff = (ri == rings - 1)
                              ? 0.0f
                              : ((1.0f - t) * (1.0f - t) * std::exp(-2.2f * t * t));
    const ImU32 ring_col = rgba(r_ch, g_ch, b_ch, pk * falloff);
    const float rad_x = rx * t;
    const float rad_y = ry * t;
    for (int s = 0; s < segments; ++s) {
      dl->PrimWriteVtx(ImVec2(center.x + cos_a[s] * rad_x, center.y + sin_a[s] * rad_y), uv, ring_col);
    }
  }

  // Center fan (center -> ring 0)
  const ImDrawIdx r0 = (ImDrawIdx)(base_vtx + 1);
  for (int s = 0; s < segments; ++s) {
    const int sn = (s + 1 == segments) ? 0 : (s + 1);
    dl->PrimWriteIdx(base_vtx);
    dl->PrimWriteIdx((ImDrawIdx)(r0 + s));
    dl->PrimWriteIdx((ImDrawIdx)(r0 + sn));
  }

  // Concentric quad bands (ring ri-1 -> ring ri)
  for (int ri = 1; ri < rings; ++ri) {
    const ImDrawIdx inner = (ImDrawIdx)(base_vtx + 1 + (ri - 1) * segments);
    const ImDrawIdx outer = (ImDrawIdx)(base_vtx + 1 + ri * segments);
    for (int s = 0; s < segments; ++s) {
      const int sn = (s + 1 == segments) ? 0 : (s + 1);
      dl->PrimWriteIdx((ImDrawIdx)(inner + s));
      dl->PrimWriteIdx((ImDrawIdx)(outer + s));
      dl->PrimWriteIdx((ImDrawIdx)(outer + sn));
      dl->PrimWriteIdx((ImDrawIdx)(inner + s));
      dl->PrimWriteIdx((ImDrawIdx)(outer + sn));
      dl->PrimWriteIdx((ImDrawIdx)(inner + sn));
    }
  }
}

// Invisible-edge soft radial dark feather behind boxless HUD timer/damage numbers (design_spec.md 6.5).
inline void draw_soft_feather(ImDrawList* dl, ImVec2 center, float rx, float ry, float max_alpha = 0.30f) {
  draw_radial_glow(dl, center, rx, ry, rgba(3, 6, 12, 1.0f), max_alpha, 40, 8);
}

// Soft vertex-colored volumetric diagonal light shaft (zero hard edges).
inline void draw_volumetric_shaft(ImDrawList* dl, ImVec2 top_c, ImVec2 bot_c,
                                  float half_w_top, float half_w_bot,
                                  ImU32 col_rgb, float peak_alpha) {
  if (!dl || peak_alpha <= 0.002f) return;
  const int r_ch = (int)((col_rgb >> 0) & 0xFFu);
  const int g_ch = (int)((col_rgb >> 8) & 0xFFu);
  const int b_ch = (int)((col_rgb >> 16) & 0xFFu);
  const ImVec2 uv = ImGui::GetFontTexUvWhitePixel();
  const ImU32 c_zero = rgba(r_ch, g_ch, b_ch, 0.0f);
  const ImU32 c_top = rgba(r_ch, g_ch, b_ch, peak_alpha * 0.85f);
  const ImU32 c_mid = rgba(r_ch, g_ch, b_ch, peak_alpha);
  const ImVec2 mid_c((top_c.x + bot_c.x) * 0.5f, (top_c.y + bot_c.y) * 0.5f);
  const float half_w_mid = (half_w_top + half_w_bot) * 0.5f;

  // 3x3 vertex grid (left-zero, center-peak, right-zero) x (top, mid, bottom-zero) = 9 vtx, 8 tris
  dl->PrimReserve(24, 9);
  const ImDrawIdx b = (ImDrawIdx)dl->_VtxCurrentIdx;
  dl->PrimWriteVtx(ImVec2(top_c.x - half_w_top, top_c.y), uv, c_zero);
  dl->PrimWriteVtx(top_c,                                 uv, c_top);
  dl->PrimWriteVtx(ImVec2(top_c.x + half_w_top, top_c.y), uv, c_zero);
  dl->PrimWriteVtx(ImVec2(mid_c.x - half_w_mid, mid_c.y), uv, c_zero);
  dl->PrimWriteVtx(mid_c,                                 uv, c_mid);
  dl->PrimWriteVtx(ImVec2(mid_c.x + half_w_mid, mid_c.y), uv, c_zero);
  dl->PrimWriteVtx(ImVec2(bot_c.x - half_w_bot, bot_c.y), uv, c_zero);
  dl->PrimWriteVtx(bot_c,                                 uv, c_zero);
  dl->PrimWriteVtx(ImVec2(bot_c.x + half_w_bot, bot_c.y), uv, c_zero);

  auto quad = [&](int i0, int i1, int i2, int i3) {
    dl->PrimWriteIdx((ImDrawIdx)(b + i0));
    dl->PrimWriteIdx((ImDrawIdx)(b + i1));
    dl->PrimWriteIdx((ImDrawIdx)(b + i2));
    dl->PrimWriteIdx((ImDrawIdx)(b + i0));
    dl->PrimWriteIdx((ImDrawIdx)(b + i2));
    dl->PrimWriteIdx((ImDrawIdx)(b + i3));
  };
  quad(0, 1, 4, 3);
  quad(1, 2, 5, 4);
  quad(3, 4, 7, 6);
  quad(4, 5, 8, 7);
}

// ---- Living Procedural Atmospheric Backdrop (design_spec.md Sections 4.2 & 6.1) ----
enum class BackdropMood {
  CosmicMain = 0,  // deep cosmos slate + indigo/violet nebula bloom + floating stage shards
  StageMistVs = 1, // atmospheric emerald-amber stage mist + Battlefield silhouette for VS
  OnlineCyan = 2,  // cool electric cyan-navy + perspective netplay horizon grid for Online
  CssNeutral = 3,  // deep abyssal teal + smooth reactive fighter hue aura
  SssNeutral = 4   // obsidian floor ready for full-bleed stage overlay
};

inline void draw_living_backdrop(ImDrawList* dl, ImVec2 p0, ImVec2 p1, float t,
                                 BackdropMood mood = BackdropMood::CosmicMain,
                                 ImU32 custom_aura_rgb = 0, float custom_aura_strength = 0.0f) {
  const float w = p1.x - p0.x, h = p1.y - p0.y;
  const float scale_u = h / 1080.0f;
  ImU32 tl = cosmos_slate(1.0f);
  ImU32 tr = rgba(18, 28, 48, 1.0f);
  ImU32 bl = obsidian_void(1.0f);
  ImU32 br = rgba(14, 22, 38, 1.0f);
  ImU32 n1_rgb = rgba(48, 76, 148, 1.0f);
  ImU32 n2_rgb = rgba(34, 46, 98, 1.0f);
  float n1_a = 0.22f, n2_a = 0.14f;

  switch (mood) {
    case BackdropMood::CosmicMain:
      tl = rgba(8, 12, 23, 1.0f);
      tr = rgba(24, 24, 54, 1.0f);
      bl = obsidian_void(1.0f);
      br = rgba(15, 20, 40, 1.0f);
      n1_rgb = rgba(84, 96, 196, 1.0f);
      n2_rgb = rgba(112, 58, 168, 1.0f);
      n1_a = 0.26f; n2_a = 0.18f;
      break;
    case BackdropMood::StageMistVs:
      tl = rgba(7, 15, 23, 1.0f);
      tr = rgba(18, 36, 44, 1.0f);
      bl = obsidian_void(1.0f);
      br = rgba(20, 22, 32, 1.0f);
      n1_rgb = rgba(52, 146, 128, 1.0f);
      n2_rgb = rgba(186, 114, 56, 1.0f);
      n1_a = 0.22f; n2_a = 0.16f;
      break;
    case BackdropMood::OnlineCyan:
      tl = rgba(5, 13, 24, 1.0f);
      tr = rgba(12, 38, 62, 1.0f);
      bl = obsidian_void(1.0f);
      br = rgba(9, 24, 44, 1.0f);
      n1_rgb = rgba(34, 174, 208, 1.0f);
      n2_rgb = rgba(42, 96, 188, 1.0f);
      n1_a = 0.24f; n2_a = 0.17f;
      break;
    case BackdropMood::CssNeutral:
      tl = rgba(7, 13, 22, 1.0f);
      tr = abyssal_teal(1.0f);
      bl = obsidian_void(1.0f);
      br = rgba(11, 21, 35, 1.0f);
      n1_rgb = rgba(36, 108, 152, 1.0f);
      n2_rgb = rgba(28, 62, 106, 1.0f);
      n1_a = 0.20f; n2_a = 0.14f;
      break;
    case BackdropMood::SssNeutral:
      tl = obsidian_void(1.0f);
      tr = cosmos_slate(1.0f);
      bl = obsidian_void(1.0f);
      br = rgba(9, 14, 24, 1.0f);
      n1_rgb = rgba(42, 78, 128, 1.0f);
      n2_rgb = rgba(24, 48, 84, 1.0f);
      n1_a = 0.16f; n2_a = 0.11f;
      break;
  }

  dl->AddRectFilledMultiColor(p0, p1, tl, tr, br, bl);

  // Smooth zero-banding GPU vertex-alpha nebula lobes (replaces concentric stepped circles)
  const ImVec2 c1(p0.x + w * (0.67f + 0.024f * std::sin(t * 0.22f)),
                  p0.y + h * (0.37f + 0.018f * std::cos(t * 0.17f)));
  draw_radial_glow(dl, c1, w * 0.56f, h * 0.72f, n1_rgb, n1_a, 48, 10);

  const ImVec2 c2(p0.x + w * (0.48f - 0.018f * std::cos(t * 0.19f)),
                  p0.y + h * (0.68f + 0.014f * std::sin(t * 0.21f)));
  draw_radial_glow(dl, c2, w * 0.44f, h * 0.54f, n2_rgb, n2_a, 44, 10);

  // Optional reactive fighter/stage hue bloom (smoothly shifts backdrop mood!)
  if (custom_aura_rgb != 0 && custom_aura_strength > 0.01f) {
    const ImVec2 ca(p0.x + w * 0.50f, p0.y + h * 0.42f);
    draw_radial_glow(dl, ca, w * 0.54f, h * 0.50f, custom_aura_rgb,
                     0.24f * std::clamp(custom_aura_strength, 0.0f, 1.0f), 48, 10);
  }

  // Subtle volumetric diagonal light shafts across the upper-right negative space
  if (mood == BackdropMood::CosmicMain || mood == BackdropMood::StageMistVs ||
      mood == BackdropMood::OnlineCyan || mood == BackdropMood::CssNeutral) {
    const float drift = std::sin(t * 0.18f) * w * 0.015f;
    const ImU32 shaft_col = (mood == BackdropMood::StageMistVs) ? rgba(210, 232, 224, 1.0f)
                          : (mood == BackdropMood::OnlineCyan)  ? rgba(132, 224, 250, 1.0f)
                                                                : rgba(176, 198, 248, 1.0f);
    const float shaft_a = (mood == BackdropMood::CssNeutral) ? 0.032f : 0.052f;
    draw_volumetric_shaft(dl,
                          ImVec2(p0.x + w * 0.74f + drift, p0.y - h * 0.04f),
                          ImVec2(p0.x + w * 0.46f + drift, p0.y + h * 0.90f),
                          w * 0.14f, w * 0.22f, shaft_col, shaft_a);
    draw_volumetric_shaft(dl,
                          ImVec2(p0.x + w * 0.92f - drift * 0.6f, p0.y - h * 0.02f),
                          ImVec2(p0.x + w * 0.68f - drift * 0.6f, p0.y + h * 0.86f),
                          w * 0.09f, w * 0.15f, shaft_col, shaft_a * 0.70f);
  }

  // Subtle clean-room architectural silhouettes in the upper-right open canvas (alpha <= 0.13)
  if (mood == BackdropMood::CosmicMain) {
    const float bob1 = std::sin(t * 0.32f) * 4.0f * scale_u;
    const float bob2 = std::cos(t * 0.27f + 1.4f) * 3.0f * scale_u;
    const float bob3 = std::sin(t * 0.24f + 2.8f) * 2.5f * scale_u;
    const ImU32 rock_dark = rgba(4, 7, 15, 0.62f);
    const ImU32 rock_mid  = rgba(10, 16, 30, 0.48f);
    const ImU32 rim_hi    = rgba(186, 206, 250, 0.13f);
    const ImU32 rim_soft  = rgba(154, 178, 232, 0.08f);

    // Upper-right high floating island slab
    {
      const ImVec2 poly[5] = {
        ImVec2(p0.x + w * 0.62f, p0.y + h * 0.175f + bob2),
        ImVec2(p0.x + w * 0.85f, p0.y + h * 0.115f + bob2),
        ImVec2(p0.x + w * 0.89f, p0.y + h * 0.155f + bob2),
        ImVec2(p0.x + w * 0.77f, p0.y + h * 0.215f + bob2),
        ImVec2(p0.x + w * 0.65f, p0.y + h * 0.205f + bob2)
      };
      dl->AddConvexPolyFilled(poly, 5, rock_dark);
      dl->AddLine(poly[0], poly[1], rim_hi, std::max(1.0f, 1.4f * scale_u));
      dl->AddLine(poly[1], poly[2], rim_soft, std::max(1.0f, 1.1f * scale_u));
    }
    // Mid-center angled floating platform shard
    {
      const ImVec2 poly[5] = {
        ImVec2(p0.x + w * 0.42f, p0.y + h * 0.355f + bob3),
        ImVec2(p0.x + w * 0.59f, p0.y + h * 0.415f + bob3),
        ImVec2(p0.x + w * 0.64f, p0.y + h * 0.465f + bob3),
        ImVec2(p0.x + w * 0.53f, p0.y + h * 0.468f + bob3),
        ImVec2(p0.x + w * 0.44f, p0.y + h * 0.405f + bob3)
      };
      dl->AddConvexPolyFilled(poly, 5, rock_mid);
      dl->AddLine(poly[0], poly[1], rim_soft, std::max(1.0f, 1.2f * scale_u));
      dl->AddLine(poly[1], poly[2], rim_hi, std::max(1.0f, 1.2f * scale_u));
    }
    // Main hero floating dark monolithic platform in right-center (echoing Dave's 03_main_menu_full.png)
    {
      const ImVec2 deck[5] = {
        ImVec2(p0.x + w * 0.58f, p0.y + h * 0.525f + bob1),
        ImVec2(p0.x + w * 0.76f, p0.y + h * 0.565f + bob1),
        ImVec2(p0.x + w * 0.85f, p0.y + h * 0.665f + bob1),
        ImVec2(p0.x + w * 0.66f, p0.y + h * 0.715f + bob1),
        ImVec2(p0.x + w * 0.54f, p0.y + h * 0.610f + bob1)
      };
      dl->AddConvexPolyFilled(deck, 5, rock_dark);
      // Crisp luminous bevel edge along upper-right crest
      dl->AddLine(deck[0], deck[1], rim_hi, std::max(1.0f, 1.6f * scale_u));
      dl->AddLine(deck[1], deck[2], rim_soft, std::max(1.0f, 1.2f * scale_u));
      // Subtle geometric deck facet stripe
      dl->AddLine(ImVec2(p0.x + w * 0.60f, p0.y + h * 0.562f + bob1),
                  ImVec2(p0.x + w * 0.75f, p0.y + h * 0.600f + bob1),
                  rgba(164, 190, 240, 0.09f), std::max(1.0f, 1.1f * scale_u));
    }
    // Distant right horizon slab
    {
      const ImVec2 poly[4] = {
        ImVec2(p0.x + w * 0.76f, p0.y + h * 0.395f + bob2 * 0.7f),
        ImVec2(p0.x + w * 0.96f, p0.y + h * 0.382f + bob2 * 0.7f),
        ImVec2(p0.x + w * 0.94f, p0.y + h * 0.448f + bob2 * 0.7f),
        ImVec2(p0.x + w * 0.78f, p0.y + h * 0.445f + bob2 * 0.7f)
      };
      dl->AddConvexPolyFilled(poly, 4, rock_mid);
      dl->AddLine(poly[0], poly[1], rim_soft, std::max(1.0f, 1.2f * scale_u));
    }
    // 10 restrained drifting angular debris shards orbiting around the floating stage
    static constexpr float kShards[10][4] = {
      {0.51f, 0.72f, 14.0f, 0.4f}, {0.55f, 0.76f, 10.0f, 1.1f}, {0.61f, 0.79f, 12.0f, 2.0f},
      {0.48f, 0.66f,  9.0f, 2.7f}, {0.72f, 0.48f, 11.0f, 0.8f}, {0.82f, 0.53f,  8.0f, 1.9f},
      {0.69f, 0.27f,  9.0f, 3.3f}, {0.57f, 0.31f,  7.0f, 4.1f}, {0.88f, 0.61f, 10.0f, 2.4f},
      {0.46f, 0.78f,  8.0f, 5.0f}
    };
    for (int i = 0; i < 10; ++i) {
      const float sx = p0.x + w * kShards[i][0];
      const float sy = p0.y + h * kShards[i][1] + std::sin(t * 0.45f + kShards[i][3]) * 3.5f * scale_u;
      const float sr = kShards[i][2] * scale_u;
      const ImVec2 tri[3] = {
        ImVec2(sx - sr, sy + sr * 0.35f),
        ImVec2(sx + sr * 0.65f, sy - sr * 0.45f),
        ImVec2(sx + sr * 0.95f, sy + sr * 0.55f)
      };
      dl->AddTriangleFilled(tri[0], tri[1], tri[2], rgba(5, 8, 16, 0.54f));
      dl->AddLine(tri[0], tri[1], rgba(178, 202, 246, 0.09f), 1.0f);
    }
  } else if (mood == BackdropMood::StageMistVs) {
    // Minimalist Battlefield stage + 3 floating platforms silhouette in upper-right open space
    const float scx = p0.x + w * 0.69f;
    const float deck_y = p0.y + h * 0.61f;
    const float deck_w = w * 0.36f;
    const ImU32 sil_body = rgba(5, 10, 16, 0.54f);
    const ImU32 sil_rim = rgba(168, 224, 210, 0.12f);
    const ImVec2 base[4] = {
      ImVec2(scx - deck_w * 0.50f, deck_y),
      ImVec2(scx + deck_w * 0.50f, deck_y),
      ImVec2(scx + deck_w * 0.28f, deck_y + h * 0.19f),
      ImVec2(scx - deck_w * 0.28f, deck_y + h * 0.19f)
    };
    dl->AddConvexPolyFilled(base, 4, sil_body);
    dl->AddLine(base[0], base[1], sil_rim, std::max(1.0f, 1.8f * scale_u));
    const float pw = deck_w * 0.28f;
    const float ph = 4.5f * scale_u;
    auto plat = [&](float px, float py) {
      dl->AddRectFilled(ImVec2(px - pw * 0.5f, py), ImVec2(px + pw * 0.5f, py + ph), sil_body, 1.5f * scale_u);
      dl->AddLine(ImVec2(px - pw * 0.5f, py), ImVec2(px + pw * 0.5f, py), sil_rim, std::max(1.0f, 1.3f * scale_u));
    };
    plat(scx - deck_w * 0.31f, deck_y - h * 0.135f);
    plat(scx + deck_w * 0.31f, deck_y - h * 0.135f);
    plat(scx,                  deck_y - h * 0.265f);
  } else if (mood == BackdropMood::OnlineCyan) {
    // Subtle perspective netplay horizon grid + telemetry nodes in upper-right open canvas
    const ImVec2 vp(p0.x + w * 0.72f, p0.y + h * 0.44f);
    const float grid_bot = p0.y + h * 0.89f;
    const ImU32 grid_col = rgba(108, 214, 246, 0.065f);
    for (int i = -4; i <= 4; ++i) {
      const float bx = vp.x + (float)i * w * 0.095f;
      dl->AddLine(ImVec2(vp.x + (float)i * w * 0.018f, vp.y + h * 0.04f),
                  ImVec2(bx, grid_bot), grid_col, 1.0f);
    }
    for (int r = 1; r <= 5; ++r) {
      const float frac = (float)(r * r) / 25.0f;
      const float gy = vp.y + h * 0.04f + frac * (grid_bot - (vp.y + h * 0.04f));
      const float span = w * (0.08f + 0.36f * frac);
      dl->AddLine(ImVec2(vp.x - span, gy), ImVec2(vp.x + span, gy),
                  rgba(108, 214, 246, 0.030f + 0.045f * frac), 1.0f);
    }
    // Quiet telemetry beacon diamonds
    static constexpr float kNodes[4][3] = {
      {0.62f, 0.30f, 5.5f}, {0.79f, 0.24f, 4.5f}, {0.85f, 0.38f, 5.0f}, {0.69f, 0.40f, 6.0f}
    };
    for (int i = 0; i < 4; ++i) {
      const ImVec2 np(p0.x + w * kNodes[i][0], p0.y + h * kNodes[i][1]);
      const float nr = kNodes[i][2] * scale_u;
      const float pulse = 0.55f + 0.45f * std::sin(t * 1.6f + (float)i * 1.5f);
      const ImVec2 dm[4] = { ImVec2(np.x, np.y - nr), ImVec2(np.x + nr, np.y),
                             ImVec2(np.x, np.y + nr), ImVec2(np.x - nr, np.y) };
      dl->AddPolyline(dm, 4, rgba(114, 226, 250, 0.13f * pulse), 1.2f, ImDrawFlags_Closed);
      if (i + 1 < 4) {
        dl->AddLine(np, ImVec2(p0.x + w * kNodes[i + 1][0], p0.y + h * kNodes[i + 1][1]),
                    rgba(114, 226, 250, 0.055f), 1.0f);
      }
    }
  }

  // Layered drifting starlight & bokeh dust motes (48 crisp varied multi-depth specks)
  for (int i = 0; i < 48; ++i) {
    const float seed = (float)i * 1.6180339f;
    const float depth = 0.45f + (float)(i % 4) * 0.25f;
    const float fx = std::fmod(seed * 3.71f + t * (0.0026f * depth), 1.0f);
    const float fy = std::fmod(seed * 7.13f - t * (0.0017f * depth) + 20.0f, 1.0f);
    const float px = p0.x + fx * w;
    const float py = p0.y + fy * h;
    const float rad = (0.85f + (float)(i % 3) * 0.65f) * scale_u * depth;
    const float pulse = 0.30f + 0.70f * (0.5f + 0.5f * std::sin(t * (0.9f + 0.25f * depth) + seed * 5.0f));
    const ImU32 mote_col = (i % 7 == 0 && custom_aura_rgb != 0 && custom_aura_strength > 0.1f)
                               ? with_alpha(custom_aura_rgb, 0.22f * pulse)
                               : rgba(214, 230, 254, (0.09f + 0.10f * depth) * pulse);
    if (i < 6) {
      draw_radial_glow(dl, ImVec2(px, py), rad * 4.5f, rad * 4.5f, mote_col, 0.16f * pulse, 16, 4);
    }
    dl->AddCircleFilled(ImVec2(px, py), rad, mote_col, 8);
  }

  // Lower-left legibility gradient scrim (guarantees crisp white menu text contrast)
  dl->AddRectFilledMultiColor(p0, ImVec2(p0.x + w * 0.52f, p1.y),
                              rgba(4, 7, 14, 0.38f), rgba(4, 7, 14, 0.0f),
                              rgba(4, 7, 14, 0.0f), rgba(4, 7, 14, 0.78f));
  // Bottom rail reading vignette
  dl->AddRectFilledMultiColor(ImVec2(p0.x, p1.y - h * 0.22f), p1,
                              rgba(4, 7, 14, 0.0f), rgba(4, 7, 14, 0.0f),
                              rgba(4, 7, 14, 0.74f), rgba(4, 7, 14, 0.74f));
}

// Compat wrapper for existing callers (menus.inl / settings previews)
inline void draw_atmospheric_backdrop(ImDrawList* dl, ImVec2 p0, ImVec2 p1, float t,
                                      ImU32 tint_top = 0, ImU32 tint_bot = 0) {
  (void)tint_top; (void)tint_bot;
  draw_living_backdrop(dl, p0, p1, t, BackdropMood::CosmicMain);
}

// ---- Outlined Vector GameCube Button Ring System (design_spec.md Section 3.4) ----
// Matches Dave Abarra's outlined rings (29_reel_pause_quit_chord.png, 03_main_menu_full.png):
//   - A: #19D3A2 mint-teal ring
//   - B: #E5253B crimson ring
//   - X/Y/L/R/Z: crisp white ring
//   - START: signature ~255-degree open C-arc with crisp white START breathing cleanly across the opening
enum class GcButton { A, B, X, Y, Z, L, R, Start };

inline float draw_gc_ring_1080(ImDrawList* dl, ImFont* font, ImVec2 left_center, float u1080,
                               GcButton btn, float alpha = 1.0f) {
  font = pick_font(font);
  const float r = 10.5f * u1080;
  const float stroke = std::max(1.2f, 1.8f * u1080);
  const ImU32 fill = rgba(6, 10, 18, 0.55f * alpha);

  if (btn == GcButton::Start) {
    // Signature ~255-degree open C-arc open on the right, with "START" extending cleanly out of the ring
    const ImVec2 center(left_center.x + r, left_center.y);
    const float kPi = 3.14159265f;
    const float gap_half = 0.92f; // ~52.7 deg half-gap => ~254.6 deg visible arc (matches 29_reel_pause_quit_chord.png)
    dl->AddCircleFilled(center, r, rgba(6, 10, 18, 0.42f * alpha), 24);
    dl->PathClear();
    dl->PathArcTo(center, r, gap_half, 2.0f * kPi - gap_half, 24);
    dl->PathStroke(gc_btn_neutral(0.92f * alpha), stroke, 0);

    const float lsz = 11.5f * u1080;
    const char* txt = "START";
    const float tw = measure_tracked(font, lsz, txt, 0.6f * u1080);
    const ImVec2 ts = font->CalcTextSizeA(lsz, FLT_MAX, 0.0f, txt);
    const float tx = center.x - r * 0.14f;
    draw_text_tracked(dl, font, lsz, ImVec2(tx, center.y - ts.y * 0.5f - 0.3f * u1080),
                      ink_primary(alpha), txt, 0.6f * u1080, true);
    return (tx - left_center.x) + tw;
  }

  ImU32 ring = gc_btn_neutral(0.88f * alpha);
  const char* letter = "A";
  switch (btn) {
    case GcButton::A: ring = gc_btn_a(0.96f * alpha); letter = "A"; break;
    case GcButton::B: ring = gc_btn_b(0.96f * alpha); letter = "B"; break;
    case GcButton::X: letter = "X"; break;
    case GcButton::Y: letter = "Y"; break;
    case GcButton::Z: letter = "Z"; break;
    case GcButton::L: letter = "L"; break;
    case GcButton::R: letter = "R"; break;
    case GcButton::Start: break;
  }

  const ImVec2 center(left_center.x + r, left_center.y);
  dl->AddCircleFilled(center, r, fill, 24);
  dl->AddCircle(center, r, ring, 24, stroke);

  const float lsz = 13.0f * u1080;
  const ImVec2 lsize = font->CalcTextSizeA(lsz, FLT_MAX, 0.0f, letter);
  dl->AddText(font, lsz, ImVec2(center.x - lsize.x * 0.5f, center.y - lsize.y * 0.5f - 0.3f * u1080),
              ink_primary(alpha), letter);
  return 2.0f * r;
}

inline float measure_gc_prompt_1080(ImFont* font, float u1080, GcButton btn, const char* label) {
  font = pick_font(font);
  const float r = 10.5f * u1080;
  float glyph_w = 2.0f * r;
  if (btn == GcButton::Start) {
    const float lsz = 11.5f * u1080;
    glyph_w = r * 0.86f + measure_tracked(font, lsz, "START", 0.6f * u1080);
  }
  if (label && *label) {
    const float tsz = 15.0f * u1080;
    return glyph_w + 8.0f * u1080 + measure_tracked(font, tsz, label, 0.3f * u1080) + 26.0f * u1080;
  }
  return glyph_w + 8.0f * u1080;
}

inline float draw_gc_prompt_1080(ImDrawList* dl, ImFont* font, ImVec2 left_center, float u1080,
                                 GcButton btn, const char* label, float alpha = 1.0f) {
  font = pick_font(font);
  const float glyph_w = draw_gc_ring_1080(dl, font, left_center, u1080, btn, alpha);
  if (label && *label) {
    const float tsz = 15.0f * u1080;
    const float tx = left_center.x + glyph_w + 8.0f * u1080;
    const ImVec2 tsize = font->CalcTextSizeA(tsz, FLT_MAX, 0.0f, label);
    draw_text_tracked(dl, font, tsz, ImVec2(tx, left_center.y - tsize.y * 0.5f),
                      ink_secondary(0.92f * alpha), label, 0.3f * u1080, true);
    return glyph_w + 8.0f * u1080 + measure_tracked(font, tsz, label, 0.3f * u1080) + 26.0f * u1080;
  }
  return glyph_w + 8.0f * u1080;
}

// Legacy 720p-scaled compat wrapper (pos is top-left of prompt row, u is H/720)
inline float draw_gc_prompt(ImDrawList* dl, ImFont* font, ImVec2 pos, float u,
                            GcButton btn, const char* label, float alpha = 1.0f) {
  const float u1080 = u * 1.35f;
  const float cy = pos.y + 10.5f * u1080;
  return draw_gc_prompt_1080(dl, font, ImVec2(pos.x, cy), u1080, btn, label, alpha);
}

// ---- Canonical Melee fighter metadata (indexed by External CharacterKind 0..25) ----
struct FighterInfo {
  const char* upper_name;
  const char* line1;
  const char* line2;
  const char* abbr;
  uint8_t r, g, b;   // signature atmospheric / emblem hue
  uint8_t css_icon;  // vanilla CSSIcon index (0..25)
};

inline const FighterInfo& fighter_info(int ckind) {
  static const FighterInfo kUnknown = {"RANDOM", "RANDOM", "", "?", 120, 134, 156, 25};
  // Indexed by Melee external CharacterKind (CKind_*: 0..25)
  static const FighterInfo kTable[26] = {
    {"CAPTAIN FALCON", "CAPTAIN",  "FALCON",   "CF", 198,  58,  64,  7}, // 0
    {"DONKEY KONG",    "DONKEY",   "KONG",     "DK", 168,  98,  48,  6}, // 1
    {"FOX",            "FOX",      "",         "FX",  74, 152, 224, 10}, // 2
    {"MR. GAME & WATCH","MR. GAME","& WATCH",  "GW", 104, 114, 132, 22}, // 3
    {"KIRBY",          "KIRBY",    "",         "KB", 236, 128, 172, 13}, // 4
    {"BOWSER",         "BOWSER",   "",         "BW",  96, 158,  74,  3}, // 5
    {"LINK",           "LINK",     "",         "LK",  62, 168,  96, 16}, // 6
    {"LUIGI",          "LUIGI",    "",         "LG",  54, 188,  88,  2}, // 7
    {"MARIO",          "MARIO",    "",         "MR", 224,  54,  62,  1}, // 8
    {"MARTH",          "MARTH",    "",         "MT",  64, 122, 226, 23}, // 9
    {"MEWTWO",         "MEWTWO",   "",         "M2", 158, 102, 220, 21}, // 10
    {"NESS",           "NESS",     "",         "NS", 220,  72,  84, 11}, // 11
    {"PEACH",          "PEACH",    "",         "PC", 238, 138, 190,  4}, // 12
    {"PIKACHU",        "PIKACHU",  "",         "PK", 244, 202,  48, 19}, // 13
    {"ICE CLIMBERS",   "ICE",      "CLIMBERS", "IC",  92, 184, 238, 12}, // 14
    {"JIGGLYPUFF",     "JIGGLY",   "PUFF",     "JP", 242, 156, 200, 20}, // 15
    {"SAMUS",          "SAMUS",    "",         "SM", 228, 108,  48, 14}, // 16
    {"YOSHI",          "YOSHI",    "",         "YS",  92, 198,  76,  5}, // 17
    {"ZELDA",          "ZELDA",    "",         "ZD", 186,  92, 204, 15}, // 18
    {"SHEIK",          "SHEIK",    "",         "SK",  92, 132, 224, 15}, // 19
    {"FALCO",          "FALCO",    "",         "FL",  72, 140, 228,  9}, // 20
    {"YOUNG LINK",     "YOUNG",    "LINK",     "YL",  82, 186,  98, 17}, // 21
    {"DR. MARIO",      "DR.",      "MARIO",    "DM", 188, 200, 216,  0}, // 22
    {"ROY",            "ROY",      "",         "RY", 224,  74,  52, 24}, // 23
    {"PICHU",          "PICHU",    "",         "PU", 246, 216,  86, 18}, // 24
    {"GANONDORF",      "GANON",    "DORF",     "GN", 142,  72, 160,  8}, // 25
  };
  if (ckind >= 0 && ckind < 26) return kTable[ckind];
  return kUnknown;
}

inline ImU32 fighter_aura_color(int ckind, float a = 1.0f) {
  const auto& fi = fighter_info(ckind);
  return rgba(fi.r, fi.g, fi.b, a);
}

// Default costume counts per Melee external CharacterKind (fallback when snapshot costume_count == 0).
inline int default_costume_count(int ckind) {
  static const uint8_t kCounts[26] = {
    6, 5, 4, 4, 6, 4, 5, 4, 5, 5,
    4, 4, 5, 4, 4, 5, 5, 6, 5, 5,
    4, 5, 5, 5, 4, 5
  };
  return (ckind >= 0 && ckind < 26) ? (int)kCounts[ckind] : 4;
}

// Subtle costume color swatches for CSS costume pips (0=neutral, 1=red, 2=blue, 3=green, 4=gold, 5=violet).
inline ImU32 fighter_costume_swatch(int ckind, int costume, float a = 0.85f) {
  if (costume == 0) return fighter_aura_color(ckind, a);
  static const uint8_t kSwatches[6][3] = {
    {220, 228, 240},
    {228,  72,  82},
    { 64, 152, 240},
    { 66, 202, 124},
    {242, 198,  68},
    {184, 118, 232}
  };
  const int idx = std::clamp(costume, 0, 5);
  return rgba(kSwatches[idx][0], kSwatches[idx][1], kSwatches[idx][2], a);
}

// Map vanilla CSSIcon index (0..25) to external CharacterKind (0..25, or -1 for Random)
inline int css_icon_to_ckind(int icon_idx) {
  static const int8_t map[26] = {
    22, 8, 7, 5, 12, 17, 1, 0, 25,
    20, 2, 11, 14, 4, 16, 18, 6, 21,
    24, 13, 15, 10, 3, 9, 23, -1
  };
  return (icon_idx >= 0 && icon_idx < 26) ? map[icon_idx] : -1;
}

// ---- Canonical Melee stage metadata (indexed by mnStageSel_803F06D0[0..29]) ----
struct StageInfo {
  const char* name;
  const char* short_name;
  uint8_t r1, g1, b1;
  uint8_t r2, g2, b2;
  uint8_t stkind;
};

inline const StageInfo& stage_info_by_icon(int icon_idx) {
  static const StageInfo kRandom = {"RANDOM STAGE", "RANDOM", 34, 44, 62, 14, 20, 32, 0};
  static const StageInfo kTable[30] = {
    {"PRINCESS PEACH'S CASTLE", "PEACH'S CASTLE",   78, 132, 198,  32,  58,  98, 0x04}, // 0
    {"RAINBOW CRUISE",          "RAINBOW CRUISE",  112, 152, 224,  48,  76, 136, 0x0B}, // 1
    {"KONGO JUNGLE",            "KONGO JUNGLE",     56, 138,  86,  24,  62,  42, 0x05}, // 2
    {"JUNGLE JAPES",            "JUNGLE JAPES",     48, 124,  78,  20,  54,  38, 0x0C}, // 3
    {"GREAT BAY",               "GREAT BAY",        46, 134, 186,  20,  58,  92, 0x0D}, // 4
    {"HYRULE TEMPLE",           "TEMPLE",          116, 142, 188,  44,  62,  86, 0x0E}, // 5
    {"YOSHI'S STORY",           "YOSHI'S STORY",   106, 178,  92,  44,  92,  52, 0x08}, // 6
    {"GREEN GREENS",            "GREEN GREENS",     72, 168,  96,  28,  76,  44, 0x10}, // 7
    {"FOUNTAIN OF DREAMS",      "FOUNTAIN",         86,  72, 178,  24,  28,  76, 0x02}, // 8
    {"YOSHI'S ISLAND",          "YOSHI'S ISLAND",   92, 164, 118,  38,  84,  58, 0x11}, // 9
    {"CORNERIA",                "CORNERIA",         66,  94, 148,  26,  38,  68, 0x07}, // 10
    {"VENOM",                   "VENOM",           148,  98,  58,  62,  38,  24, 0x16}, // 11
    {"BRINSTAR",                "BRINSTAR",        162,  76,  52,  66,  28,  22, 0x06}, // 12
    {"BRINSTAR DEPTHS",         "BRINSTAR DEPTHS", 128,  54,  68,  48,  22,  30, 0x0F}, // 13
    {"ONETT",                   "ONETT",            94, 128, 176,  38,  56,  86, 0x09}, // 14
    {"FOURSIDE",                "FOURSIDE",         52,  66, 124,  18,  24,  52, 0x12}, // 15
    {"MUTE CITY",               "MUTE CITY",        68,  84, 168,  28,  32,  76, 0x0A}, // 16
    {"BIG BLUE",                "BIG BLUE",         48, 118, 198,  18,  48,  96, 0x18}, // 17
    {"POKEMON STADIUM",         "POKEMON STADIUM",  82, 116, 152,  32,  48,  72, 0x03}, // 18
    {"POKE FLOATS",             "POKE FLOATS",     116, 144, 196,  48,  66, 108, 0x17}, // 19
    {"MUSHROOM KINGDOM",        "MUSHROOM K. I",    86, 148, 198,  38,  72, 108, 0x13}, // 20
    {"MUSHROOM KINGDOM II",     "MUSHROOM K. II",   98, 154, 174,  44,  74,  92, 0x14}, // 21
    {"ICICLE MOUNTAIN",         "ICICLE MTN",      106, 162, 208,  42,  76, 112, 0x19}, // 22
    {"FLAT ZONE",               "FLAT ZONE",       112, 124, 108,  48,  54,  46, 0x1B}, // 23
    {"BATTLEFIELD",             "BATTLEFIELD",      52,  72, 128,  16,  24,  48, 0x1F}, // 24
    {"FINAL DESTINATION",       "FINAL DEST.",     134,  42, 158,  26,  14,  54, 0x20}, // 25
    {"DREAM LAND N64",          "DREAM LAND",       84, 158, 124,  34,  78,  66, 0x1C}, // 26
    {"YOSHI'S ISLAND N64",      "YOSHI N64",        92, 166,  98,  36,  82,  48, 0x1D}, // 27
    {"KONGO JUNGLE N64",        "KONGO N64",        64, 132,  82,  26,  58,  38, 0x1E}, // 28
    {"RANDOM STAGE",            "RANDOM",           44,  58,  82,  16,  22,  34, 0x00}, // 29
  };
  if (icon_idx >= 0 && icon_idx < 30) return kTable[icon_idx];
  return kRandom;
}

// ---- Canonical Melee Menu Definitions (indexed by Melee MenuKind) ----
struct MenuDef {
  const char* heading;
  int count;
  const char* items[8];
  const char* descs[8];
};

inline const MenuDef* menu_def(int menu_kind, int online_page) {
  static const MenuDef kMain = {
    "MAIN MENU", 5,
    {"1-P MODE", "VS. MODE", "TROPHIES", "OPTIONS", "DATA"},
    {
      "Play Single-Player modes, Training, or Online Play.",
      "Battle locally in Melee, Tournament, or Special Melee.",
      "Browse your trophy collection and lottery.",
      "Adjust audio, screen, rumble, language, and PC Settings.",
      "View snapshots, archives, sound test, and VS. records."
    }
  };
  static const MenuDef k1P = {
    "1-P MODE", 5,
    {"REGULAR MATCH", "EVENT MATCH", "ONLINE PLAY", "STADIUM", "TRAINING"},
    {
      "Play Classic, Adventure, or All-Star single-player campaigns.",
      "Take on themed challenges and event battles.",
      "Play online with YouGame and Slippi rollback netplay.",
      "Compete in Target Test, Home-Run Contest, and Multi-Man Melee.",
      "Practice combos, movement, and setups freely."
    }
  };
  static const MenuDef kReg = {
    "REGULAR MATCH", 3,
    {"CLASSIC", "ADVENTURE", "ALL-STAR"},
    {
      "Fight through randomized stages and face Master Hand.",
      "Journey across themed Nintendo worlds.",
      "Battle every fighter in the roster on one life."
    }
  };
  static const MenuDef kVs = {
    "VS. MODE", 5,
    {"MELEE", "TOURNAMENT MELEE", "SPECIAL MELEE", "CUSTOM RULES", "NAME ENTRY"},
    {
      "Standard multiplayer Smash battle with custom rules.",
      "Bracket tournament play for up to 64 entrants.",
      "Play Camera, Stamina, Super Sudden Death, Giant, and more.",
      "Configure stock count, time limit, items, and stage select.",
      "Create and manage player name tags."
    }
  };
  // Matches live YouGame page (5 rows; overridden dynamically by snap.menu_row_labels when set)
  static const MenuDef kOnlineYouGame = {
    "ONLINE PLAY", 5,
    {"YOUGAME RANKED", "YOUGAME UNRANKED", "YOUGAME DOUBLES", "YOUGAME FRIENDS", "SQUAD STRIKE"},
    {
      "Competitive ranked sets with matchmaking rating (Left/Right toggles Doubles).",
      "Quick rollback matchmaking (Left/Right switches YouGame / Both / Slippi).",
      "2v2 doubles rollback netplay with YouGame matchmaking.",
      "Join or host a lobby with friends.",
      "4-fighter elimination sets against online opponents."
    }
  };
  static const MenuDef kOnlineSlippi = {
    "SLIPPI ONLINE", 4,
    {"SLIPPI DIRECT", "SLIPPI UNRANKED", "SLIPPI TEAMS", "SLIPPI PARTY"},
    {
      "Connect directly to a specific opponent by connect code.",
      "Play Slippi unranked rollback matches (Left/Right switches service).",
      "2v2 doubles rollback netplay on Slippi.",
      "Create or join a Slippi party lobby."
    }
  };
  static const MenuDef kStadium = {
    "STADIUM", 3,
    {"TARGET TEST", "HOME-RUN CONTEST", "MULTI-MAN MELEE"},
    {
      "Break all 10 targets as fast as possible.",
      "Launch the Sandbag as far as you can in 10 seconds.",
      "Survive waves of Wire Frames in Endless, 100-Man, or Cruel Melee."
    }
  };
  static const MenuDef kSpecial = {
    "SPECIAL MELEE", 8,
    {"CAMERA MODE", "STAMINA MODE", "SUPER SUDDEN DEATH", "GIANT MELEE",
     "TINY MELEE", "INVISIBLE MELEE", "FIXED-CAMERA", "SINGLE-BUTTON"},
    {
      "Pause freely and take snapshots during battles.",
      "Fight with HP bars instead of knockback percents.",
      "Every fighter starts at 300% damage.",
      "All fighters are permanently giant sized.",
      "All fighters are permanently tiny sized.",
      "All fighters turn completely invisible.",
      "Battle with a locked wide stage camera.",
      "Play using only the A button and control stick."
    }
  };
  static const MenuDef kToy = {
    "TROPHIES", 4,
    {"GALLERY", "LOTTERY", "", "COLLECTION"},
    {
      "Inspect unlocked trophies up close.",
      "Spend coins to unlock new trophies.",
      "",
      "Browse trophies sorted by series and category."
    }
  };
  static const MenuDef kSettings = {
    "OPTIONS", 6,
    {"RUMBLE", "SOUND", "SCREEN DISPLAY", "PC SETTINGS", "LANGUAGE", "ERASE DATA"},
    {
      "Toggle controller vibration per port.",
      "Configure music/SFX balance and mono/stereo audio.",
      "Adjust screen offset and deflicker.",
      "Open Melee Unlocked graphics, audio, controller, and UI settings.",
      "Switch between English and Japanese text.",
      "Reset save data on Memory Card Slot A."
    }
  };
  static const MenuDef kData = {
    "DATA", 5,
    {"SNAPSHOTS", "ARCHIVES", "SOUND TEST", "VS. RECORDS", "SPECIAL MOVIE"},
    {
      "Browse saved camera mode photographs.",
      "View notices, milestones, and unlocked fighters.",
      "Listen to Melee music tracks and sound effects.",
      "Inspect match history, KO counts, and fighter stats.",
      "Watch unlocked movies and credits."
    }
  };

  switch (menu_kind) {
    case 0: return &kMain;
    case 1: return &k1P;
    case 2: return &kVs;
    case 3: return &kToy;
    case 4: return &kSettings;
    case 5: return &kData;
    case 6: return &kReg;
    case 8: return (online_page == 1) ? &kOnlineSlippi : &kOnlineYouGame;
    case 9: return &kStadium;
    case 12: return &kSpecial;
    default: return nullptr;
  }
}

}  // namespace gx::redesigned::theme
