// Title Screen, Main Menu & Submenus (incl. live YouGame/Slippi Online), Character Select Screen
// (Borderless Hero Showcase + Open Twin-Rail Nameplates + Clean 2x13 Roster), and Stage Select Screen
// (Full-Bleed Stage Showcase + Lower-Third Competitive Strip + Secondary 23-Stage Strip).
// Clean-room ImGui implementation faithful to Dave Abarra's "Melee Redesigned" (XbPBV71g1_s &
// ZC3DofH1h7Q) elevated with 2026 smoked-glass, reactive lighting, and dampened motion polish.
// SPDX-License-Identifier: GPL-2.0-or-later

namespace gx::redesigned::menus {

// The live 3D fighter in door 1 on the last drawn select frame (live-3d.md; test and budget line only).
struct LiveDoorDebug {
  bool shown = false;              // the model, not the portrait, was drawn
  int kind = -1;                   // the door's fighter in the snapshot
  int state = 0;                   // snapshot live_state
  uint32_t age = ~0u;              // the view's age in presented frames
  int view_kind = -1;              // the fighter the view's tag says it shows
  int view_seq = -1;               // the sequence byte of the view's tag
  int anim = -1;                   // snapshot live_anim: 1 playing, 0 a still model
  uint64_t texture = 0;
  float x0 = 0, y0 = 0, x1 = 0, y1 = 0;   // the model rectangle, screen pixels (whole numbers)
};
inline LiveDoorDebug& live_door_debug() { static LiveDoorDebug d; return d; }

// The game's corner (shim/mu_live3d.c L3_W x L3_H): the view keeps its shape.
constexpr float kLiveAspect = 320.0f / 400.0f;

// The model rectangle for a portrait rectangle: the view at its own shape, as large as fits, standing
// on the rectangle's bottom edge, centred. The overlay lays out in 1080-line units and is drawn scaled
// by fb (pc_settings.cpp game_ui_scale: 1.111 at 1200 lines, 1.333 at 1440p), so the rectangle is
// snapped to whole screen pixels after that scale (px: x0, y0, x1, y1) and returned in overlay units
// that land exactly on them: one texel to one screen pixel at every size (live-3d.md 3.1 C, review L3).
inline void live_rect(ImVec2 a, ImVec2 b, float fb, ImVec2* out_a, ImVec2* out_b, int px[4]) {
  fb = fb > 0.0f ? fb : 1.0f;
  const float ax = a.x * fb, ay = a.y * fb, bx = b.x * fb, by = b.y * fb;
  const float rw = bx - ax, rh = by - ay;
  float w = rw, h = rh;
  if (rw / std::max(rh, 1.0f) > kLiveAspect) w = rh * kLiveAspect;
  else h = rw / kLiveAspect;
  (void)ay;
  const int x0 = (int)std::floor(ax + (rw - w) * 0.5f);
  const int y1 = (int)std::floor(by);
  const int iw = std::max(0, (int)std::floor(w)), ih = std::max(0, (int)std::floor(h));
  px[0] = x0; px[1] = y1 - ih; px[2] = x0 + iw; px[3] = y1;
  *out_a = ImVec2((float)px[0] / fb, (float)px[1] / fb);
  *out_b = ImVec2((float)px[2] / fb, (float)px[3] / fb);
}

// When the door shows the live view rather than the portrait (live-3d.md 3.1 C and 7.4): the game says
// the model is ready and the view's tag is the door's fighter, costume and sequence (the low byte the
// token carries). A playing model's picture is at most two presented frames old; a still model (Motion
// Reduced or Off) is drawn once, so for it the tag alone says the picture is current.
inline bool live_view_current(bool locked, const MuRuiCssLive& lv, int char_kind, int costume,
                              const gx::live_view::View& view, bool have) {
  return locked && have && view.texture != 0 && lv.live_state == MU_RUI_LIVE_READY && lv.live_kind == char_kind &&
         lv.live_costume == costume && view.kind == char_kind && view.costume == costume &&
         view.seq == (uint8_t)lv.live_seq && (lv.live_anim == 0 || view.age <= 2);
}

struct MenuAnimState {
  // Main Menu & Submenus
  int last_menu_kind = -1;
  int last_menu_sel = -1;
  float menu_enter_t = 1.0f;
  float desc_fade_t = 1.0f;
  float menu_tick_t = 1.0f;
  float cursor_y_smooth = -1.0f;
  float menu_row_slide[8] = {};

  // Character Select Screen (CSS)
  float css_last_clock = -10.0f;
  uint32_t css_last_fc = 0;
  float css_enter_t = 1.0f;
  float css_tab_caret_x = -1.0f;
  float css_aura_r = 46.0f;
  float css_aura_g = 96.0f;
  float css_aura_b = 148.0f;
  bool css_aura_init = false;
  float css_tile_hover[MU_RUI_CSS_SLOTS] = {};
  int css_last_ckind[4] = {-1, -1, -1, -1};
  int css_last_costume[4] = {-1, -1, -1, -1};
  uint8_t css_last_locked[4] = {};
  float css_char_glide_t[4] = {1.0f, 1.0f, 1.0f, 1.0f};
  float css_lock_settle_t[4] = {1.0f, 1.0f, 1.0f, 1.0f};
  float css_port_rgb[4][3] = {};
  bool css_port_rgb_init[4] = {};
  float ready_banner_alpha = 0.0f;

  // Stage Select Screen (SSS)
  float sss_last_clock = -10.0f;
  uint32_t sss_last_fc = 0;
  float sss_enter_t = 1.0f;
  int sss_cur_bg_icon = -1;
  int sss_prev_bg_icon = -1;
  float sss_bg_fade_t = 1.0f;
  float sss_sec_focus_t = 0.0f;
  float sss_dim_t = 0.0f;
  float sss_hover_lift[30] = {};
  float sss_strike_anim[30] = {};
  uint32_t sss_last_struck_mask = 0;
};

namespace detail {

constexpr float kPi = 3.14159265f;

inline float step_linear(float cur, float target, float duration_sec, float dt) {
  if (duration_sec <= 0.0001f) return target;
  const float delta = std::max(0.0f, dt) / duration_sec;
  if (cur < target) return std::min(target, cur + delta);
  if (cur > target) return std::max(target, cur - delta);
  return target;
}

inline ImU32 rgb_u32(float r, float g, float b, float a = 1.0f) {
  return theme::rgba((int)(r + 0.5f), (int)(g + 0.5f), (int)(b + 0.5f), a);
}

inline void unpack_rgb(ImU32 col, float& r, float& g, float& b) {
  r = (float)((col >> 0) & 0xFFu);
  g = (float)((col >> 8) & 0xFFu);
  b = (float)((col >> 16) & 0xFFu);
}

inline bool iequals(const char* a, const char* b) {
  if (!a || !b) return false;
  while (*a && *b) {
    char ca = *a++, cb = *b++;
    if (ca >= 'a' && ca <= 'z') ca = (char)(ca - 'a' + 'A');
    if (cb >= 'a' && cb <= 'z') cb = (char)(cb - 'a' + 'A');
    if (ca != cb) return false;
  }
  return *a == '\0' && *b == '\0';
}

// Parses "|"-delimited slider text (stripping "[...]" active brackets) and renders a sleek
// segmented smoked-glass pill flanked by crisp vector ◂ / ▸ arrows.
inline float draw_segmented_slider_pill(ImDrawList* dl, ImFont* font, float x0, float rcy,
                                        float su, const char* raw_text, bool selected, float alpha) {
  font = theme::pick_font(font);
  struct Seg {
    char text[36];
    bool active;
    float tw;
    float w;
  };
  Seg segs[6];
  int n_segs = 0;
  bool any_active = false;

  const char* p = raw_text ? raw_text : "";
  while (*p && n_segs < 6) {
    const char* start = p;
    while (*p && *p != '|') ++p;
    const char* end = p;
    if (*p == '|') ++p;

    while (start < end && *start == ' ') ++start;
    while (end > start && *(end - 1) == ' ') --end;
    if (start >= end) continue;

    bool active = false;
    if (end - start >= 2 && *start == '[' && *(end - 1) == ']') {
      active = true;
      ++start;
      --end;
      while (start < end && *start == ' ') ++start;
      while (end > start && *(end - 1) == ' ') --end;
    }
    if (start >= end) continue;

    Seg& s = segs[n_segs++];
    const size_t len = std::min<size_t>((size_t)(end - start), sizeof(s.text) - 1);
    std::memcpy(s.text, start, len);
    s.text[len] = '\0';
    s.active = active;
    if (active) any_active = true;
  }
  if (n_segs == 0) return x0;
  if (!any_active) segs[0].active = true;

  const float ssz = 13.0f * su;
  const float str = 0.8f * su;
  const float arrow_zone = 22.0f * su;
  const float seg_gap = 4.0f * su;
  float inner_w = 0.0f;
  for (int i = 0; i < n_segs; ++i) {
    segs[i].tw = theme::measure_tracked(font, ssz, segs[i].text, str);
    const float pad_x = segs[i].active ? 10.0f * su : 8.0f * su;
    segs[i].w = segs[i].tw + 2.0f * pad_x;
    inner_w += segs[i].w;
    if (i + 1 < n_segs) inner_w += seg_gap;
  }

  const float pill_w = arrow_zone * 2.0f + inner_w;
  const float pill_h = 28.0f * su;
  const ImVec2 pa(x0, rcy - pill_h * 0.5f);
  const ImVec2 pb(x0 + pill_w, rcy + pill_h * 0.5f);

  // Outer smoked-glass track
  dl->AddRectFilled(pa, pb, theme::rgba(10, 18, 32, (selected ? 0.82f : 0.58f) * alpha), 4.0f * su);
  dl->AddRectFilledMultiColor(pa, ImVec2(pb.x, pa.y + pill_h * 0.45f),
                              theme::rgba(255, 255, 255, (selected ? 0.06f : 0.025f) * alpha),
                              theme::rgba(255, 255, 255, (selected ? 0.06f : 0.025f) * alpha),
                              theme::rgba(255, 255, 255, 0.0f), theme::rgba(255, 255, 255, 0.0f));
  dl->AddRect(pa, pb,
              selected ? theme::frozen_cyan(0.54f * alpha) : theme::glass_edge(0.20f * alpha),
              4.0f * su, 0, selected ? 1.2f : 1.0f);

  // Crisp left/right vector arrows
  const ImU32 arr_col = selected ? theme::frozen_cyan(0.96f * alpha) : theme::ink_muted(0.72f * alpha);
  const float ah = 3.8f * su;
  const float aw = 4.8f * su;
  const float alx = pa.x + 12.5f * su;
  const float arx = pb.x - 12.5f * su;
  dl->AddTriangleFilled(ImVec2(alx, rcy - ah), ImVec2(alx, rcy + ah), ImVec2(alx - aw, rcy), arr_col);
  dl->AddTriangleFilled(ImVec2(arx, rcy - ah), ImVec2(arx, rcy + ah), ImVec2(arx + aw, rcy), arr_col);

  // Segmented pills inside track
  float sx = pa.x + arrow_zone;
  const float sub_inset = 3.0f * su;
  for (int i = 0; i < n_segs; ++i) {
    const Seg& s = segs[i];
    const ImVec2 sa(sx, pa.y + sub_inset);
    const ImVec2 sb(sx + s.w, pb.y - sub_inset);
    if (s.active) {
      dl->AddRectFilled(sa, sb,
                        theme::rgba(77, 212, 247, (selected ? 0.24f : 0.14f) * alpha),
                        3.0f * su);
      dl->AddRect(sa, sb,
                  theme::frozen_cyan((selected ? 0.62f : 0.30f) * alpha),
                  3.0f * su, 0, 1.0f);
    }
    const ImVec2 ts = font->CalcTextSizeA(ssz, FLT_MAX, 0.0f, s.text);
    const ImU32 tcol = s.active ? theme::ink_primary(alpha)
                                : theme::ink_secondary(0.56f * alpha);
    theme::draw_text_tracked(dl, font, ssz,
                             ImVec2(sx + (s.w - s.tw) * 0.5f, rcy - ts.y * 0.5f),
                             tcol, s.text, str, s.active);
    sx += s.w;
    if (i + 1 < n_segs) {
      if (!s.active && !segs[i + 1].active) {
        const float div_x = sx + seg_gap * 0.5f;
        dl->AddLine(ImVec2(div_x, pa.y + 7.0f * su), ImVec2(div_x, pb.y - 7.0f * su),
                    theme::rgba(255, 255, 255, 0.16f * alpha), 1.0f);
      }
      sx += seg_gap;
    }
  }
  return pb.x;
}

// Animated emerald online connection pulse dot.
inline void draw_online_dot(ImDrawList* dl, ImVec2 center, float su, float t, bool connected, float alpha) {
  const float r = 4.2f * su;
  if (connected) {
    const float pulse = 0.5f + 0.5f * std::sin(t * 2.0f * kPi * 0.85f);
    dl->AddCircleFilled(center, r + (3.2f + 2.6f * pulse) * su,
                        theme::online_emerald((0.26f - 0.14f * pulse) * alpha), 20);
    dl->AddCircleFilled(center, r, theme::online_emerald(0.98f * alpha), 16);
    dl->AddCircleFilled(ImVec2(center.x - r * 0.25f, center.y - r * 0.25f), r * 0.35f,
                        theme::rgba(220, 255, 240, 0.85f * alpha), 10);
  } else {
    dl->AddCircleFilled(center, r * 0.85f, theme::ink_muted(0.65f * alpha), 16);
  }
}

// Draws a crisp outlined Left/Right vector glyph + label (e.g. "(◀/▶) Switch") without relying on
// missing Unicode triangle glyphs in Latin-1 font atlases.
inline float draw_lr_switch_prompt(ImDrawList* dl, ImFont* font, ImVec2 left_center, float su,
                                   const char* label, float alpha) {
  font = theme::pick_font(font);
  const float h = 21.0f * su;
  const float w = 32.0f * su;
  const float stroke = std::max(1.2f, 1.8f * su);
  const ImVec2 p0(left_center.x, left_center.y - h * 0.5f);
  const ImVec2 p1(left_center.x + w, left_center.y + h * 0.5f);
  dl->AddRectFilled(p0, p1, theme::rgba(6, 10, 18, 0.55f * alpha), h * 0.5f);
  dl->AddRect(p0, p1, theme::gc_btn_neutral(0.88f * alpha), h * 0.5f, 0, stroke);

  // Crisp inward-paired left and right mini triangles inside the pill
  const float cy = left_center.y;
  const float th = 4.0f * su;
  const float tw = 4.8f * su;
  const float lx = left_center.x + 11.2f * su;
  const float rx = left_center.x + w - 11.2f * su;
  dl->AddTriangleFilled(ImVec2(lx, cy - th), ImVec2(lx, cy + th), ImVec2(lx - tw, cy),
                        theme::ink_primary(alpha));
  dl->AddTriangleFilled(ImVec2(rx, cy - th), ImVec2(rx, cy + th), ImVec2(rx + tw, cy),
                        theme::ink_primary(alpha));

  if (label && *label) {
    const float tsz = 15.0f * su;
    const float tx = left_center.x + w + 8.0f * su;
    const ImVec2 ts = font->CalcTextSizeA(tsz, FLT_MAX, 0.0f, label);
    theme::draw_text_tracked(dl, font, tsz, ImVec2(tx, cy - ts.y * 0.5f),
                             theme::ink_secondary(0.92f * alpha), label, 0.3f * su, true);
    return w + 8.0f * su + theme::measure_tracked(font, tsz, label, 0.3f * su) + 26.0f * su;
  }
  return w + 8.0f * su;
}

// Draws Dave's iconic metallic circular CSS player medallion (22_reel_css_grid_macro.png):
// dark metallic core, bold port outer ring, thin white inner ring, 3 rim notches clear of text, bold centered label.
inline void draw_css_medallion(ImDrawList* dl, ImFont* font, ImVec2 pos, float su,
                               ImU32 pcol, ImU32 pglow, const char* tok, float alpha = 1.0f) {
  font = theme::pick_font(font);
  const float r = 17.0f * su;
  const float outer_stroke = std::max(1.8f, 2.5f * su);
  const float inner_r = r - 2.9f * su;

  // Ambient shadow + subtle outer port glow
  dl->AddCircleFilled(ImVec2(pos.x + 1.2f * su, pos.y + 2.6f * su), r + 1.5f * su,
                      theme::rgba(0, 3, 8, 0.64f * alpha), 28);
  dl->AddCircle(pos, r + 1.8f * su, theme::with_alpha(pglow, 0.34f * alpha), 28, std::max(1.5f, 2.2f * su));

  // Dark metallic core (#11151D) with subtle top-half specular sheen
  dl->AddCircleFilled(pos, r, theme::rgba(17, 21, 29, 0.97f * alpha), 28);
  dl->AddCircleFilled(ImVec2(pos.x, pos.y - r * 0.22f), r * 0.58f,
                      theme::rgba(255, 255, 255, 0.06f * alpha), 24);

  // Bold port-colored outer ring + thin crisp white inner ring
  dl->AddCircle(pos, r, theme::with_alpha(pcol, alpha), 28, outer_stroke);
  dl->AddCircle(pos, inner_r, theme::ink_primary(0.86f * alpha), 28, std::max(0.9f, 1.1f * su));

  // 3 crisp radial rim notches at 120° kept strictly on the outer bezel (never colliding with text)
  for (int k = 0; k < 3; ++k) {
    const float ang = -kPi * 0.5f + (float)k * (2.0f * kPi / 3.0f);
    const float ca = std::cos(ang), sa = std::sin(ang);
    dl->AddLine(ImVec2(pos.x + ca * (inner_r - 0.8f * su), pos.y + sa * (inner_r - 0.8f * su)),
                ImVec2(pos.x + ca * (r + 0.5f * su), pos.y + sa * (r + 0.5f * su)),
                theme::ink_primary(0.92f * alpha), std::max(1.2f, 1.5f * su));
  }

  // Bold crisp centered P1..P4 / CP label (pixel-snapped so glyphs stay razor-sharp at 720p & 1080p)
  const float tsz = std::max(11.0f, 14.5f * su);
  const ImVec2 ts = font->CalcTextSizeA(tsz, FLT_MAX, 0.0f, tok);
  const ImVec2 tpos(std::floor(pos.x - ts.x * 0.5f + 0.5f),
                    std::floor(pos.y - ts.y * 0.5f + 0.5f));
  theme::draw_text_tracked(dl, font, tsz, tpos, theme::ink_primary(alpha), tok, 0.0f, true);
}

// Draws a crisp 3-tick 120° target reticle cursor (24_reel_sss_selected_fd.png, 11_sss_full.png).
inline void draw_sss_reticle(ImDrawList* dl, ImVec2 cpos, float su, float alpha = 1.0f) {
  const float r = 18.0f * su;
  const float stroke = std::max(1.8f, 2.4f * su);
  const float sh_stroke = stroke + 2.2f * su;
  const ImU32 sh_col = theme::rgba(0, 3, 8, 0.65f * alpha);
  const ImU32 fg_col = theme::ink_primary(0.98f * alpha);

  // Dark outer shadow ring + bright white target ring
  dl->AddCircle(cpos, r, sh_col, 36, sh_stroke);
  dl->AddCircle(cpos, r, fg_col, 36, stroke);

  // Tiny crisp center dot with dark halo
  dl->AddCircleFilled(cpos, 3.8f * su, sh_col, 14);
  dl->AddCircleFilled(cpos, 2.5f * su, fg_col, 14);

  // 3 inward radial ticks at 120° (top-left/top, bottom-right, bottom-left matching 11_sss_full.png)
  const float tick_in = r - 6.0f * su;
  const float tick_out = r - 0.4f * su;
  for (int k = 0; k < 3; ++k) {
    const float ang = -kPi * 0.5f - 0.35f + (float)k * (2.0f * kPi / 3.0f);
    const float ca = std::cos(ang), sa = std::sin(ang);
    const ImVec2 a(cpos.x + ca * tick_in, cpos.y + sa * tick_in);
    const ImVec2 b(cpos.x + ca * tick_out, cpos.y + sa * tick_out);
    dl->AddLine(a, b, sh_col, std::max(2.6f, 3.8f * su));
    dl->AddLine(a, b, fg_col, std::max(1.5f, 2.0f * su));
  }
}

// Draws animated crimson diagonal X ban slash over a struck stage card.
inline void draw_stage_ban_slash(ImDrawList* dl, ImVec2 ca, ImVec2 cb, float su, float prog, bool compact) {
  const float p = theme::ease_out_cubic(std::clamp(prog, 0.0f, 1.0f));
  if (p <= 0.01f) return;
  const float pad = compact ? 5.0f * su : 11.0f * su;
  const float thick = compact ? std::max(1.8f, 2.2f * su) : std::max(2.4f, 3.2f * su);
  const float sh_thick = thick + 2.0f * su;
  const ImU32 sh = theme::rgba(0, 2, 6, 0.55f * p);
  const ImU32 red = theme::gc_btn_b(0.95f * p);

  // First stroke (\): draws 0..0.60; second stroke (/): draws 0.35..1.00
  const float p1 = std::clamp(p / 0.60f, 0.0f, 1.0f);
  const float p2 = std::clamp((p - 0.35f) / 0.65f, 0.0f, 1.0f);

  const ImVec2 s1a(ca.x + pad, ca.y + pad);
  const ImVec2 s1b(s1a.x + (cb.x - ca.x - 2.0f * pad) * p1,
                   s1a.y + (cb.y - ca.y - 2.0f * pad) * p1);
  dl->AddLine(s1a, s1b, sh, sh_thick);
  dl->AddLine(s1a, s1b, red, thick);

  if (p2 > 0.01f) {
    const ImVec2 s2a(cb.x - pad, ca.y + pad);
    const ImVec2 s2b(s2a.x - (cb.x - ca.x - 2.0f * pad) * p2,
                     s2a.y + (cb.y - ca.y - 2.0f * pad) * p2);
    dl->AddLine(s2a, s2b, sh, sh_thick);
    dl->AddLine(s2a, s2b, red, thick);
  }
}

// Helper for full-bleed SSS background art with subtle Ken Burns settle scale.
inline void draw_sss_full_bg_layer(ImDrawList* dl, ImVec2 pic_min, ImVec2 pic_max,
                                   assets::DiscAssetBank& bank, int icon_idx,
                                   float alpha, float scale) {
  if (icon_idx < 0 || icon_idx >= 29 || alpha <= 0.005f) return;
  const float w = pic_max.x - pic_min.x;
  const float h = pic_max.y - pic_min.y;
  const float cx = (pic_min.x + pic_max.x) * 0.5f;
  const float cy = (pic_min.y + pic_max.y) * 0.5f;
  const float sw = w * scale * 0.5f;
  const float sh = h * scale * 0.5f;
  const ImVec2 a(cx - sw, cy - sh);
  const ImVec2 b(cx + sw, cy + sh);
  ImTextureData* tex = bank.stage_preview(icon_idx);
  if (tex) {
    // Grade stretched 64x56 disc stage preview into a sleek moody ambient color wash over the living starfield
    assets::draw_image_cover(dl, tex, a, b,
                             IM_COL32(255, 255, 255, (int)(255.0f * std::clamp(0.34f * alpha, 0.0f, 1.0f))),
                             0.48f);
  } else {
    assets::draw_stage_card_art(dl, a, b, icon_idx, nullptr, 0.55f * alpha, true);
  }
}

// Formats 1-P difficulty string (0..4: Very Easy..Very Hard).
inline const char* difficulty_name(uint8_t d) {
  switch (d) {
    case 0: return "VERY EASY";
    case 1: return "EASY";
    case 2: return "NORMAL";
    case 3: return "HARD";
    case 4: return "VERY HARD";
    default: return "NORMAL";
  }
}

// Resolves clean uppercase CSS mode title from snapshot mode kind & online mode string.
inline void format_css_mode_title(const MuRedesignedUiSnapshot& snap, char* out, size_t cap) {
  if (snap.css_is_online || snap.is_online) {
    if (snap.css_online_mode[0] != '\0') {
      if (std::strncmp(snap.css_online_mode, "ONLINE", 6) == 0) {
        std::snprintf(out, cap, "%s", snap.css_online_mode);
      } else {
        std::snprintf(out, cap, "ONLINE %s", snap.css_online_mode);
      }
      return;
    }
    switch (snap.online_mode) {
      case 0: std::snprintf(out, cap, "ONLINE RANKED"); return;
      case 1: std::snprintf(out, cap, "ONLINE UNRANKED"); return;
      case 2: std::snprintf(out, cap, "ONLINE DIRECT"); return;
      case 3: std::snprintf(out, cap, "ONLINE TEAMS"); return;
      case 4: std::snprintf(out, cap, "ONLINE PARTY"); return;
      default: std::snprintf(out, cap, "ONLINE PLAY"); return;
    }
  }
  switch (snap.css_mode_kind) {
    case MU_RUI_CSS_MODE_1P_CLASSIC:   std::snprintf(out, cap, "1-P CLASSIC"); return;
    case MU_RUI_CSS_MODE_1P_ADVENTURE: std::snprintf(out, cap, "1-P ADVENTURE"); return;
    case MU_RUI_CSS_MODE_1P_ALLSTAR:   std::snprintf(out, cap, "1-P ALL-STAR"); return;
    case MU_RUI_CSS_MODE_TRAINING:     std::snprintf(out, cap, "TRAINING"); return;
    case MU_RUI_CSS_MODE_TARGET_TEST:  std::snprintf(out, cap, "TARGET TEST"); return;
    case MU_RUI_CSS_MODE_HOMERUN:      std::snprintf(out, cap, "HOME-RUN"); return;
    case MU_RUI_CSS_MODE_MULTIMAN:     std::snprintf(out, cap, "MULTI-MAN"); return;
    case MU_RUI_CSS_MODE_ONLINE:       std::snprintf(out, cap, "ONLINE PLAY"); return;
    case MU_RUI_CSS_MODE_EVENT:        std::snprintf(out, cap, "EVENT MATCH"); return;
    case MU_RUI_CSS_MODE_TOURNAMENT:   std::snprintf(out, cap, "TOURNAMENT"); return;
    case MU_RUI_CSS_MODE_VS:
    default:
      if (snap.is_training || snap.css_match_type == 1) {
        std::snprintf(out, cap, "TRAINING");
      } else {
        std::snprintf(out, cap, "MELEE");
      }
      return;
  }
}

}  // namespace detail

// ============================================================================================
// 1. TITLE SCREEN (01_title_full.png — Live 3D Opening + Swiss Centered Wordmark Stack)
// ============================================================================================
inline void draw_title(ImDrawList* dl, const theme::Fonts& fonts, const MuRedesignedUiSnapshot& snap,
                       ImVec2 pic_min, ImVec2 pic_max, float u, float t) {
  (void)u;
  const theme::SwissGrid g = theme::compute_swiss_grid(pic_min, pic_max);
  const float su = g.u;
  const float cx = g.x(0.50f);

  // Cinematic dark radial/vertical scrim: rgba(4,7,14,0.58) center -> rgba(3,5,10,0.84) top/bottom
  // so Melee's live 3D opening shines cleanly through while typography stays razor-sharp.
  const float y_mid_a = g.y(0.42f);
  const float y_mid_b = g.y(0.58f);
  dl->AddRectFilledMultiColor(pic_min, ImVec2(pic_max.x, y_mid_a),
                              theme::rgba(3, 5, 10, 0.84f), theme::rgba(3, 5, 10, 0.84f),
                              theme::rgba(4, 7, 14, 0.58f), theme::rgba(4, 7, 14, 0.58f));
  dl->AddRectFilled(ImVec2(pic_min.x, y_mid_a), ImVec2(pic_max.x, y_mid_b),
                    theme::rgba(4, 7, 14, 0.58f));
  dl->AddRectFilledMultiColor(ImVec2(pic_min.x, y_mid_b), pic_max,
                              theme::rgba(4, 7, 14, 0.58f), theme::rgba(4, 7, 14, 0.58f),
                              theme::rgba(3, 5, 10, 0.84f), theme::rgba(3, 5, 10, 0.84f));

  // Wide two-stop horizontal side vignette (0.30W, 0.62f edge) to blend vanilla 4:3 title fog seamlessly into 16:9
  const float side_mid = g.W * 0.14f;
  const float side_w = g.W * 0.30f;
  dl->AddRectFilledMultiColor(pic_min, ImVec2(pic_min.x + side_mid, pic_max.y),
                              theme::rgba(3, 5, 10, 0.62f), theme::rgba(3, 5, 10, 0.24f),
                              theme::rgba(3, 5, 10, 0.24f), theme::rgba(3, 5, 10, 0.62f));
  dl->AddRectFilledMultiColor(ImVec2(pic_min.x + side_mid, pic_min.y), ImVec2(pic_min.x + side_w, pic_max.y),
                              theme::rgba(3, 5, 10, 0.24f), theme::rgba(3, 5, 10, 0.0f),
                              theme::rgba(3, 5, 10, 0.0f), theme::rgba(3, 5, 10, 0.24f));
  dl->AddRectFilledMultiColor(ImVec2(pic_max.x - side_w, pic_min.y), ImVec2(pic_max.x - side_mid, pic_max.y),
                              theme::rgba(3, 5, 10, 0.0f), theme::rgba(3, 5, 10, 0.24f),
                              theme::rgba(3, 5, 10, 0.24f), theme::rgba(3, 5, 10, 0.0f));
  dl->AddRectFilledMultiColor(ImVec2(pic_max.x - side_mid, pic_min.y), pic_max,
                              theme::rgba(3, 5, 10, 0.24f), theme::rgba(3, 5, 10, 0.62f),
                              theme::rgba(3, 5, 10, 0.62f), theme::rgba(3, 5, 10, 0.24f));

  // Smooth vertex-alpha ambient radial glow behind MELEE (zero stepped rings!)
  const ImVec2 word_center(cx, g.y(0.365f));
  theme::draw_radial_glow(dl, word_center, g.safe_w * 0.28f, g.H * 0.19f,
                          theme::rgba(82, 128, 210, 1.0f), 0.14f);

  ImFont* f_disp = theme::pick_font(fonts.display ? fonts.display : fonts.heading);
  ImFont* f_head = theme::pick_font(fonts.heading ? fonts.heading : fonts.body);
  ImFont* f_body = theme::pick_font(fonts.body ? fonts.body : fonts.heading);

  // "SUPER SMASH BROS." eyebrow (y = 0.277H, 26u, +4.5u)
  const char* eyebrow = "SUPER SMASH BROS.";
  const float eye_sz = 26.0f * su;
  const float eye_tr = 4.5f * su;
  const float eye_w = theme::measure_tracked(f_head, eye_sz, eyebrow, eye_tr);
  theme::draw_text_tracked(dl, f_head, eye_sz, ImVec2(cx - eye_w * 0.5f, g.y(0.277f)),
                           theme::ink_primary(0.96f), eyebrow, eye_tr, true);

  // Giant "MELEE" (y = 0.312H, 104u, +14u) with subtle ambient glow
  const char* melee = "MELEE";
  const float m_sz = 104.0f * su;
  const float m_tr = 14.0f * su;
  const float m_w = theme::measure_tracked(f_disp, m_sz, melee, m_tr);
  const ImVec2 m_pos(cx - m_w * 0.5f, g.y(0.312f));
  theme::draw_text_tracked(dl, f_disp, m_sz, ImVec2(m_pos.x, m_pos.y - 1.5f * su),
                           theme::rgba(186, 216, 255, 0.14f), melee, m_tr, false);
  theme::draw_text_tracked(dl, f_disp, m_sz, ImVec2(m_pos.x, m_pos.y + 1.5f * su),
                           theme::rgba(186, 216, 255, 0.12f), melee, m_tr, false);
  theme::draw_text_tracked(dl, f_disp, m_sz, m_pos, theme::ink_primary(1.0f), melee, m_tr, true);

  // Animated 2px pure white center-out horizontal divider (y = 0.425H, width = m_w * 1.06)
  const float rule_anim = (snap.frame_counter == 0)
                              ? theme::ease_out_cubic(std::clamp(t / 0.45f, 0.0f, 1.0f))
                              : theme::ease_out_cubic(gx::redesigned_ui::screen_transition_t());
  const float rule_y = g.y(0.425f);
  const float rule_half = m_w * 0.53f * std::max(0.06f, rule_anim);
  dl->AddLine(ImVec2(cx - rule_half, rule_y), ImVec2(cx + rule_half, rule_y),
              theme::rgba(255, 255, 255, 0.16f), std::max(3.5f, 4.5f * su));
  dl->AddLine(ImVec2(cx - rule_half, rule_y), ImVec2(cx + rule_half, rule_y),
              theme::ink_primary(0.96f), std::max(1.5f, 2.0f * su));

  // "MELEE UNLOCKED" subtitle (y = 0.438H, 16u, +9u, 82% silver-white)
  const char* sub = "MELEE UNLOCKED";
  const float sub_sz = 16.0f * su;
  const float sub_tr = 9.0f * su;
  const float sub_w = theme::measure_tracked(f_head, sub_sz, sub, sub_tr);
  theme::draw_text_tracked(dl, f_head, sub_sz, ImVec2(cx - sub_w * 0.5f, g.y(0.438f)),
                           theme::rgba(222, 232, 246, 0.82f), sub, sub_tr, true);

  // Breathing "PRESS START" at 0.762H (18u, +4.5u, 0.6 Hz alpha 62%..100%; INITIALIZING... only when intro active)
  const bool booting = (snap.title_intro_active != 0);
  const char* prompt = booting ? "INITIALIZING..." : "PRESS START";
  const float breath = 0.81f + 0.19f * std::sin(t * 2.0f * detail::kPi * 0.6f);
  const float pr_alpha = booting ? 0.68f : breath;
  const float pr_sz = 18.0f * su;
  const float pr_tr = 4.5f * su;
  const float pr_w = theme::measure_tracked(f_head, pr_sz, prompt, pr_tr);
  theme::draw_text_tracked(dl, f_head, pr_sz, ImVec2(cx - pr_w * 0.5f, g.y(0.762f)),
                           theme::ink_primary(pr_alpha), prompt, pr_tr, true);

  // Subtle bottom footer (12u, 45% alpha)
  const char* foot = "REDESIGNED UI  \xC2\xB7  F1 PC SETTINGS";
  const float ft_sz = 12.0f * su;
  const float ft_tr = 2.4f * su;
  const float ft_w = theme::measure_tracked(f_body, ft_sz, foot, ft_tr);
  theme::draw_text_tracked(dl, f_body, ft_sz, ImVec2(cx - ft_w * 0.5f, g.y(0.922f)),
                           theme::ink_primary(0.45f), foot, ft_tr, true);
}

// ============================================================================================
// 2. MAIN MENU & ALL SUBMENUS (03_main_menu_full.png — Lower-Left Swiss Grid + Live Online)
// ============================================================================================
inline void draw_main_menu(ImDrawList* dl, const theme::Fonts& fonts, MenuAnimState& anim,
                           const MuRedesignedUiSnapshot& snap, ImVec2 pic_min, ImVec2 pic_max,
                           float u, float t, float dt) {
  (void)u;
  if (!snap.menu_supported) return;
  const auto* def = theme::menu_def(snap.menu_kind, (int)snap.menu_online_page);
  if (!def) return;

  const theme::SwissGrid g = theme::compute_swiss_grid(pic_min, pic_max);
  const float su = g.u;

  const int anim_key = (int)snap.menu_kind * 8 + (int)snap.menu_online_page;
  if (anim.last_menu_kind != anim_key) {
    anim.last_menu_kind = anim_key;
    anim.last_menu_sel = (int)snap.menu_selection;
    anim.menu_enter_t = 0.0f;
    anim.desc_fade_t = 0.0f;
    anim.menu_tick_t = 1.0f;
    anim.cursor_y_smooth = -1.0f;
    for (int i = 0; i < 8; ++i) anim.menu_row_slide[i] = 0.0f;
  }
  anim.menu_enter_t = detail::step_linear(anim.menu_enter_t, 1.0f, 0.10f, dt);
  const float ep = theme::ease_out_cubic(anim.menu_enter_t);
  const float text_a = 0.45f + 0.55f * ep;

  // Tailored living atmospheric backdrop per submenu (cosmic violet Main, emerald-amber VS,
  // electric cyan-navy Online, obsidian-slate 1P/Options/Data/Trophies)
  theme::BackdropMood mood = theme::BackdropMood::CosmicMain;
  ImU32 accent_aura = 0;
  float aura_str = 0.0f;
  if (snap.menu_kind == 0) {
    mood = theme::BackdropMood::CosmicMain;
  } else if (snap.menu_kind == 2 || snap.menu_kind == 12) {
    mood = theme::BackdropMood::StageMistVs;
  } else if (snap.menu_kind == 8) {
    mood = theme::BackdropMood::OnlineCyan;
    if (snap.menu_online_connected) {
      accent_aura = theme::online_emerald(1.0f);
      aura_str = 0.35f;
    }
  } else {
    mood = theme::BackdropMood::CssNeutral;
    accent_aura = (snap.menu_kind == 1 || snap.menu_kind == 6 || snap.menu_kind == 9)
                      ? theme::rgba(92, 118, 174, 1.0f)
                      : theme::rgba(116, 134, 168, 1.0f);
    aura_str = 0.30f;
  }
  theme::draw_living_backdrop(dl, pic_min, pic_max, t, mood, accent_aura, aura_str);

  // Extra bottom-left contrast gradient scrim (rgba(4,7,14,0.82) -> 0% upper-right)
  dl->AddRectFilledMultiColor(ImVec2(pic_min.x, g.y(0.38f)), ImVec2(g.x(0.62f), pic_max.y),
                              theme::rgba(4, 7, 14, 0.0f), theme::rgba(4, 7, 14, 0.0f),
                              theme::rgba(4, 7, 14, 0.0f), theme::rgba(4, 7, 14, 0.62f));

  ImFont* f_disp = theme::pick_font(fonts.display ? fonts.display : fonts.heading);
  ImFont* f_head = theme::pick_font(fonts.heading ? fonts.heading : fonts.body);
  ImFont* f_body = theme::pick_font(fonts.body ? fonts.body : fonts.heading);

  // Build visible row list (prefer dynamic v2 snap.menu_row_* when populated, e.g. live Online Play)
  const bool has_dyn = (snap.menu_row_count > 0);
  int max_items = has_dyn ? std::min<int>((int)snap.menu_row_count, 8) : def->count;
  if (!has_dyn && snap.menu_item_count > 0 && (int)snap.menu_item_count < max_items) {
    max_items = (int)snap.menu_item_count;
  }

  int shown_idx[8];
  int visible_count = 0;
  for (int i = 0; i < max_items && i < 8; ++i) {
    const char* lbl = nullptr;
    if (has_dyn && snap.menu_row_labels[i][0] != '\0') {
      lbl = snap.menu_row_labels[i];
    } else if (i < def->count && def->items[i] && def->items[i][0] != '\0') {
      lbl = def->items[i];
    }
    if (!lbl || !lbl[0]) continue;
    if (!has_dyn && snap.menu_item_mask != 0u && (((snap.menu_item_mask >> i) & 1u) == 0u) &&
        i != (int)snap.menu_selection) {
      continue;
    }
    shown_idx[visible_count++] = i;
  }
  if (visible_count == 0) {
    shown_idx[0] = 0;
    visible_count = 1;
  }

  int sel_row = 0;
  for (int r = 0; r < visible_count; ++r) {
    if (shown_idx[r] == (int)snap.menu_selection) {
      sel_row = r;
      break;
    }
  }
  const int sel_item = shown_idx[sel_row];

  if (anim.last_menu_sel != sel_item) {
    anim.last_menu_sel = sel_item;
    anim.desc_fade_t = 0.0f;
    anim.menu_tick_t = 0.0f;
  }
  anim.desc_fade_t = detail::step_linear(anim.desc_fade_t, 1.0f, 0.12f, dt);
  anim.menu_tick_t = detail::step_linear(anim.menu_tick_t, 1.0f, 0.08f, dt);
  const float desc_ep = theme::ease_out_cubic(anim.desc_fade_t);
  const float tick_flash = 1.0f - theme::ease_out_cubic(anim.menu_tick_t);

  // Lower-left Swiss Grid anchors (slide horizontally by 18u on menu switch; bottom hairline stays fixed!)
  const float slide_x = -(1.0f - ep) * 18.0f * su;
  const float lx = g.rail_left + slide_x;
  const float desc_y = g.y(0.858f);

  // Dynamically adapt pitch for 7+ / 8 items so rows NEVER collide with description at 0.858H
  const float heading_y = (visible_count >= 8) ? g.y(0.510f) : g.y(0.525f);
  const float crumb_y = (visible_count >= 8) ? g.y(0.488f) : g.y(0.502f);
  const float list_top = (visible_count >= 8) ? g.y(0.592f)
                                              : ((visible_count >= 7) ? g.y(0.606f) : g.y(0.612f));
  const float base_pitch = (visible_count >= 7) ? 34.0f * su : 40.0f * su;
  const float avail_h = std::max(40.0f * su, (desc_y - 16.0f * su) - list_top);
  const float row_pitch = std::min(base_pitch, avail_h / (float)visible_count);

  // Multi-level breadcrumb eyebrow at 0.502H (never duplicates bare heading above itself!)
  char crumb_buf[96] = {};
  if (snap.menu_breadcrumb[0] != '\0') {
    if (detail::iequals(snap.menu_breadcrumb, def->heading)) {
      if (snap.menu_kind != 0) {
        std::snprintf(crumb_buf, sizeof crumb_buf, "MAIN MENU / %s", def->heading);
      }
    } else {
      std::snprintf(crumb_buf, sizeof crumb_buf, "%s", snap.menu_breadcrumb);
    }
  } else if (snap.menu_kind != 0) {
    std::snprintf(crumb_buf, sizeof crumb_buf, "MAIN MENU / %s", def->heading);
  }
  if (crumb_buf[0] != '\0') {
    theme::draw_text_tracked(dl, f_body, 12.5f * su, ImVec2(lx, crumb_y),
                             theme::ink_secondary(0.68f * text_a), crumb_buf, 2.2f * su, true);
  }

  // Screen Heading at y = 0.525H (54u DIN Medium, tracked +6.5u, crisp pure #FFFFFF)
  theme::draw_text_tracked(dl, f_disp, 54.0f * su, ImVec2(lx - 2.0f * su, heading_y),
                           IM_COL32(255, 255, 255, (int)(255.0f * text_a)), def->heading, 6.5f * su, true);

  // Smooth-gliding cursor position (k = 28)
  const float target_cy = list_top + ((float)sel_row + 0.5f) * row_pitch;
  if (anim.cursor_y_smooth < 0.0f) {
    anim.cursor_y_smooth = target_cy;
  } else {
    anim.cursor_y_smooth = theme::smooth_damp(anim.cursor_y_smooth, target_cy, 28.0f, dt);
  }

  // Whisper-soft horizontal light wash behind active row (NO solid selection box!)
  const float wash_half_h = row_pitch * 0.44f;
  const float wash_a = (0.065f + 0.045f * tick_flash) * text_a;
  dl->AddRectFilledMultiColor(ImVec2(lx - 10.0f * su, anim.cursor_y_smooth - wash_half_h),
                              ImVec2(lx + 360.0f * su, anim.cursor_y_smooth + wash_half_h),
                              theme::rgba(255, 255, 255, wash_a), theme::rgba(255, 255, 255, 0.0f),
                              theme::rgba(255, 255, 255, 0.0f), theme::rgba(255, 255, 255, wash_a * 0.85f));

  // Smooth-gliding crisp white triangle cursor (`▸`)
  theme::draw_cursor_tri(dl, ImVec2(lx, anim.cursor_y_smooth), 7.5f * su, theme::ink_primary(text_a));

  // Render menu rows + sleek segmented slider pills + inline compact Coming Soon glass tags
  const float row_fsz = (visible_count >= 7) ? 20.5f * su : 22.5f * su;
  const float row_tr = (visible_count >= 7) ? 1.9f * su : 2.2f * su;
  const float slider_col_x = lx + 300.0f * su;

  for (int r = 0; r < visible_count; ++r) {
    const int idx = shown_idx[r];
    const bool selected = (r == sel_row);
    const char* label = (has_dyn && snap.menu_row_labels[idx][0] != '\0')
                            ? snap.menu_row_labels[idx]
                            : ((idx < def->count && def->items[idx]) ? def->items[idx] : "");
    const bool disabled = (((snap.menu_row_disabled_mask >> idx) & 1u) != 0u) ||
                          (!has_dyn && snap.menu_item_mask != 0u && (((snap.menu_item_mask >> idx) & 1u) == 0u));
    const bool coming_soon = (((snap.menu_row_coming_soon_mask >> idx) & 1u) != 0u);
    const bool has_slider = (snap.menu_row_has_slider[idx] != 0) && (snap.menu_row_slider_text[idx][0] != '\0');

    anim.menu_row_slide[r] = theme::smooth_damp(anim.menu_row_slide[r], selected ? 1.0f : 0.0f, 28.0f, dt);
    const float s_amt = anim.menu_row_slide[r];
    const float ry = list_top + (float)r * row_pitch;
    const float rcy = ry + row_pitch * 0.5f;
    const float tx = lx + 16.0f * su + s_amt * 6.0f * su;

    ImU32 col = theme::ink_muted(0.38f * text_a);
    if (!disabled) {
      col = theme::lerp_color(theme::ink_secondary(0.74f * text_a), theme::ink_primary(text_a), s_amt);
    }

    const ImVec2 lsize = f_head->CalcTextSizeA(row_fsz, FLT_MAX, 0.0f, label);
    const float lw = theme::measure_tracked(f_head, row_fsz, label, row_tr);
    theme::draw_text_tracked(dl, f_head, row_fsz, ImVec2(tx, rcy - lsize.y * 0.5f),
                             col, label, row_tr, true);

    float tag_x = tx + lw + 18.0f * su;

    // Sleek segmented smoked-glass slider pill (parses "|" tokens & strips "[ ]" brackets)
    if (has_slider) {
      const float pill_x0 = std::max(tag_x, slider_col_x);
      tag_x = detail::draw_segmented_slider_pill(dl, f_head, pill_x0, rcy, su,
                                                 snap.menu_row_slider_text[idx], selected, text_a) +
              12.0f * su;
    }

    // Sleek compact inline smoked-glass "COMING SOON" tag (NO rainbow stickers!)
    if (coming_soon) {
      const char* cs = "COMING SOON";
      const float csz = 10.5f * su;
      const float ctr = 1.4f * su;
      const float csw = theme::measure_tracked(f_body, csz, cs, ctr);
      const ImVec2 css = f_body->CalcTextSizeA(csz, FLT_MAX, 0.0f, cs);
      const float ch = 20.0f * su;
      const ImVec2 ca(tag_x, rcy - ch * 0.5f);
      const ImVec2 cb(tag_x + csw + 16.0f * su, rcy + ch * 0.5f);
      dl->AddRectFilled(ca, cb, theme::rgba(14, 22, 36, 0.68f * text_a), 2.5f * su);
      dl->AddRect(ca, cb, theme::glass_edge(0.22f * text_a), 2.5f * su, 0, 1.0f);
      theme::draw_text_tracked(dl, f_body, csz, ImVec2(ca.x + 8.0f * su, rcy - css.y * 0.5f),
                               theme::ink_secondary(0.76f * text_a), cs, ctr, false);
    }
  }

  // Clean translucent smoked-glass notice strip on right rail when snap.menu_notice is non-empty
  if (snap.menu_notice[0] != '\0') {
    const float nsz = 13.5f * su;
    const float max_nw = std::min(430.0f * su, g.rail_w * 0.36f);
    const float pad_x = 18.0f * su;
    const float pad_y = 12.0f * su;
    const ImVec2 text_sz = f_body->CalcTextSizeA(nsz, FLT_MAX, max_nw - 2.0f * pad_x, snap.menu_notice);
    const float box_w = std::min(max_nw, std::max(210.0f * su, text_sz.x + 2.0f * pad_x + 6.0f * su));
    const float box_h = text_sz.y + 2.0f * pad_y;
    const ImVec2 nb(g.rail_right, g.bot_rail_y - 26.0f * su);
    const ImVec2 na(nb.x - box_w, nb.y - box_h);
    const ImU32 rule_col = snap.menu_online_connected ? theme::online_emerald(0.92f * text_a)
                                                      : theme::frozen_cyan(0.88f * text_a);
    theme::draw_glass_panel(dl, na, nb, 3.0f * su, 0.74f * text_a);
    dl->AddRectFilled(na, ImVec2(na.x + 3.0f * su, nb.y), rule_col, 2.0f * su, ImDrawFlags_RoundCornersLeft);
    dl->AddText(f_body, nsz, ImVec2(na.x + pad_x, na.y + pad_y),
                theme::ink_primary(0.94f * text_a), snap.menu_notice, nullptr, box_w - 2.0f * pad_x);
  }

  // Crisp fade-sliding description line at y = 0.858H (no ep*desc_ep double-multiply; boosted 15.5u @ 0.86f!)
  const char* desc = "";
  if (has_dyn && snap.menu_row_descs[sel_item][0] != '\0') {
    desc = snap.menu_row_descs[sel_item];
  } else if (sel_item >= 0 && sel_item < def->count && def->descs[sel_item]) {
    desc = def->descs[sel_item];
  }
  if (desc[0] != '\0') {
    const float dx = lx + (1.0f - desc_ep) * 8.0f * su;
    const float desc_a = 0.86f * std::min(text_a, 0.35f + 0.65f * desc_ep);
    const float d_max_w = (snap.menu_notice[0] != '\0') ? (g.rail_w * 0.58f) : (g.rail_w * 0.92f);
    dl->AddText(f_body, 15.5f * su, ImVec2(dx, desc_y - 1.0f * su),
                theme::ink_secondary(desc_a), desc, nullptr, d_max_w);
  }

  // Universal bottom hairline at y = 0.891H (stays anchored across transitions!)
  theme::draw_hairline(dl, ImVec2(g.rail_left, g.bot_rail_y), ImVec2(g.rail_right, g.bot_rail_y),
                       0.86f, std::max(1.2f, 1.4f * su));

  // Footer Row at y = 0.916H: Outlined GC rings left, live online tag / F1 PC SETTINGS right
  const float fy = g.footer_y;
  float px = g.rail_left;
  px += theme::draw_gc_prompt_1080(dl, f_body, ImVec2(px, fy), su, theme::GcButton::A, "Select", text_a);
  if (snap.menu_kind != 0) {
    px += theme::draw_gc_prompt_1080(dl, f_body, ImVec2(px, fy), su, theme::GcButton::B, "Back", text_a);
  }
  if (snap.menu_kind == 8 && snap.menu_online_sub != 0) {
    px += theme::draw_gc_prompt_1080(dl, f_body, ImVec2(px, fy), su, theme::GcButton::Z,
                                     snap.menu_online_page == 1 ? "YouGame" : "Slippi", text_a);
  }
  if (snap.menu_row_has_slider[sel_item] != 0 && snap.menu_row_slider_text[sel_item][0] != '\0') {
    detail::draw_lr_switch_prompt(dl, f_body, ImVec2(px, fy), su, "Switch", text_a);
  }

  // Right-aligned live online tag + emerald pulse dot, or sleek muted F1 PC SETTINGS when offline
  if (snap.menu_online_tag[0] != '\0') {
    const float tsz = 15.0f * su;
    const float ttr = 1.2f * su;
    const float tw = theme::measure_tracked(f_head, tsz, snap.menu_online_tag, ttr);
    const ImVec2 ts = f_head->CalcTextSizeA(tsz, FLT_MAX, 0.0f, snap.menu_online_tag);
    const float tx = g.rail_right - tw;
    theme::draw_text_tracked(dl, f_head, tsz, ImVec2(tx, fy - ts.y * 0.5f),
                             theme::ink_primary(0.95f * text_a), snap.menu_online_tag, ttr, true);
    detail::draw_online_dot(dl, ImVec2(tx - 14.0f * su, fy), su, t, snap.menu_online_connected != 0, text_a);
  } else {
    const char* f1 = "F1  PC SETTINGS";
    const float fsz = 13.0f * su;
    const float ftr = 2.0f * su;
    const float fw = theme::measure_tracked(f_body, fsz, f1, ftr);
    const ImVec2 fs = f_body->CalcTextSizeA(fsz, FLT_MAX, 0.0f, f1);
    theme::draw_text_tracked(dl, f_body, fsz, ImVec2(g.rail_right - fw, fy - fs.y * 0.5f),
                             theme::ink_muted(0.86f * text_a), f1, ftr, true);
  }
}

// ============================================================================================
// 3. CHARACTER SELECT SCREEN (08_css_both_picked.png / 09_css_ready_to_fight.png / 21-23_reel)
// ============================================================================================
inline void draw_css(ImDrawList* dl, const theme::Fonts& fonts, assets::DiscAssetBank& bank,
                     MenuAnimState& anim, const MuRedesignedUiSnapshot& snap,
                     ImVec2 pic_min, ImVec2 pic_max, float u, float t, float dt) {
  (void)u;
  const theme::SwissGrid g = theme::compute_swiss_grid(pic_min, pic_max);
  const float su = g.u;
  const float css_rl = g.x(MU_RUI_RAIL_LEFT);
  const float css_rr = g.x(MU_RUI_RAIL_RIGHT);

  // Detect fresh entry into CSS for smooth 220ms staggered column tile reveal (never delays input!)
  const bool entered_css = (t < anim.css_last_clock) || ((t - anim.css_last_clock) > 0.35f) ||
                           (snap.frame_counter > 0 && anim.css_last_fc > 0 && snap.frame_counter > anim.css_last_fc + 10);
  if (entered_css) {
    anim.css_enter_t = 0.0f;
    anim.css_tab_caret_x = -1.0f;
    for (int s = 0; s < MU_RUI_CSS_SLOTS; ++s) anim.css_tile_hover[s] = 0.0f;
  }
  anim.css_last_clock = t;
  anim.css_last_fc = snap.frame_counter;
  anim.css_enter_t = detail::step_linear(anim.css_enter_t, 1.0f, 0.22f, dt);

  // Exact door count (P1-1 fix: 1 -> 1, 2 -> 2, 4 -> 4; NEVER fall through 1 to 4!)
  const int doors = (snap.css_door_count == 1) ? 1 : ((snap.css_door_count == 2) ? 2 : 4);

  // Reactive fighter-hue aura smoothly lerping toward primary selected fighter
  int aura_ckind = -1;
  for (int i = 0; i < doors; ++i) {
    if (snap.css_ports[i].kind != 3 && snap.css_ports[i].char_kind < 26) {
      aura_ckind = (int)snap.css_ports[i].char_kind;
      break;
    }
  }
  if (aura_ckind >= 0) {
    float tr = 0.0f, tg = 0.0f, tb = 0.0f;
    detail::unpack_rgb(theme::fighter_aura_color(aura_ckind, 1.0f), tr, tg, tb);
    if (!anim.css_aura_init) {
      anim.css_aura_r = tr; anim.css_aura_g = tg; anim.css_aura_b = tb;
      anim.css_aura_init = true;
    } else {
      anim.css_aura_r = theme::smooth_damp(anim.css_aura_r, tr, 6.0f, dt);
      anim.css_aura_g = theme::smooth_damp(anim.css_aura_g, tg, 6.0f, dt);
      anim.css_aura_b = theme::smooth_damp(anim.css_aura_b, tb, 6.0f, dt);
    }
  }
  const ImU32 bg_aura = detail::rgb_u32(anim.css_aura_r, anim.css_aura_g, anim.css_aura_b, 1.0f);
  theme::draw_living_backdrop(dl, pic_min, pic_max, t, theme::BackdropMood::CssNeutral,
                              bg_aura, aura_ckind >= 0 ? 0.72f : 0.0f);

  ImFont* f_disp = theme::pick_font(fonts.display ? fonts.display : fonts.heading);
  ImFont* f_head = theme::pick_font(fonts.heading ? fonts.heading : fonts.body);
  ImFont* f_body = theme::pick_font(fonts.body ? fonts.body : fonts.heading);

  // Per-port smooth color lerp & fighter glide/lock animations
  ImU32 port_cols[4] = {};
  ImU32 port_glows[4] = {};
  for (int i = 0; i < 4; ++i) {
    const auto& cp = snap.css_ports[i];
    const bool is_cpu = (cp.kind == 1);
    const int team = snap.css_is_teams ? (int)cp.team : -1;
    const ImU32 target_col = theme::port_color(i, team, is_cpu, 1.0f);
    float tr = 0.0f, tg = 0.0f, tb = 0.0f;
    detail::unpack_rgb(target_col, tr, tg, tb);
    if (!anim.css_port_rgb_init[i]) {
      anim.css_port_rgb[i][0] = tr;
      anim.css_port_rgb[i][1] = tg;
      anim.css_port_rgb[i][2] = tb;
      anim.css_port_rgb_init[i] = true;
    } else {
      anim.css_port_rgb[i][0] = theme::smooth_damp(anim.css_port_rgb[i][0], tr, 18.0f, dt);
      anim.css_port_rgb[i][1] = theme::smooth_damp(anim.css_port_rgb[i][1], tg, 18.0f, dt);
      anim.css_port_rgb[i][2] = theme::smooth_damp(anim.css_port_rgb[i][2], tb, 18.0f, dt);
    }
    port_cols[i] = detail::rgb_u32(anim.css_port_rgb[i][0], anim.css_port_rgb[i][1], anim.css_port_rgb[i][2], 1.0f);
    port_glows[i] = theme::port_glow(i, team, is_cpu, 1.0f);

    const int ckind = (cp.kind != 3 && cp.char_kind < 26) ? (int)cp.char_kind : -1;
    if (ckind != anim.css_last_ckind[i] || (int)cp.costume != anim.css_last_costume[i]) {
      if (anim.css_last_ckind[i] != -1 || ckind != -1) anim.css_char_glide_t[i] = 0.0f;
      anim.css_last_ckind[i] = ckind;
      anim.css_last_costume[i] = (int)cp.costume;
    }
    anim.css_char_glide_t[i] = detail::step_linear(anim.css_char_glide_t[i], 1.0f, 0.11f, dt);

    if (cp.locked && !anim.css_last_locked[i]) {
      anim.css_lock_settle_t[i] = 0.0f;
    }
    anim.css_last_locked[i] = cp.locked;
    anim.css_lock_settle_t[i] = detail::step_linear(anim.css_lock_settle_t[i], 1.0f, 0.14f, dt);
  }

  // Nameplate vertical anchors (shared with LAYER 1 clip rect so hero CSPs NEVER bleed into 2x13 grid!)
  const float np_y0 = g.y(MU_RUI_CSS_NAMEPLATE_NY0);
  const float np_y1 = g.y(MU_RUI_CSS_NAMEPLATE_NY1);
  const float bar_y0 = np_y0 + 3.0f * su;
  const float bar_y1 = np_y1 - 2.0f * su;
  const float bar_cy = 0.5f * (bar_y0 + bar_y1);

  // ---- LAYER 1: Borderless Floating Hero Fighter Showcase (clipped cleanly at [top_rail_y, bar_y1]!) ----
  live_door_debug() = LiveDoorDebug{};
  for (int i = 0; i < doors; ++i) {
    const auto& cp = snap.css_ports[i];
    if (cp.kind == 3) continue;
    const int ckind = (cp.char_kind < 26) ? (int)cp.char_kind : -1;
    if (ckind < 0) continue;

    float dnx0 = 0.0f, dnx1 = 0.0f;
    mu_rui_css_door_nx(i, doors, &dnx0, &dnx1);
    const float dx0 = g.x(dnx0);
    const float dx1 = g.x(dnx1);
    const float dw = dx1 - dx0;

    // Clamp width per door so neighboring fighters never collide shoulders, and anchor waist-up
    // 136x188 CSPs dead onto bar_y1 with a smooth 48u bottom melt gradient into the nameplate!
    const float hero_cx = 0.5f * (dx0 + dx1);
    const float hero_w = (doors <= 2) ? std::min(dw * 0.96f, g.safe_w * 0.34f) : (dw * 0.96f);
    const float hero_y1 = bar_y1 + ((doors <= 2) ? 16.0f : 14.0f) * su;
    const float csp_h = hero_w * (188.0f / 136.0f);
    const float hero_y0 = std::max(g.top_rail_y + 6.0f * su, hero_y1 - csp_h - 6.0f * su);

    const float glide_ep = theme::ease_out_cubic(anim.css_char_glide_t[i]);
    const float settle_ep = theme::ease_out_cubic(anim.css_lock_settle_t[i]);
    const float dir_sign = (doors == 1 || i < doors / 2) ? -1.0f : 1.0f;
    const float glide_dx = (1.0f - glide_ep) * 12.0f * su * dir_sign;
    const float lock_scale = 1.0f + 0.04f * (1.0f - settle_ep);
    const float hw = hero_w * 0.5f * lock_scale;
    const float hh = (hero_y1 - hero_y0) * 0.5f * lock_scale;
    const float hcy = 0.5f * (hero_y0 + hero_y1);

    const ImVec2 ha(hero_cx + glide_dx - hw, hcy - hh);
    const ImVec2 hb(hero_cx + glide_dx + hw, hcy + hh);
    const float hero_alpha = (cp.locked ? 1.0f : 0.86f) * (0.65f + 0.35f * glide_ep);

    const float col_pad = (doors <= 2) ? 16.0f * su : 6.0f * su;
    const float clip_x0 = std::max(pic_min.x, dx0 - col_pad);
    const float clip_x1 = std::min(pic_max.x, dx1 + col_pad);
    dl->PushClipRect(ImVec2(clip_x0, g.top_rail_y), ImVec2(clip_x1, bar_y1), true);

    // The live fighter (live-3d.md 3.4, phase L-A: door 1, locked): the engine's own picture of the
    // door's fighter replaces the portrait when the game says it is ready, the view's tag is this
    // door's fighter and costume, and it is no older than two presented frames. Anything else is the
    // portrait, at once and silently (section 7). It never glides or scales: it is there or not.
    bool live_shown = false;
    if (i == 0 && (snap.active_flags & MU_RUI_FLAG_LIVE3D) && snap.snapshot_version >= 5) {
      const ImVec2 rest_a(hero_cx - hero_w * 0.5f, hero_y0), rest_b(hero_cx + hero_w * 0.5f, hero_y1);
      // Above 1080 lines the overlay lays out in 1080 units and draws them scaled (pc_settings.cpp
      // game_ui_scale): the view is asked for, and drawn at, exactly the whole screen pixels it covers.
      const float fb = ImGui::GetIO().DisplayFramebufferScale.x > 0.0f ? ImGui::GetIO().DisplayFramebufferScale.x : 1.0f;
      ImVec2 la, lb;
      int px[4];
      live_rect(rest_a, rest_b, fb, &la, &lb, px);
      gx::live_view::request(0, px[2] - px[0], px[3] - px[1]);
      const MuRuiCssLive& lv = snap.css_live[0];
      gx::live_view::expect(0, lv.live_state == MU_RUI_LIVE_READY, lv.live_kind, lv.live_costume, (uint8_t)lv.live_seq);
      gx::live_view::View view;
      const bool have = gx::live_view::get(0, &view);
      auto& dbg = live_door_debug();
      dbg.kind = ckind; dbg.state = lv.live_state; dbg.age = have ? view.age : ~0u;
      dbg.view_kind = have ? (int)view.kind : -1; dbg.texture = have ? view.texture : 0;
      dbg.view_seq = have ? (int)view.seq : -1; dbg.anim = lv.live_anim;
      dbg.x0 = (float)px[0]; dbg.y0 = (float)px[1]; dbg.x1 = (float)px[2]; dbg.y1 = (float)px[3];   // screen pixels
      if (live_view_current(cp.locked != 0, lv, cp.char_kind, cp.costume, view, have)) {
        const ImVec2 c((rest_a.x + rest_b.x) * 0.5f, rest_a.y + (rest_b.y - rest_a.y) * 0.48f);
        theme::draw_radial_glow(dl, c, (rest_b.x - rest_a.x) * 0.72f, (rest_b.y - rest_a.y) * 0.58f, port_cols[i], 0.30f, 44, 10);
        // The hard shadow: the silhouette in void at 45%, (8, 8)u down and right.
        const float off_px = std::round(8.0f * su * fb) / fb;   // whole screen pixels, as the view
        const ImVec2 off(off_px, off_px);
        dl->AddImage(ImTextureRef((ImTextureID)view.texture), ImVec2(la.x + off.x, la.y + off.y),
                     ImVec2(lb.x + off.x, lb.y + off.y), ImVec2(0, 0), ImVec2(1, 1), theme::rgba(5, 6, 15, 0.45f));
        dl->AddImage(ImTextureRef((ImTextureID)view.texture), la, lb, ImVec2(0, 0), ImVec2(1, 1), IM_COL32_WHITE);
        live_shown = true;
      }
      dbg.shown = live_shown;
    }
    if (!live_shown) {
      ImTextureData* ctex = bank.csp_portrait(ckind, cp.costume);
      if (!ctex) ctex = bank.css_icon(ckind);
      assets::draw_hero_fighter_floating(dl, f_disp, ha, hb, ckind, cp.costume, ctex,
                                         port_cols[i], hero_alpha, cp.locked != 0);
    }

    // Smooth 48u bottom alpha-fade gradient melting the waist-up CSP cleanly into the twin-rail nameplate
    const float fade_top = bar_y1 - 48.0f * su;
    const float fade_mid = bar_y1 - 16.0f * su;
    dl->AddRectFilledMultiColor(ImVec2(clip_x0, fade_top), ImVec2(clip_x1, fade_mid),
                                theme::rgba(7, 13, 22, 0.0f), theme::rgba(7, 13, 22, 0.0f),
                                theme::rgba(7, 13, 22, 0.42f), theme::rgba(7, 13, 22, 0.42f));
    dl->AddRectFilledMultiColor(ImVec2(clip_x0, fade_mid), ImVec2(clip_x1, bar_y1),
                                theme::rgba(7, 13, 22, 0.42f), theme::rgba(7, 13, 22, 0.42f),
                                theme::rgba(7, 13, 22, 0.88f), theme::rgba(7, 13, 22, 0.88f));
    dl->PopClipRect();
  }

  // ---- LAYER 2: Top Header Bar (y = 0.055..0.110H, rail_left..rail_right) ----
  char mode_title[48];
  detail::format_css_mode_title(snap, mode_title, sizeof mode_title);
  const float title_sz = 36.0f * su;
  const float title_tr = 4.0f * su;
  const float title_y = g.y(0.056f);
  const float title_w = theme::measure_tracked(f_disp, title_sz, mode_title, title_tr);
  if (snap.css_hover_header == MU_RUI_CSS_HDR_BACK) {
    theme::draw_text_tracked(dl, f_disp, title_sz, ImVec2(css_rl, title_y),
                             theme::rgba(255, 110, 130, 0.25f), mode_title, title_tr, false);
  }
  theme::draw_text_tracked(dl, f_disp, title_sz, ImVec2(css_rl, title_y),
                           theme::ink_primary(1.0f), mode_title, title_tr, true);

  // Inline SINGLES / DOUBLES tabs in VS mode with smooth-gliding upward `▴` caret on 0.110H hairline
  const bool show_vs_tabs = !snap.css_is_online && !snap.is_online &&
                            (snap.css_mode_kind == MU_RUI_CSS_MODE_VS) &&
                            !snap.is_training && (snap.css_match_type != 1);
  if (show_vs_tabs) {
    const float tab_sz = 15.5f * su;
    const float tab_tr = 2.2f * su;
    const float tab_y = g.top_rail_y - 28.0f * su;
    const float singles_x = std::max(css_rl + title_w + 48.0f * su, g.x(MU_RUI_CSS_HDR_TEAMS_NX0) + 8.0f * su);
    const float singles_w = theme::measure_tracked(f_head, tab_sz, "SINGLES", tab_tr);
    const float doubles_x = singles_x + singles_w + 40.0f * su;
    const float doubles_w = theme::measure_tracked(f_head, tab_sz, "DOUBLES", tab_tr);

    if (snap.css_hover_header == MU_RUI_CSS_HDR_TEAMS) {
      dl->AddRectFilled(ImVec2(singles_x - 14.0f * su, g.y(0.054f)),
                        ImVec2(doubles_x + doubles_w + 14.0f * su, g.top_rail_y - 2.0f * su),
                        theme::rgba(255, 255, 255, 0.08f), 3.0f * su);
    }

    const bool is_doubles = (snap.css_is_teams != 0);
    theme::draw_text_tracked(dl, f_head, tab_sz, ImVec2(singles_x, tab_y),
                             is_doubles ? theme::ink_muted(0.50f) : theme::ink_primary(1.0f),
                             "SINGLES", tab_tr, true);
    theme::draw_text_tracked(dl, f_head, tab_sz, ImVec2(doubles_x, tab_y),
                             is_doubles ? theme::ink_primary(1.0f) : theme::ink_muted(0.50f),
                             "DOUBLES", tab_tr, true);

    const float target_cx = is_doubles ? (doubles_x + doubles_w * 0.5f) : (singles_x + singles_w * 0.5f);
    if (anim.css_tab_caret_x < 0.0f) anim.css_tab_caret_x = target_cx;
    else anim.css_tab_caret_x = theme::smooth_damp(anim.css_tab_caret_x, target_cx, 24.0f, dt);

    theme::draw_caret_up(dl, ImVec2(anim.css_tab_caret_x, g.top_rail_y),
                         11.0f * su, 6.0f * su, theme::ink_primary(1.0f));
  }

  // Compact uppercase rules summary aligned cleanly inside MU_RUI_CSS_HDR_RULES_NX0..NX1 (0.540..0.815)
  char rules_buf[96];
  if (snap.css_mode_kind == MU_RUI_CSS_MODE_1P_CLASSIC ||
      snap.css_mode_kind == MU_RUI_CSS_MODE_1P_ADVENTURE ||
      snap.css_mode_kind == MU_RUI_CSS_MODE_1P_ALLSTAR) {
    const unsigned st = snap.css_1p_stocks ? snap.css_1p_stocks : (snap.css_stocks ? snap.css_stocks : 3u);
    std::snprintf(rules_buf, sizeof rules_buf, "%s / %u STOCKS",
                  detail::difficulty_name(snap.css_1p_difficulty), st);
  } else if (snap.css_mode_kind == MU_RUI_CSS_MODE_TRAINING || snap.is_training || snap.css_match_type == 1) {
    std::snprintf(rules_buf, sizeof rules_buf, "FREE PRACTICE");
  } else if (snap.css_mode_kind == MU_RUI_CSS_MODE_TARGET_TEST) {
    std::snprintf(rules_buf, sizeof rules_buf, "BREAK 10 TARGETS");
  } else if (snap.css_mode_kind == MU_RUI_CSS_MODE_HOMERUN) {
    std::snprintf(rules_buf, sizeof rules_buf, "10 SECOND LAUNCH");
  } else if (snap.css_mode_kind == MU_RUI_CSS_MODE_MULTIMAN) {
    std::snprintf(rules_buf, sizeof rules_buf, "MULTI-MAN SURVIVAL");
  } else if (snap.css_mode == 0) {
    const unsigned tm = snap.css_time_minutes ? snap.css_time_minutes : 2u;
    std::snprintf(rules_buf, sizeof rules_buf, "TIME / %u MINUTES / NO ITEMS", tm);
  } else if (snap.css_mode == 2) {
    const unsigned tm = snap.css_time_minutes ? snap.css_time_minutes : 2u;
    std::snprintf(rules_buf, sizeof rules_buf, "COIN / %u MINUTES", tm);
  } else if (snap.css_mode == 3) {
    const unsigned tm = snap.css_time_minutes ? snap.css_time_minutes : 2u;
    std::snprintf(rules_buf, sizeof rules_buf, "BONUS / %u MINUTES", tm);
  } else {
    const unsigned st = snap.css_stocks ? snap.css_stocks : 4u;
    if (snap.css_time_minutes > 0) {
      std::snprintf(rules_buf, sizeof rules_buf, "%u STOCKS / %u MINUTES / NO ITEMS",
                    st, (unsigned)snap.css_time_minutes);
    } else {
      std::snprintf(rules_buf, sizeof rules_buf, "%u STOCKS / NO TIME LIMIT", st);
    }
  }
  const float rsz = 13.5f * su;
  const float rtr = 1.6f * su;
  const float rw = theme::measure_tracked(f_head, rsz, rules_buf, rtr);
  const float rules_y = g.top_rail_y - 24.0f * su;
  const float rules_right = g.x(MU_RUI_CSS_HDR_RULES_NX1) - 6.0f * su;
  const float rules_x = rules_right - rw;
  if (snap.css_hover_header == MU_RUI_CSS_HDR_RULES) {
    dl->AddRectFilled(ImVec2(rules_x - 10.0f * su, g.y(0.058f)),
                      ImVec2(rules_right + 8.0f * su, g.top_rail_y - 2.0f * su),
                      theme::rgba(255, 255, 255, 0.10f), 3.0f * su);
    dl->AddLine(ImVec2(rules_x - 10.0f * su, g.top_rail_y),
                ImVec2(rules_right + 8.0f * su, g.top_rail_y),
                theme::ink_primary(1.0f), std::max(2.0f, 2.5f * su));
  }
  theme::draw_text_tracked(dl, f_head, rsz, ImVec2(rules_x, rules_y),
                           snap.css_hover_header == MU_RUI_CSS_HDR_RULES
                               ? theme::ink_primary(1.0f)
                               : theme::ink_secondary(0.84f),
                           rules_buf, rtr, true);

  // Subtle top-right BACK target aligned cleanly inside MU_RUI_CSS_HDR_BACK_NX0..rail_right
  {
    const char* bk = "BACK";
    const float bkw = theme::measure_tracked(f_head, 13.0f * su, bk, 1.8f * su);
    const float bkx = css_rr - bkw;
    const bool hov_back = (snap.css_hover_header == MU_RUI_CSS_HDR_BACK);
    const float div_x = g.x(MU_RUI_CSS_HDR_BACK_NX0) + 4.0f * su;
    dl->AddLine(ImVec2(div_x, rules_y), ImVec2(div_x, g.top_rail_y - 8.0f * su),
                theme::hairline_soft(0.32f), 1.0f);
    if (hov_back) {
      dl->AddRectFilled(ImVec2(bkx - 12.0f * su, g.y(0.058f)),
                        ImVec2(css_rr + 4.0f * su, g.top_rail_y - 2.0f * su),
                        theme::gc_btn_b(0.26f), 3.0f * su);
      dl->AddLine(ImVec2(bkx - 12.0f * su, g.top_rail_y),
                  ImVec2(css_rr + 4.0f * su, g.top_rail_y),
                  theme::gc_btn_b(0.95f), std::max(2.0f, 2.5f * su));
    }
    theme::draw_text_tracked(dl, f_head, 13.0f * su, ImVec2(bkx, rules_y),
                             hov_back ? theme::ink_primary(1.0f) : theme::ink_muted(0.55f),
                             bk, 1.8f * su, true);
  }

  // Crisp full-width white top hairline at y = 0.110H
  theme::draw_hairline(dl, ImVec2(css_rl, g.top_rail_y), ImVec2(css_rr, g.top_rail_y),
                       0.86f, std::max(1.2f, 1.4f * su));

  // ---- Online CSS Status Overlay (sleek smoked-glass pill below top rail) ----
  if (snap.css_is_online) {
    const bool has_status = (snap.css_online_status[0] != '\0');
    const bool has_opp = (snap.css_online_opp_tag[0] != '\0');
    const bool has_rank = (snap.css_online_rank[0] != '\0');
    if (has_status || has_opp || has_rank || snap.css_online_searching) {
      char line[192] = {};
      if (has_status && has_opp) {
        std::snprintf(line, sizeof line, "%s   \xC2\xB7   VS %s", snap.css_online_status, snap.css_online_opp_tag);
      } else if (has_status) {
        std::snprintf(line, sizeof line, "%s", snap.css_online_status);
      } else if (has_opp) {
        std::snprintf(line, sizeof line, "OPPONENT: %s", snap.css_online_opp_tag);
      } else {
        std::snprintf(line, sizeof line, "SEARCHING FOR OPPONENT...");
      }
      if (has_rank) {
        const size_t cur_len = std::strlen(line);
        std::snprintf(line + cur_len, sizeof(line) - cur_len, "   \xC2\xB7   %s", snap.css_online_rank);
      }
      const float osz = 13.5f * su;
      const float otr = 1.4f * su;
      const float ow = theme::measure_tracked(f_head, osz, line, otr);
      const ImVec2 os = f_head->CalcTextSizeA(osz, FLT_MAX, 0.0f, line);
      const float pad_l = snap.css_online_searching ? 34.0f * su : 18.0f * su;
      const float pill_w = std::min(g.rail_w, ow + pad_l + 18.0f * su);
      const float pill_h = 30.0f * su;
      const float px0 = g.x(0.50f) - pill_w * 0.5f;
      const float py0 = g.top_rail_y + 12.0f * su;
      theme::draw_glass_panel(dl, ImVec2(px0, py0), ImVec2(px0 + pill_w, py0 + pill_h),
                              4.0f * su, 0.76f,
                              snap.css_online_searching ? theme::online_emerald(0.90f) : theme::frozen_cyan(0.80f),
                              2.0f * su);
      if (snap.css_online_searching) {
        detail::draw_online_dot(dl, ImVec2(px0 + 16.0f * su, py0 + pill_h * 0.5f), su, t, true, 1.0f);
      }
      theme::draw_text_tracked(dl, f_head, osz, ImVec2(px0 + pad_l, py0 + (pill_h - os.y) * 0.5f),
                               theme::ink_primary(0.96f), line, otr, true);
    }

    // Transient online quick-chat toast cleanly right-aligned below top rail
    if (snap.css_online_chat[0] != '\0') {
      const float csz = 13.5f * su;
      const float cw = theme::measure_tracked(f_body, csz, snap.css_online_chat, 0.6f * su);
      const ImVec2 cs = f_body->CalcTextSizeA(csz, FLT_MAX, 0.0f, snap.css_online_chat);
      const float tw = cw + 28.0f * su;
      const float th = 28.0f * su;
      const ImVec2 ta(css_rr - tw, g.top_rail_y + 48.0f * su);
      const ImVec2 tb(css_rr, ta.y + th);
      theme::draw_glass_panel(dl, ta, tb, 3.0f * su, 0.80f);
      dl->AddRectFilled(ta, ImVec2(ta.x + 2.5f * su, tb.y), theme::frozen_cyan(0.90f));
      theme::draw_text_tracked(dl, f_body, csz, ImVec2(ta.x + 14.0f * su, ta.y + (th - cs.y) * 0.5f),
                               theme::ink_primary(0.94f), snap.css_online_chat, 0.6f * su, true);
    }
  }

  // ---- LAYER 3: Floating Outlined Fighter Names + Open Twin-Rail Nameplates (0.608..0.652H) ----
  for (int i = 0; i < doors; ++i) {
    const auto& cp = snap.css_ports[i];
    float dnx0 = 0.0f, tog_nx1 = 0.0f, tag_nx1 = 0.0f, dnx1 = 0.0f;
    mu_rui_css_door_subzones(i, doors, &dnx0, &tog_nx1, &tag_nx1, &dnx1);
    const float dx0 = g.x(dnx0);
    const float dx1 = g.x(dnx1);
    const float dw = dx1 - dx0;

    // Determine if any human cursor tip hovers a subzone on this door
    int hovered_subzone = 0;
    for (int p = 0; p < 4; ++p) {
      if (snap.css_ports[p].kind != 0) continue;
      const float tip_nx = mu_rui_css_world_to_nx(snap.css_ports[p].hand_x + MU_RUI_CSS_HAND_TO_TIP_X);
      const float tip_ny = mu_rui_css_world_to_ny(snap.css_ports[p].hand_y + MU_RUI_CSS_HAND_TO_TIP_Y);
      if (tip_ny >= MU_RUI_CSS_NAMEPLATE_NY0 && tip_ny <= MU_RUI_CSS_NAMEPLATE_NY1 &&
          tip_nx >= dnx0 && tip_nx <= dnx1) {
        if (tip_nx < tog_nx1) hovered_subzone = 1;
        else if (tip_nx < tag_nx1) hovered_subzone = 2;
        else hovered_subzone = 3;
        break;
      }
    }

    // Open / inactive port: whisper-thin 1px muted gray baseline aligned to bottom rail (ZERO ugly boxes!)
    if (cp.kind == 3) {
      dl->AddLine(ImVec2(dx0, bar_y1), ImVec2(dx1, bar_y1),
                  hovered_subzone ? theme::ink_secondary(0.60f) : theme::hairline_soft(0.32f),
                  hovered_subzone ? std::max(1.4f, 1.6f * su) : 1.0f);
      if (hovered_subzone != 0) {
        const char* add_lbl = "CLICK TO ADD CPU";
        const float asz = 12.0f * su;
        const float aw = theme::measure_tracked(f_body, asz, add_lbl, 1.6f * su);
        theme::draw_text_tracked(dl, f_body, asz,
                                 ImVec2(dx0 + (dw - aw) * 0.5f, bar_y1 - 20.0f * su),
                                 theme::ink_secondary(0.76f), add_lbl, 1.6f * su, true);
      }
      continue;
    }

    const bool is_cpu = (cp.kind == 1);
    const int ckind = (cp.char_kind < 26) ? (int)cp.char_kind : -1;
    const ImU32 pcol = port_cols[i];
    const ImU32 pglow = port_glows[i];
    const float flash = 1.0f - theme::ease_out_cubic(anim.css_lock_settle_t[i]);

    // Floating outlined uppercase fighter name directly above nameplate (23_reel_css_card_macro.png)
    if (ckind >= 0) {
      const int n_costumes = (cp.costume_count > 0 && cp.costume_count <= 6)
                                 ? (int)cp.costume_count
                                 : theme::default_costume_count(ckind);
      const float pip_gap = 12.5f * su;
      const float pip_block_w = (float)(std::max(1, n_costumes) - 1) * pip_gap + 22.0f * su;
      const auto& fi = theme::fighter_info(ckind);
      const bool two_lines = (fi.line2 && fi.line2[0] != '\0');
      float name_sz = (doors <= 2) ? 44.0f * su : 36.0f * su;
      const float name_tr = (doors <= 2) ? 2.8f * su : 1.8f * su;
      const float max_name_w = std::max(60.0f * su, dw - pip_block_w - 10.0f * su);
      const float w1 = theme::measure_tracked(f_disp, name_sz, fi.line1, name_tr);
      const float w2 = two_lines ? theme::measure_tracked(f_disp, name_sz, fi.line2, name_tr) : 0.0f;
      const float widest = std::max(w1, w2);
      if (widest > max_name_w && widest > 1.0f) {
        name_sz *= (max_name_w / widest);
      }
      const ImU32 fill_col = theme::ink_primary(cp.locked ? 1.0f : 0.90f);
      const ImU32 out_col = theme::rgba(6, 10, 18, 0.88f);
      const float line_step = name_sz * 0.90f;
      const float base_y = two_lines ? (bar_y0 - line_step * 2.04f - 6.0f * su)
                                     : (bar_y0 - name_sz * 0.98f - 6.0f * su);
      theme::draw_text_outlined(dl, f_disp, name_sz, ImVec2(dx0, base_y),
                                fill_col, out_col, fi.line1, name_tr, 1.8f * su);
      if (two_lines) {
        theme::draw_text_outlined(dl, f_disp, name_sz, ImVec2(dx0, base_y + line_step),
                                  fill_col, out_col, fi.line2, name_tr, 1.8f * su);
      }

      // Exact costume pips (4/5/6) colored with fighter_costume_swatch seated cleanly above top rail
      const float pip_y = bar_y0 - 11.0f * su;
      const float pip_right = dx1 - 6.0f * su;
      for (int c = 0; c < n_costumes; ++c) {
        const float px = pip_right - (float)(n_costumes - 1 - c) * pip_gap;
        const bool cur = (c == (int)cp.costume);
        const ImU32 sw = theme::fighter_costume_swatch(ckind, c, cur ? 1.0f : 0.65f);
        dl->AddCircleFilled(ImVec2(px, pip_y), (cur ? 5.2f : 3.4f) * su, theme::rgba(5, 8, 15, 0.72f), 14);
        dl->AddCircleFilled(ImVec2(px, pip_y), (cur ? 4.0f : 2.5f) * su, sw, 14);
        if (cur) {
          dl->AddCircle(ImVec2(px, pip_y), 5.0f * su, theme::ink_primary(0.96f), 16, std::max(1.0f, 1.3f * su));
        }
      }
    } else if (cp.sel_icon == 25) {
      const float name_sz = (doors <= 2) ? 40.0f * su : 28.0f * su;
      theme::draw_text_outlined(dl, f_disp, name_sz, ImVec2(dx0, bar_y0 - name_sz - 6.0f * su),
                                theme::ink_primary(0.92f), theme::rgba(6, 10, 18, 0.85f),
                                "RANDOM", 2.5f * su, 1.8f * su);
    } else {
      const float ssz = 14.0f * su;
      theme::draw_text_tracked(dl, f_head, ssz, ImVec2(dx0, bar_y0 - 22.0f * su),
                               theme::ink_muted(0.65f), "SELECT FIGHTER", 2.0f * su, true);
    }

    // Open Twin-Rail Nameplate Bar (NO side borders! Smoked-glass port-tinted fill + 2px top/bottom rails)
    const ImVec2 ba(dx0, bar_y0);
    const ImVec2 bb(dx1, bar_y1);
    dl->AddRectFilled(ba, bb, theme::rgba(6, 10, 18, 0.56f));
    dl->AddRectFilled(ba, bb, theme::with_alpha(pcol, cp.locked ? 0.24f : 0.16f));
    dl->AddRectFilledMultiColor(ba, ImVec2(bb.x, ba.y + (bar_y1 - bar_y0) * 0.45f),
                                theme::rgba(255, 255, 255, 0.06f), theme::rgba(255, 255, 255, 0.06f),
                                theme::rgba(255, 255, 255, 0.0f), theme::rgba(255, 255, 255, 0.0f));

    // Subtle interactive subzone hover wash
    if (hovered_subzone == 1) {
      dl->AddRectFilled(ba, ImVec2(g.x(tog_nx1), bar_y1), theme::rgba(255, 255, 255, 0.10f));
    } else if (hovered_subzone == 2) {
      dl->AddRectFilled(ImVec2(g.x(tog_nx1), bar_y0), ImVec2(g.x(tag_nx1), bar_y1), theme::rgba(255, 255, 255, 0.10f));
    } else if (hovered_subzone == 3 && snap.css_is_teams) {
      dl->AddRectFilled(ImVec2(g.x(tag_nx1), bar_y0), bb, theme::rgba(255, 255, 255, 0.14f));
    }

    // Top & bottom 2px port-colored rails with 140ms white lock-in flash
    const ImU32 rail_col = theme::lerp_color(pcol, theme::ink_primary(1.0f), flash * 0.92f);
    const float rail_th = std::max(1.6f, 2.0f * su);
    if (cp.locked || flash > 0.02f) {
      const ImU32 glow_c = theme::with_alpha(pglow, (0.20f + 0.35f * flash));
      dl->AddLine(ImVec2(dx0, bar_y0), ImVec2(dx1, bar_y0), glow_c, rail_th + 3.0f * su);
      dl->AddLine(ImVec2(dx0, bar_y1), ImVec2(dx1, bar_y1), glow_c, rail_th + 3.0f * su);
    }
    dl->AddLine(ImVec2(dx0, bar_y0), ImVec2(dx1, bar_y0), rail_col, rail_th);
    dl->AddLine(ImVec2(dx0, bar_y1), ImVec2(dx1, bar_y1), rail_col, rail_th);

    // Right-side 3 stacked horizontal port-colored `≡` stripes (exact match to 22/23_reel macros!)
    const float st_w = 18.0f * su;
    const float st_h = 3.6f * su;
    const float st_gap = 4.0f * su;
    const float st_total_h = 3.0f * st_h + 2.0f * st_gap;
    const float st_x0 = dx1 - 6.0f * su - st_w;
    const float st_y0 = bar_cy - st_total_h * 0.5f;
    const float st_alpha = cp.locked ? 1.0f : (hovered_subzone == 3 && snap.css_is_teams ? 0.95f : 0.58f);
    const ImU32 st_col = theme::lerp_color(theme::with_alpha(pcol, st_alpha),
                                           theme::ink_primary(1.0f), flash * 0.75f);
    for (int s = 0; s < 3; ++s) {
      const float sy = st_y0 + (float)s * (st_h + st_gap);
      dl->AddRectFilled(ImVec2(st_x0, sy), ImVec2(st_x0 + st_w, sy + st_h), st_col);
    }

    // Subtle left HMN/CPU mode cue (brightens when hovering zone 1) + HC badge if active
    float left_pill_end = dx0 + 8.0f * su;
    if (hovered_subzone == 1) {
      const char* kind_lbl = is_cpu ? "CPU" : "HMN";
      const float ksz = 11.0f * su;
      const ImVec2 ks = f_body->CalcTextSizeA(ksz, FLT_MAX, 0.0f, kind_lbl);
      theme::draw_text_tracked(dl, f_body, ksz, ImVec2(dx0 + 8.0f * su, bar_cy - ks.y * 0.5f),
                               theme::ink_primary(0.92f), kind_lbl, 1.0f * su, false);
      left_pill_end = dx0 + 8.0f * su + ks.x + 8.0f * su;
    }
    if (cp.handicap_active != 0) {
      char hc[12];
      std::snprintf(hc, sizeof hc, "HC %u", (unsigned)std::clamp<int>(cp.handicap_level, 1, 9));
      const float hsz = 11.0f * su;
      const float hw_t = theme::measure_tracked(f_body, hsz, hc, 0.8f * su);
      const ImVec2 hs = f_body->CalcTextSizeA(hsz, FLT_MAX, 0.0f, hc);
      const ImVec2 ha(left_pill_end, bar_cy - 9.5f * su);
      const ImVec2 hb(left_pill_end + hw_t + 10.0f * su, bar_cy + 9.5f * su);
      dl->AddRectFilled(ha, hb, theme::rgba(8, 14, 24, 0.72f), 2.0f * su);
      dl->AddRect(ha, hb, theme::glass_edge(0.26f), 2.0f * su, 0, 1.0f);
      theme::draw_text_tracked(dl, f_body, hsz, ImVec2(ha.x + 5.0f * su, bar_cy - hs.y * 0.5f),
                               theme::ink_primary(0.90f), hc, 0.8f * su, false);
    }

    // Center nameplate text (nametag / online tag / CPU LV. X / PLAYER N)
    char bar_lbl[40];
    if (cp.nametag[0] != '\0') {
      std::snprintf(bar_lbl, sizeof bar_lbl, "%s", cp.nametag);
    } else if (snap.css_is_online && i == 0 && snap.css_online_local_tag[0] != '\0') {
      std::snprintf(bar_lbl, sizeof bar_lbl, "%s", snap.css_online_local_tag);
    } else if (snap.css_is_online && i == 1 && snap.css_online_opp_tag[0] != '\0') {
      std::snprintf(bar_lbl, sizeof bar_lbl, "%s", snap.css_online_opp_tag);
    } else if (is_cpu) {
      std::snprintf(bar_lbl, sizeof bar_lbl, "CPU LV.%u", (unsigned)std::max<uint8_t>(1, cp.cpu_level));
    } else {
      std::snprintf(bar_lbl, sizeof bar_lbl, "PLAYER %d", i + 1);
    }
    const float bsz = (doors <= 2 ? 15.5f : 14.0f) * su;
    const float btr = (doors <= 2 ? 2.0f : 1.4f) * su;
    const float blw = theme::measure_tracked(f_head, bsz, bar_lbl, btr);
    const ImVec2 bls = f_head->CalcTextSizeA(bsz, FLT_MAX, 0.0f, bar_lbl);
    const float text_cx = dx0 + (dw - 22.0f * su) * 0.5f;
    theme::draw_text_tracked(dl, f_head, bsz, ImVec2(text_cx - blw * 0.5f, bar_cy - bls.y * 0.5f),
                             theme::ink_primary(1.0f), bar_lbl, btr, true);

    // Inline CPU Level Slider (when CPU port drags LV. 1..9)
    if (is_cpu && cp.cpu_slider_open != 0) {
      const float sx0 = g.x(tog_nx1);
      const float sx1 = g.x(tag_nx1);
      const float sp_h = 30.0f * su;
      const ImVec2 sa(sx0 - 8.0f * su, bar_y0 - sp_h - 6.0f * su);
      const ImVec2 sb(sx1 + 8.0f * su, bar_y0 - 6.0f * su);
      theme::draw_glass_panel(dl, sa, sb, 4.0f * su, 0.90f, pcol, 2.0f * su);

      const int lvl = std::clamp<int>(cp.cpu_level, 1, 9);
      const float track_x0 = sa.x + 12.0f * su;
      const float track_x1 = sb.x - 52.0f * su;
      const float track_y = 0.5f * (sa.y + sb.y);
      const float frac = (float)(lvl - 1) / 8.0f;
      const float knob_x = track_x0 + (track_x1 - track_x0) * frac;

      dl->AddLine(ImVec2(track_x0, track_y), ImVec2(track_x1, track_y), theme::hairline_soft(0.35f), 2.5f * su);
      dl->AddLine(ImVec2(track_x0, track_y), ImVec2(knob_x, track_y), pcol, 3.0f * su);
      for (int tk = 0; tk < 9; ++tk) {
        const float tx = track_x0 + (track_x1 - track_x0) * ((float)tk / 8.0f);
        dl->AddLine(ImVec2(tx, track_y - 4.0f * su), ImVec2(tx, track_y + 4.0f * su),
                    tk < lvl ? theme::ink_primary(0.85f) : theme::hairline_soft(0.40f), 1.0f);
      }
      dl->AddCircleFilled(ImVec2(knob_x, track_y), 5.5f * su, theme::ink_primary(1.0f), 16);
      dl->AddCircle(ImVec2(knob_x, track_y), 5.5f * su, pcol, 16, 1.5f * su);

      char lv_s[10];
      std::snprintf(lv_s, sizeof lv_s, "LV.%d", lvl);
      const ImVec2 lvs = f_head->CalcTextSizeA(12.5f * su, FLT_MAX, 0.0f, lv_s);
      theme::draw_text_tracked(dl, f_head, 12.5f * su,
                               ImVec2(track_x1 + 10.0f * su, track_y - lvs.y * 0.5f),
                               theme::ink_primary(1.0f), lv_s, 0.8f * su, false);
    }

    // Sleek Nametag Dropdown Panel cleanly above nameplate
    if (cp.tag_dropdown_open != 0) {
      const int cnt = std::clamp<int>(cp.tag_dropdown_count, 0, 8);
      const float row_h = 26.0f * su;
      const float hdr_h = 24.0f * su;
      const float drop_w = std::max(188.0f * su, g.x(tag_nx1) - g.x(tog_nx1) + 20.0f * su);
      const float drop_h = hdr_h + (float)std::max(1, cnt) * row_h + 10.0f * su;
      const float d_cx = 0.5f * (g.x(tog_nx1) + g.x(tag_nx1));
      const ImVec2 da(std::clamp(d_cx - drop_w * 0.5f, css_rl, css_rr - drop_w),
                      bar_y0 - drop_h - 8.0f * su);
      const ImVec2 db(da.x + drop_w, bar_y0 - 8.0f * su);
      theme::draw_glass_panel(dl, da, db, 4.0f * su, 0.90f, pcol, 2.0f * su);

      theme::draw_text_tracked(dl, f_body, 11.0f * su, ImVec2(da.x + 12.0f * su, da.y + 7.0f * su),
                               theme::ink_muted(0.85f), "NAME TAG", 1.8f * su, false);
      dl->AddLine(ImVec2(da.x + 10.0f * su, da.y + hdr_h), ImVec2(db.x - 10.0f * su, da.y + hdr_h),
                  theme::hairline_soft(0.28f), 1.0f);

      for (int r = 0; r < cnt; ++r) {
        const float ry = da.y + hdr_h + 4.0f * su + (float)r * row_h;
        const float rcy = ry + row_h * 0.5f;
        const bool rsel = (r == (int)cp.tag_dropdown_sel);
        if (rsel) {
          dl->AddRectFilledMultiColor(ImVec2(da.x + 4.0f * su, ry + 1.0f * su),
                                      ImVec2(db.x - 4.0f * su, ry + row_h - 1.0f * su),
                                      theme::with_alpha(pcol, 0.28f), theme::with_alpha(pcol, 0.04f),
                                      theme::with_alpha(pcol, 0.04f), theme::with_alpha(pcol, 0.24f));
          theme::draw_cursor_tri(dl, ImVec2(da.x + 12.0f * su, rcy), 6.0f * su, theme::ink_primary(1.0f));
        }
        const char* entry = cp.tag_dropdown_entries[r][0] ? cp.tag_dropdown_entries[r] : "---";
        const float esz = 14.0f * su;
        const ImVec2 es = f_head->CalcTextSizeA(esz, FLT_MAX, 0.0f, entry);
        theme::draw_text_tracked(dl, f_head, esz,
                                 ImVec2(da.x + (rsel ? 26.0f : 20.0f) * su, rcy - es.y * 0.5f),
                                 rsel ? theme::ink_primary(1.0f) : theme::ink_secondary(0.76f),
                                 entry, 1.2f * su, false);
      }
    }
  }

  // ---- LAYER 4: Centered Clean 2x13 Roster Grid (exact mu_rui_css_slot_rect_norm, ZERO face text!) ----
  // Pass 0 draws resting tiles; Pass 1 draws hovered/locked tiles on top so hover scale pop never clips behind neighbors.
  for (int pass = 0; pass < 2; ++pass) {
    for (int slot = 0; slot < MU_RUI_CSS_SLOTS; ++slot) {
      const int col = slot % MU_RUI_CSS_COLS;
      const int icon_idx = (int)mu_rui_css_slot_to_icon(slot);
      const int ckind = theme::css_icon_to_ckind(icon_idx);
      const bool unlocked = (icon_idx == 25) || (snap.css_unlocked_mask == 0u) ||
                            (((snap.css_unlocked_mask >> icon_idx) & 1u) != 0u);

      int hovered_port = -1;
      int locked_port = -1;
      for (int p = 0; p < doors; ++p) {
        if (snap.css_ports[p].kind == 3) continue;
        if ((int)snap.css_ports[p].sel_icon == icon_idx) {
          if (snap.css_ports[p].locked) locked_port = p;
          else hovered_port = p;
        }
      }
      const bool elevated = (hovered_port >= 0 || locked_port >= 0);
      if ((pass == 0 && elevated) || (pass == 1 && !elevated)) continue;

      if (pass == 0 || elevated) {
        anim.css_tile_hover[slot] = theme::smooth_damp(anim.css_tile_hover[slot],
                                                       (hovered_port >= 0) ? 1.0f : 0.0f, 22.0f, dt);
      }

      // 220ms staggered left-to-right column reveal
      const float col_delay = (float)col * 0.032f;
      const float tile_ep = theme::ease_out_cubic(
          std::clamp((anim.css_enter_t - col_delay) / (1.0f - 12.0f * 0.032f), 0.0f, 1.0f));
      if (tile_ep <= 0.01f) continue;

      float cnx0 = 0.0f, cny0 = 0.0f, cnx1 = 0.0f, cny1 = 0.0f;
      mu_rui_css_slot_rect_norm(slot, &cnx0, &cny0, &cnx1, &cny1);
      const float cell_x0 = g.x(cnx0), cell_y0 = g.y(cny0);
      const float cell_x1 = g.x(cnx1), cell_y1 = g.y(cny1);
      const float cell_w = cell_x1 - cell_x0;
      const float cell_h = cell_y1 - cell_y0;
      const float base_s = std::max(12.0f, std::min(cell_w, cell_h) - 10.0f * su);
      const float pop_scale = 1.0f + 0.06f * anim.css_tile_hover[slot];
      const float half_s = base_s * 0.5f * pop_scale;
      const float tcx = 0.5f * (cell_x0 + cell_x1);
      const float tcy = 0.5f * (cell_y0 + cell_y1) + (1.0f - tile_ep) * 12.0f * su;

      const ImVec2 ta(tcx - half_s, tcy - half_s);
      const ImVec2 tb(tcx + half_s, tcy + half_s);

      // Soft ambient drop shadow beneath hovered tile
      if (anim.css_tile_hover[slot] > 0.02f) {
        const float ha = anim.css_tile_hover[slot] * tile_ep;
        dl->AddRectFilled(ImVec2(ta.x - 3.0f * su, ta.y - 3.0f * su),
                          ImVec2(tb.x + 3.0f * su, tb.y + 5.0f * su),
                          theme::rgba(0, 3, 8, 0.52f * ha), 2.0f * su);
        dl->AddRect(ImVec2(ta.x - 2.0f * su, ta.y - 2.0f * su),
                    ImVec2(tb.x + 2.0f * su, tb.y + 2.0f * su),
                    theme::rgba(255, 255, 255, 0.28f * ha), 2.0f * su, 0, 3.0f * su);
      }

      if (icon_idx == 25) {
        // Slot 25 (RANDOM): obsidian square with crisp 2px white border + bold centered "?"
        dl->AddRectFilled(ta, tb, theme::rgba(16, 22, 34, 0.84f * tile_ep));
        const float qsz = base_s * 0.56f * pop_scale;
        const ImVec2 qs = f_disp->CalcTextSizeA(qsz, FLT_MAX, 0.0f, "?");
        theme::draw_text_tracked(dl, f_disp, qsz,
                                 ImVec2(tcx - qs.x * 0.5f, tcy - qs.y * 0.5f - 1.0f * su),
                                 theme::ink_primary(0.96f * tile_ep), "?", 0.0f, true);
      } else {
        // Pure square character portrait art — ZERO text labels over character faces!
        ImTextureData* ctex = bank.css_icon(ckind);
        assets::draw_fighter_portrait_card(dl, f_head, ta, tb, ckind, 0, ctex,
                                           (unlocked ? 1.0f : 0.25f) * tile_ep, false);
      }

      // Crisp white portrait borders (bright white glow on hover, subtle port outer halo when locked)
      if (locked_port >= 0) {
        dl->AddRect(ImVec2(ta.x - 1.5f * su, ta.y - 1.5f * su),
                    ImVec2(tb.x + 1.5f * su, tb.y + 1.5f * su),
                    theme::with_alpha(port_glows[locked_port], 0.45f * tile_ep), 0.0f, 0, 2.8f * su);
        dl->AddRect(ta, tb, theme::ink_primary(1.0f * tile_ep), 0.0f, 0, std::max(1.8f, 2.2f * su));
      } else if (hovered_port >= 0) {
        dl->AddRect(ta, tb, theme::ink_primary(1.0f * tile_ep), 0.0f, 0, std::max(2.0f, 2.4f * su));
      } else {
        const float ba = (icon_idx == 25) ? 0.90f : 0.78f;
        const float bth = (icon_idx == 25) ? std::max(1.6f, 2.0f * su) : std::max(1.4f, 1.8f * su);
        dl->AddRect(ta, tb, theme::ink_primary(ba * tile_ep), 0.0f, 0, bth);
      }
    }
  }

  // ---- LAYER 5: Circular Metallic P1..P4/CP Medallions & Exact Reticles (mu_rui_css_world_to_nx/ny) ----
  auto css_world_to_px = [&](float wx, float wy) -> ImVec2 {
    const float nx = std::clamp(mu_rui_css_world_to_nx(wx), 0.0f, 1.0f);
    const float ny = std::clamp(mu_rui_css_world_to_ny(wy), 0.0f, 1.0f);
    return g.pt(nx, ny);
  };

  for (int i = 0; i < doors; ++i) {
    const auto& cp = snap.css_ports[i];
    if (cp.kind == 3) continue;
    const bool is_cpu = (cp.kind == 1);
    const ImU32 pcol = port_cols[i];
    const ImU32 pglow = port_glows[i];
    char tok[8];
    if (is_cpu) std::snprintf(tok, sizeof tok, "CP");
    else std::snprintf(tok, sizeof tok, "P%d", i + 1);

    const ImVec2 ppos = css_world_to_px(cp.puck_x, cp.puck_y);
    detail::draw_css_medallion(dl, f_head, ppos, su, pcol, pglow, tok, 1.0f);

    if (!is_cpu) {
      // When holding puck, center the reticle directly on the puck (no awkward diagonal double-circle!).
      // When free-roaming, map pointer tip (hand_x + 2.7, hand_y - 2.0) 1:1 with mu_rui_css_hit_header/door.
      const ImVec2 rpos = cp.holding_puck
                              ? ppos
                              : css_world_to_px(cp.hand_x + MU_RUI_CSS_HAND_TO_TIP_X,
                                                cp.hand_y + MU_RUI_CSS_HAND_TO_TIP_Y);
      const float hr = cp.holding_puck ? 22.5f * su : 13.0f * su;
      dl->AddCircle(rpos, hr + 2.0f * su, theme::with_alpha(pglow, 0.48f), 32, std::max(1.8f, 2.4f * su));
      dl->AddCircle(rpos, hr, theme::ink_primary(0.92f), 32, std::max(1.4f, 1.8f * su));
      if (!cp.holding_puck) {
        dl->AddCircleFilled(rpos, 2.2f * su, theme::ink_primary(0.96f), 12);
      }
    }
  }

  // ---- LAYER 6: Full-Width Translucent Crimson "READY TO FIGHT" Sweep (y = 0.257..0.405H, 0..W) ----
  anim.ready_banner_alpha = detail::step_linear(anim.ready_banner_alpha,
                                                snap.css_ready_to_fight ? 1.0f : 0.0f,
                                                snap.css_ready_to_fight ? 0.11f : 0.12f, dt);
  if (anim.ready_banner_alpha > 0.01f) {
    const float a = theme::ease_out_cubic(anim.ready_banner_alpha);
    const float txt_a = std::clamp(a * 1.35f, 0.0f, 1.0f);
    const float ry0 = g.y(0.257f);
    const float ry1 = g.y(0.405f);
    const float rcy = 0.5f * (ry0 + ry1);
    const float half_h = 0.5f * (ry1 - ry0) * a;
    const ImVec2 b0(pic_min.x, rcy - half_h);
    const ImVec2 b1(pic_max.x, rcy + half_h);
    const float mid_x = 0.5f * (pic_min.x + pic_max.x);

    // Rich deep tournament crimson sweep (196, 16, 46 @ 0.84 peak alpha -> 156, 10, 36 @ 0.74 edges)
    const ImU32 edge_red = theme::rgba(156, 10, 36, 0.74f * a);
    const ImU32 core_red = theme::rgba(196, 16, 46, 0.84f * a);
    dl->AddRectFilledMultiColor(b0, ImVec2(mid_x, b1.y), edge_red, core_red, core_red, edge_red);
    dl->AddRectFilledMultiColor(ImVec2(mid_x, b0.y), b1, core_red, edge_red, edge_red, core_red);

    // Periodic animated diagonal light-sheen glint every 2.4s
    const float sheen_cycle = std::fmod(std::max(0.0f, t), 2.4f);
    if (sheen_cycle < 0.65f) {
      const float sp = theme::ease_in_out_cubic(sheen_cycle / 0.65f);
      const float sx = pic_min.x - g.W * 0.15f + sp * (g.W * 1.30f);
      const float sw = 120.0f * su;
      const float skew = 68.0f * su;
      dl->PushClipRect(b0, b1, true);
      const ImVec2 quad[4] = {
        ImVec2(sx, b0.y),
        ImVec2(sx + sw, b0.y),
        ImVec2(sx + sw - skew, b1.y),
        ImVec2(sx - skew, b1.y)
      };
      dl->AddConvexPolyFilled(quad, 4, theme::rgba(255, 255, 255, 0.12f * a));
      dl->PopClipRect();
    }

    // Softened subtle specular edge hairlines (0.18f)
    dl->AddLine(b0, ImVec2(b1.x, b0.y), theme::rgba(255, 255, 255, 0.18f * a), std::max(1.0f, 1.3f * su));
    dl->AddLine(ImVec2(b0.x, b1.y), b1, theme::rgba(255, 255, 255, 0.18f * a), std::max(1.0f, 1.3f * su));

    // Giant pure #FFFFFF "READY TO FIGHT" (66u, +12u) with crisp dark shadow + visible ">> PRESS START <<"
    const float cx = g.x(0.50f);
    const char* rtf = "READY TO FIGHT";
    const float rsz_main = 66.0f * su;
    const float rtr_main = 12.0f * su;
    const float rtw = theme::measure_tracked(f_disp, rsz_main, rtf, rtr_main);
    const ImVec2 rtf_pos(cx - rtw * 0.5f, rcy - 46.0f * su);
    theme::draw_text_tracked(dl, f_disp, rsz_main, ImVec2(rtf_pos.x, rtf_pos.y + 3.0f * su),
                             theme::rgba(0, 3, 8, 0.45f * txt_a), rtf, rtr_main, false);
    theme::draw_text_tracked(dl, f_disp, rsz_main, rtf_pos,
                             IM_COL32(255, 255, 255, (int)(255.0f * txt_a)), rtf, rtr_main, true);

    const float conv = 0.5f + 0.5f * std::sin(t * 5.2f);
    const float chev_gap = (6.0f + 7.0f * (1.0f - conv)) * su;
    const float ps_alpha = (0.88f + 0.12f * conv) * txt_a;
    const ImU32 ps_col = IM_COL32(255, 255, 255, (int)(255.0f * ps_alpha));
    const float psz = 15.0f * su;
    const float ptr = 4.2f * su;
    const char* ps_core = "PRESS START";
    const float core_w = theme::measure_tracked(f_head, psz, ps_core, ptr);
    const float chev_w = theme::measure_tracked(f_head, psz, ">>", 1.0f * su);
    const float ps_y = rcy + 27.0f * su;
    theme::draw_text_tracked(dl, f_head, psz, ImVec2(cx - core_w * 0.5f, ps_y),
                             ps_col, ps_core, ptr, true);
    theme::draw_text_tracked(dl, f_head, psz, ImVec2(cx - core_w * 0.5f - chev_gap - chev_w, ps_y),
                             ps_col, ">>", 1.0f * su, true);
    theme::draw_text_tracked(dl, f_head, psz, ImVec2(cx + core_w * 0.5f + chev_gap, ps_y),
                             ps_col, "<<", 1.0f * su, true);
  }

  // ---- LAYER 7: Universal Bottom Hairline (0.891H) & Accurate Outlined Footer Prompts (0.916H) ----
  theme::draw_hairline(dl, ImVec2(css_rl, g.bot_rail_y), ImVec2(css_rr, g.bot_rail_y),
                       0.86f, std::max(1.2f, 1.4f * su));

  const float fy = g.footer_y;
  float px = css_rl;
  px += theme::draw_gc_prompt_1080(dl, f_body, ImVec2(px, fy), su, theme::GcButton::A, "Select", 1.0f);
  px += theme::draw_gc_prompt_1080(dl, f_body, ImVec2(px, fy), su, theme::GcButton::B, "Back (Hold)", 1.0f);
  // "(X) OR (Y) Color Change" (exact match to 08_css_both_picked.png)
  px += theme::draw_gc_ring_1080(dl, f_body, ImVec2(px, fy), su, theme::GcButton::X, 1.0f);
  {
    const float or_sz = 12.0f * su;
    const ImVec2 or_s = f_body->CalcTextSizeA(or_sz, FLT_MAX, 0.0f, "OR");
    px += 6.0f * su;
    theme::draw_text_tracked(dl, f_body, or_sz, ImVec2(px, fy - or_s.y * 0.5f),
                             theme::ink_muted(0.85f), "OR", 0.5f * su, true);
    px += or_s.x + 6.0f * su;
  }
  px += theme::draw_gc_prompt_1080(dl, f_body, ImVec2(px, fy), su, theme::GcButton::Y, "Color Change", 1.0f);

  // Online Warm-Up prompt when available (NEVER falsely claim Z = Team Color offline!)
  if (snap.css_online_can_warmup != 0) {
    px += theme::draw_gc_ring_1080(dl, f_body, ImVec2(px, fy), su, theme::GcButton::L, 1.0f);
    const float plus_sz = 13.0f * su;
    const ImVec2 plus_s = f_body->CalcTextSizeA(plus_sz, FLT_MAX, 0.0f, "+");
    px += 4.0f * su;
    theme::draw_text_tracked(dl, f_body, plus_sz, ImVec2(px, fy - plus_s.y * 0.5f),
                             theme::ink_muted(0.88f), "+", 0.0f, true);
    px += plus_s.x + 4.0f * su;
    theme::draw_gc_prompt_1080(dl, f_body, ImVec2(px, fy), su, theme::GcButton::R, "Hold to Warm Up", 1.0f);
  }

  // Optional right-aligned local online tag on CSS footer
  if (snap.css_is_online && snap.css_online_local_tag[0] != '\0') {
    const float tsz = 14.5f * su;
    const float tw = theme::measure_tracked(f_head, tsz, snap.css_online_local_tag, 1.2f * su);
    const ImVec2 ts = f_head->CalcTextSizeA(tsz, FLT_MAX, 0.0f, snap.css_online_local_tag);
    const float tx = css_rr - tw;
    theme::draw_text_tracked(dl, f_head, tsz, ImVec2(tx, fy - ts.y * 0.5f),
                             theme::ink_primary(0.92f), snap.css_online_local_tag, 1.2f * su, true);
    detail::draw_online_dot(dl, ImVec2(tx - 13.0f * su, fy), su, t, true, 1.0f);
  }

  // Tests (MELEE_TEST_RUI_LIVE3D_MATTE=1): the live fighter's coverage, measurable in a capture: its
  // rectangle in white with the view's alpha in black on top of everything (live-3d.md L-A, 1).
  static const bool matte = [] { const char* v = std::getenv("MELEE_TEST_RUI_LIVE3D_MATTE"); return v && *v == '1'; }();
  const auto& live_dbg = live_door_debug();
  if (matte && live_dbg.shown && live_dbg.texture) {
    const float fb = ImGui::GetIO().DisplayFramebufferScale.x > 0.0f ? ImGui::GetIO().DisplayFramebufferScale.x : 1.0f;
    const ImVec2 la(live_dbg.x0 / fb, live_dbg.y0 / fb), lb(live_dbg.x1 / fb, live_dbg.y1 / fb);
    dl->PushClipRect(la, lb, false);
    dl->AddRectFilled(la, lb, IM_COL32_WHITE);
    dl->AddImage(ImTextureRef((ImTextureID)live_dbg.texture), la, lb, ImVec2(0, 0), ImVec2(1, 1), IM_COL32(0, 0, 0, 255));
    dl->PopClipRect();
  }
}

// ============================================================================================
// 4. STAGE SELECT SCREEN (11_sss_full.png / 13_sss_loading.png / 24_reel_sss_selected_fd.png)
// ============================================================================================
inline void draw_sss(ImDrawList* dl, const theme::Fonts& fonts, assets::DiscAssetBank& bank,
                     MenuAnimState& anim, const MuRedesignedUiSnapshot& snap,
                     ImVec2 pic_min, ImVec2 pic_max, float u, float t, float dt) {
  (void)u;
  const theme::SwissGrid g = theme::compute_swiss_grid(pic_min, pic_max);
  const float su = g.u;
  const float sss_rl = g.x(MU_RUI_RAIL_LEFT);
  const float sss_rr = g.x(MU_RUI_RAIL_RIGHT);

  // Detect fresh entry into SSS for smooth 220ms staggered entrance
  const bool entered_sss = (t < anim.sss_last_clock) || ((t - anim.sss_last_clock) > 0.35f) ||
                           (snap.frame_counter > 0 && anim.sss_last_fc > 0 && snap.frame_counter > anim.sss_last_fc + 10);
  if (entered_sss) {
    anim.sss_enter_t = 0.0f;
    anim.sss_dim_t = 0.0f;
    anim.sss_last_struck_mask = snap.sss_struck_mask;
    for (int i = 0; i < 30; ++i) {
      anim.sss_hover_lift[i] = 0.0f;
      anim.sss_strike_anim[i] = (((snap.sss_struck_mask >> i) & 1u) != 0u) ? 1.0f : 0.0f;
    }
  }
  anim.sss_last_clock = t;
  anim.sss_last_fc = snap.frame_counter;
  anim.sss_enter_t = detail::step_linear(anim.sss_enter_t, 1.0f, 0.22f, dt);

  // Respect snap.sss_hover_valid on v2 snapshots (fallback cleanly if legacy v1 snapshot)
  const bool hover_valid = ((snap.sss_hover_valid != 0) ||
                            (snap.snapshot_version < 2u && snap.sss_hovered_index < 30)) &&
                           (snap.sss_hovered_index < 30);
  const int hovered = hover_valid ? (int)snap.sss_hovered_index : -1;
  const bool is_loading = (snap.sss_confirmed != 0 || snap.sss_loading != 0);

  // Track newly struck stages for 120ms crimson diagonal X draw-in
  for (int i = 0; i < 30; ++i) {
    const bool struck = (((snap.sss_struck_mask >> i) & 1u) != 0u);
    const bool was_struck = (((anim.sss_last_struck_mask >> i) & 1u) != 0u);
    if (struck && !was_struck) {
      anim.sss_strike_anim[i] = 0.0f;
    }
    anim.sss_strike_anim[i] = detail::step_linear(anim.sss_strike_anim[i], struck ? 1.0f : 0.0f, 0.12f, dt);
  }
  anim.sss_last_struck_mask = snap.sss_struck_mask;

  // Track full-bleed background stage cross-fade (220ms + 1.03x -> 1.00x settle)
  const int bg_target = hover_valid ? hovered : ((is_loading && snap.sss_hovered_index < 30) ? (int)snap.sss_hovered_index : -1);
  if (bg_target >= 0 && bg_target != anim.sss_cur_bg_icon) {
    anim.sss_prev_bg_icon = anim.sss_cur_bg_icon;
    anim.sss_cur_bg_icon = bg_target;
    anim.sss_bg_fade_t = 0.0f;
  }
  anim.sss_bg_fade_t = detail::step_linear(anim.sss_bg_fade_t, 1.0f, 0.22f, dt);
  const float bg_ep = theme::ease_out_cubic(anim.sss_bg_fade_t);

  // ---- LAYER 1: Full-Bleed Hovered Stage Showcase (Upper 55%+ unobstructed!) ----
  const int display_icon = (bg_target >= 0) ? bg_target : anim.sss_cur_bg_icon;
  ImU32 stage_aura = 0;
  if (display_icon >= 0 && display_icon < 30) {
    const auto& dst = theme::stage_info_by_icon(display_icon);
    stage_aura = theme::rgba(dst.r1, dst.g1, dst.b1, 1.0f);
  }
  theme::draw_living_backdrop(dl, pic_min, pic_max, t, theme::BackdropMood::SssNeutral,
                              stage_aura, display_icon >= 0 ? 0.50f : 0.0f);

  if (anim.sss_prev_bg_icon >= 0 && anim.sss_prev_bg_icon < 29 && bg_ep < 0.999f) {
    detail::draw_sss_full_bg_layer(dl, pic_min, pic_max, bank, anim.sss_prev_bg_icon, 1.0f - bg_ep, 1.0f);
  }
  if (anim.sss_cur_bg_icon >= 0 && anim.sss_cur_bg_icon < 29) {
    const float settle_scale = 1.0f + 0.03f * (1.0f - bg_ep);
    const float cur_a = (hover_valid || is_loading) ? bg_ep : (0.45f * bg_ep);
    detail::draw_sss_full_bg_layer(dl, pic_min, pic_max, bank, anim.sss_cur_bg_icon, cur_a, settle_scale);
  }

  // Moody cinematic bottom-up gradient scrim (0.48 top -> 0.62 mid -> 0.94 lower third)
  const float scrim_mid = g.y(0.50f);
  dl->AddRectFilledMultiColor(pic_min, ImVec2(pic_max.x, scrim_mid),
                              theme::rgba(5, 8, 15, 0.48f), theme::rgba(5, 8, 15, 0.48f),
                              theme::rgba(5, 8, 15, 0.62f), theme::rgba(5, 8, 15, 0.62f));
  dl->AddRectFilledMultiColor(ImVec2(pic_min.x, scrim_mid), pic_max,
                              theme::rgba(5, 8, 15, 0.62f), theme::rgba(5, 8, 15, 0.62f),
                              theme::rgba(5, 8, 15, 0.94f), theme::rgba(5, 8, 15, 0.94f));

  ImFont* f_disp = theme::pick_font(fonts.display ? fonts.display : fonts.heading);
  ImFont* f_head = theme::pick_font(fonts.heading ? fonts.heading : fonts.body);
  ImFont* f_body = theme::pick_font(fonts.body ? fonts.body : fonts.heading);

  // ---- LAYER 2: Left "STAGE SELECT" Header (+10u breathing gap above RANDOM) + Giant Pure-White Stage Name ----
  const float pri_top_px = g.y(MU_RUI_SSS_PRI_NY0);
  theme::draw_text_tracked(dl, f_disp, 32.0f * su, ImVec2(sss_rl, pri_top_px - 90.0f * su),
                           theme::ink_primary(0.98f), "STAGE SELECT", 4.0f * su, true);

  auto draw_giant_stage_title = [&](float title_alpha) {
    if (display_icon < 0 || display_icon >= 30 || (!hover_valid && !is_loading)) return;
    const auto& st = theme::stage_info_by_icon(display_icon);
    float st_sz = 52.0f * su;
    const float st_tr = 5.0f * su;
    float st_w = theme::measure_tracked(f_disp, st_sz, st.name, st_tr);
    const float max_w = g.safe_w * 0.48f;
    if (st_w > max_w && st_w > 1.0f) {
      st_sz *= (max_w / st_w);
      st_w = theme::measure_tracked(f_disp, st_sz, st.name, st_tr);
    }
    const float eff_a = std::clamp(title_alpha * (0.45f + 0.55f * bg_ep), 0.0f, 1.0f);
    const float title_y = g.y(0.520f) + (1.0f - bg_ep) * 8.0f * su;
    const float cx = g.x(0.50f);
    theme::draw_text_tracked(dl, f_disp, st_sz, ImVec2(cx - st_w * 0.5f, title_y),
                             IM_COL32(255, 255, 255, (int)(255.0f * eff_a)), st.name, st_tr, true);

    // Subtle crisp 24u centered pure-white underline accent beneath the stage title
    const float ul_y = title_y + st_sz * 0.96f + 3.0f * su;
    const float ul_half = 12.0f * su * (0.35f + 0.65f * bg_ep);
    dl->AddLine(ImVec2(cx - ul_half, ul_y), ImVec2(cx + ul_half, ul_y),
                IM_COL32(255, 255, 255, (int)(215.0f * eff_a)), std::max(1.5f, 2.0f * su));

    // Sleek cyan FROZEN STADIUM pill when hovering Pokemon Stadium with Frozen PS enabled
    if (display_icon == 18 && snap.sss_frozen_stadium != 0) {
      const char* fz = "FROZEN STADIUM";
      const float fz_sz = 12.0f * su;
      const float fz_tr = 2.0f * su;
      const float fzw = theme::measure_tracked(f_head, fz_sz, fz, fz_tr);
      const ImVec2 fzs = f_head->CalcTextSizeA(fz_sz, FLT_MAX, 0.0f, fz);
      const float pw = fzw + 20.0f * su;
      const float ph = 22.0f * su;
      const ImVec2 fa(cx - pw * 0.5f, ul_y + 8.0f * su);
      const ImVec2 fb(fa.x + pw, fa.y + ph);
      dl->AddRectFilled(fa, fb, theme::rgba(20, 108, 146, 0.36f * title_alpha), 3.0f * su);
      dl->AddRect(fa, fb, theme::frozen_cyan(0.88f * title_alpha), 3.0f * su, 0, 1.2f);
      theme::draw_text_tracked(dl, f_head, fz_sz,
                               ImVec2(fa.x + 10.0f * su, fa.y + (ph - fzs.y) * 0.5f),
                               theme::rgba(232, 250, 255, title_alpha), fz, fz_tr, false);
    }
  };
  draw_giant_stage_title(1.0f);

  // ---- LAYER 3: Lower-Third 7-Card Primary Strip (exact mu_rui_sss_primary_rect_norm(0..6)) ----
  auto draw_group_hdr = [&](int s_start, int s_end, const char* title) {
    float x0 = 0.0f, y0 = 0.0f, x1 = 0.0f, y1 = 0.0f;
    float ex0 = 0.0f, ey0 = 0.0f, ex1 = 0.0f, ey1 = 0.0f;
    mu_rui_sss_primary_rect_norm(s_start, &x0, &y0, &x1, &y1);
    mu_rui_sss_primary_rect_norm(s_end, &ex0, &ey0, &ex1, &ey1);
    const float gx0 = g.x(x0);
    const float gx1 = g.x(ex1);
    const float gy = g.y(y0) - 27.0f * su;
    theme::draw_text_tracked(dl, f_head, 12.0f * su, ImVec2(gx0, gy),
                             theme::ink_secondary(0.82f), title, 2.0f * su, true);
    theme::draw_hairline(dl, ImVec2(gx0, g.y(y0) - 9.0f * su), ImVec2(gx1, g.y(y0) - 9.0f * su),
                         0.66f, std::max(1.0f, 1.2f * su));
  };
  draw_group_hdr(0, 0, "RANDOM");
  draw_group_hdr(1, 5, "NEUTRAL STAGES");
  draw_group_hdr(6, 6, "COUNTERPICK");

  auto draw_primary_card = [&](int slot, float override_alpha) {
    const int icon = (int)mu_rui_sss_primary_icon(slot);
    const bool is_hov = (hover_valid && icon == hovered);
    const bool unlocked = (icon == 29) || (snap.sss_unlocked_mask == 0u) ||
                          (((snap.sss_unlocked_mask >> icon) & 1u) != 0u);
    const bool struck = (((snap.sss_struck_mask >> icon) & 1u) != 0u);

    const float col_delay = (float)slot * 0.055f;
    const float card_ep = theme::ease_out_cubic(
        std::clamp((anim.sss_enter_t - col_delay) / (1.0f - 6.0f * 0.055f), 0.0f, 1.0f));
    if (card_ep <= 0.01f) return;

    const float lift = anim.sss_hover_lift[icon] * 6.0f * su;
    float nx0 = 0.0f, ny0 = 0.0f, nx1 = 0.0f, ny1 = 0.0f;
    mu_rui_sss_primary_rect_norm(slot, &nx0, &ny0, &nx1, &ny1);
    const float slide_y = (1.0f - card_ep) * 14.0f * su;
    const ImVec2 ca(g.x(nx0), g.y(ny0) - lift + slide_y);
    const ImVec2 cb(g.x(nx1), g.y(ny1) - lift + slide_y);

    // Subtle drop shadow + bright outer glow when hovered
    dl->AddRectFilled(ImVec2(ca.x + 2.0f * su, ca.y + 5.0f * su),
                      ImVec2(cb.x + 2.0f * su, cb.y + 7.0f * su),
                      theme::rgba(0, 3, 8, 0.50f * card_ep * override_alpha));
    if (is_hov) {
      dl->AddRect(ImVec2(ca.x - 2.5f * su, ca.y - 2.5f * su),
                  ImVec2(cb.x + 2.5f * su, cb.y + 2.5f * su),
                  theme::rgba(255, 255, 255, 0.26f * card_ep * override_alpha), 0.0f, 0, 4.0f * su);
    }

    // Focus contrast: hovered = 100%, non-hovered when something hovered = 62%, struck = 28%
    float bright = 0.88f;
    if (!unlocked) bright = 0.24f;
    else if (struck) bright = 0.28f;
    else if (is_hov) bright = 1.0f;
    else if (hover_valid) bright = 0.62f;

    const float art_a = card_ep * override_alpha;
    if (icon == 29) {
      dl->AddRectFilled(ca, cb, theme::rgba(14, 20, 32, 0.88f * art_a));
      const float qsz = (cb.y - ca.y) * 0.52f;
      const ImVec2 qs = f_disp->CalcTextSizeA(qsz, FLT_MAX, 0.0f, "?");
      theme::draw_text_tracked(dl, f_disp, qsz,
                               ImVec2(0.5f * (ca.x + cb.x - qs.x), 0.5f * (ca.y + cb.y - qs.y) - 1.0f * su),
                               theme::ink_primary(bright * art_a), "?", 0.0f, true);
    } else {
      // Clean 16:9 stage art — ZERO text stamped over thumbnails!
      assets::draw_stage_card_art(dl, ca, cb, icon, bank.stage_preview(icon), art_a, false);
      if (bright < 0.99f) {
        dl->AddRectFilled(ca, cb, theme::rgba(6, 9, 15, (1.0f - bright) * art_a));
      }
    }

    if (anim.sss_strike_anim[icon] > 0.01f) {
      detail::draw_stage_ban_slash(dl, ca, cb, su, anim.sss_strike_anim[icon] * override_alpha, false);
    }

    // Crisp white border (2.5px bright on hover, 2px white default)
    const ImU32 bcol = is_hov ? theme::ink_primary(art_a)
                              : theme::ink_primary((hover_valid ? 0.52f : 0.80f) * art_a);
    const float bth = is_hov ? std::max(2.0f, 2.5f * su) : std::max(1.5f, 2.0f * su);
    dl->AddRect(ca, cb, bcol, 0.0f, 0, bth);
  };

  for (int slot = 0; slot < MU_RUI_SSS_PRIMARY_COUNT; ++slot) {
    const int icon = (int)mu_rui_sss_primary_icon(slot);
    const bool is_hov = (hover_valid && icon == hovered);
    anim.sss_hover_lift[icon] = theme::smooth_damp(anim.sss_hover_lift[icon], is_hov ? 1.0f : 0.0f, 20.0f, dt);
    if (!is_hov) draw_primary_card(slot, 1.0f);
  }
  for (int slot = 0; slot < MU_RUI_SSS_PRIMARY_COUNT; ++slot) {
    const int icon = (int)mu_rui_sss_primary_icon(slot);
    if (hover_valid && icon == hovered) draw_primary_card(slot, 1.0f);
  }

  // ---- LAYER 4: Compact Muted 23-Stage Secondary Strip (exact mu_rui_sss_extra_rect_norm(0..22)) ----
  const float cur_ny = mu_rui_sss_world_to_ny(snap.sss_cursor_y);
  bool hovered_is_extra = false;
  if (hover_valid) {
    for (int idx = 0; idx < MU_RUI_SSS_EXTRA_COUNT; ++idx) {
      if ((int)mu_rui_sss_extra_icon(idx) == hovered) {
        hovered_is_extra = true;
        break;
      }
    }
  }
  const bool sec_active = hovered_is_extra || (cur_ny >= MU_RUI_SSS_SEC_NY0 - 0.015f);
  anim.sss_sec_focus_t = theme::smooth_damp(anim.sss_sec_focus_t, sec_active ? 1.0f : 0.0f, 14.0f, dt);
  const float sec_base_alpha = 0.55f + 0.45f * anim.sss_sec_focus_t;

  auto draw_extra_card = [&](int idx, float override_alpha) {
    const int icon = (int)mu_rui_sss_extra_icon(idx);
    const bool is_hov = (hover_valid && icon == hovered);
    const bool unlocked = (snap.sss_unlocked_mask == 0u) || (((snap.sss_unlocked_mask >> icon) & 1u) != 0u);
    const bool struck = (((snap.sss_struck_mask >> icon) & 1u) != 0u);

    const float lift = anim.sss_hover_lift[icon] * 3.5f * su;
    float nx0 = 0.0f, ny0 = 0.0f, nx1 = 0.0f, ny1 = 0.0f;
    mu_rui_sss_extra_rect_norm(idx, &nx0, &ny0, &nx1, &ny1);
    const ImVec2 ca(g.x(nx0), g.y(ny0) - lift);
    const ImVec2 cb(g.x(nx1), g.y(ny1) - lift);

    const float tile_a = (is_hov ? 1.0f : sec_base_alpha) * anim.sss_enter_t * override_alpha;
    if (is_hov) {
      dl->AddRect(ImVec2(ca.x - 2.0f * su, ca.y - 2.0f * su),
                  ImVec2(cb.x + 2.0f * su, cb.y + 2.0f * su),
                  theme::rgba(255, 255, 255, 0.28f * tile_a), 0.0f, 0, 3.0f * su);
    }

    float bright = !unlocked ? 0.24f : (struck ? 0.28f : (is_hov ? 1.0f : (hovered_is_extra ? 0.65f : 0.85f)));
    assets::draw_stage_card_art(dl, ca, cb, icon, bank.stage_preview(icon), tile_a, false);
    if (bright < 0.99f) {
      dl->AddRectFilled(ca, cb, theme::rgba(6, 9, 15, (1.0f - bright) * tile_a));
    }
    if (anim.sss_strike_anim[icon] > 0.01f) {
      detail::draw_stage_ban_slash(dl, ca, cb, su, anim.sss_strike_anim[icon] * override_alpha, true);
    }
    dl->AddRect(ca, cb,
                is_hov ? theme::ink_primary(tile_a) : theme::ink_primary(0.42f * tile_a),
                0.0f, 0, is_hov ? std::max(1.8f, 2.2f * su) : 1.0f);
  };

  for (int idx = 0; idx < MU_RUI_SSS_EXTRA_COUNT; ++idx) {
    const int icon = (int)mu_rui_sss_extra_icon(idx);
    const bool is_hov = (hover_valid && icon == hovered);
    anim.sss_hover_lift[icon] = theme::smooth_damp(anim.sss_hover_lift[icon], is_hov ? 1.0f : 0.0f, 20.0f, dt);
    if (!is_hov) draw_extra_card(idx, 1.0f);
  }
  for (int idx = 0; idx < MU_RUI_SSS_EXTRA_COUNT; ++idx) {
    const int icon = (int)mu_rui_sss_extra_icon(idx);
    if (hover_valid && icon == hovered) draw_extra_card(idx, 1.0f);
  }

  // ---- LAYER 5: Universal Bottom Rail (0.891H) & Accurate Outlined Footer Prompts (0.916H) ----
  theme::draw_hairline(dl, ImVec2(sss_rl, g.bot_rail_y), ImVec2(sss_rr, g.bot_rail_y),
                       0.86f, std::max(1.2f, 1.4f * su));

  const float fy = g.footer_y;
  float px = sss_rl;
  px += theme::draw_gc_prompt_1080(dl, f_body, ImVec2(px, fy), su, theme::GcButton::A, "Select", 1.0f);
  px += theme::draw_gc_prompt_1080(dl, f_body, ImVec2(px, fy), su, theme::GcButton::B, "Back", 1.0f);
  if (snap.sss_strike_enabled != 0) {
    px += theme::draw_gc_prompt_1080(dl, f_body, ImVec2(px, fy), su, theme::GcButton::X, "Ban Stage", 1.0f);
  }
  if (snap.sss_frozen_toggle_enabled != 0) {
    theme::draw_gc_prompt_1080(dl, f_body, ImVec2(px, fy), su, theme::GcButton::Y, "Frozen Stadium", 1.0f);
  }

  // ---- LAYER 6: Crisp 3-Tick Target Reticle Cursor (exact mu_rui_sss_world_to_nx/ny) ----
  if (!is_loading) {
    const ImVec2 cpos = g.pt(std::clamp(mu_rui_sss_world_to_nx(snap.sss_cursor_x), 0.0f, 1.0f),
                             std::clamp(mu_rui_sss_world_to_ny(snap.sss_cursor_y), 0.0f, 1.0f));
    detail::draw_sss_reticle(dl, cpos, su, 1.0f);
  }

  // ---- LAYER 7: Cinematic Loading Dim + Bottom-Right "LOADING..." (13_sss_loading.png, NO center box!) ----
  anim.sss_dim_t = detail::step_linear(anim.sss_dim_t, is_loading ? 1.0f : 0.0f, 0.24f, dt);
  if (anim.sss_dim_t > 0.01f) {
    const float da = theme::ease_out_cubic(anim.sss_dim_t);
    dl->AddRectFilled(pic_min, pic_max, theme::rgba(3, 5, 10, 0.78f * da));

    // Keep the chosen stage card & stage title faintly luminous right through the cinematic dim
    if (display_icon >= 0 && display_icon < 30) {
      draw_giant_stage_title(0.32f * da);
      for (int slot = 0; slot < MU_RUI_SSS_PRIMARY_COUNT; ++slot) {
        if ((int)mu_rui_sss_primary_icon(slot) == display_icon) {
          draw_primary_card(slot, 0.34f * da);
          break;
        }
      }
      for (int idx = 0; idx < MU_RUI_SSS_EXTRA_COUNT; ++idx) {
        if ((int)mu_rui_sss_extra_icon(idx) == display_icon) {
          draw_extra_card(idx, 0.34f * da);
          break;
        }
      }
    }

    // Crisp tracked "LOADING..." with animated trailing dots at bottom-right (aligned to rail_right)
    const int dot_count = 1 + ((int)(std::max(0.0f, t) * 2.8f) % 3);
    const char* ltxt = (dot_count == 1) ? "LOADING." : ((dot_count == 2) ? "LOADING.." : "LOADING...");
    const float lsz = 16.0f * su;
    const float ltr = 2.4f * su;
    const float max_lw = theme::measure_tracked(f_head, lsz, "LOADING...", ltr);
    const ImVec2 ls = f_head->CalcTextSizeA(lsz, FLT_MAX, 0.0f, ltxt);
    theme::draw_text_tracked(dl, f_head, lsz, ImVec2(sss_rr - max_lw, fy - ls.y * 0.5f),
                             theme::ink_primary(da), ltxt, ltr, true);
  }
}

}  // namespace gx::redesigned::menus
