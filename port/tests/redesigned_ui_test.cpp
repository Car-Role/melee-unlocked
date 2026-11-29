// Automated unit + headless ImGui rendering + PNG visual preview generator for the optional
// Redesigned UI refresh (mu_redesigned_ui.h / redesigned_ui.h / ui_sources/redesigned/).
// Run without args to execute all assertions (CTest).
// Run with `--render-previews <out_dir> [--iso <path>]` to rasterize 1280x720 previews of every
// screen plus the 320x240 `redesigned.png` F1 Settings gallery thumbnail.
// SPDX-License-Identifier: GPL-2.0-or-later
#include "redesigned_ui.h"
#include "live_view.h"
#include "render_options.h"
#include "mu_host.h"
#include "ui_sources/redesigned/theme.h"
#include "ui_sources/redesigned/settings_theme.inl"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb/stb_image_write.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <future>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_set>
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
    const float fx = std::clamp(u * (float)w - 0.5f, 0.0f, (float)(w - 1));
    const float fy = std::clamp(v * (float)h - 0.5f, 0.0f, (float)(h - 1));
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

// The stand-in game frame of the style frames (docs/redesigned-ui/mockups/_hud.css): not part of the
// design, it is what the HUD has to survive. Bright = the Dream Land / Fountain extreme.
void draw_stand_in_game(ImDrawList* dl, float w, float h, bool bright, bool paused) {
  const float u = h / 1080.0f, x0 = (w - 1920.0f * u) * 0.5f;
  auto P = [&](float x, float y) { return ImVec2(x0 + x * u, y * u); };
  auto band = [&](float y0, float y1, ImU32 a, ImU32 b) {
    dl->AddRectFilledMultiColor(ImVec2(0, y0 * h), ImVec2(w, y1 * h), a, a, b, b);
  };
  if (bright) {
    band(0.0f, 0.5f, IM_COL32(207, 224, 255, 255), IM_COL32(241, 236, 255, 255));
    band(0.5f, 0.72f, IM_COL32(241, 236, 255, 255), IM_COL32(255, 255, 255, 255));
    band(0.72f, 1.0f, IM_COL32(255, 255, 255, 255), IM_COL32(232, 246, 255, 255));
  } else {
    band(0.0f, 0.55f, IM_COL32(7, 10, 34, 255), IM_COL32(21, 26, 82, 255));
    band(0.55f, 1.0f, IM_COL32(21, 26, 82, 255), IM_COL32(42, 30, 92, 255));
    for (int i = 0; i < 120; ++i) {
      const float sx = std::fmod(20.0f + (float)i * 190.0f + (float)(i / 10) * 37.0f, 1920.0f);
      const float sy = std::fmod(30.0f + (float)i * 170.0f, 1080.0f);
      dl->AddRectFilled(P(sx, sy), P(sx + 1.5f, sy + 1.5f), IM_COL32(255, 255, 255, 120));
    }
  }
  const ImU32 plat_top = bright ? IM_COL32(246, 241, 255, 255) : IM_COL32(93, 106, 168, 255);
  const ImU32 plat_bot = bright ? IM_COL32(207, 198, 238, 255) : IM_COL32(42, 49, 96, 255);
  const ImU32 plat_edge = bright ? IM_COL32(255, 255, 255, 255) : IM_COL32(170, 182, 255, 255);
  auto plat = [&](float x, float y, float pw, float ph) {
    dl->AddRectFilledMultiColor(P(x, y), P(x + pw, y + ph), plat_top, plat_top, plat_bot, plat_bot);
    dl->AddRectFilled(P(x, y), P(x + pw, y + 6), plat_edge);
  };
  plat(420, 700, 1080, 80);
  plat(560, 540, 240, 18);
  plat(1120, 540, 240, 18);
  plat(840, 392, 240, 18);
  const ImU32 f_top = bright ? IM_COL32(95, 102, 148, 255) : IM_COL32(233, 236, 255, 255);
  const ImU32 f_bot = bright ? IM_COL32(43, 48, 89, 255) : IM_COL32(141, 149, 196, 255);
  auto fighter = [&](float x, float y) {
    dl->AddRectFilledMultiColor(P(x, y + 32), P(x + 64, y + 78), f_top, f_top, f_bot, f_bot);
    dl->AddCircleFilled(P(x + 32, y + 32), 32 * u, f_top, 32);
    dl->AddCircleFilled(P(x + 32, y + 78), 32 * u, f_bot, 32);
  };
  fighter(paused ? 900 : 700, 592);
  fighter(1206, 432);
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

// Review round 2 (F9, F11, P12): the half-plane clips that slanted wipes, the pause blade and the
// split-colour cursor rule are built on.
void run_clip_tests() {
  namespace th = gx::redesigned::theme;
  const th::ClipVert quad[4] = {{ImVec2(0, 0), ImVec2(0, 0)}, {ImVec2(100, 0), ImVec2(1, 0)},
                                {ImVec2(100, 100), ImVec2(1, 1)}, {ImVec2(0, 100), ImVec2(0, 1)}};
  th::ClipVert out[16];
  expect(th::clip_convex(quad, 4, out, 16) == 4, "clip: no planes keeps a quad whole");
  {
    th::ClipScope s{th::keep_left_of_slant(50.0f, 100.0f)};
    const int n = th::clip_convex(quad, 4, out, 16);
    float max_bottom = -1.0f, max_top = -1.0f;
    for (int i = 0; i < n; ++i) {
      if (out[i].p.y > 99.0f) max_bottom = std::max(max_bottom, out[i].p.x);
      if (out[i].p.y < 1.0f) max_top = std::max(max_top, out[i].p.x);
    }
    expect(n == 4, "clip: a slanted edge cuts a quad into a quad");
    expect(std::fabs(max_bottom - 50.0f) < 0.01f, "clip: the slanted edge passes through its point");
    expect(std::fabs(max_top - (50.0f + 100.0f * th::kTanSlant)) < 0.01f, "clip: the edge leans right going up, like a blade");
  }
  expect(th::clip_planes().empty(), "clip: a ClipScope pops its planes");
  {
    th::ClipScope s{th::keep_below(200.0f)};
    expect(th::clip_convex(quad, 4, out, 16) == 0, "clip: a quad wholly outside is dropped");
  }
  // draw_split: the inside and the outside pieces cover the plane once, without overlap.
  const th::Plane region[3] = {th::keep_below(20.0f), th::keep_above(60.0f), th::keep_left_of_slant(70.0f, 40.0f)};
  float area_in = 0.0f, area_out = 0.0f;
  auto area = [&]() {
    const int n = th::clip_convex(quad, 4, out, 16);
    float a = 0.0f;
    for (int i = 0; i < n; ++i) a += out[i].p.x * out[(i + 1) % n].p.y - out[(i + 1) % n].p.x * out[i].p.y;
    return std::fabs(a) * 0.5f;
  };
  th::draw_split(region, 3, [&](bool inside) { (inside ? area_in : area_out) += area(); });
  expect(std::fabs(area_in - 40.0f * 70.0f) < 0.5f, "draw_split: the inside is the plate's shape");
  expect(std::fabs(area_in + area_out - 10000.0f) < 0.5f, "draw_split: inside and outside tile the quad exactly");
}

void run_abi_and_options_tests() {
  run_clip_tests();
  expect(MU_HOST_API_VERSION == 35u, "MU_HOST_API_VERSION is 35 (34 control options, 35 Redesigned UI)");
  expect(MU_RUI_SNAPSHOT_VERSION == 6u, "MU_RUI_SNAPSHOT_VERSION is 6 (live-3d L-B step 0: live3d_draw_us)");
  {
    // Review round 3, H26: the lens keep-out lines (ring outer edge = centre +- (27 x 2.25 + 9)u).
    auto ring_bottom_u = [](float y480) { return y480 * 2.25f + 27.0f * 2.25f + 9.0f; };
    auto ring_top_u = [](float y480) { return y480 * 2.25f - 27.0f * 2.25f - 9.0f; };
    const float bottom = mu_rui_lens_keep_out_y(402.7f, 400.0f);   // Melee's bottom edge, far from centre
    expect(std::fabs(ring_bottom_u(bottom) - 800.0f) < 0.01f, "lens: a bottom-edge ring ends on y 800");
    expect(std::fabs(ring_bottom_u(mu_rui_lens_keep_out_y(402.7f, 0.0f)) - 800.0f) < 0.01f, "lens: also at the centre");
    const float top = mu_rui_lens_keep_out_y(77.3f, 120.0f);         // Melee's top edge, near the timer
    expect(std::fabs(ring_top_u(top) - 110.0f) < 0.01f, "lens: a top-edge ring near the centre starts at y 110");
    expect(std::fabs(ring_top_u(mu_rui_lens_keep_out_y(77.3f, -190.0f)) - 110.0f) < 0.01f, "lens: 190u is still near");
    expect(mu_rui_lens_keep_out_y(77.3f, 191.0f) == 77.3f, "lens: away from the centre line the top is the game's");
    expect(mu_rui_lens_keep_out_y(240.0f, 0.0f) == 240.0f, "lens: a side lens mid-height is the game's");
  }
  static_assert(sizeof(MuRuiHudPlayerExt) % 4 == 0, "MuRuiHudPlayerExt stays 4-byte aligned");
  static_assert(offsetof(MuRedesignedUiSnapshot, hud_ext) == offsetof(MuRedesignedUiSnapshot, match_pad_v3) + 2,
                "v4 fields are appended after every v3 field");
  static_assert(offsetof(MuRedesignedUiSnapshot, hud_ext) % 4 == 0, "v4 hud_ext is aligned");
  static_assert(sizeof(MuRuiHudPlayer) % 4 == 0, "MuRuiHudPlayer stays 4-byte aligned");
  static_assert(offsetof(MuRedesignedUiSnapshot, match_frame) % 4 == 0, "v3 match_frame is aligned");
  static_assert(offsetof(MuRedesignedUiSnapshot, match_winner_port) == offsetof(MuRedesignedUiSnapshot, match_frame) + 4,
                "v3 winner fields follow match_frame");
  static_assert(sizeof(MuRedesignedUiSnapshot) % 4 == 0, "snapshot size stays 4-byte aligned");
  static_assert(offsetof(MuRedesignedUiSnapshot, css_live) == offsetof(MuRedesignedUiSnapshot, training_values) +
                    sizeof(((MuRedesignedUiSnapshot*)nullptr)->training_values),
                "v5 css_live is appended after every v4 field");
  static_assert(sizeof(MuRuiCssLive) == 8, "MuRuiCssLive is 8 bytes");
  static_assert(offsetof(MuRedesignedUiSnapshot, live3d_draw_us) == offsetof(MuRedesignedUiSnapshot, live3d_sim_us) + 4,
                "v6 live3d_draw_us is appended after every v5 field");
  static_assert((MU_RUI_FLAG_ALL & (MU_RUI_FLAG_LIVE3D | MU_RUI_FLAG_LIVE3D_STILL | MU_RUI_FLAG_LIVE3D_REDRAW_ALL)) == 0,
                "the live fighter is not part of MU_RUI_FLAG_ALL");
  static_assert(MU_RUI_FLAG_LIVE3D_REDRAW_ALL == (MU_RUI_FLAG_LIVE3D_REDRAW0 * 0xFu),
                "one redraw bit per door slot");
  static_assert((MU_RUI_FLAG_LIVE3D_REDRAW_ALL & (MU_RUI_FLAG_LIVE3D | MU_RUI_FLAG_LIVE3D_STILL)) == 0,
                "the redraw bits are their own");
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

  // 7. Main Stage damage ramp (DIRECTION.md 3.1): exact stops, monotonic, never darker than #D61F3A.
  {
    namespace th = gx::redesigned::theme;
    auto ch = [](ImU32 c, int shift) { return (int)((c >> shift) & 0xFFu); };
    auto is_hex = [&](ImU32 c, uint32_t hex) {
      return std::abs(ch(c, IM_COL32_R_SHIFT) - (int)((hex >> 16) & 0xFF)) <= 1 &&
             std::abs(ch(c, IM_COL32_G_SHIFT) - (int)((hex >> 8) & 0xFF)) <= 1 &&
             std::abs(ch(c, IM_COL32_B_SHIFT) - (int)(hex & 0xFF)) <= 1;
    };
    expect(is_hex(th::damage_color(0.0f), 0xF4F6FF), "ramp 0% is paper #F4F6FF");
    expect(is_hex(th::damage_color(40.0f), 0xFFE08A), "ramp 40% is #FFE08A");
    expect(is_hex(th::damage_color(80.0f), 0xFF9E4B), "ramp 80% is #FF9E4B");
    expect(is_hex(th::damage_color(110.0f), 0xFF6B3D), "ramp 110% is #FF6B3D");
    expect(is_hex(th::damage_color(150.0f), 0xF0283C), "ramp 150% is #F0283C");
    expect(is_hex(th::damage_color(200.0f), 0xD61F3A), "ramp 200% is #D61F3A");
    expect(is_hex(th::damage_color(999.0f), 0xD61F3A), "ramp never goes darker than #D61F3A");
    int prev_g = 256;
    for (int p = 0; p <= 200; p += 5) {
      const int gch = ch(th::damage_color((float)p), IM_COL32_G_SHIFT);
      expect(gch <= prev_g, "ramp green falls monotonically with damage");
      prev_g = gch;
    }
    expect(is_hex(th::stamina_color(150.0f, 150.0f), 0xF4F6FF) && is_hex(th::stamina_color(0.0f, 150.0f), 0xD61F3A),
           "stamina uses the ramp inverted on remaining HP");
    // Tokens and port voices (3.1).
    expect(is_hex(th::tok::signal(), 0xFFD60A) && is_hex(th::tok::void_(), 0x05060F) && is_hex(th::tok::paper(), 0xF4F6FF),
           "signal, void and paper tokens");
    expect(is_hex(th::port_bright(0), 0xFF4757) && is_hex(th::port_bright(1), 0x3F8CFF) && is_hex(th::port_bright(2), 0xFFC53D) &&
           is_hex(th::port_bright(3), 0x35D07F) && is_hex(th::port_bright(0, -1, true), 0x9BA3BD), "port bright voices");
    expect(is_hex(th::port_deep(0), 0xB3152A) && is_hex(th::port_bright(3, 1), 0x3F8CFF) && is_hex(th::port_bright(1, 2), 0x35D07F),
           "port deep voice; teams take red/blue/green");
  }

  // 7b. Motion library (DIRECTION.md 4).
  {
    namespace mo = gx::redesigned::motion;
    mo::set_mode(mo::Mode::Full);
    expect(near_f(mo::snap(0.0f), 0.0f) && near_f(mo::snap(1.0f), 1.0f), "snap runs 0 to 1");
    expect(mo::snap(0.25f) > 0.6f, "snap front-loads (an input is answered at once)");
    expect(mo::exit(0.25f) < 0.15f, "exit back-loads");
    float peak = 0.0f;
    for (int i = 0; i <= 100; ++i) peak = std::max(peak, mo::punch((float)i / 100.0f));
    expect(peak > 1.05f && peak < 1.15f, "punch overshoots by about 10%");
    expect(near_f(mo::stagger(0), 0.0f) && near_f(mo::stagger(1), 0.024f) && near_f(mo::stagger(9), mo::stagger(5)),
           "stagger is 24 ms per item, capped at six steps");
    // Springs integrate on fixed substeps: 60 Hz and 240 Hz land on the same value.
    mo::Spring a, b;
    a.snap_to(0.0f); b.snap_to(0.0f);
    for (int i = 0; i < 12; ++i) a.step(1.0f, 1.0f / 60.0f);
    for (int i = 0; i < 48; ++i) b.step(1.0f, 1.0f / 240.0f);
    expect(std::fabs(a.x - b.x) < 1e-3f, "spring-ui is frame-rate independent");
    mo::Spring c;
    c.snap_to(0.0f);
    for (int i = 0; i < 120; ++i) c.step(1.0f, 1.0f / 60.0f);
    expect(near_f(c.x, 1.0f, 1e-3f), "spring-ui settles");
    mo::set_mode(mo::Mode::Reduced);
    peak = 0.0f;
    for (int i = 0; i <= 100; ++i) peak = std::max(peak, mo::punch((float)i / 100.0f));
    expect(peak <= 1.0001f, "Reduced motion removes overshoot");
    expect(mo::enter(0.04f, mo::kBase).travel == 0.0f, "Reduced motion removes travel");
    mo::set_mode(mo::Mode::Off);
    expect(mo::enter(0.0f, mo::kBase).alpha == 1.0f, "Motion Off: an entrance is complete on frame 0");
    mo::set_mode(mo::Mode::Full);
  }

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

  // 10. The live 3D fighter's flag (live-3d.md 7.1, 7.3): only with the select on, on a backend that
  // resolves the tagged copy, never in Clean Replays; Motion Reduced or Off holds the first frame.
  {
    gx::RenderOptions lo{};
    lo.redesigned_ui = true;
    gx::live_view::set_supported(false);
    expect((gx::redesigned_ui::effective_flags(lo, false) & MU_RUI_FLAG_LIVE3D) == 0u,
           "live 3D: off on a backend without the live view");
    gx::live_view::set_supported(true);
    expect((gx::redesigned_ui::effective_flags(lo, false) & (MU_RUI_FLAG_LIVE3D | MU_RUI_FLAG_LIVE3D_STILL)) ==
               MU_RUI_FLAG_LIVE3D,
           "live 3D: on with the select, playing at Motion Full");
    lo.redesigned_ui_motion = 2;
    expect((gx::redesigned_ui::effective_flags(lo, false) & MU_RUI_FLAG_LIVE3D_STILL) != 0u,
           "live 3D: Motion Off holds the first frame");
    lo.redesigned_ui_motion = 0;
    expect(gx::redesigned_ui::effective_flags(lo, true) == 0u, "live 3D: nothing in Clean Replays");
    lo.redesigned_ui_live3d = false;
    expect((gx::redesigned_ui::effective_flags(lo, false) & MU_RUI_FLAG_LIVE3D) == 0u, "live 3D: the ini switch");
    lo.redesigned_ui_live3d = true;
    lo.redesigned_ui_select = false;
    expect((gx::redesigned_ui::effective_flags(lo, false) & MU_RUI_FLAG_LIVE3D) == 0u, "live 3D: only with the select");
    gx::live_view::set_supported(false);

    // The view: fresh only while resolved, stale after two frames, a dropped texture is no view.
    gx::live_view::set_texture(1, 0x1234, 240, 300);
    gx::live_view::begin_frame();
    gx::live_view::note_resolve(1, 2, 0, 7);
    gx::live_view::View v;
    expect(gx::live_view::get(1, &v) && v.kind == 2 && v.age == 0 && v.width == 240, "live view: fresh after a resolve");
    gx::live_view::begin_frame();
    gx::live_view::begin_frame();
    gx::live_view::begin_frame();
    expect(gx::live_view::get(1, &v) && v.age == 3, "live view: ages one per frame without a resolve");
    gx::live_view::set_texture(1, 0, 0, 0);
    expect(!gx::live_view::get(1, &v), "live view: none once the texture is dropped");

    // Review L4: a recreated texture (new size, or the same id over a new resource) holds no picture
    // until a copy resolves into it; the sequence byte is part of the tag.
    gx::live_view::set_texture(1, 0x1234, 240, 300);
    gx::live_view::begin_frame();
    gx::live_view::note_resolve(1, 2, 0, 7);
    expect(gx::live_view::get(1, &v), "live view L4: fresh before the resize");
    gx::live_view::set_texture(1, 0x1234, 241, 301);
    expect(!gx::live_view::get(1, &v), "live view L4: a resized texture inherits nothing");
    gx::live_view::note_resolve(1, 2, 0, 7);
    expect(gx::live_view::get(1, &v), "live view L4: fresh again after its first resolve");
    gx::live_view::invalidate(1);
    expect(!gx::live_view::get(1, &v), "live view L4: a recreated resource inherits nothing");
    gx::live_view::note_resolve(1, 2, 0, 7);

    // The door's decision (menus.inl live_view_current): fighter, costume and sequence byte; two frames
    // for a playing model, the tag alone for a still one.
    MuRuiCssLive lv{};
    lv.live_state = MU_RUI_LIVE_READY; lv.live_kind = 2; lv.live_costume = 0; lv.live_anim = 1; lv.live_seq = 0x107;
    expect(gx::redesigned_ui::live_door_current(true, lv, 2, 0, 1), "live door: the tag matches (seq low byte)");
    lv.live_seq = 0x108;
    expect(!gx::redesigned_ui::live_door_current(true, lv, 2, 0, 1), "live door L4: another sequence is the portrait");
    lv.live_seq = 0x107;
    expect(!gx::redesigned_ui::live_door_current(false, lv, 2, 0, 1), "live door: an unlocked door is the portrait");
    expect(!gx::redesigned_ui::live_door_current(true, lv, 20, 0, 1), "live door: another fighter is the portrait");
    for (int k = 0; k < 3; ++k) gx::live_view::begin_frame();
    expect(!gx::redesigned_ui::live_door_current(true, lv, 2, 0, 1), "live door: a playing model three frames old is the portrait");
    lv.live_anim = 0;
    expect(gx::redesigned_ui::live_door_current(true, lv, 2, 0, 1), "live door (ruling 4.4): a still model's picture stays current");

    // The redraw request (MU_RUI_FLAG_LIVE3D_REDRAW0 << slot): a ready model whose picture is missing,
    // recreated or another tag; none for a slot nobody asked for.
    gx::live_view::request(1, 240, 300);
    gx::live_view::expect(1, true, 2, 0, 7);
    expect(gx::live_view::redraw_mask() == 0u, "live view: no redraw while the picture is the model's");
    gx::live_view::expect(1, true, 2, 0, 8);
    expect(gx::live_view::redraw_mask() == 2u, "live view: a new sequence asks for a draw");
    gx::live_view::expect(1, true, 2, 0, 7);
    gx::live_view::invalidate(1);
    expect(gx::live_view::redraw_mask() == 2u, "live view: a recreated texture asks for a draw");
    gx::live_view::expect(1, false, 2, 0, 7);
    expect(gx::live_view::redraw_mask() == 0u, "live view: nothing asked without a ready model");
    gx::live_view::request(1, 0, 0);
    gx::live_view::set_texture(1, 0, 0, 0);

    // Review M3 (rule 5.13): the game's read is one atomic load. It returns, with the redraw bits, while
    // another thread holds the live views' mutex (the render thread or the overlay, preempted).
    {
      const uint32_t seat = MU_RUI_FLAG_ALL | MU_RUI_FLAG_LIVE3D | MU_RUI_FLAG_LIVE3D_STILL;
      gx::live_view::set_supported(true);
      gx::redesigned_ui::set_flags(seat);
      gx::live_view::request(1, 240, 300);
      gx::live_view::expect(1, true, 2, 0, 9);   // a ready still model with no picture: redraw bit 1
      std::atomic<int> held{0};
      std::atomic<bool> release{false};
      std::thread holder([&] {
        std::lock_guard<std::mutex> lock(gx::live_view::registry().mutex);
        held.store(1);
        while (!release.load()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
      });
      while (!held.load()) std::this_thread::yield();
      auto read = std::async(std::launch::async, [] { return gx::redesigned_ui::game_flags(); });
      const bool returned = read.wait_for(std::chrono::seconds(2)) == std::future_status::ready;
      expect(returned, "M3: game_flags() returns while another thread holds the live views' mutex");
      release.store(true);
      holder.join();
      const uint32_t got = read.get();
      expect(got == (seat | (MU_RUI_FLAG_LIVE3D_REDRAW0 << 1)), "M3: the word carries the seat's flags and the redraw bit");
      gx::live_view::expect(1, false, 2, 0, 9);
      expect(gx::redesigned_ui::game_flags() == seat, "M3: the redraw bit goes when the model is not ready");
      gx::live_view::request(1, 0, 0);

      // Review M4 (rule 5.14): a wanted slot with no texture for 8 game frames is given up for the visit,
      // and the game loses the live flag (its module stops through its own guard); a repeated present
      // of the same game frame counts nothing; leaving the select lifts it.
      gx::live_view::request(1, 240, 300);
      uint64_t seq = 1000;
      for (int k = 0; k < 7; ++k) gx::live_view::note_game_frame(++seq);
      gx::live_view::note_game_frame(seq);
      gx::live_view::note_game_frame(seq);
      expect(!gx::live_view::given_up(1) && (gx::redesigned_ui::game_flags() & MU_RUI_FLAG_LIVE3D),
             "M4: seven game frames without a texture are not yet a give-up");
      gx::live_view::note_game_frame(++seq);
      expect(gx::live_view::given_up(1), "M4: the eighth game frame without a texture gives the slot up");
      expect((gx::redesigned_ui::game_flags() & (MU_RUI_FLAG_LIVE3D | MU_RUI_FLAG_LIVE3D_STILL | MU_RUI_FLAG_LIVE3D_REDRAW_ALL)) == 0u &&
                 (gx::redesigned_ui::game_flags() & MU_RUI_FLAG_CSS),
             "M4: given up, the game loses the live flag and keeps the select");
      gx::live_view::request(1, 0, 0);
      expect(!gx::live_view::given_up(1) && (gx::redesigned_ui::game_flags() & MU_RUI_FLAG_LIVE3D),
             "M4: leaving the select ends the visit and lifts the give-up");
      // A redraw request unanswered (a texture, but the copy never lands with the model's tag).
      gx::live_view::request(1, 240, 300);
      gx::live_view::set_texture(1, 0x1234, 240, 300);
      gx::live_view::note_resolve(1, 2, 0, 3);
      gx::live_view::expect(1, true, 2, 0, 4);
      for (int k = 0; k < 7; ++k) gx::live_view::note_game_frame(++seq);
      expect(!gx::live_view::given_up(1), "M4: seven unanswered redraw frames are not yet a give-up");
      gx::live_view::note_resolve(1, 2, 0, 4);
      gx::live_view::note_game_frame(++seq);
      expect(!gx::live_view::given_up(1), "M4: an answer resets the count");
      gx::live_view::expect(1, true, 2, 0, 5);
      for (int k = 0; k < 8; ++k) gx::live_view::note_game_frame(++seq);
      expect(gx::live_view::given_up(1) && !(gx::redesigned_ui::game_flags() & MU_RUI_FLAG_LIVE3D),
             "M4: eight unanswered redraw frames give the slot up");
      gx::live_view::request(1, 0, 0);
      gx::live_view::set_texture(1, 0, 0, 0);
      gx::redesigned_ui::set_flags(0);
      gx::live_view::set_supported(false);
    }

    // Review X1, whole screens: a select the game runs vanilla (a console session, MEX, the lobby) gets
    // nothing of the overlay's, whatever the seat's own setting.
    {
      MuRedesignedUiSnapshot sel{};
      sel.screen = MU_RUI_SCREEN_CSS;
      sel.vanilla_suppressed = 1;
      const uint32_t all = MU_RUI_FLAG_ALL | MU_RUI_FLAG_LIVE3D;
      expect(gx::redesigned_ui::screen_flags(sel, all) == all, "whole screens: the Redesigned select keeps its flags");
      sel.vanilla_suppressed = 0;
      expect((gx::redesigned_ui::screen_flags(sel, all) & (MU_RUI_FLAG_CSS | MU_RUI_FLAG_SSS | MU_RUI_FLAG_LIVE3D)) == 0u,
             "whole screens X1: a vanilla select draws nothing of the overlay's");
      sel.screen = MU_RUI_SCREEN_SSS;
      expect((gx::redesigned_ui::screen_flags(sel, all) & MU_RUI_FLAG_SSS) == 0u, "whole screens X1: a vanilla stage select too");
      sel.screen = MU_RUI_SCREEN_MATCH;
      expect(gx::redesigned_ui::screen_flags(sel, all) == all, "whole screens: other screens keep their flags");
    }

    // Review L3: the rectangle has whole edges in screen pixels at 1080p (x1), 1200 lines (x1.111),
    // 1440p (x1.333) and 4K (x2), keeps the 4:5 shape and stands on the portrait's bottom edge.
    const float scales[] = {1.0f, 1200.0f / 1080.0f, 1440.0f / 1080.0f, 2.0f};
    for (float fb : scales) {
      int px[4];
      gx::redesigned_ui::live_door_rect_px(312.3f, 300.0f, 667.7f, 716.0f, fb, px);
      const int w = px[2] - px[0], h = px[3] - px[1];
      char what[96];
      std::snprintf(what, sizeof what, "live rect L3 at x%.3f: %d x %d from %d,%d", fb, w, h, px[0], px[1]);
      expect(w > 0 && h > 0 && std::abs((float)w / (float)h - 0.8f) < 0.01f && px[3] == (int)std::floor(716.0f * fb) &&
                 (float)px[0] >= 312.3f * fb - 0.5f && (float)px[2] <= 667.7f * fb + 0.5f,
             what);
    }
  }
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
  // The bundled Main Stage faces, straight from the source tree.
  const bool bundled = gx::redesigned_ui::load_fonts(io.Fonts, [](const char* file) {
    return (std::filesystem::path(MU_RUI_FONT_DIR) / file).string();
  });
  expect(bundled, "bundled Barlow Condensed / Barlow / JetBrains Mono load from assets/fonts");
  f_disp = io.Fonts->Fonts.Size > 0 ? io.Fonts->Fonts[0] : nullptr;
  f_head = f_disp;
  f_body = io.Fonts->Fonts.Size > 4 ? io.Fonts->Fonts[4] : f_disp;
  if (!bundled) {
    f_disp = io.Fonts->AddFontDefaultVector();
    f_head = f_body = f_disp;
    gx::redesigned_ui::set_fonts(f_disp, f_head, f_body, f_disp);
  }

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
    measure_snapshot_vertices(p_base);   // opens the pause (its entrance starts on this frame)
    measure_snapshot_vertices(p_base);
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

    // ---- Main Stage HUD (DIRECTION.md 6.9, 6.10) ----
    namespace mo = gx::redesigned::motion;
    auto vertex_bounds = [&](const MuRedesignedUiSnapshot& snap, float dt, float y_min, float y_max, ImVec2* lo, ImVec2* hi) -> int {
      io.DisplaySize = ImVec2(1920.0f, 1080.0f);
      io.DeltaTime = 1.0f / 60.0f;
      ImGui::NewFrame();
      gx::redesigned_ui::draw_snapshot_for_test(snap, ImGui::GetBackgroundDrawList(), ImVec2(0, 0), ImVec2(1920.0f, 1080.0f), 1.0f, dt);
      ImGui::Render();
      ImDrawData* dd = ImGui::GetDrawData();
      ack_textures(dd);
      *lo = ImVec2(1e9f, 1e9f);
      *hi = ImVec2(-1e9f, -1e9f);
      int n = 0;
      for (int li = 0; dd && li < dd->CmdListsCount; ++li) {
        const ImDrawList* l = dd->CmdLists[li];
        for (int vi = 0; vi < l->VtxBuffer.Size; ++vi) {
          const ImVec2 p = l->VtxBuffer[vi].pos;
          if (p.y < y_min || p.y > y_max || (l->VtxBuffer[vi].col >> 24) == 0) continue;
          lo->x = std::min(lo->x, p.x); lo->y = std::min(lo->y, p.y);
          hi->x = std::max(hi->x, p.x); hi->y = std::max(hi->y, p.y);
          ++n;
        }
      }
      return n;
    };
    auto hud_player = [](int stocks, int dmg, const char* name) {
      MuRuiHudPlayer p{};
      p.present = 1; p.alive = 1; p.char_kind = 0xFF; p.team = -1; p.stocks = (uint8_t)stocks;
      p.damage = (int16_t)dmg; p.damage_exact = (float)dmg; p.nana_damage = -1;
      p.tag_x = p.tag_y = NAN;
      if (name) std::snprintf(p.name, sizeof p.name, "%s", name);
      return p;
    };
    MuRedesignedUiSnapshot h = make_v2_snap(MU_RUI_SCREEN_MATCH);
    h.active_flags = MU_RUI_FLAG_ENABLED | MU_RUI_FLAG_HUD;
    h.match_active = 1;
    h.match_is_stock = 1;
    h.hud_players[0] = hud_player(4, 12, "KESTREL");
    h.hud_players[1] = hud_player(3, 78, "NOVA");
    ImVec2 lo, hi;

    // Centre console: both plates at the bottom centre, bottom edge 40u above the picture bottom.
    gx::redesigned_ui::set_presentation(0, 0, true);
    reset_match_anim();
    vertex_bounds(h, 1.0f / 60.0f, 700.0f, 1080.0f, &lo, &hi);
    expect(lo.x > 960.0f - 520.0f && hi.x < 960.0f + 560.0f, "1v1 console sits at the bottom centre");
    expect(hi.y <= 1080.0f - 40.0f + 8.0f, "plate bottom edge is 40u above the picture bottom");

    // Classic columns: P1's plate starts at x 150 (four columns from 150 + 440k).
    gx::redesigned_ui::set_presentation(1, 0, true);
    reset_match_anim();
    MuRedesignedUiSnapshot p1_only = h;
    p1_only.hud_players[1].present = 0;
    p1_only.hud_players[3] = hud_player(2, 40, "ORBIT");
    vertex_bounds(p1_only, 1.0f / 60.0f, 700.0f, 1080.0f, &lo, &hi);
    expect(lo.x >= 150.0f - 4.0f && lo.x <= 150.0f + 8.0f, "classic columns: P1's plate starts at x 150");
    gx::redesigned_ui::set_presentation(0, 0, true);

    // Hit feedback: the chip appears with a hit, and not when it is turned off.
    reset_match_anim();
    vertex_bounds(h, 1.0f / 60.0f, 0.0f, 1080.0f, &lo, &hi);
    MuRedesignedUiSnapshot hit = h;
    hit.frame_counter = 1;
    hit.hud_players[1].damage = 92;
    vertex_bounds(hit, 1.0f / 60.0f, 0.0f, 1080.0f, &lo, &hi);
    const int with_chip = vertex_bounds(hit, 0.2f, 0.0f, 1080.0f, &lo, &hi);
    gx::redesigned_ui::set_presentation(0, 0, false);
    reset_match_anim();
    vertex_bounds(h, 1.0f / 60.0f, 0.0f, 1080.0f, &lo, &hi);
    vertex_bounds(hit, 1.0f / 60.0f, 0.0f, 1080.0f, &lo, &hi);
    const int without_chip = vertex_bounds(hit, 0.2f, 0.0f, 1080.0f, &lo, &hi);
    expect(with_chip > without_chip, "the damage delta chip appears on a hit and can be turned off");
    gx::redesigned_ui::set_presentation(0, 0, true);

    // Budget (section 5): the 1v1 HUD with the timer stays under 3k vertices.
    MuRedesignedUiSnapshot budget = h;
    budget.timer_enabled = 1;
    budget.timer_seconds = 402;
    budget.timer_centiseconds = 17;
    reset_match_anim();
    vertex_bounds(budget, 1.0f / 60.0f, 0.0f, 1080.0f, &lo, &hi);
    const int hud_vtx = vertex_bounds(budget, 1.0f / 60.0f, 0.0f, 1080.0f, &lo, &hi);
    std::printf("redesigned_ui_test: 1v1 HUD vertices %d\n", hud_vtx);
    expect(hud_vtx > 0 && hud_vtx < 3000, "1v1 HUD stays under 3k vertices");
    // Four players with four stocks each, over-fighter chips and the timer: still under 3k.
    MuRedesignedUiSnapshot budget4 = budget;
    for (int i = 0; i < 4; ++i) {
      budget4.hud_players[i] = hud_player(4, 40 * i + 7, nullptr);
      budget4.hud_players[i].char_kind = (uint8_t)(i * 5);
      budget4.hud_players[i].tag_visible = 1;
      budget4.hud_players[i].tag_x = 120.0f + 130.0f * (float)i;
      budget4.hud_players[i].tag_y = 200.0f;
    }
    reset_match_anim();
    vertex_bounds(budget4, 1.0f / 60.0f, 0.0f, 1080.0f, &lo, &hi);
    const int hud4_vtx = vertex_bounds(budget4, 1.0f / 60.0f, 0.0f, 1080.0f, &lo, &hi);
    std::printf("redesigned_ui_test: 4-player HUD vertices %d\n", hud4_vtx);
    expect(hud4_vtx > 0 && hud4_vtx < 3000, "4-player HUD stays under 3k vertices");
    // The worst case of section 5 (round 4; review round 4, H28): four players, two lenses up and four
    // delta chips, every vertex counted (the budget line counts the transparent edges too).
    {
      MuRedesignedUiSnapshot pre = budget4, worst = budget4;
      for (int i = 0; i < 4; ++i) worst.hud_players[i].damage = (int16_t)(pre.hud_players[i].damage + 13 + i);
      const int lens_ports[2] = {1, 3};
      for (int k = 0; k < 2; ++k) {
        const int p = lens_ports[k];
        worst.hud_players[p].tag_visible = 0;
        worst.hud_ext[p].lens_x = k ? 600.0f : 250.0f;
        worst.hud_ext[p].lens_y = k ? 150.0f : 300.0f;
        worst.hud_ext[p].lens_r = MU_RUI_LENS_RADIUS_480;
        worst.hud_ext[p].lens_edge = k ? MU_RUI_EDGE_RIGHT : MU_RUI_EDGE_BOTTOM;
      }
      auto all_vertices = [&](const MuRedesignedUiSnapshot& s, float dt) {
        io.DisplaySize = ImVec2(1920.0f, 1080.0f);
        io.DeltaTime = 1.0f / 60.0f;
        ImGui::NewFrame();
        gx::redesigned_ui::draw_snapshot_for_test(s, ImGui::GetBackgroundDrawList(), ImVec2(0, 0), ImVec2(1920.0f, 1080.0f), 1.0f, dt);
        ImGui::Render();
        ImDrawData* dd = ImGui::GetDrawData();
        ack_textures(dd);
        return count_draw_vertices(dd);
      };
      reset_match_anim();
      all_vertices(pre, 1.0f / 60.0f);
      all_vertices(pre, 1.0f / 60.0f);
      const int worst_vtx = all_vertices(worst, 0.2f);
      std::printf("redesigned_ui_test: 4-player HUD, two lenses, four delta chips: %d vertices\n", worst_vtx);
      expect(worst_vtx > 0 && worst_vtx <= 3000, "4-player HUD with two lenses and four delta chips stays within 3k vertices");
      // The mask table never refuses (review round 5, H30): 60 more radii, then the same frame again.
      uint64_t evicted = 0;
      const size_t held = gx::redesigned_ui::mask_table_churn_for_test(60, &evicted);
      reset_match_anim();
      all_vertices(pre, 1.0f / 60.0f);
      all_vertices(pre, 1.0f / 60.0f);
      const int after_vtx = all_vertices(worst, 0.2f);
      std::printf("redesigned_ui_test: mask table after 60 more radii: %zu held, %llu let go; the worst frame %d vertices\n", held,
                  (unsigned long long)evicted, after_vtx);
      expect(held <= 64 && evicted > 0, "the mask table stays bounded and lets the least recently used masks go");
      expect(after_vtx == worst_vtx && after_vtx <= 3000, "after 60 more masks the worst frame draws the same, within 3k vertices");
    }

    // GO!: 1.7x on frame 0, 1x by frame 7, gone by frame 30; Motion Off draws it at rest at once.
    MuRedesignedUiSnapshot gos = make_v2_snap(MU_RUI_SCREEN_MATCH);
    gos.active_flags = MU_RUI_FLAG_ENABLED | MU_RUI_FLAG_HUD;
    gos.match_active = 1;
    gos.match_banner = MU_RUI_BANNER_GO;
    // The banner is drawn on consecutive frames from its first (the overlay counts its own drawn
    // frames too), so each width is measured at the end of a run from frame 0.
    auto go_width = [&](int frame) {
      reset_match_anim();
      ImVec2 a, b;
      float w = 0.0f;
      for (int f = 0; f <= frame; ++f) {
        gos.match_banner_frame = (uint8_t)f;
        w = vertex_bounds(gos, 1.0f / 60.0f, 0.0f, 1080.0f, &a, &b) > 0 ? (b.x - a.x) : 0.0f;
      }
      return w;
    };
    const float go0 = go_width(0), go7 = go_width(7), go30 = go_width(30);
    expect(go0 > go7 * 1.5f, "GO! lands at 1.7x and settles to 1x by frame 7");
    expect(go30 == 0.0f, "GO! is never on screen past frame 30");
    mo::set_mode(mo::Mode::Off);
    expect(std::fabs(go_width(0) - go7) < 2.0f, "Motion Off: GO! is at rest on frame 0");
    mo::set_mode(mo::Mode::Full);
    reset_match_anim();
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

  // 6-9. Main Stage match surfaces at 1920x1080 and 1440x1080 over the stand-in game frames of the
  // style frames (bright and dark): HUD 1v1, HUD 4P teams, READY, GO!, GAME!, pause, last stock.
  {
    auto hp = [](int ckind, int stocks, int dmg, const char* name, int8_t team = -1, uint8_t cpu = 0) {
      MuRuiHudPlayer p{};
      p.present = 1; p.alive = 1; p.char_kind = (uint8_t)ckind; p.team = team; p.stocks = (uint8_t)stocks;
      p.damage = (int16_t)dmg; p.damage_exact = (float)dmg; p.nana_damage = -1; p.is_cpu = cpu;
      p.cpu_level = cpu ? 9 : 0;
      p.tag_x = p.tag_y = NAN;
      if (name) std::snprintf(p.name, sizeof p.name, "%s", name);
      return p;
    };
    MuRedesignedUiSnapshot one = make_v2_snap(MU_RUI_SCREEN_MATCH);
    one.match_active = 1;
    one.match_is_stock = 1;
    one.timer_enabled = 1;
    one.timer_seconds = 402;
    one.timer_centiseconds = 17;
    one.match_frame = 24102;
    one.match_winner_port = -1;
    one.match_winner_team = -1;
    one.hud_pref_flags = MU_RUI_HUD_PREF_PLAYER_NICKNAMES;
    one.hud_players[0] = hp(2, 4, 12, "KESTREL");
    one.hud_players[1] = hp(20, 3, 78, "NOVA");
    one.hud_players[0].tag_visible = 1; one.hud_players[0].tag_x = 0.3833f * 640.0f; one.hud_players[0].tag_y = 0.535f * 480.0f;
    one.hud_players[1].tag_visible = 1; one.hud_players[1].tag_x = 0.6458f * 640.0f; one.hud_players[1].tag_y = 0.385f * 480.0f;

    MuRedesignedUiSnapshot four = one;
    four.match_is_teams = 1;
    four.hud_pref_flags = 0;
    four.hud_players[0] = hp(2, 2, 97, "KESTREL", 0);
    four.hud_players[1] = hp(20, 1, 143, "VANTA", 0);
    four.hud_players[2] = hp(9, 3, 0, "NOVA", 1);
    four.hud_players[2].is_ko_respawning = 1;
    four.hud_players[3] = hp(15, 2, 38, nullptr, 1, 1);

    struct Shot {
      const char* png; MuRedesignedUiSnapshot snap; bool bright; int warm;
      bool has_pre = false; MuRedesignedUiSnapshot pre{};   // drawn on the first frame (e.g. before a hit)
      bool lens_stand_in = false;   // the renderer reports the lens picture skipped (review round 5, H29)
    };
    std::vector<Shot> shots;
    shots.push_back({"06_hud_1v1_dark", one, false, 3});
    shots.push_back({"06_hud_1v1_bright", one, true, 3});
    shots.push_back({"07_hud_4p_teams_bright", four, true, 3});
    shots.push_back({"07_hud_4p_teams_dark", four, false, 3});
    MuRedesignedUiSnapshot ready = one;
    ready.match_banner = MU_RUI_BANNER_READY;
    ready.match_banner_frame = 40;
    shots.push_back({"08_banner_ready", ready, false, 3});
    MuRedesignedUiSnapshot go = one;
    go.match_banner = MU_RUI_BANNER_GO;
    go.match_banner_frame = 12;
    shots.push_back({"08_banner_go", go, false, 3});
    MuRedesignedUiSnapshot game = one;
    game.match_banner = MU_RUI_BANNER_GAME;
    game.match_banner_frame = 20;
    game.match_winner_port = 0;
    game.hud_players[1].stocks = 0;
    game.hud_players[1].alive = 0;
    shots.push_back({"08_banner_game", game, true, 3});
    MuRedesignedUiSnapshot pz = one;
    pz.match_paused = 1;
    pz.match_pauser = 0;
    pz.match_pause_flags = 7;
    shots.push_back({"09_pause", pz, false, 30});
    MuRedesignedUiSnapshot last = one;
    last.hud_players[1].stocks = 1;
    last.hud_players[1].damage = 131;
    last.timer_seconds = 7;
    last.timer_centiseconds = 45;
    shots.push_back({"09_hud_last_stock_low_time", last, true, 3});

    // ---- Review round 1 states ----
    // Banners with no in-game route: SUDDEN DEATH, COMPLETE, FAILURE (B1), and TIME! alone (B5).
    const uint8_t kBanners[4] = {MU_RUI_BANNER_SUDDEN_DEATH, MU_RUI_BANNER_COMPLETE, MU_RUI_BANNER_FAILURE, MU_RUI_BANNER_TIME};
    const char* kBannerPng[4] = {"10_banner_sudden_death", "10_banner_complete", "10_banner_failure", "10_banner_time"};
    for (int i = 0; i < 4; ++i) {
      MuRedesignedUiSnapshot b = one;
      b.match_banner = kBanners[i];
      b.match_banner_frame = 40;
      if (kBanners[i] == MU_RUI_BANNER_TIME) { b.timer_seconds = 0; b.timer_centiseconds = 0; }
      shots.push_back({kBannerPng[i], b, i == 1, 3});
    }
    // Four level 9 CPUs: port colours, "CPU LV 9", CP1..CP4 chips, last stock, eliminated (H1, H6, H7).
    MuRedesignedUiSnapshot cpu4 = one;
    cpu4.hud_pref_flags = 0;
    cpu4.hud_players[0] = hp(2, 1, 141, nullptr, -1, 1);
    cpu4.hud_players[1] = hp(20, 0, 0, nullptr, -1, 1);
    cpu4.hud_players[1].alive = 0;
    cpu4.hud_players[1].is_ko_respawning = 1;
    cpu4.hud_players[2] = hp(9, 3, 67, nullptr, -1, 1);
    cpu4.hud_players[3] = hp(15, 1, 187, nullptr, -1, 1);
    cpu4.hud_players[0].tag_visible = 1; cpu4.hud_players[0].tag_x = 0.30f * 640.0f; cpu4.hud_players[0].tag_y = 0.53f * 480.0f;
    cpu4.hud_players[2].tag_visible = 1; cpu4.hud_players[2].tag_x = 0.55f * 640.0f; cpu4.hud_players[2].tag_y = 0.38f * 480.0f;
    // P4 is off screen: the game draws its lens picture; we draw the ring and the docked chip (H4).
    cpu4.hud_players[3].offscreen_edge = MU_RUI_EDGE_RIGHT;
    cpu4.hud_players[3].offscreen_x = 616.0f; cpu4.hud_players[3].offscreen_y = 120.0f;
    cpu4.hud_ext[3].lens_x = 569.0f; cpu4.hud_ext[3].lens_y = 112.0f; cpu4.hud_ext[3].lens_r = 27.0f;
    cpu4.hud_ext[3].lens_edge = MU_RUI_EDGE_RIGHT;
    for (auto& e : cpu4.hud_ext) e.hp = -1;
    shots.push_back({"11_hud_cpu4_bright", cpu4, true, 3});
    shots.push_back({"11_hud_cpu4_dark", cpu4, false, 3});
    // The lens stand-in (6.10, round 5): what the ring holds while the renderer has no lens picture.
    {
      Shot sh{"11_hud_cpu4_lens_standin", cpu4, true, 3};
      sh.lens_stand_in = true;
      shots.push_back(sh);
    }
    // Delta chip in the notch above the percent sign: +7, +15 and +114 (H5), three-digit console.
    const int kDelta[3] = {7, 15, 114};
    const char* kDeltaPng[3] = {"12_delta_chip_7", "12_delta_chip_15", "12_delta_chip_114"};
    for (int i = 0; i < 3; ++i) {
      Shot sh{kDeltaPng[i], one, true, 8};
      sh.has_pre = true;
      sh.pre = one;
      sh.pre.hud_players[0].damage = 104 - kDelta[i];
      sh.pre.hud_players[1].damage = 187 - kDelta[i];
      sh.snap.hud_players[0].damage = 104;
      sh.snap.hud_players[1].damage = 187;
      shots.push_back(sh);
    }
    // Stamina out of a published starting HP, a set score, an hours timer (H9, H11, H12).
    MuRedesignedUiSnapshot stam = one;
    stam.match_is_stamina = 1;
    stam.match_is_stock = 0;
    stam.timer_shows_hours = 1;
    stam.timer_seconds = 3725;
    stam.set_best_of = 3;
    stam.hud_ext[0].hp = 112; stam.hud_ext[0].hp_max = 150; stam.hud_ext[0].set_games_won = 1;
    stam.hud_ext[1].hp = 31; stam.hud_ext[1].hp_max = 150; stam.hud_ext[1].set_games_won = 1;
    shots.push_back({"13_hud_stamina_set_hours", stam, false, 3});
    // Pause variants (P1, P3, P6): Z retries, no pauser, a CPU pauser.
    MuRedesignedUiSnapshot pr = pz;
    pr.match_pause_z_is_retry = 1;
    pr.match_pause_flags = 1;
    shots.push_back({"14_pause_retry", pr, false, 30});
    MuRedesignedUiSnapshot pn = pz;
    pn.match_pauser = -1;
    pn.match_pause_flags = 4;
    shots.push_back({"14_pause_no_pauser", pn, true, 30});
    MuRedesignedUiSnapshot pc4 = cpu4;
    pc4.match_paused = 1;
    pc4.match_pauser = 2;
    pc4.match_pause_flags = 7;
    shots.push_back({"14_pause_cpu4", pc4, false, 30});
    // The Training pause as a real menu with a cursor (P7).
    MuRedesignedUiSnapshot tr = one;
    tr.match_is_training = 1;
    tr.match_is_training_pause = 1;
    tr.training_row_count = 8;
    tr.training_cursor = 3;
    tr.training_row_is_action = (1u << 6) | (1u << 7);
    // The game's words (sourceport/game/shim/mu_redesigned_ui.c, docs/redesigned-ui/training-wording.md).
    const char* kRows[8][2] = {{"SPEED", "1/2"}, {"ITEM", "MOTION-SENSOR BOMB"}, {"NO. OF CPUS", "1"}, {"CPU", "JUMP"},
                               {"CPU DAMAGE", "42%"}, {"CAMERA", "NORMAL"}, {"RESET", ""}, {"FINISH", ""}};
    for (int i = 0; i < 8; ++i) {
      std::snprintf(tr.training_labels[i], sizeof tr.training_labels[i], "%s", kRows[i][0]);
      std::snprintf(tr.training_values[i], sizeof tr.training_values[i], "%s", kRows[i][1]);
    }
    shots.push_back({"15_pause_training", tr, false, 30});

    // Review round 3, F15 (DIRECTION.md 3.2): the match glyph prewarm, stepped on a select-screen
    // snapshot until it is done; then the match surfaces, drawn under a probe, need no glyph and no
    // outline that is not already made.
    {
      namespace th = gx::redesigned::theme;
      const float W = 1920.0f, H = 1080.0f;
      MuRedesignedUiSnapshot css = make_v2_snap(MU_RUI_SCREEN_CSS);
      css.hud_pref_flags = MU_RUI_HUD_PREF_PLAYER_NICKNAMES;
      const uint8_t chars[4] = {2, 20, 9, 15};
      for (int i = 0; i < 4; ++i) {
        css.css_ports[i].kind = (uint8_t)(i == 0 ? 0 : 1);
        css.css_ports[i].char_kind = chars[i];
        css.css_ports[i].locked = 1;
      }
      bool done = false;
      int frames = 0;
      for (; frames < 6000 && !done; ++frames) {
        io.DisplaySize = ImVec2(W, H);
        io.DeltaTime = 1.0f / 60.0f;
        ImGui::NewFrame();
        done = gx::redesigned_ui::prewarm_step_for_test(css, ImVec2(0, 0), ImVec2(W, H));
        ImGui::Render();
        ack_textures(ImGui::GetDrawData());
      }
      expect(done, "prewarm: finishes on the select screens");
      std::printf("prewarm: done after %d frames\n", frames);
      th::WarmProbe probe;
      auto probe_draw = [&](const MuRedesignedUiSnapshot& s, int n) {
        for (int i = 0; i < n; ++i) {
          io.DisplaySize = ImVec2(W, H);
          io.DeltaTime = 1.0f / 60.0f;
          ImGui::NewFrame();
          MuRedesignedUiSnapshot step = s;
          step.frame_counter = (uint32_t)(1000 + i);
          th::warm_probe() = &probe;
          gx::redesigned_ui::draw_snapshot_for_test(step, ImGui::GetBackgroundDrawList(), ImVec2(0, 0), ImVec2(W, H), 1.0f,
                                                    1.0f / 60.0f);
          th::warm_probe() = nullptr;
          ImGui::Render();
          ack_textures(ImGui::GetDrawData());
        }
        static size_t before = 0;
        if (probe.needs.size() != before) std::printf("prewarm: %zu new needs by state %d\n", probe.needs.size() - before, (int)s.match_banner * 100 + (int)s.match_paused * 10 + (int)s.match_is_training_pause);
        before = probe.needs.size();
      };
      MuRedesignedUiSnapshot r1 = one;
      r1.match_banner = MU_RUI_BANNER_READY;
      r1.match_banner_frame = 1;
      reset_match_anim();
      probe_draw(r1, 2);
      MuRedesignedUiSnapshot g0 = one;
      g0.match_banner = MU_RUI_BANNER_GO;
      g0.match_banner_frame = 0;
      probe_draw(g0, 1);
      reset_match_anim();
      probe_draw(four, 2);
      probe_draw(game, 2);
      reset_match_anim();
      probe_draw(pz, 12);
      reset_match_anim();
      probe_draw(tr, 12);
      int misses = 0;
      std::unordered_set<uint64_t> shown;
      for (const th::WarmNeed& n : probe.needs) {
        // A glyph the font does not have is never "loaded"; only a real miss counts.
        if (n.radius <= 0.0f && !n.font->IsGlyphInFont((ImWchar)n.cp)) continue;
        ++misses;
        const uint64_t k = ((uint64_t)n.cp << 40) ^ ((uint64_t)std::lround(n.px * 4.0f) << 16) ^ (uint64_t)std::lround(n.radius * 4.0f);
        if (shown.insert(k).second && shown.size() <= 12)
          std::printf("prewarm miss: U+%04X at %.2f px (outline %.2f)\n", n.cp, n.px, n.radius);
      }
      expect(misses == 0, "prewarm: READY, GO!, GAME!, the four-player HUD, pause and Training need nothing new");
      reset_match_anim();
    }

    for (int pass = 0; pass < 2; ++pass) {
      const int w = pass == 0 ? 1920 : 1440, h = 1080;
      for (Shot& sh : shots) {
        reset_match_anim();
        gx::redesigned_ui::set_lens_picture_missing(sh.lens_stand_in);
        char name[96];
        std::snprintf(name, sizeof name, "%s_%s.png", sh.png, pass == 0 ? "1080" : "1440");
        for (int i = 0; i + 1 < sh.warm; ++i) {
          io.DisplaySize = ImVec2((float)w, (float)h);
          io.DeltaTime = 1.0f / 60.0f;
          ImGui::NewFrame();
          MuRedesignedUiSnapshot step = (sh.has_pre && i == 0) ? sh.pre : sh.snap;
          step.frame_counter = (uint32_t)(i + 1);
          gx::redesigned_ui::draw_snapshot_for_test(step, ImGui::GetBackgroundDrawList(), ImVec2(0, 0), ImVec2((float)w, (float)h),
                                                    6.0f, 1.0f / 60.0f);
          ImGui::Render();
          ack_textures(ImGui::GetDrawData());
        }
        MuRedesignedUiSnapshot last_step = sh.snap;
        last_step.frame_counter = (uint32_t)sh.warm;
        render_scene(name, out_dir.empty() ? nullptr : name, w, h, [&](ImDrawList* dl, float cw, float ch) {
          draw_stand_in_game(dl, cw, ch, sh.bright, sh.snap.match_paused != 0 || sh.snap.match_is_training_pause != 0);
          gx::redesigned_ui::draw_snapshot_for_test(last_step, dl, ImVec2(0, 0), ImVec2(cw, ch), 6.0f, 1.0f / 60.0f);
        });
      }
    }
    gx::redesigned_ui::set_lens_picture_missing(false);
    reset_match_anim();
  }

  // 16. Kerning check (review round 1, F3): every banner and pause word at 300u, kerned, in the
  // display faces they are drawn in (BC 900 for the call-outs, BC 800 for the rest).
  if (bundled && io.Fonts->Fonts.Size > 3) {
    struct Word { const char* text; int face; };
    const Word words[] = {{"PAUSED", 2}, {"GO!", 3}, {"GAME!", 3}, {"TIME!", 3}, {"READY", 2}, {"SUDDEN DEATH", 2},
                          {"COMPLETE", 2}, {"FAILURE", 2}, {"TRAINING", 2}, {"CONTINUE", 2}, {"QUIT MATCH", 2},
                          {"CAMERA", 2}, {"RETRY", 2}, {"HIDE HUD", 2}, {"NO. OF CPUS", 2}, {"CPU DAMAGE", 2},
                          {"FINISH", 2}, {"SPEED", 2}, {"STAND", 2}, {"EVADE", 2}, {"ATTACK", 2}, {"ZOOM", 2},
                          {"MAXIM TOMATO", 2}, {"WARP STAR", 2}};
    const int n = (int)(sizeof words / sizeof words[0]);
    const int w = 3000, h = 300 * ((n + 1) / 2) + 80;
    render_scene("kerning_300u", "16_kerning_300u.png", w, h, [&](ImDrawList* dl, float cw, float) {
      for (int i = 0; i < n; ++i) {
        namespace th = gx::redesigned::theme;
        th::Type t;
        t.font = io.Fonts->Fonts[words[i].face];
        t.em = 300.0f * 0.8f;   // 240 px em: a 300u word on a 1080 picture at the 4:3 scale (0.8)
        t.px = th::font_px(t.font, t.em);
        th::TextOpts o;
        o.kern = true;
        const float x = (i % 2) ? cw * 0.5f + 40.0f : 40.0f;
        const float y = 60.0f + 300.0f * (float)(i / 2) + 230.0f;
        th::draw_text(dl, t, ImVec2(x, y), th::tok::paper(), words[i].text, o, th::Affine{}, nullptr, true, true);
      }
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
