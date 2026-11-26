// Automated unit + headless ImGui rendering + PNG visual preview generator for the optional
// Redesigned UI refresh (mu_redesigned_ui.h / redesigned_ui.h / ui_sources/redesigned/).
// Run without args to execute all assertions (CTest).
// Run with `--render-previews <out_dir> [--iso <path>]` to rasterize 1280x720 previews of every
// screen plus the 320x240 `redesigned.png` F1 Settings gallery thumbnail.
// SPDX-License-Identifier: GPL-2.0-or-later
#include "redesigned_ui.h"
#include "render_options.h"
#include "mu_host.h"
#include "ui_sources/redesigned/theme.h"
#include "ui_sources/redesigned/settings_theme.inl"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb/stb_image_write.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

namespace {

int g_failures = 0;

void expect(bool cond, const char* msg) {
  if (!cond) {
    std::fprintf(stderr, "FAIL: %s\n", msg);
    ++g_failures;
  }
}

bool near_f(float a, float b, float eps = 1e-3f) {
  return std::fabs(a - b) <= eps;
}

// ---- Minimal software rasterizer for ImDrawData (RGBA32 / Alpha8 ImGui 1.92 font atlas) ----
struct Canvas {
  int w = 0, h = 0;
  std::vector<uint8_t> rgba;

  Canvas(int width, int height) : w(width), h(height), rgba((size_t)width * height * 4, 0) {}

  void clear(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) {
    for (int i = 0; i < w * h; ++i) {
      rgba[i * 4 + 0] = r;
      rgba[i * 4 + 1] = g;
      rgba[i * 4 + 2] = b;
      rgba[i * 4 + 3] = a;
    }
  }

  void blend_pixel(int x, int y, float sr, float sg, float sb, float sa) {
    if (x < 0 || y < 0 || x >= w || y >= h || sa <= 0.001f) return;
    uint8_t* dst = &rgba[((size_t)y * w + x) * 4];
    const float inv = 1.0f - sa;
    dst[0] = (uint8_t)std::clamp(sr * sa + (float)dst[0] * inv + 0.5f, 0.0f, 255.0f);
    dst[1] = (uint8_t)std::clamp(sg * sa + (float)dst[1] * inv + 0.5f, 0.0f, 255.0f);
    dst[2] = (uint8_t)std::clamp(sb * sa + (float)dst[2] * inv + 0.5f, 0.0f, 255.0f);
    dst[3] = 255;
  }
};

struct AtlasSampler {
  const uint8_t* pixels = nullptr;
  int w = 0, h = 0, bpp = 4;

  void sample(float u, float v, float& tr, float& tg, float& tb, float& ta) const {
    if (!pixels || w <= 0 || h <= 0) {
      tr = tg = tb = ta = 1.0f;
      return;
    }
    const float fx = std::clamp(u, 0.0f, 1.0f) * (float)(w - 1);
    const float fy = std::clamp(v, 0.0f, 1.0f) * (float)(h - 1);
    const int x0 = (int)fx, y0 = (int)fy;
    const int x1 = std::min(x0 + 1, w - 1), y1 = std::min(y0 + 1, h - 1);
    const float dx = fx - (float)x0, dy = fy - (float)y0;
    auto at = [&](int x, int y, int ch) -> float {
      if (bpp == 1) return ch == 3 ? (float)pixels[(size_t)y * w + x] / 255.0f : 1.0f;
      return (float)pixels[((size_t)y * w + x) * 4 + ch] / 255.0f;
    };
    auto bilerp = [&](int ch) -> float {
      const float a = at(x0, y0, ch) * (1.0f - dx) + at(x1, y0, ch) * dx;
      const float b = at(x0, y1, ch) * (1.0f - dx) + at(x1, y1, ch) * dx;
      return a * (1.0f - dy) + b * dy;
    };
    tr = bilerp(0);
    tg = bilerp(1);
    tb = bilerp(2);
    ta = bilerp(3);
  }
};

void rasterize_draw_data(Canvas& canvas, ImDrawData* dd) {
  if (!dd) return;
  auto& io = ImGui::GetIO();
  auto sampler_for = [&](const ImDrawCmd& cmd) -> AtlasSampler {
    AtlasSampler s{};
    ImTextureData* td = cmd.TexRef._TexData ? cmd.TexRef._TexData : (io.Fonts ? io.Fonts->TexData : nullptr);
    if (td && td->GetPixels()) {
      s.pixels = (const uint8_t*)td->GetPixels();
      s.w = td->Width;
      s.h = td->Height;
      s.bpp = td->BytesPerPixel;
    }
    return s;
  };

  auto edge = [](float ax, float ay, float bx, float by, float cx, float cy) -> float {
    return (cx - ax) * (by - ay) - (cy - ay) * (bx - ax);
  };

  for (int li = 0; li < dd->CmdListsCount; ++li) {
    const ImDrawList* dl = dd->CmdLists[li];
    for (int ci = 0; ci < dl->CmdBuffer.Size; ++ci) {
      const ImDrawCmd& cmd = dl->CmdBuffer[ci];
      const AtlasSampler atlas = sampler_for(cmd);
      const int clip_x0 = std::max(0, (int)std::floor(cmd.ClipRect.x));
      const int clip_y0 = std::max(0, (int)std::floor(cmd.ClipRect.y));
      const int clip_x1 = std::min(canvas.w, (int)std::ceil(cmd.ClipRect.z));
      const int clip_y1 = std::min(canvas.h, (int)std::ceil(cmd.ClipRect.w));
      if (clip_x1 <= clip_x0 || clip_y1 <= clip_y0) continue;

      for (unsigned int ei = 0; ei + 2 < cmd.ElemCount; ei += 3) {
        const ImDrawVert& v0 = dl->VtxBuffer[cmd.VtxOffset + dl->IdxBuffer[cmd.IdxOffset + ei + 0]];
        const ImDrawVert& v1 = dl->VtxBuffer[cmd.VtxOffset + dl->IdxBuffer[cmd.IdxOffset + ei + 1]];
        const ImDrawVert& v2 = dl->VtxBuffer[cmd.VtxOffset + dl->IdxBuffer[cmd.IdxOffset + ei + 2]];

        float area = edge(v0.pos.x, v0.pos.y, v1.pos.x, v1.pos.y, v2.pos.x, v2.pos.y);
        if (std::fabs(area) < 1e-4f) continue;

        const ImDrawVert *a = &v0, *b = &v1, *c = &v2;
        if (area < 0.0f) {
          std::swap(b, c);
          area = -area;
        }
        const float inv_area = 1.0f / area;

        const int min_x = std::max(clip_x0, (int)std::floor(std::min({a->pos.x, b->pos.x, c->pos.x})));
        const int max_x = std::min(clip_x1 - 1, (int)std::ceil(std::max({a->pos.x, b->pos.x, c->pos.x})));
        const int min_y = std::max(clip_y0, (int)std::floor(std::min({a->pos.y, b->pos.y, c->pos.y})));
        const int max_y = std::min(clip_y1 - 1, (int)std::ceil(std::max({a->pos.y, b->pos.y, c->pos.y})));
        if (min_x > max_x || min_y > max_y) continue;

        const float r0 = (float)((a->col >> 0) & 0xFF), g0 = (float)((a->col >> 8) & 0xFF),
                    b0 = (float)((a->col >> 16) & 0xFF), a0 = (float)((a->col >> 24) & 0xFF) / 255.0f;
        const float r1 = (float)((b->col >> 0) & 0xFF), g1 = (float)((b->col >> 8) & 0xFF),
                    b1 = (float)((b->col >> 16) & 0xFF), a1 = (float)((b->col >> 24) & 0xFF) / 255.0f;
        const float r2 = (float)((c->col >> 0) & 0xFF), g2 = (float)((c->col >> 8) & 0xFF),
                    b2 = (float)((c->col >> 16) & 0xFF), a2 = (float)((c->col >> 24) & 0xFF) / 255.0f;

        for (int y = min_y; y <= max_y; ++y) {
          const float py = (float)y + 0.5f;
          for (int x = min_x; x <= max_x; ++x) {
            const float px = (float)x + 0.5f;
            const float w0 = edge(b->pos.x, b->pos.y, c->pos.x, c->pos.y, px, py);
            if (w0 < 0.0f) continue;
            const float w1 = edge(c->pos.x, c->pos.y, a->pos.x, a->pos.y, px, py);
            if (w1 < 0.0f) continue;
            const float w2 = edge(a->pos.x, a->pos.y, b->pos.x, b->pos.y, px, py);
            if (w2 < 0.0f) continue;

            const float l0 = w0 * inv_area, l1 = w1 * inv_area, l2 = w2 * inv_area;
            const float u = a->uv.x * l0 + b->uv.x * l1 + c->uv.x * l2;
            const float v = a->uv.y * l0 + b->uv.y * l1 + c->uv.y * l2;
            float tr, tg, tb, ta;
            atlas.sample(u, v, tr, tg, tb, ta);
            const float sr = (r0 * l0 + r1 * l1 + r2 * l2) * tr;
            const float sg = (g0 * l0 + g1 * l1 + g2 * l2) * tg;
            const float sb = (b0 * l0 + b1 * l1 + b2 * l2) * tb;
            const float sa = (a0 * l0 + a1 * l1 + a2 * l2) * ta;
            canvas.blend_pixel(x, y, sr, sg, sb, sa);
          }
        }
      }
    }
  }
}

int count_draw_vertices(ImDrawData* dd) {
  if (!dd) return 0;
  int total_vtx = 0;
  for (int i = 0; i < dd->CmdListsCount; ++i) {
    total_vtx += dd->CmdLists[i]->VtxBuffer.Size;
  }
  return total_vtx;
}

void verify_draw_data(const char* name, ImDrawData* dd) {
  expect(dd != nullptr, name);
  if (!dd) return;
  int total_vtx = 0, total_idx = 0;
  bool all_finite = true;
  bool all_in_bounds = true;
  for (int i = 0; i < dd->CmdListsCount; ++i) {
    const ImDrawList* dl = dd->CmdLists[i];
    total_vtx += dl->VtxBuffer.Size;
    total_idx += dl->IdxBuffer.Size;
    for (int v = 0; v < dl->VtxBuffer.Size; ++v) {
      if (!std::isfinite(dl->VtxBuffer[v].pos.x) || !std::isfinite(dl->VtxBuffer[v].pos.y)) {
        all_finite = false;
      }
    }
    for (int idx = 0; idx < dl->IdxBuffer.Size; ++idx) {
      if ((int)dl->IdxBuffer[idx] >= dl->VtxBuffer.Size) {
        all_in_bounds = false;
      }
    }
  }
  expect(total_vtx > 0 && total_idx > 0, name);
  expect(all_finite, name);
  expect(all_in_bounds, name);
}

// Simulated stylized Final Destination / Battlefield stage scene drawn behind HUD/Title/Pause
// previews so visual inspection evaluates contrast & legibility over an actual game-like backdrop.
void draw_simulated_stage_backdrop(ImDrawList* dl, float w, float h) {
  dl->AddRectFilledMultiColor(ImVec2(0, 0), ImVec2(w, h),
                              IM_COL32(16, 22, 48, 255), IM_COL32(34, 48, 92, 255),
                              IM_COL32(14, 18, 38, 255), IM_COL32(10, 14, 28, 255));
  // Smooth atmospheric horizon nebula (zero bullseye rings!)
  gx::redesigned::theme::draw_radial_glow(dl, ImVec2(w * 0.50f, h * 0.42f), h * 0.52f, h * 0.42f,
                                          IM_COL32(84, 126, 204, 255), 0.24f, 48, 10);
  gx::redesigned::theme::draw_radial_glow(dl, ImVec2(w * 0.50f, h * 0.44f), h * 0.28f, h * 0.24f,
                                          IM_COL32(138, 178, 244, 255), 0.20f, 40, 8);
  // Main stage platform
  const float cx = w * 0.5f, fy = h * 0.62f, sw = w * 0.48f;
  const ImVec2 base[4] = {
    ImVec2(cx - sw * 0.5f, fy), ImVec2(cx + sw * 0.5f, fy),
    ImVec2(cx + sw * 0.30f, fy + h * 0.22f), ImVec2(cx - sw * 0.30f, fy + h * 0.22f)
  };
  dl->AddConvexPolyFilled(base, 4, IM_COL32(34, 44, 68, 255));
  dl->AddRectFilled(ImVec2(cx - sw * 0.5f, fy - 6), ImVec2(cx + sw * 0.5f, fy + 6), IM_COL32(136, 166, 212, 255), 2.0f);
  // Three floating platforms
  const float pw = w * 0.13f;
  dl->AddRectFilled(ImVec2(cx - sw * 0.40f, h * 0.46f), ImVec2(cx - sw * 0.40f + pw, h * 0.46f + 7), IM_COL32(146, 176, 224, 240));
  dl->AddRectFilled(ImVec2(cx + sw * 0.40f - pw, h * 0.46f), ImVec2(cx + sw * 0.40f, h * 0.46f + 7), IM_COL32(146, 176, 224, 240));
  dl->AddRectFilled(ImVec2(cx - pw * 0.5f, h * 0.31f), ImVec2(cx + pw * 0.5f, h * 0.31f + 7), IM_COL32(146, 176, 224, 240));
  // Stylized fighter silhouettes on stage
  dl->AddCircleFilled(ImVec2(w * 0.37f, fy - 34), 22, IM_COL32(236, 158, 72, 220), 24);
  dl->AddCircleFilled(ImVec2(w * 0.61f, h * 0.46f - 28), 22, IM_COL32(88, 152, 240, 220), 24);
}

MuRedesignedUiSnapshot make_v2_snap(uint8_t screen) {
  MuRedesignedUiSnapshot s{};
  s.valid = 1;
  s.snapshot_version = MU_RUI_SNAPSHOT_VERSION;
  s.active_flags = MU_RUI_FLAG_ALL;
  s.screen = screen;
  s.match_pauser = -1;
  s.hud_stock_scale = 1.0f;
  s.hud_damage_scale = 1.0f;
  return s;
}

void run_abi_and_options_tests() {
  expect(MU_HOST_API_VERSION == 35u, "MU_HOST_API_VERSION is 35 (34 control options, 35 Redesigned UI)");
  expect(MU_RUI_SNAPSHOT_VERSION == 2u, "MU_RUI_SNAPSHOT_VERSION is 2");
  expect(MU_RUI_CSS_SLOTS == 26, "CSS has 26 slots (2x13)");
  expect(MU_RUI_SSS_PRIMARY_COUNT + MU_RUI_SSS_EXTRA_COUNT == 30, "SSS covers all 30 icons");

  // 1. Verify 2x13 CSS bijective mapping (0..25) & inverse lookup
  std::array<int, 26> css_seen{};
  for (int s = 0; s < MU_RUI_CSS_SLOTS; ++s) {
    const uint8_t icon = mu_rui_css_slot_to_icon(s);
    expect(icon < 26, "CSS slot maps to valid icon 0..25");
    expect(mu_rui_css_icon_to_slot(icon) == s, "mu_rui_css_icon_to_slot is exact inverse");
    if (icon < 26) css_seen[icon]++;
  }
  for (int i = 0; i < 26; ++i) expect(css_seen[i] == 1, "Every CSS icon mapped exactly once");
  expect(mu_rui_css_slot_to_icon(25) == 25, "Bottom-right slot 25 is Random");

  // 2. Verify CSS world <-> normalized screen bijection & exact grid boundaries
  for (int i = 0; i <= 10; ++i) {
    const float n = (float)i * 0.1f;
    expect(near_f(mu_rui_css_world_to_nx(mu_rui_css_nx_to_world(n)), n), "CSS nx round-trip bijection");
    expect(near_f(mu_rui_css_world_to_ny(mu_rui_css_ny_to_world(n)), n), "CSS ny round-trip bijection");
  }
  expect(near_f(mu_rui_css_world_to_nx(MU_RUI_CSS_GRID_LEFT), MU_RUI_CSS_GRID_NX0), "CSS grid left aligns with NX0");
  expect(near_f(mu_rui_css_world_to_nx(MU_RUI_CSS_GRID_RIGHT), MU_RUI_CSS_GRID_NX1), "CSS grid right aligns with NX1");
  expect(near_f(mu_rui_css_world_to_ny(MU_RUI_CSS_GRID_TOP), MU_RUI_CSS_GRID_NY0), "CSS grid top aligns with NY0");
  expect(near_f(mu_rui_css_world_to_ny(MU_RUI_CSS_GRID_BOTTOM), MU_RUI_CSS_GRID_NY1), "CSS grid bottom aligns with NY1");

  // 3. Verify mu_rui_css_in_roster_zone (P0-1 fix: lower-third roster zone vs upper doors/header)
  expect(mu_rui_css_in_roster_zone(MU_RUI_CSS_GRID_TOP) == 1, "Roster row 0 top is inside roster zone");
  expect(mu_rui_css_in_roster_zone(MU_RUI_CSS_GRID_BOTTOM) == 1, "Roster row 1 bottom is inside roster zone");
  expect(mu_rui_css_in_roster_zone(MU_RUI_CSS_ROSTER_WORLD_TOP) == 1, "Roster top cushion boundary is inside roster zone");
  expect(mu_rui_css_in_roster_zone(MU_RUI_CSS_NAMEPLATE_WORLD_BOT) == 0, "Nameplate bottom is outside roster zone");
  expect(mu_rui_css_in_roster_zone(MU_RUI_CSS_WORLD_Y_MAX) == 0, "Header top is outside roster zone");

  // 4. Verify mu_rui_css_hit_header hit zones
  const float hdr_wy = mu_rui_css_ny_to_world(0.075f);
  expect(mu_rui_css_hit_header(mu_rui_css_nx_to_world(0.32f), hdr_wy) == MU_RUI_CSS_HDR_TEAMS, "Header hit: TEAMS");
  expect(mu_rui_css_hit_header(mu_rui_css_nx_to_world(0.68f), hdr_wy) == MU_RUI_CSS_HDR_RULES, "Header hit: RULES");
  expect(mu_rui_css_hit_header(mu_rui_css_nx_to_world(0.86f), hdr_wy) == MU_RUI_CSS_HDR_BACK, "Header hit: BACK");
  expect(mu_rui_css_hit_header(mu_rui_css_nx_to_world(0.15f), hdr_wy) == MU_RUI_CSS_HDR_NONE, "Header hit: title left is NONE");
  expect(mu_rui_css_hit_header(mu_rui_css_nx_to_world(0.32f), mu_rui_css_ny_to_world(0.40f)) == MU_RUI_CSS_HDR_NONE,
         "Mid-screen is not header");

  // 5. Verify mu_rui_css_door_subzones across 1-, 2-, and 4-door layouts
  for (int door_count : {1, 2, 4}) {
    float prev_x1 = -1.0f;
    for (int d = 0; d < door_count; ++d) {
      float x0 = 0, tog = 0, tag = 0, x1 = 0;
      mu_rui_css_door_subzones(d, door_count, &x0, &tog, &tag, &x1);
      expect(x0 >= MU_RUI_RAIL_LEFT - 1e-4f && x1 <= MU_RUI_RAIL_RIGHT + 1e-4f, "CSS door within Swiss rails");
      expect(x0 < tog && tog < tag && tag < x1, "CSS door subzones strictly monotonic");
      if (d > 0) expect(x0 > prev_x1, "Adjacent CSS doors do not overlap");
      prev_x1 = x1;
    }
  }

  // 6. Verify SSS primary (7) + extra (23) cover 0..29 bijectively + world-to-norm bijection
  std::array<int, 30> sss_seen{};
  for (int i = 0; i < MU_RUI_SSS_PRIMARY_COUNT; ++i) {
    const uint8_t icon = mu_rui_sss_primary_icon(i);
    expect(icon < 30, "Primary SSS icon in range");
    if (icon < 30) sss_seen[icon]++;
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    mu_rui_sss_primary_rect_norm(i, &x0, &y0, &x1, &y1);
    expect(x0 >= MU_RUI_RAIL_LEFT - 1e-4f && x1 <= MU_RUI_RAIL_RIGHT + 1e-4f, "SSS primary card inside Swiss rails");
    expect(x0 < x1 && y0 < y1, "SSS primary card has positive area");
  }
  for (int i = 0; i < MU_RUI_SSS_EXTRA_COUNT; ++i) {
    const uint8_t icon = mu_rui_sss_extra_icon(i);
    expect(icon < 30, "Extra SSS icon in range");
    if (icon < 30) sss_seen[icon]++;
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    mu_rui_sss_extra_rect_norm(i, &x0, &y0, &x1, &y1);
    expect(x0 >= MU_RUI_RAIL_LEFT - 1e-4f && x1 <= MU_RUI_RAIL_RIGHT + 1e-4f, "SSS extra card inside Swiss rails");
    expect(x0 < x1 && y0 < y1, "SSS extra card has positive area");
  }
  for (int i = 0; i < 30; ++i) expect(sss_seen[i] == 1, "Every Melee stage icon 0..29 mapped exactly once");
  expect(mu_rui_sss_primary_icon(0) == 29, "SSS slot 0 is Random");
  expect(mu_rui_sss_primary_icon(1) == 25, "SSS slot 1 is Final Destination");
  expect(mu_rui_sss_primary_icon(2) == 24, "SSS slot 2 is Battlefield");
  expect(mu_rui_sss_primary_icon(6) == 18, "SSS slot 6 is Counterpick Pokemon Stadium");
  expect(near_f(mu_rui_sss_world_to_nx(MU_RUI_SSS_WORLD_X_MIN), 0.0f), "SSS world X min -> 0");
  expect(near_f(mu_rui_sss_world_to_nx(MU_RUI_SSS_WORLD_X_MAX), 1.0f), "SSS world X max -> 1");
  expect(near_f(mu_rui_sss_world_to_ny(MU_RUI_SSS_WORLD_Y_MAX), 0.0f), "SSS world Y max -> 0");
  expect(near_f(mu_rui_sss_world_to_ny(MU_RUI_SSS_WORLD_Y_MIN), 1.0f), "SSS world Y min -> 1");

  // 7. Verify Dave's fiery damage color ramp monotonicity (0% white -> 34% peach -> 57% orange -> 100% crimson -> 160% ruby)
  auto ch_r = [](ImU32 c) { return (int)((c >> 0) & 0xFFu); };
  auto ch_g = [](ImU32 c) { return (int)((c >> 8) & 0xFFu); };
  auto ch_b = [](ImU32 c) { return (int)((c >> 16) & 0xFFu); };
  const ImU32 d0   = gx::redesigned::theme::damage_color(0.0f);
  const ImU32 d34  = gx::redesigned::theme::damage_color(34.0f);
  const ImU32 d57  = gx::redesigned::theme::damage_color(57.0f);
  const ImU32 d100 = gx::redesigned::theme::damage_color(100.0f);
  const ImU32 d160 = gx::redesigned::theme::damage_color(160.0f);
  expect(ch_r(d0) >= 245 && ch_g(d0) >= 245 && ch_b(d0) >= 245, "0% damage is crisp pure white");
  expect(ch_g(d0) > ch_g(d34) && ch_g(d34) > ch_g(d57) && ch_g(d57) > ch_g(d100) && ch_g(d100) > ch_g(d160),
         "Damage ramp green channel decreases monotonically 0 -> 34 -> 57 -> 100 -> 160%");
  expect(ch_b(d0) > ch_b(d34) && ch_b(d34) > ch_b(d57) && ch_b(d57) > ch_b(d100) && ch_b(d100) >= ch_b(d160),
         "Damage ramp blue channel decreases monotonically 0 -> 160%");
  expect(ch_r(d160) >= 180 && ch_r(d160) > ch_g(d160) * 6, "160% damage stays deep ruby red");

  // 8. Verify settings_theme curated palette names
  expect(std::strcmp(gx::redesigned::settings_theme::palette_name(0), "Tournament Crimson") == 0, "Palette 0 name");
  expect(std::strcmp(gx::redesigned::settings_theme::palette_name(1), "Battlefield Cobalt") == 0, "Palette 1 name");
  expect(std::strcmp(gx::redesigned::settings_theme::palette_name(2), "Emerald Stock") == 0, "Palette 2 name");
  expect(std::strcmp(gx::redesigned::settings_theme::palette_name(3), "Obsidian Platinum") == 0, "Palette 3 name");

  // 9. Verify RenderOptions defaults & Clean Replays suppression
  gx::RenderOptions opts{};
  expect(opts.redesigned_ui == false, "Redesigned UI is OFF by default");
  expect(gx::redesigned_ui::effective_flags(opts, false) == 0u, "Default flags are 0");
  opts.redesigned_ui = true;
  expect(gx::redesigned_ui::effective_flags(opts, false) == MU_RUI_FLAG_ALL, "All flags active when enabled");
  expect(gx::redesigned_ui::effective_flags(opts, true) == 0u, "Clean Replays suppresses Redesigned UI completely");
  opts.redesigned_ui_select = false;
  expect((gx::redesigned_ui::effective_flags(opts, false) & (MU_RUI_FLAG_CSS | MU_RUI_FLAG_SSS)) == 0u,
         "Granular select toggle disables CSS/SSS bits");
  expect((gx::redesigned_ui::effective_flags(opts, false) & MU_RUI_FLAG_HUD) != 0u,
         "HUD bit stays active when select toggle is off");
}

void run_headless_render_tests(const std::string& out_dir, const std::string& iso_path) {
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
  if (!iso_path.empty()) gx::redesigned_ui::set_iso_path(iso_path);

  ImFont* f_disp = nullptr;
  ImFont* f_head = nullptr;
  ImFont* f_body = nullptr;
#ifdef _WIN32
  if (std::filesystem::exists("C:\\Windows\\Fonts\\bahnschrift.ttf")) {
    f_disp = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\bahnschrift.ttf", 64.0f);
    f_head = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\bahnschrift.ttf", 28.0f);
    f_body = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\bahnschrift.ttf", 18.0f);
  }
#endif
  if (!f_disp) {
    f_disp = io.Fonts->AddFontDefaultVector();
    f_head = f_disp;
    f_body = f_disp;
  }
  gx::redesigned_ui::set_fonts(f_disp, f_head, f_body, f_disp);

  auto ack_textures = [](ImDrawData* dd) {
    if (dd && dd->Textures) {
      for (int ti = 0; ti < dd->Textures->Size; ++ti) {
        ImTextureData* td = (*dd->Textures)[ti];
        if (td && (td->Status == ImTextureStatus_WantCreate || td->Status == ImTextureStatus_WantUpdates)) {
          td->SetTexID((ImTextureID)(intptr_t)(td->UniqueID + 1));
          td->SetStatus(ImTextureStatus_OK);
        } else if (td && td->Status == ImTextureStatus_WantDestroy) {
          td->SetTexID(ImTextureID_Invalid);
          td->SetStatus(ImTextureStatus_Destroyed);
        }
      }
    }
  };

  auto render_scene = [&](const char* name, const char* png_name, int w, int h,
                          auto&& draw_fn) {
    // Run a 1-frame pre-warm + ImGui 1.92 texture status ack so dynamic font atlas growth
    // completes before rasterizing the final frame (matching real GPU backend behavior).
    for (int pass = 0; pass < 2; ++pass) {
      io.DisplaySize = ImVec2((float)w, (float)h);
      io.DeltaTime = 1.0f / 60.0f;
      ImGui::NewFrame();
      draw_fn(ImGui::GetBackgroundDrawList(), (float)w, (float)h);
      ImGui::Render();
      ImDrawData* dd = ImGui::GetDrawData();
      ack_textures(dd);
      if (pass == 1) {
        verify_draw_data(name, dd);
        if (!out_dir.empty() && png_name) {
          std::filesystem::create_directories(out_dir);
          Canvas canvas(w, h);
          canvas.clear(5, 8, 15, 255);
          rasterize_draw_data(canvas, dd);
          const std::string path = (std::filesystem::path(out_dir) / png_name).string();
          expect(stbi_write_png(path.c_str(), w, h, 4, canvas.rgba.data(), w * 4) != 0, path.c_str());
        }
      }
    }
  };

  auto measure_snapshot_vertices = [&](const MuRedesignedUiSnapshot& snap, float time_sec = 8.0f, float dt = 1.0f) -> int {
    io.DisplaySize = ImVec2(1280.0f, 720.0f);
    io.DeltaTime = 1.0f / 60.0f;
    ImGui::NewFrame();
    gx::redesigned_ui::draw_snapshot_for_test(snap, ImGui::GetBackgroundDrawList(),
                                              ImVec2(0, 0), ImVec2(1280.0f, 720.0f), time_sec, dt);
    ImGui::Render();
    ImDrawData* dd = ImGui::GetDrawData();
    ack_textures(dd);
    return count_draw_vertices(dd);
  };

  auto reset_match_anim = [&]() {
    MuRedesignedUiSnapshot none{};
    none.valid = 1;
    none.snapshot_version = MU_RUI_SNAPSHOT_VERSION;
    none.screen = MU_RUI_SCREEN_NONE;
    none.active_flags = MU_RUI_FLAG_ALL;
    io.DisplaySize = ImVec2(1280.0f, 720.0f);
    io.DeltaTime = 1.0f / 60.0f;
    ImGui::NewFrame();
    gx::redesigned_ui::draw_snapshot_for_test(none, ImGui::GetBackgroundDrawList(),
                                              ImVec2(0, 0), ImVec2(1280.0f, 720.0f), 0.0f, 1.0f);
    ImGui::Render();
    ack_textures(ImGui::GetDrawData());
  };

  // ---- Functional HUD, Pause & True Widescreen Regression Assertions (P0-4, P1-8, P2-6) ----
  {
    // True Widescreen over-fighter tag X alignment assertion (matches pc_settings.cpp:549, 219/320 at 16:9).
    auto measure_tag_centroid_x = [&](float ws_factor) -> float {
      reset_match_anim();
      gx::redesigned_ui::set_widescreen_factor(ws_factor);
      MuRedesignedUiSnapshot ws_snap = make_v2_snap(MU_RUI_SCREEN_MATCH);
      ws_snap.active_flags = MU_RUI_FLAG_ENABLED | MU_RUI_FLAG_HUD;
      ws_snap.match_active = 1;
      ws_snap.match_is_stock = 0;
      ws_snap.timer_enabled = 0;
      ws_snap.hud_pref_flags = MU_RUI_HUD_PREF_HIDE_PERCENTS | MU_RUI_HUD_PREF_HIDE_EMBLEMS;
      ws_snap.hud_players[0].present = 1;
      ws_snap.hud_players[0].alive = 1;
      ws_snap.hud_players[0].char_kind = 2;
      ws_snap.hud_players[0].team = -1;
      ws_snap.hud_players[0].nana_damage = -1;
      ws_snap.hud_players[0].tag_visible = 1;
      ws_snap.hud_players[0].tag_x = 160.0f;  // 0.25 of 640 (quarter-width left of center)
      ws_snap.hud_players[0].tag_y = 200.0f;
      io.DisplaySize = ImVec2(1280.0f, 720.0f);
      io.DeltaTime = 1.0f / 60.0f;
      ImGui::NewFrame();
      gx::redesigned_ui::draw_snapshot_for_test(ws_snap, ImGui::GetBackgroundDrawList(),
                                                ImVec2(0, 0), ImVec2(1280.0f, 720.0f), 1.0f, 1.0f / 60.0f);
      ImGui::Render();
      ImDrawData* dd = ImGui::GetDrawData();
      ack_textures(dd);
      double sum_x = 0.0;
      int cnt = 0;
      for (int li = 0; dd && li < dd->CmdListsCount; ++li) {
        const ImDrawList* dl = dd->CmdLists[li];
        for (int vi = 0; vi < dl->VtxBuffer.Size; ++vi) {
          if (dl->VtxBuffer[vi].pos.y < 360.0f) {  // strictly upper-half over-fighter tag vertices
            sum_x += dl->VtxBuffer[vi].pos.x;
            ++cnt;
          }
        }
      }
      return cnt > 0 ? (float)(sum_x / (double)cnt) : -1.0f;
    };
    const float cx_4x3 = measure_tag_centroid_x(1.0f);
    const float kTrue16x9 = 219.0f / 320.0f;
    const float cx_16x9 = measure_tag_centroid_x(kTrue16x9);
    const float expected_4x3 = 0.25f * 1280.0f;  // 320.0 px
    const float expected_16x9 = (0.5f + (0.25f - 0.5f) * kTrue16x9) * 1280.0f;  // 421.0 px
    expect(std::fabs(cx_4x3 - expected_4x3) < 10.0f, "4:3 over-fighter tag projects to exact 640x480 X");
    expect(std::fabs(cx_16x9 - expected_16x9) < 10.0f, "True 16:9 over-fighter tag scales inward around 0.5f by 219/320");
    gx::redesigned_ui::set_widescreen_factor(1.0f);
    reset_match_anim();

    // Training Pause Suppression (P0-4): match_is_training_pause == 1 MUST suppress Pause overlay completely.
    MuRedesignedUiSnapshot tp = make_v2_snap(MU_RUI_SCREEN_MATCH);
    tp.active_flags = MU_RUI_FLAG_ENABLED | MU_RUI_FLAG_PAUSE;  // Pause only (HUD off)
    tp.match_active = 1;
    tp.match_paused = 1;
    tp.match_pauser = 0;
    tp.match_pause_flags = 7;
    tp.match_is_training = 1;
    tp.match_is_training_pause = 1;
    expect(measure_snapshot_vertices(tp) == 0, "P0-4: Training Pause suppresses Redesigned Pause overlay (0 vertices)");

    // Z-Hide Pause Suppression (P1-8): holding Z in VS pause hides both HUD & Pause overlay cleanly.
    MuRedesignedUiSnapshot zh = make_v2_snap(MU_RUI_SCREEN_MATCH);
    zh.active_flags = MU_RUI_FLAG_ENABLED | MU_RUI_FLAG_HUD | MU_RUI_FLAG_PAUSE;
    zh.match_active = 1;
    zh.match_paused = 1;
    zh.match_pauser = 0;
    zh.match_pause_flags = 7;
    zh.match_pause_hud_hidden = 1;
    zh.timer_enabled = 1;
    zh.timer_seconds = 300;
    expect(measure_snapshot_vertices(zh) == 0, "P1-8: match_pause_hud_hidden suppresses Pause & HUD cleanly (0 vertices)");

    // Pause bitmask check (P1-8): bit 1 = LRAS Quit, bit 2 = Z, bit 4 = Free Camera.
    MuRedesignedUiSnapshot p_base = make_v2_snap(MU_RUI_SCREEN_MATCH);
    p_base.active_flags = MU_RUI_FLAG_ENABLED | MU_RUI_FLAG_PAUSE;
    p_base.match_active = 1;
    p_base.match_paused = 1;
    p_base.match_pauser = 0;

    p_base.match_pause_flags = 0;  // Continue + Camera Locked only
    const int vtx_p0 = measure_snapshot_vertices(p_base);
    p_base.match_pause_flags = 4;  // Bit 4: Free Camera unlocked ("FREE CAMERA / STICK")
    const int vtx_p4 = measure_snapshot_vertices(p_base);
    p_base.match_pause_flags = 5;  // Bit 1 + Bit 4: adds Quit Game row + bottom-right (L)(R)(A)(START chord
    const int vtx_p5 = measure_snapshot_vertices(p_base);
    p_base.match_pause_flags = 7;  // Bit 1 + Bit 2 + Bit 4: adds Hide HUD row + (Z) prompt
    const int vtx_p7 = measure_snapshot_vertices(p_base);
    expect(vtx_p0 > 0 && vtx_p4 > 0, "Pause renders with valid vertices");
    expect(vtx_p4 != vtx_p0, "P1-8: Pause bit 4 toggles Free Camera vs Camera Locked");
    expect(vtx_p5 > vtx_p4, "P1-8: Pause bit 1 adds Quit Game row and LRAS chord");
    expect(vtx_p7 > vtx_p5, "P1-8: Pause bit 2 adds Z Hide HUD / Retry row and prompt");

    // HUD Preference NO_GO_TEXT suppression check (P2-6)
    MuRedesignedUiSnapshot go = make_v2_snap(MU_RUI_SCREEN_MATCH);
    go.active_flags = MU_RUI_FLAG_ENABLED | MU_RUI_FLAG_HUD;
    go.match_active = 1;
    go.match_banner = MU_RUI_BANNER_GO;
    go.match_banner_frame = 6;
    go.hud_pref_flags = 0;
    const int vtx_go_shown = measure_snapshot_vertices(go);
    go.hud_pref_flags = MU_RUI_HUD_PREF_NO_GO_TEXT;
    const int vtx_go_hidden = measure_snapshot_vertices(go);
    expect(vtx_go_shown > 0, "GO! callout draws when NO_GO_TEXT is off");
    expect(vtx_go_hidden == 0, "P2-6: MU_RUI_HUD_PREF_NO_GO_TEXT suppresses READY/GO! callouts");
  }

  // ---- Headless Preview Renders (All v2 Rich Fixtures) ----

  // 1. Title Screen
  {
    MuRedesignedUiSnapshot s = make_v2_snap(MU_RUI_SCREEN_TITLE);
    s.title_ready = 1;
    s.title_intro_active = 0;
    render_scene("title", "01_title.png", 1280, 720, [&](ImDrawList* dl, float w, float h) {
      draw_simulated_stage_backdrop(dl, w, h);
      gx::redesigned_ui::draw_snapshot_for_test(s, dl, ImVec2(0, 0), ImVec2(w, h), 1.4f, 1.0f / 60.0f);
    });
  }

  // 2. Main Menu (Lower-left Swiss grid + online status pill)
  {
    MuRedesignedUiSnapshot s = make_v2_snap(MU_RUI_SCREEN_MAIN_MENU);
    s.menu_kind = 0;
    s.menu_selection = 1;
    s.menu_item_count = 5;
    s.menu_supported = 1;
    s.menu_item_mask = 0x1Fu;
    s.menu_online_connected = 1;
    std::snprintf(s.menu_online_tag, sizeof s.menu_online_tag, "SFWY (3910 RP)");
    render_scene("main_menu", "02_main_menu.png", 1280, 720, [&](ImDrawList* dl, float w, float h) {
      gx::redesigned_ui::draw_snapshot_for_test(s, dl, ImVec2(0, 0), ImVec2(w, h), 2.0f, 1.0f);
    });
  }

  // 3. Online Play Submenu (v2 dynamic rows + sliders + notice + breadcrumb)
  {
    MuRedesignedUiSnapshot s = make_v2_snap(MU_RUI_SCREEN_MAIN_MENU);
    s.menu_kind = 8;
    s.menu_prev = 1;
    s.menu_selection = 1;
    s.menu_item_count = 5;
    s.menu_row_count = 5;
    s.menu_supported = 1;
    s.menu_online_page = 0;
    s.menu_online_connected = 1;
    s.menu_item_mask = 0x1Fu;
    s.menu_row_coming_soon_mask = 0x10u;
    std::snprintf(s.menu_breadcrumb, sizeof s.menu_breadcrumb, "1-P MODE / ONLINE PLAY");
    std::snprintf(s.menu_online_tag, sizeof s.menu_online_tag, "SFWY (3910 RP)");
    std::snprintf(s.menu_notice, sizeof s.menu_notice, "Connected to YouGame & Slippi rollback matchmaking.");
    static constexpr const char* kRows[5] = {
      "YOUGAME RANKED", "YOUGAME UNRANKED", "YOUGAME DOUBLES", "YOUGAME FRIENDS", "SQUAD STRIKE"
    };
    static constexpr const char* kDescs[5] = {
      "Competitive ranked sets with matchmaking rating.",
      "Quick rollback matchmaking across YouGame and Slippi.",
      "2v2 doubles rollback netplay with YouGame matchmaking.",
      "Join or host an arena lobby with friends.",
      "4-fighter elimination sets against online opponents."
    };
    for (int i = 0; i < 5; ++i) {
      std::snprintf(s.menu_row_labels[i], sizeof s.menu_row_labels[i], "%s", kRows[i]);
      std::snprintf(s.menu_row_descs[i], sizeof s.menu_row_descs[i], "%s", kDescs[i]);
    }
    s.menu_row_has_slider[0] = 1;
    std::snprintf(s.menu_row_slider_text[0], sizeof s.menu_row_slider_text[0], "Ranked | Doubles");
    s.menu_row_has_slider[1] = 1;
    std::snprintf(s.menu_row_slider_text[1], sizeof s.menu_row_slider_text[1], "YouGame | Both | Slippi");
    render_scene("online_menu", "03_online_menu.png", 1280, 720, [&](ImDrawList* dl, float w, float h) {
      gx::redesigned_ui::draw_snapshot_for_test(s, dl, ImVec2(0, 0), ImVec2(w, h), 2.5f, 1.0f);
    });
  }

  // 4. Character Select Screen (v2 2x13 grid + exact world coords + costume counts + Ready To Fight)
  {
    auto slot_center_world = [](int slot, float& wx, float& wy) {
      float nx0 = 0, ny0 = 0, nx1 = 0, ny1 = 0;
      mu_rui_css_slot_rect_norm(slot, &nx0, &ny0, &nx1, &ny1);
      wx = mu_rui_css_nx_to_world((nx0 + nx1) * 0.5f);
      wy = mu_rui_css_ny_to_world((ny0 + ny1) * 0.5f);
    };
    MuRedesignedUiSnapshot s = make_v2_snap(MU_RUI_SCREEN_CSS);
    s.css_active = 1;
    s.css_ready_to_fight = 1;
    s.css_mode_kind = MU_RUI_CSS_MODE_VS;
    s.css_stocks = 4;
    s.css_time_minutes = 8;
    s.css_mode = 1;
    s.css_door_count = 4;
    s.css_unlocked_mask = 0xFFFFFFFFu;
    // P1 Captain Falcon (slot 7 -> icon 7, ckind 0, 6 costumes)
    s.css_ports[0].kind = 0;
    s.css_ports[0].sel_icon = 7;
    s.css_ports[0].char_kind = 0;
    s.css_ports[0].costume = 0;
    s.css_ports[0].costume_count = 6;
    s.css_ports[0].locked = 1;
    slot_center_world(7, s.css_ports[0].puck_x, s.css_ports[0].puck_y);
    s.css_ports[0].hand_x = s.css_ports[0].puck_x - MU_RUI_CSS_HAND_TO_TIP_X;
    s.css_ports[0].hand_y = s.css_ports[0].puck_y - MU_RUI_CSS_HAND_TO_TIP_Y;
    std::snprintf(s.css_ports[0].nametag, sizeof s.css_ports[0].nametag, "ACE");
    // P2 Fox (slot 14 -> icon 10, ckind 2, 4 costumes)
    s.css_ports[1].kind = 0;
    s.css_ports[1].sel_icon = 10;
    s.css_ports[1].char_kind = 2;
    s.css_ports[1].costume = 2;
    s.css_ports[1].costume_count = 4;
    s.css_ports[1].locked = 1;
    slot_center_world(14, s.css_ports[1].puck_x, s.css_ports[1].puck_y);
    s.css_ports[1].hand_x = s.css_ports[1].puck_x - MU_RUI_CSS_HAND_TO_TIP_X;
    s.css_ports[1].hand_y = s.css_ports[1].puck_y - MU_RUI_CSS_HAND_TO_TIP_Y;
    // P3 & P4 Open
    s.css_ports[2].kind = 3; s.css_ports[2].sel_icon = 0xFF; s.css_ports[2].char_kind = 0xFF;
    s.css_ports[3].kind = 3; s.css_ports[3].sel_icon = 0xFF; s.css_ports[3].char_kind = 0xFF;
    render_scene("css", "04_css.png", 1280, 720, [&](ImDrawList* dl, float w, float h) {
      gx::redesigned_ui::draw_snapshot_for_test(s, dl, ImVec2(0, 0), ImVec2(w, h), 3.0f, 1.0f);
    });

    // Also verify 1P door layout + 2P Training + nametag dropdown emit valid draw data (no PNG needed)
    MuRedesignedUiSnapshot css_1p = s;
    css_1p.css_door_count = 1;
    css_1p.css_mode_kind = MU_RUI_CSS_MODE_1P_CLASSIC;
    css_1p.css_1p_difficulty = 3;
    css_1p.css_1p_stocks = 3;
    css_1p.css_ready_to_fight = 0;
    css_1p.css_ports[0].tag_dropdown_open = 1;
    css_1p.css_ports[0].tag_dropdown_count = 3;
    css_1p.css_ports[0].tag_dropdown_sel = 1;
    std::snprintf(css_1p.css_ports[0].tag_dropdown_entries[0], 12, "ACE");
    std::snprintf(css_1p.css_ports[0].tag_dropdown_entries[1], 12, "BOLT");
    std::snprintf(css_1p.css_ports[0].tag_dropdown_entries[2], 12, "NEW NAME");
    expect(measure_snapshot_vertices(css_1p) > 0, "CSS 1P layout with nametag dropdown renders cleanly");

    MuRedesignedUiSnapshot css_2p = s;
    css_2p.css_door_count = 2;
    css_2p.css_mode_kind = MU_RUI_CSS_MODE_TRAINING;
    css_2p.css_ready_to_fight = 0;
    css_2p.css_ports[1].kind = 1;
    css_2p.css_ports[1].cpu_level = 9;
    expect(measure_snapshot_vertices(css_2p) > 0, "CSS 2P Training layout renders cleanly");
  }

  // 5. Stage Select Screen (v2 lower-third strip + sss_hover_valid + striking + Frozen Stadium)
  {
    MuRedesignedUiSnapshot s = make_v2_snap(MU_RUI_SCREEN_SSS);
    s.sss_active = 1;
    s.sss_hovered_index = 25;  // Final Destination (primary slot 1)
    s.sss_hovered_stkind = 0x20;
    s.sss_hover_valid = 1;
    s.sss_strike_enabled = 1;
    s.sss_frozen_toggle_enabled = 1;
    s.sss_frozen_stadium = 1;
    s.sss_unlocked_mask = 0x3FFFFFFFu;
    s.sss_struck_mask = (1u << 24) | (1u << 8);  // Battlefield & FoD struck
    float nx0 = 0, ny0 = 0, nx1 = 0, ny1 = 0;
    mu_rui_sss_primary_rect_norm(1, &nx0, &ny0, &nx1, &ny1);
    s.sss_cursor_x = MU_RUI_SSS_WORLD_X_MIN + (nx0 + nx1) * 0.5f * (MU_RUI_SSS_WORLD_X_MAX - MU_RUI_SSS_WORLD_X_MIN);
    s.sss_cursor_y = MU_RUI_SSS_WORLD_Y_MAX - (ny0 + ny1) * 0.5f * (MU_RUI_SSS_WORLD_Y_MAX - MU_RUI_SSS_WORLD_Y_MIN);
    render_scene("sss", "05_sss.png", 1280, 720, [&](ImDrawList* dl, float w, float h) {
      gx::redesigned_ui::draw_snapshot_for_test(s, dl, ImVec2(0, 0), ImVec2(w, h), 4.0f, 1.0f);
    });
  }

  // 6. Match HUD 2P (Dave's centered inner Slots 1 & 2, quiet outer hairlines, 0% / 57%, off-screen edge tag)
  {
    auto make_hp = [](uint8_t ckind, uint8_t costume, int8_t team, uint8_t stocks, int16_t dmg,
                      int16_t nana, uint8_t hitstun, uint8_t is_cpu, uint8_t alive,
                      float tx, float ty, uint8_t tvis, const char* name,
                      uint8_t edge = MU_RUI_EDGE_NONE, float ox = 0.0f, float oy = 0.0f) {
      MuRuiHudPlayer p{};
      p.present = 1; p.is_cpu = is_cpu; p.alive = alive; p.hitstun = hitstun;
      p.char_kind = ckind; p.costume = costume; p.team = team; p.stocks = stocks;
      p.damage = dmg; p.nana_damage = nana; p.damage_exact = (float)dmg;
      p.tag_x = tx; p.tag_y = ty; p.tag_visible = tvis;
      p.offscreen_edge = edge; p.offscreen_x = ox; p.offscreen_y = oy;
      if (name && *name) std::snprintf(p.name, sizeof p.name, "%s", name);
      return p;
    };
    MuRedesignedUiSnapshot s = make_v2_snap(MU_RUI_SCREEN_MATCH);
    s.match_active = 1;
    s.match_is_stock = 1;
    s.timer_enabled = 1;
    s.timer_seconds = 475;
    s.timer_centiseconds = 68;
    s.hud_players[0] = make_hp(0, 0, -1, 4, 0, -1, 0, 0, 1, 236.0f, 250.0f, 1, "");
    s.hud_players[1] = make_hp(2, 0, -1, 4, 57, -1, 1, 0, 1, 616.0f, 224.0f, 0, "ACE",
                               MU_RUI_EDGE_RIGHT, 616.0f, 224.0f);
    reset_match_anim();
    render_scene("match_hud_2p", "06_match_hud_2p.png", 1280, 720, [&](ImDrawList* dl, float w, float h) {
      draw_simulated_stage_backdrop(dl, w, h);
      gx::redesigned_ui::draw_snapshot_for_test(s, dl, ImVec2(0, 0), ImVec2(w, h), 5.0f, 1.0f / 60.0f);
    });

    // Exercise replay bar clearance + odometer damage roll + stock loss burst + KO % hide
    gx::redesigned_ui::set_replay_bar_height(72.0f);
    s.is_replay = 1;
    s.frame_counter = 2;
    s.hud_players[1].damage = 84;
    s.hud_players[1].damage_exact = 84.0f;
    s.hud_players[1].stocks = 3;
    expect(measure_snapshot_vertices(s, 5.05f, 0.05f) > 0, "HUD odometer roll, stock burst, and replay lift render cleanly");
    s.hud_players[1].is_ko_respawning = 1;
    expect(measure_snapshot_vertices(s, 5.20f, 1.0f) > 0, "HUD KO respawning % hide renders cleanly");
    gx::redesigned_ui::set_replay_bar_height(0.0f);
    reset_match_anim();
  }

  // 7. Match HUD 4P Teams + Ice Climbers Nana + KO Respawning + Urgent <10s Timer + GAME! Callout
  {
    auto make_hp = [](uint8_t ckind, uint8_t costume, int8_t team, uint8_t stocks, int16_t dmg,
                      int16_t nana, uint8_t hitstun, uint8_t is_cpu, uint8_t alive,
                      uint8_t ko_respawn, const char* name) {
      MuRuiHudPlayer p{};
      p.present = 1; p.is_cpu = is_cpu; p.alive = alive; p.hitstun = hitstun;
      p.char_kind = ckind; p.costume = costume; p.team = team; p.stocks = stocks;
      p.damage = dmg; p.nana_damage = nana; p.damage_exact = (float)dmg;
      p.is_ko_respawning = ko_respawn;
      if (name && *name) std::snprintf(p.name, sizeof p.name, "%s", name);
      return p;
    };
    MuRedesignedUiSnapshot s = make_v2_snap(MU_RUI_SCREEN_MATCH);
    s.match_active = 1;
    s.match_is_stock = 1;
    s.match_is_teams = 1;
    s.timer_enabled = 1;
    s.timer_seconds = 7;
    s.timer_centiseconds = 45;
    s.match_banner = MU_RUI_BANNER_GAME;
    s.match_banner_frame = 12;
    s.hud_pref_flags = MU_RUI_HUD_PREF_NANA_PERCENT | MU_RUI_HUD_PREF_PLAYER_NICKNAMES;
    s.hud_players[0] = make_hp(19, 0, 0, 2, 64, -1, 0, 0, 1, 0, "PLUP");     // Sheik portrait check!
    s.hud_players[1] = make_hp(14, 0, 0, 3, 18, 47, 0, 0, 1, 0, "WOBBLES");  // Ice Climbers + Nana pill
    s.hud_players[2] = make_hp(9, 1, 1, 1, 168, -1, 1, 0, 1, 0, "BOLT");     // Critical 160%+ ruby glow
    s.hud_players[3] = make_hp(15, 2, 1, 0, 0, -1, 0, 1, 0, 1, "");          // KO'd -> % hidden cleanly
    reset_match_anim();
    render_scene("match_hud_4p_banner", "07_match_hud_4p_banner.png", 1280, 720, [&](ImDrawList* dl, float w, float h) {
      draw_simulated_stage_backdrop(dl, w, h);
      gx::redesigned_ui::draw_snapshot_for_test(s, dl, ImVec2(0, 0), ImVec2(w, h), 6.0f, 1.0f / 60.0f);
    });
    reset_match_anim();
  }

  // 8. Centered Twin-Rail Pause Overlay (flag = 7 -> LRAS + Z + Free Camera bit 4)
  {
    auto make_hp = [](uint8_t ckind, uint8_t stocks, int16_t dmg) {
      MuRuiHudPlayer p{};
      p.present = 1; p.alive = 1; p.char_kind = ckind; p.team = -1;
      p.stocks = stocks; p.damage = dmg; p.nana_damage = -1; p.damage_exact = (float)dmg;
      return p;
    };
    MuRedesignedUiSnapshot s = make_v2_snap(MU_RUI_SCREEN_MATCH);
    s.match_active = 1;
    s.match_is_stock = 1;
    s.timer_enabled = 1;
    s.timer_seconds = 315;
    s.timer_centiseconds = 50;
    s.match_paused = 1;
    s.match_pauser = 0;
    s.match_pause_flags = 7;  // LRAS (1) | Z Hide HUD (2) | Free Camera (4)
    s.match_is_training_pause = 0;
    s.match_pause_hud_hidden = 0;
    s.hud_players[0] = make_hp(0, 4, 42);
    s.hud_players[1] = make_hp(2, 3, 98);
    render_scene("pause", "08_pause.png", 1280, 720, [&](ImDrawList* dl, float w, float h) {
      draw_simulated_stage_backdrop(dl, w, h);
      gx::redesigned_ui::draw_snapshot_for_test(s, dl, ImVec2(0, 0), ImVec2(w, h), 7.0f, 1.0f);
    });
  }

  // 9. F1 Settings "Redesigned" Style Gallery Preview Card (320x240)
  render_scene("settings_preview", "redesigned.png", 320, 240, [&](ImDrawList* dl, float w, float h) {
    draw_simulated_stage_backdrop(dl, w, h);
    const ImVec2 p0(14, 12), p1(w - 14, h - 12);
    const ImU32 accent = gx::redesigned::settings_theme::accent_for(0);
    gx::redesigned::settings_theme::draw_panel_backdrop(dl, p0, p1, 0.96f, accent);
    gx::redesigned::theme::draw_text_tracked(dl, f_body, 7.0f, ImVec2(p0.x + 12, p0.y + 8),
                                             gx::redesigned::theme::ink_muted(0.86f), "MELEE UNLOCKED / REDESIGNED", 1.0f, false);
    gx::redesigned::theme::draw_text_tracked(dl, f_head, 15.5f, ImVec2(p0.x + 11, p0.y + 18),
                                             gx::redesigned::theme::ink_primary(1.0f), "PC SETTINGS", 1.6f, false);
    dl->AddLine(ImVec2(p0.x + 12, p0.y + 37), ImVec2(p1.x - 12, p0.y + 37), gx::redesigned::theme::rgba(246, 249, 252, 0.24f), 1.0f);
    gx::redesigned::settings_theme::draw_nav_rail_divider(dl, p0.x + 98, p0.y + 42, p1.y - 28);
    static const char* nav[6] = {"VIDEO", "AUDIO", "GAME", "CONTROLS", "OVERLAYS", "CUSTOMIZE"};
    for (int i = 0; i < 6; ++i) {
      const ImVec2 na(p0.x + 10, p0.y + 43 + i * 24.0f), nb(p0.x + 94, na.y + 21.0f);
      const bool sel = (i == 5);
      if (sel) {
        dl->AddRectFilledMultiColor(na, nb,
                                    gx::redesigned::theme::rgba(255, 255, 255, 0.11f),
                                    gx::redesigned::theme::rgba(255, 255, 255, 0.0f),
                                    gx::redesigned::theme::rgba(255, 255, 255, 0.0f),
                                    gx::redesigned::theme::rgba(255, 255, 255, 0.08f));
        dl->AddRectFilled(na, ImVec2(na.x + 2.5f, nb.y), accent);
        gx::redesigned::theme::draw_cursor_tri(dl, ImVec2(na.x + 6.5f, (na.y + nb.y) * 0.5f), 5.5f,
                                               gx::redesigned::theme::ink_primary(1.0f));
      }
      dl->AddText(f_body, 9.2f, ImVec2(na.x + (sel ? 16.0f : 10.0f), na.y + 5.5f),
                  sel ? gx::redesigned::theme::ink_primary(1.0f) : gx::redesigned::theme::ink_secondary(0.70f), nav[i]);
    }
    // Right section header + sleek preview rows
    const float rx = p0.x + 106.0f, rw = p1.x - 12.0f - rx;
    gx::redesigned::settings_theme::draw_section_header(dl, f_head, ImVec2(rx, p0.y + 43), rw, 17.0f,
                                                        "REDESIGNED UI", true, false, accent);
    static const char* rows[4] = {"Enable Redesigned UI", "Match HUD & Timer", "Pause Menu", "Character & Stage Select"};
    for (int i = 0; i < 4; ++i) {
      const ImVec2 ra(rx, p0.y + 65 + i * 29.0f), rb(rx + rw, ra.y + 23.0f);
      dl->AddRectFilled(ra, rb, gx::redesigned::theme::rgba(11, 18, 30, 0.88f), 2.0f);
      dl->AddLine(ImVec2(ra.x, rb.y), rb, gx::redesigned::theme::rgba(246, 249, 252, 0.14f), 1.0f);
      dl->AddText(f_body, 9.0f, ImVec2(ra.x + 7, ra.y + 6.5f), gx::redesigned::theme::ink_primary(0.94f), rows[i]);
      const ImVec2 ta(rb.x - 30, ra.y + 5.5f), tb(rb.x - 6, rb.y - 5.5f);
      dl->AddRectFilled(ta, tb, accent, 6.0f);
      dl->AddCircleFilled(ImVec2(tb.x - 6.0f, (ta.y + tb.y) * 0.5f), 4.2f, gx::redesigned::theme::ink_primary(1.0f), 16);
    }
    dl->AddLine(ImVec2(p0.x + 12, p1.y - 24), ImVec2(p1.x - 12, p1.y - 24), gx::redesigned::theme::rgba(246, 249, 252, 0.24f), 1.0f);
    dl->AddText(f_body, 8.2f, ImVec2(p0.x + 12, p1.y - 18), gx::redesigned::theme::ink_secondary(0.85f), "F1 RETURN");
    dl->AddRectFilled(ImVec2(p1.x - 64, p1.y - 20), ImVec2(p1.x - 12, p1.y - 6), gx::redesigned::theme::ready_crimson(0.92f), 2.0f);
    dl->AddText(f_body, 8.0f, ImVec2(p1.x - 56, p1.y - 17), gx::redesigned::theme::ink_primary(1.0f), "QUIT GAME");
  });

  gx::redesigned_ui::shutdown();
  ImGui::DestroyContext();
}

}  // namespace

int main(int argc, char** argv) {
  std::string out_dir;
  std::string iso_path;
  for (int i = 1; i + 1 < argc; ++i) {
    if (std::strcmp(argv[i], "--render-previews") == 0) out_dir = argv[i + 1];
    else if (std::strcmp(argv[i], "--iso") == 0) iso_path = argv[i + 1];
  }
  run_abi_and_options_tests();
  run_headless_render_tests(out_dir, iso_path);
  if (g_failures > 0) {
    std::fprintf(stderr, "redesigned_ui_test: %d failure(s)\n", g_failures);
    return 1;
  }
  std::printf("redesigned_ui_test: all checks passed\n");
  return 0;
}
