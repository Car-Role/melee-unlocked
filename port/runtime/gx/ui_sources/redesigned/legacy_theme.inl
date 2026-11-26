// Pre-"Main Stage" drawing helpers still used by menus.inl and settings_theme.inl.
// Phase P2 (select screens) and P3 (menus, F1 theme) replace their callers with the Main Stage
// primitives in theme.h; each helper here is deleted when its last caller goes. The colour helpers
// below already resolve to Main Stage tokens, so those screens share the new palette meanwhile.
// SPDX-License-Identifier: GPL-2.0-or-later
// Included by theme.h inside namespace gx::redesigned::theme.

// ---- Legacy colour names, mapped onto the Main Stage tokens ----
inline ImU32 obsidian_void(float a = 1.0f)   { return tok::void_(a); }
inline ImU32 cosmos_slate(float a = 1.0f)    { return tok::ink900(a); }
inline ImU32 abyssal_teal(float a = 1.0f)    { return tok::ink800(a); }
inline ImU32 indigo_bloom(float a = 1.0f)    { return tok::ink700(a); }
inline ImU32 glass_scrim(float a = 0.54f)    { return tok::void_(a); }
inline ImU32 glass_card(float a = 0.74f)     { return tok::ink800(a); }
inline ImU32 glass_edge(float a = 0.16f)     { return tok::paper(a); }
inline ImU32 ink_primary(float a = 1.0f)     { return tok::paper(a); }
inline ImU32 ink_secondary(float a = 0.72f)  { return tok::mist(a); }
inline ImU32 ink_muted(float a = 0.48f)      { return tok::haze(a); }
inline ImU32 hairline_strong(float a = 0.86f){ return tok::paper(a); }
inline ImU32 hairline_soft(float a = 0.28f)  { return tok::paper(a); }
inline ImU32 ready_crimson(float a = 0.80f)  { return tok::signal(a); }
inline ImU32 gc_btn_a(float a = 1.0f)        { return tok::ok(a); }
inline ImU32 gc_btn_b(float a = 1.0f)        { return tok::danger(a); }
inline ImU32 gc_btn_neutral(float a = 0.90f) { return tok::mist(a); }
inline ImU32 online_emerald(float a = 1.0f)  { return tok::ok(a); }
inline ImU32 frozen_cyan(float a = 1.0f)     { return tok::frost(a); }
inline ImU32 bg_deep(float a = 1.0f)    { return tok::void_(a); }
inline ImU32 bg_mid(float a = 1.0f)     { return tok::ink900(a); }
inline ImU32 bg_glow(float a = 1.0f)    { return tok::ink700(a); }
inline ImU32 glass(float a = 0.78f)     { return tok::ink800(a); }
inline ImU32 glass_hi(float a = 0.90f)  { return tok::ink700(a); }
inline ImU32 white(float a = 1.0f)      { return tok::paper(a); }
inline ImU32 silver(float a = 1.0f)     { return tok::mist(a); }
inline ImU32 muted(float a = 1.0f)      { return tok::haze(a); }
inline ImU32 hairline(float a = 0.45f)  { return tok::paper(a); }
inline ImU32 crimson(float a = 0.84f)   { return tok::signal(a); }
inline ImU32 crimson_hi(float a = 1.0f) { return tok::signal(a); }
inline ImU32 emerald(float a = 1.0f)    { return tok::ok(a); }
inline ImU32 port_glow(int port, int team = -1, bool is_cpu = false, float a = 1.0f) {
  return port_bright(port, team, is_cpu, a);
}
inline ImU32 port_tint_fill(int port, int team = -1, bool is_cpu = false, float a = 0.22f) {
  return port_deep(port, team, is_cpu, a);
}

// ---- Legacy easing (menus.inl) ----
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
