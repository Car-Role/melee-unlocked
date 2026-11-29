// "Main Stage" match banners (docs/redesigned-ui/DIRECTION.md 6.9): READY, GO!, GAME!, TIME!,
// SUDDEN DEATH, COMPLETE and FAILURE. Timed by the game's own banner frame counter (60 Hz game
// frames), so they stay locked to the announcer. Hidden entirely with the "no GO text" preference.
// Original clean-room code. SPDX-License-Identifier: GPL-2.0-or-later

namespace gx::redesigned::banners {

namespace mo = gx::redesigned::motion;
using theme::Affine;
using theme::Role;
using theme::TextOpts;
using theme::Type;
namespace tok = theme::tok;

struct BannerState {
  bool ready_seen = false;   // READY was up this match (its band wipes off as GO lands)
  uint8_t last = MU_RUI_BANNER_NONE;
  int shown = 0;             // frames this banner has been drawn
};

inline void reset(BannerState& s) { s = BannerState{}; }

enum class Caps { Ports, Paper, Ok, Danger, DangerHatch };

// The band's wipe (6.9, round 2): its moving edges lean 10 degrees like every blade, never a
// vertical cut. `reveal` 0..1 brings the leading edge in from the left; `conceal` 0..1 sends the
// trailing edge off to the right. The planes clip the band, its caps and its text alike.
struct Wipe {
  theme::Plane planes[2];
  int n = 0;
  bool empty = false;
};
inline Wipe band_wipe(const theme::SwissGrid& g, float reveal, float conceal) {
  const float u = g.u;
  const float y0 = g.uy(440.0f), y1 = g.uy(640.0f), mid = (y0 + y1) * 0.5f;
  // The edge's x at mid-height runs from where it clears the band's left end at the top to where it
  // clears its right end at the bottom.
  const float lean = (y1 - y0) * 0.5f * theme::kTanSlant + 2.0f * u;
  const float a = g.pic_min.x - lean, b = g.pic_max.x + lean;
  Wipe w;
  if (reveal < 1.0f) w.planes[w.n++] = theme::keep_left_of_slant(a + (b - a) * mo::clamp01(reveal), mid);
  if (conceal > 0.0f) w.planes[w.n++] = theme::keep_right_of_slant(a + (b - a) * mo::clamp01(conceal), mid);
  w.empty = reveal <= 0.0f || conceal >= 1.0f;
  return w;
}

// The band: 200u at y 440, full picture width plus 80u bleed, ink-900 94% with 2u paper edges and a
// 220u striped end-cap at each end. `reveal` 0..1 grows it from the left; `conceal` 0..1 wipes it
// off to the right, both on a slanted edge.
inline void draw_band(ImDrawList* dl, const MuRedesignedUiSnapshot& snap, const theme::SwissGrid& g, Caps caps,
                      float reveal, float conceal, float alpha) {
  const float u = g.u;
  const float y0 = g.uy(440.0f), y1 = g.uy(640.0f), mid = (y0 + y1) * 0.5f;
  const float x0 = g.pic_min.x - 80.0f * u, x1 = g.pic_max.x + 80.0f * u;
  const Wipe wipe = band_wipe(g, reveal, conceal);
  if (wipe.empty || alpha <= 0.0f) return;
  theme::ClipScope clip(wipe.planes, (size_t)wipe.n);
  const float edge = g.stroke(2.0f);
  theme::blade(dl, ImVec2(x0, y0), ImVec2(x1, y1), tok::ink900(0.94f * alpha), mid);
  const bool danger_edges = (caps == Caps::DangerHatch);
  const ImU32 edge_col = danger_edges ? tok::danger(alpha) : tok::paper(alpha);
  theme::blade(dl, ImVec2(x0, y0), ImVec2(x1, y0 + edge), edge_col, mid);
  theme::blade(dl, ImVec2(x0, y1 - edge), ImVec2(x1, y1), edge_col, mid);
  // End-caps: 0-60% solid, a gap, one stripe at 68-76%, then open; mirrored on the right.
  int lp = -1, rp = -1;
  if (caps == Caps::Ports) {
    int n = 0, ports[4];
    for (int i = 0; i < 4; ++i) if (snap.hud_players[i].present) ports[n++] = i;
    if (n == 2) { lp = ports[0]; rp = ports[1]; }
  }
  auto cap_col = [&](int port) -> ImU32 {
    switch (caps) {
      case Caps::Ok: return tok::ok(alpha);
      case Caps::Danger:
      case Caps::DangerHatch: return tok::danger(alpha);
      case Caps::Ports:
        if (port >= 0) {
          const auto& hp = snap.hud_players[port];
          return theme::port_bright(port, snap.match_is_teams ? hp.team : -1, false, alpha);
        }
        return tok::paper(alpha);
      default: return tok::paper(alpha);
    }
  };
  const float cw = 220.0f * u;
  for (int side = 0; side < 2; ++side) {
    const ImU32 col = cap_col(side == 0 ? lp : rp);
    auto span = [&](float a, float b) {
      // a, b are fractions of the cap measured from the band's outer end.
      if (side == 0) return std::make_pair(x0 + a * cw, x0 + b * cw);
      return std::make_pair(x1 - b * cw, x1 - a * cw);
    };
    if (caps == Caps::DangerHatch) {
      auto s = span(0.0f, 0.76f);
      theme::blade(dl, ImVec2(s.first, y0 + edge), ImVec2(s.second, y1 - edge), col, mid);
      theme::hatch(dl, ImVec2(s.first, y0 + edge), ImVec2(s.second, y1 - edge), 6.0f * u, 13.0f * u, tok::void_(alpha), mid);
      continue;
    }
    auto a = span(0.0f, 0.60f), b = span(0.68f, 0.76f);
    theme::blade(dl, ImVec2(a.first, y0 + edge), ImVec2(a.second, y1 - edge), col, mid);
    theme::blade(dl, ImVec2(b.first, y0 + edge), ImVec2(b.second, y1 - edge), col, mid);
  }
}

// Band text: BC 800 148u, tracking 0.14em (closing from 0.4em on entry), centred, baseline 598u.
inline void draw_band_text(ImDrawList* dl, const theme::Fonts& f, const theme::SwissGrid& g, const char* text,
                           float tracking_em, float alpha, float reveal = 1.0f) {
  if (alpha <= 0.0f) return;
  const Wipe wipe = band_wipe(g, reveal, 0.0f);
  if (wipe.empty) return;
  theme::ClipScope clip(wipe.planes, (size_t)wipe.n);
  Type t = theme::role(f, Role::DisplayL, g.u, 148.0f);
  t.tracking = tracking_em * t.em;
  TextOpts o;
  o.tracking = t.tracking;
  const float w = theme::text_width(t.font, t.px, text, o);
  const float base = std::round(g.uy(598.0f));
  const float cap = theme::cap_height(t.font, t.px);
  const float x = std::round(g.cx - w * 0.5f - cap * 0.5f * theme::kTanSlant);
  theme::draw_text(dl, t, ImVec2(x, base), tok::paper(alpha), text, o);
}

// The 400u call-outs (GO!, GAME!, TIME!): `frame` counts from the banner's first frame.
// Returns false once the call-out has left (GO! never stays past frame 30).
inline void draw_callout(ImDrawList* dl, const theme::Fonts& f, const theme::SwissGrid& g, const char* text, ImU32 fill,
                         int frame, bool leaves, ImU32 underline, const char* sub, const char* chip = nullptr) {
  const float u = g.u;
  const float size_u = g.is_narrow ? 320.0f : 400.0f;   // 4:3: display above 150u scales by 0.8
  Type t = theme::role(f, Role::DisplayXXL, u, size_u);
  // The outline's visible width equals the shadow offset (6.9): 14u at 400u type, 11u at 320u.
  const float outline = 14.0f * u * (size_u / 400.0f);
  const float shadow = outline;
  TextOpts o;
  o.kern = true;
  const float w = theme::text_width(t.font, t.px, text, o);
  const float cap = theme::cap_height(t.font, t.px);
  const float base = std::round(g.uy(540.0f) + cap * 0.5f);
  const float x = std::round(g.cx - w * 0.5f - cap * 0.5f * theme::kTanSlant);
  const ImVec2 pivot(g.cx, base - cap * 0.5f);

  float scale = 1.0f, alpha = 1.0f, slide = 0.0f;
  const float fr = (float)frame;
  if (mo::off()) {
    alpha = (leaves && frame >= 30) ? 0.0f : 1.0f;
  } else if (mo::reduced()) {
    // A call-out is a signal: at full strength on its frame 0 (4.7, round 2). Only the exit fades.
    alpha = leaves ? mo::clamp01((30.0f - fr) / 5.0f) : 1.0f;
  } else {
    if (fr < 7.0f) scale = 1.7f - 0.7f * mo::snap(fr / 7.0f);
    if (leaves && fr > 22.0f) {
      const float p = mo::clamp01((fr - 22.0f) / 8.0f);
      const float k = mo::exit(p);
      slide = 60.0f * u * k;
      scale = 1.0f + 0.06f * k;
      alpha = 1.0f - p;
    }
  }
  if (leaves && frame >= 30) return;
  if (alpha <= 0.0f) return;
  const Affine M = Affine::translate(slide, 0.0f).after(Affine::scale_about(pivot, scale, scale));
  const theme::Ink ink = theme::ink_over_game(outline, shadow);
  theme::draw_text(dl, t, ImVec2(x, base), theme::mul_alpha(fill, alpha), text, o, M, &ink);
  if (underline) {
    // A 16u blade in the winner's port colour (13u at the 4:3 size), 16u below the baseline, as wide
    // as the word, with a 3u void outline and the word's hard shadow, leaning with the text.
    const float k = size_u / 400.0f;
    const float uy0 = base + 16.0f * u * k, uy1 = uy0 + 16.0f * u * k;
    const ImVec2 p0(x, uy0), p1(x + w, uy1);
    const Affine MU = M.after(Affine::shear_about(base));
    const float ring = 3.0f * u;
    theme::rect_m(dl, MU, ImVec2(p0.x + shadow, p0.y + shadow), ImVec2(p1.x + shadow, p1.y + shadow), tok::void_(tok::kHardShadow * alpha));
    theme::rect_m(dl, MU, ImVec2(p0.x - ring, p0.y - ring), ImVec2(p1.x + ring, p1.y + ring), tok::void_(alpha));
    theme::rect_m(dl, MU, p0, p1, theme::mul_alpha(underline, alpha));
    if (chip && *chip) {
      // The winner's port chip, tag-style (round 2, B12): 44u high, outlined, docked on the
      // underline's left end and centred on it, so the winner reads in grayscale too.
      Type ct = theme::role(f, Role::Title, u * k, 32.0f);
      ct.font = theme::pick_font(f.bc800);
      ct.tracking = 0.03f * ct.em;
      const float tw = theme::text_width(ct.font, ct.px, chip, TextOpts{});
      const float ch = 44.0f * u * k, cw = tw + 32.0f * u * k;
      const float cy = (uy0 + uy1) * 0.5f;
      const ImVec2 c0(x, cy - ch * 0.5f), c1(x + cw, cy + ch * 0.5f);
      theme::rect_m(dl, MU, ImVec2(c0.x + shadow, c0.y + shadow), ImVec2(c1.x + shadow, c1.y + shadow), tok::void_(tok::kHardShadow * alpha));
      theme::rect_m(dl, MU, ImVec2(c0.x - ring, c0.y - ring), ImVec2(c1.x + ring, c1.y + ring), tok::void_(alpha));
      theme::rect_m(dl, MU, c0, c1, theme::mul_alpha(underline, alpha));
      const float ccap = theme::cap_height(ct.font, ct.px);
      theme::draw_text(dl, ct, ImVec2(std::round(c0.x + 16.0f * u * k), std::round(cy + ccap * 0.5f)), tok::void_(alpha), chip,
                       TextOpts{}, MU, nullptr, true, false);
    }
  }
  if (sub && *sub) {
    Type st = theme::role(f, Role::Damage, u, 96.0f);
    st.font = theme::pick_font(f.bc700);
    TextOpts so;
    so.tabular = true;
    const float sw = theme::text_width(st.font, st.px, sub, so);
    const float sbase = std::round(base + 150.0f * u);
    const theme::Ink sink = theme::ink_over_game(3.5f * u * 96.0f / 68.0f, 4.0f * u);
    theme::draw_text(dl, st, ImVec2(std::round(g.cx - sw * 0.5f), sbase), tok::paper(alpha), sub, so, M, &sink);
  }
}

inline void prewarm_go(const theme::Fonts& f, const theme::SwissGrid& g) {
  const float size_u = g.is_narrow ? 320.0f : 400.0f;
  const Type t = theme::role(f, Role::DisplayXXL, g.u, size_u);
  theme::ink_prewarm(t.font, t.px, "GO!", 14.0f * g.u * (size_u / 400.0f));
}

inline void draw(ImDrawList* dl, const theme::Fonts& f, BannerState& st, const MuRedesignedUiSnapshot& snap,
                 const theme::SwissGrid& g) {
  const uint8_t b = snap.match_banner;
  // The game's banner counter can be a frame ahead of the first frame the overlay draws (its
  // first published value is overwritten before a draw), so a banner is never shown later than
  // its own first drawn frame: GO! is at 1.7x on the frame it first appears.
  st.shown = (b != st.last) ? 0 : st.shown + 1;
  // The prewarm's probe draws a banner at its published frame (review round 4, F16): a band whose
  // first frame draws nothing is still laid out, at its resting frame.
  const int fr = theme::warm_probe() ? (int)snap.match_banner_frame : std::min((int)snap.match_banner_frame, st.shown);
  if (b == MU_RUI_BANNER_READY) st.ready_seen = true;
  st.last = b;
  if (snap.hud_pref_flags & MU_RUI_HUD_PREF_NO_GO_TEXT) return;

  auto band_in = [&](float& reveal, float& alpha, float& tracking) {
    reveal = 1.0f; alpha = 1.0f; tracking = 0.14f;
    // Reduced and Off: the band and its word are a signal, at full strength on frame 0 (round 2).
    if (!mo::full()) return;
    const float p = mo::clamp01(fr / 12.0f);
    const float k = mo::snap(p);
    reveal = k;
    alpha = k;
    tracking = 0.4f + (0.14f - 0.4f) * k;
  };

  switch (b) {
    case MU_RUI_BANNER_READY: {
      float reveal, alpha, tracking;
      band_in(reveal, alpha, tracking);
      draw_band(dl, snap, g, banners::Caps::Ports, reveal, 0.0f, 1.0f);
      draw_band_text(dl, f, g, "READY", tracking, alpha, reveal);
      prewarm_go(f, g);
      break;
    }
    case MU_RUI_BANNER_GO: {
      // The READY band wipes off to the right in 6 frames as GO lands.
      if (st.ready_seen && fr < 6 && !mo::off()) {
        if (mo::reduced()) draw_band(dl, snap, g, banners::Caps::Ports, 1.0f, 0.0f, 1.0f - fr / 6.0f);
        else draw_band(dl, snap, g, banners::Caps::Ports, 1.0f, mo::exit(fr / 6.0f), 1.0f);
      }
      draw_callout(dl, f, g, "GO!", tok::signal(), fr, true, 0, nullptr);
      break;
    }
    case MU_RUI_BANNER_GAME:
    case MU_RUI_BANNER_TIME: {
      ImU32 underline = 0;
      char chip[16] = {0};
      if (snap.match_winner_port >= 0 && snap.match_winner_port < 4) {
        const auto& hp = snap.hud_players[snap.match_winner_port];
        // A CPU winner keeps its port colour, never grey (6.9).
        underline = theme::port_bright(snap.match_winner_port, snap.match_is_teams ? hp.team : -1, false);
        if (snap.match_is_teams && hp.team >= 0) hud::team_name(chip, sizeof chip, hp.team);
        else hud::chip_label(chip, sizeof chip, snap, snap.match_winner_port);
      } else if (snap.match_winner_team >= 0) {
        underline = theme::port_bright(0, snap.match_winner_team, false);
        hud::team_name(chip, sizeof chip, snap.match_winner_team);
      }
      // TIME! stands alone: no underline and nothing beneath it (6.9, round 1).
      if (b == MU_RUI_BANNER_TIME) underline = 0;
      draw_callout(dl, f, g, b == MU_RUI_BANNER_TIME ? "TIME!" : "GAME!", tok::paper(), fr, false, underline, nullptr, chip);
      break;
    }
    case MU_RUI_BANNER_SUDDEN_DEATH:
    case MU_RUI_BANNER_COMPLETE:
    case MU_RUI_BANNER_FAILURE: {
      float reveal, alpha, tracking;
      band_in(reveal, alpha, tracking);
      const Caps caps = b == MU_RUI_BANNER_SUDDEN_DEATH ? banners::Caps::DangerHatch
                      : b == MU_RUI_BANNER_COMPLETE ? banners::Caps::Ok : banners::Caps::Danger;
      draw_band(dl, snap, g, caps, reveal, 0.0f, 1.0f);
      draw_band_text(dl, f, g, b == MU_RUI_BANNER_SUDDEN_DEATH ? "SUDDEN DEATH" : b == MU_RUI_BANNER_COMPLETE ? "COMPLETE" : "FAILURE",
                     tracking, alpha, reveal);
      break;
    }
    default:
      break;
  }
}

}  // namespace gx::redesigned::banners
