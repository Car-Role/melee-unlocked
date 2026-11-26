// Matching "Redesigned" F1 PC Settings appearance (overlay_style == 8) inspired by
// Dave Abarra's "Melee Redesigned" visual system with 2026 smoked-obsidian glass craft:
// deep obsidian-slate glass with 1px specular rim, 2px accent top rail, refined DIN header,
// smooth-gliding triangle nav rail, styled collapsible section headers, and crisp search chrome.
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "theme.h"
#include <cctype>

namespace gx::redesigned::settings_theme {

// 4 curated accents for overlay_style == 8:
// 0: Tournament Crimson, 1: Battlefield Cobalt, 2: Emerald Stock, 3: Obsidian Platinum
inline const char* palette_name(int variant) {
  static constexpr const char* kNames[4] = {
    "Tournament Crimson",
    "Battlefield Cobalt",
    "Emerald Stock",
    "Obsidian Platinum",
  };
  return kNames[std::clamp(variant, 0, 3)];
}

inline ImU32 accent_for(int variant) {
  static constexpr ImU32 kAccents[4] = {
    IM_COL32(230, 52, 68, 255),   // Tournament Crimson
    IM_COL32(42, 138, 242, 255),  // Battlefield Cobalt
    IM_COL32(34, 211, 153, 255),  // Emerald Stock
    IM_COL32(226, 234, 246, 255), // Obsidian Platinum
  };
  return kAccents[std::clamp(variant, 0, 3)];
}

inline void draw_panel_backdrop(ImDrawList* dl, ImVec2 p0, ImVec2 p1, float transparency_scale,
                                ImU32 accent) {
  const float a = std::clamp(transparency_scale, 0.25f, 1.0f);
  const float rounding = 3.0f;

  // Soft outer ambient drop shadow
  dl->AddRectFilled(ImVec2(p0.x + 3.0f, p0.y + 6.0f), ImVec2(p1.x + 3.0f, p1.y + 8.0f),
                    theme::rgba(0, 3, 8, 0.50f * a), rounding + 3.0f);

  // Smoked-obsidian glass base (rgba(8,13,22,0.92) calibrated gradient)
  dl->AddRectFilledMultiColor(p0, p1,
                              theme::rgba(8, 13, 22, 0.92f * a),
                              theme::rgba(12, 20, 33, 0.92f * a),
                              theme::rgba(8, 14, 24, 0.95f * a),
                              theme::rgba(5, 9, 16, 0.95f * a));

  // Whisper-soft top vertical glass sheen
  const float sheen_h = std::min(72.0f, (p1.y - p0.y) * 0.25f);
  dl->AddRectFilledMultiColor(p0, ImVec2(p1.x, p0.y + sheen_h),
                              theme::rgba(255, 255, 255, 0.048f * a),
                              theme::rgba(255, 255, 255, 0.036f * a),
                              theme::rgba(255, 255, 255, 0.0f),
                              theme::rgba(255, 255, 255, 0.0f));

  // Subtle accent atmospheric whisper in top-left header area
  dl->AddRectFilledMultiColor(p0, ImVec2(p0.x + std::min(340.0f, (p1.x - p0.x) * 0.45f), p0.y + 66.0f),
                              theme::with_alpha(accent, 0.065f * a),
                              theme::with_alpha(accent, 0.0f),
                              theme::with_alpha(accent, 0.0f),
                              theme::with_alpha(accent, 0.0f));

  // Crisp 1px outer specular rim (rgba(255,255,255,0.16)) + brighter top highlight
  dl->AddRect(p0, p1, theme::rgba(255, 255, 255, 0.16f * a), rounding, 0, 1.0f);
  dl->AddLine(ImVec2(p0.x + 1.0f, p0.y + 2.5f), ImVec2(p1.x - 1.0f, p0.y + 2.5f),
              theme::rgba(255, 255, 255, 0.14f * a), 1.0f);

  // Crisp 2px accent top rail
  dl->AddRectFilled(p0, ImVec2(p1.x, p0.y + 2.0f), accent, rounding, ImDrawFlags_RoundCornersTop);
}

inline void draw_header(ImDrawList* dl, ImFont* display_font, ImFont* body_font,
                        ImVec2 p0, float width, const char* active_category, ImU32 accent) {
  ImFont* f_disp = theme::pick_font(display_font);
  ImFont* f_body = theme::pick_font(body_font);

  theme::draw_text_tracked(dl, f_body, 11.0f, ImVec2(p0.x + 22.0f, p0.y + 12.0f),
                           theme::ink_muted(0.86f), "MELEE UNLOCKED  /  REDESIGNED", 2.4f, false);
  theme::draw_text_tracked(dl, f_disp, 30.0f, ImVec2(p0.x + 20.0f, p0.y + 26.0f),
                           theme::ink_primary(1.0f), "PC SETTINGS", 3.2f, true);

  if (active_category && *active_category) {
    char upper[64];
    size_t n = 0;
    for (; active_category[n] && n + 1 < sizeof upper; ++n) {
      upper[n] = (char)std::toupper((unsigned char)active_category[n]);
    }
    upper[n] = '\0';
    const float cw = theme::measure_tracked(f_body, 13.0f, upper, 2.2f);
    const float cx = p0.x + width - 64.0f - cw;
    const float cy = p0.y + 37.0f;
    dl->AddRectFilled(ImVec2(cx - 10.0f, cy + 1.0f), ImVec2(cx - 7.5f, cy + 13.0f), accent);
    theme::draw_text_tracked(dl, f_body, 13.0f, ImVec2(cx, cy),
                             theme::ink_primary(0.92f), upper, 2.2f, false);
  }

  // Crisp 1px header hairline divider
  dl->AddLine(ImVec2(p0.x + 20.0f, p0.y + 64.0f), ImVec2(p0.x + width - 20.0f, p0.y + 64.0f),
              theme::rgba(246, 249, 252, 0.24f), 1.0f);
}

inline void draw_modal_scrim(ImDrawList* dl, ImVec2 screen_size, float alpha_mul = 1.0f) {
  const float a = std::clamp(alpha_mul, 0.0f, 1.0f);
  if (a <= 0.005f) return;
  dl->AddRectFilled(ImVec2(0.0f, 0.0f), screen_size, theme::rgba(4, 7, 14, 0.68f * a));
}

inline void draw_nav_rail_divider(ImDrawList* dl, float x, float y0, float y1) {
  dl->AddLine(ImVec2(x, y0), ImVec2(x, y1), theme::rgba(246, 249, 252, 0.14f), 1.0f);
}

// Subtle bottom fade overlay inside the scroll viewport so overflowing helper text never hard-clips.
inline void draw_scroll_bottom_fade(ImDrawList* dl, ImVec2 min_pt, ImVec2 max_pt, float fade_h = 18.0f) {
  const float y0 = std::max(min_pt.y, max_pt.y - fade_h);
  dl->AddRectFilledMultiColor(ImVec2(min_pt.x, y0), max_pt,
                              theme::rgba(7, 12, 20, 0.0f), theme::rgba(7, 12, 20, 0.0f),
                              theme::rgba(7, 12, 20, 0.88f), theme::rgba(7, 12, 20, 0.88f));
}

inline void draw_nav_item(ImDrawList* dl, ImFont* head_font, ImVec2 a, ImVec2 b,
                          const char* label, bool selected, bool hovered, ImU32 accent,
                          bool draw_tri = true, bool rail_focused = false) {
  if (selected) {
    // Soft horizontal light wash fading cleanly to 0% right (matches Dave's menu cursor language)
    const float wash_a = rail_focused ? 0.13f : 0.085f;
    dl->AddRectFilledMultiColor(a, b,
                                theme::rgba(255, 255, 255, wash_a),
                                theme::rgba(255, 255, 255, 0.0f),
                                theme::rgba(255, 255, 255, 0.0f),
                                theme::rgba(255, 255, 255, wash_a * 0.75f));
    dl->AddRectFilled(a, ImVec2(a.x + (rail_focused ? 3.0f : 2.5f), b.y), accent);
    if (draw_tri) {
      const float cy = (a.y + b.y) * 0.5f;
      theme::draw_cursor_tri(dl, ImVec2(a.x + 11.0f, cy), 8.0f, theme::ink_primary(1.0f));
    }
  } else if (hovered) {
    dl->AddRectFilledMultiColor(a, b,
                                theme::rgba(255, 255, 255, 0.055f),
                                theme::rgba(255, 255, 255, 0.0f),
                                theme::rgba(255, 255, 255, 0.0f),
                                theme::rgba(255, 255, 255, 0.040f));
  }

  char upper[48];
  size_t n = 0;
  for (; label && label[n] && n + 1 < sizeof upper; ++n) {
    upper[n] = (char)std::toupper((unsigned char)label[n]);
  }
  upper[n] = '\0';

  ImFont* f = theme::pick_font(head_font);
  const float sz = selected ? 15.0f : 13.8f;
  const float tx = a.x + (selected ? 26.0f : (hovered ? 18.0f : 15.0f));
  const float ty = (a.y + b.y - sz) * 0.5f;
  theme::draw_text_tracked(dl, f, sz, ImVec2(tx, ty),
                           selected ? theme::ink_primary(1.0f)
                                    : theme::ink_secondary(hovered ? 0.94f : 0.68f),
                           upper, 1.6f, false);
}

// Smooth-gliding triangle cursor drawn independently over the left nav rail.
inline void draw_nav_cursor(ImDrawList* dl, float x, float cy, ImU32 accent, bool rail_focused = false) {
  if (rail_focused) {
    dl->AddCircleFilled(ImVec2(x + 3.0f, cy), 7.5f, theme::with_alpha(accent, 0.22f), 16);
  }
  theme::draw_cursor_tri(dl, ImVec2(x, cy), 8.0f, theme::ink_primary(1.0f));
}

// Styled collapsible settings_section header for overlay_style == 8.
inline void draw_section_header(ImDrawList* dl, ImFont* head_font, ImVec2 at, float width, float height,
                                const char* title, bool open, bool hot, ImU32 accent) {
  const ImVec2 end(at.x + width, at.y + height);
  // Subtle smoked-glass horizontal wash
  dl->AddRectFilledMultiColor(at, end,
                              theme::rgba(255, 255, 255, hot ? 0.095f : (open ? 0.055f : 0.032f)),
                              theme::rgba(255, 255, 255, hot ? 0.040f : 0.012f),
                              theme::rgba(255, 255, 255, hot ? 0.040f : 0.012f),
                              theme::rgba(255, 255, 255, hot ? 0.075f : (open ? 0.040f : 0.024f)));
  // Crisp accent left tick when open or hovered
  if (open || hot) {
    dl->AddRectFilled(at, ImVec2(at.x + 2.5f, end.y), open ? accent : theme::rgba(246, 249, 252, 0.55f));
  }
  // Crisp 1px bottom architectural hairline
  dl->AddLine(ImVec2(at.x, end.y - 0.5f), ImVec2(end.x, end.y - 0.5f),
              theme::rgba(246, 249, 252, hot ? 0.30f : 0.16f), 1.0f);

  const float mid = at.y + height * 0.5f;
  const float s = 4.2f;
  const ImU32 chev_col = open ? theme::ink_primary(0.95f) : theme::ink_secondary(0.75f);
  if (open) {
    dl->AddTriangleFilled(ImVec2(at.x + 11.0f, mid - s * 0.55f),
                          ImVec2(at.x + 11.0f + 2.0f * s, mid - s * 0.55f),
                          ImVec2(at.x + 11.0f + s, mid + s * 0.85f), chev_col);
  } else {
    dl->AddTriangleFilled(ImVec2(at.x + 12.0f, mid - s),
                          ImVec2(at.x + 12.0f, mid + s),
                          ImVec2(at.x + 12.0f + 1.55f * s, mid), chev_col);
  }

  char upper[96];
  size_t n = 0;
  for (; title && title[n] && n + 1 < sizeof upper; ++n) {
    upper[n] = (char)std::toupper((unsigned char)title[n]);
  }
  upper[n] = '\0';

  ImFont* f = theme::pick_font(head_font);
  const float sz = 13.5f;
  theme::draw_text_tracked(dl, f, sz, ImVec2(at.x + 27.0f, mid - sz * 0.52f),
                           open ? theme::ink_primary(0.96f) : theme::ink_secondary(0.82f),
                           upper, 1.8f, false);
}

// Crisp glass rim & vector magnifier icon overlaid onto ##settings_search for overlay_style == 8.
inline void draw_search_chrome(ImDrawList* dl, ImVec2 a, ImVec2 b, bool focused, bool has_text, ImU32 accent) {
  const ImU32 rim = focused ? accent : (has_text ? theme::rgba(246, 249, 252, 0.34f)
                                                 : theme::rgba(255, 255, 255, 0.16f));
  dl->AddRect(a, b, rim, 3.0f, 0, focused ? 1.4f : 1.0f);
  // Crisp vector magnifier glyph at left interior
  const float cy = (a.y + b.y) * 0.5f;
  const ImVec2 mc(a.x + 14.0f, cy - 1.0f);
  const float mr = 4.6f;
  const ImU32 icon_col = focused ? accent : theme::ink_muted(0.82f);
  dl->AddCircle(mc, mr, icon_col, 16, 1.4f);
  dl->AddLine(ImVec2(mc.x + mr * 0.72f, mc.y + mr * 0.72f),
              ImVec2(mc.x + mr * 1.45f, mc.y + mr * 1.45f), icon_col, 1.5f);
}

}  // namespace gx::redesigned::settings_theme
