// "Main Stage" pause (docs/redesigned-ui/DIRECTION.md 6.11). Melee's pause is a camera, so the
// signature is a viewfinder: four brackets snap around the frozen frame while one blade in the
// pauser's port colour slides in from the left. The HUD stays above the scrim, frozen.
// Original clean-room code. SPDX-License-Identifier: GPL-2.0-or-later

namespace gx::redesigned::pause {

namespace mo = gx::redesigned::motion;
using theme::Affine;
using theme::Role;
using theme::TextOpts;
using theme::Type;
namespace tok = theme::tok;

struct PauseState {
  bool was_paused = false;
  float age = 10.0f;        // since the pause opened
  float out_age = 10.0f;    // since it closed (everything leaves in 100 ms)
  int pauser = -1;
  MuRedesignedUiSnapshot last{};   // the last paused snapshot, drawn while leaving
};

inline void reset(PauseState& s) { s = PauseState{}; }

constexpr float kLeave = 0.100f;

inline void update(PauseState& st, const MuRedesignedUiSnapshot& snap, bool owned, float dt) {
  if (owned) {
    if (!st.was_paused) { st.age = 0.0f; st.was_paused = true; }
    else st.age += dt;
    st.out_age = 10.0f;
    st.last = snap;
  } else {
    if (st.was_paused) { st.was_paused = false; st.out_age = 0.0f; }
    else st.out_age += dt;
  }
}

// Visibility of the whole pause layer: 1 while open, falling to 0 over 100 ms after it closes.
inline float leave_alpha(const PauseState& st) {
  if (st.was_paused) return 1.0f;
  if (mo::off()) return 0.0f;
  return 1.0f - mo::clamp01(st.out_age / kLeave);
}

inline void draw_scrim(ImDrawList* dl, const PauseState& st, const theme::SwissGrid& g) {
  float a = st.was_paused ? (mo::off() ? 1.0f : mo::clamp01(st.age / mo::kFast)) : leave_alpha(st);
  if (a <= 0.0f) return;
  dl->AddRectFilled(g.pic_min, g.pic_max, tok::void_(tok::kScrimOverGame * a));
}

inline void pauser_name(char* out, size_t n, const MuRedesignedUiSnapshot& s, int pauser) {
  if (pauser < 0 || pauser > 3) { std::snprintf(out, n, "GAME PAUSED"); return; }
  const auto& hp = s.hud_players[pauser];
  char name[32];
  if (hp.name[0] && !hp.is_cpu) hud::upper_ascii(name, sizeof name, hp.name);
  else std::snprintf(name, sizeof name, "PLAYER %d", pauser + 1);
  std::snprintf(out, n, "%s PAUSED", name);
}

// Groups digits in threes with a space: 24102 -> "24 102".
inline void group_digits(char* out, size_t n, uint32_t v) {
  char raw[16];
  std::snprintf(raw, sizeof raw, "%u", v);
  const int len = (int)std::strlen(raw);
  size_t o = 0;
  for (int i = 0; i < len && o + 2 < n; ++i) {
    if (i > 0 && (len - i) % 3 == 0) out[o++] = ' ';
    out[o++] = raw[i];
  }
  out[o] = '\0';
}

// Drawn in two layers so the frozen HUD sits between them: `back` is the blade itself, the rest is
// the blade's content, the viewfinder and the readout.
inline void draw(ImDrawList* dl, const theme::Fonts& f, const PauseState& st, const theme::SwissGrid& g, bool back) {
  const float vis = leave_alpha(st);
  if (vis <= 0.0f) return;
  const MuRedesignedUiSnapshot& snap = st.last;
  const float u = g.u;
  const int pauser = (snap.match_pauser >= 0 && snap.match_pauser < 4) ? snap.match_pauser : -1;
  const auto* php = pauser >= 0 ? &snap.hud_players[pauser] : nullptr;
  const int team = (php && snap.match_is_teams) ? php->team : -1;
  const ImU32 pc = php ? theme::port_bright(pauser, team, php->is_cpu != 0) : tok::paper();
  const ImU32 pdeep = php ? theme::port_deep(pauser, team, php->is_cpu != 0) : tok::void_(tok::kHardShadow);
  const bool leaving = !st.was_paused;

  // ---- The blade: 760u at its base from the left edge, sheared about its bottom, sliding in ----
  float slide = 0.0f, content_a = vis;
  if (!leaving) {
    const mo::Entrance e = mo::enter(st.age, mo::kBase, mo::kSnap);
    slide = -(g.is_narrow ? 800.0f : 760.0f) * u * e.travel;
    content_a = e.alpha;
  } else if (!mo::off() && mo::full()) {
    slide = -(g.is_narrow ? 800.0f : 760.0f) * u * mo::exit(mo::clamp01(st.out_age / kLeave));
  }
  const float top = g.pic_min.y - 40.0f * u, bot = g.pic_max.y + 40.0f * u;
  // 4:3: 40u wider, so its leaning edge clears the centred timer.
  const float blade_w = (g.is_narrow ? 800.0f : 760.0f) * u;
  const float bx0 = g.pic_min.x - 140.0f * u + slide, bx1 = bx0 + blade_w;
  const Affine B = Affine::shear_about(bot);
  if (back) {
    theme::rect_m(dl, B, ImVec2(bx1 + 14.0f * u, top), ImVec2(bx1 + 26.0f * u, bot), tok::void_(0.5f * vis));
    theme::rect_m(dl, B, ImVec2(bx1, top), ImVec2(bx1 + 14.0f * u, bot), theme::mul_alpha(pc, vis));
    theme::rect_m(dl, B, ImVec2(bx0, top), ImVec2(bx1, bot), tok::ink900(0.95f * vis));
    theme::blueprint_grid_m(dl, ImVec2(bx0, top), ImVec2(bx1, bot), ImVec2(bx0, top), u, 0.5f * vis, B);
    return;
  }

  // ---- Content on the blade from (110, 150) ----
  const float cx = g.pic_min.x + 110.0f * u;
  const float ca = content_a * vis;
  // Pauser chip and "NAME PAUSED".
  {
    const float chip_bottom = g.uy(178.0f);
    const float cw = theme::draw_chip(dl, f, php ? theme::port_label(pauser, php->is_cpu != 0) : "--", ImVec2(cx, chip_bottom), u,
                                      theme::mul_alpha(pc, ca), tok::void_(ca));
    char who[48];
    pauser_name(who, sizeof who, snap, pauser);
    Type lt = theme::role(f, Role::LabelL, u);
    const float cap = theme::cap_height(lt.font, lt.px);
    theme::draw_text(dl, lt, ImVec2(std::round(cx + cw + 14.0f * u), std::round(g.uy(164.0f) + cap * 0.5f)), tok::mist(ca), who);
  }
  // "PAUSED" in display-xl 150u.
  {
    Type t = theme::role(f, Role::DisplayXL, u, 150.0f);
    TextOpts o;
    o.kern = true;
    theme::draw_text(dl, t, ImVec2(cx, std::round(g.uy(315.0f))), tok::paper(ca), "PAUSED", o);
  }
  // Rows: Continue, Restart, Camera, Quit Match (84u each from y 362).
  const bool can_restart = snap.match_pause_z_is_retry != 0;
  const bool can_camera = (snap.match_pause_flags & 4u) != 0;
  const bool can_quit = (snap.match_pause_flags & 1u) != 0;
  const char* kRows[4] = {"CONTINUE", "RESTART", "CAMERA", "QUIT MATCH"};
  const bool avail[4] = {true, can_restart, can_camera, can_quit};
  const int sel = std::clamp((int)snap.match_pause_cursor, 0, 3);
  for (int i = 0; i < 4; ++i) {
    const float row_top = g.uy(362.0f + 84.0f * i), row_h = 84.0f * u, mid = row_top + row_h * 0.5f;
    const mo::Entrance e = leaving ? mo::Entrance{} : mo::enter(st.age, mo::kBase, mo::kSnap, mo::stagger(i + 1));
    const float ra = (leaving ? vis : e.alpha) * vis * (avail[i] ? 1.0f : 0.35f);
    const float dx = -22.0f * u * e.travel;
    const bool is_sel = (i == sel);
    if (is_sel) {
      // The selected plate: the pauser's port colour, (8, 8) deep shadow, wiping in with scaleX.
      const mo::Entrance pe = leaving ? mo::Entrance{} : mo::enter(st.age, mo::kBase, mo::kSnap);
      const float px0 = g.pic_min.x - 150.0f * u, pw = 840.0f * u * (mo::full() ? pe.t : 1.0f);
      const float pa = (leaving ? 1.0f : pe.alpha) * vis;
      theme::blade(dl, ImVec2(px0 + 8.0f * u, row_top + 8.0f * u), ImVec2(px0 + pw + 8.0f * u, row_top + row_h + 8.0f * u),
                   theme::mul_alpha(pdeep, pa), mid + 8.0f * u);
      theme::blade(dl, ImVec2(px0, row_top), ImVec2(px0 + pw, row_top + row_h), theme::mul_alpha(pc, pa), mid);
    }
    // Index in mono, then the name sheared.
    Type it = theme::role(f, Role::Mono, u);
    if (is_sel) it.font = theme::pick_font(f.jb700);
    char idx[4];
    std::snprintf(idx, sizeof idx, "%02d", i + 1);
    const float icap = theme::cap_height(it.font, it.px);
    theme::draw_text(dl, it, ImVec2(std::round(cx + 4.0f * u + dx), std::round(mid + icap * 0.5f)),
                     is_sel ? tok::void_(ra) : tok::haze(ra), idx);
    Type nt = is_sel ? theme::role(f, Role::DisplayL, u, 68.0f) : theme::role(f, Role::DisplayM, u, 56.0f);
    nt.tracking = 0.0f;
    ImU32 ncol = is_sel ? tok::void_(ra) : tok::mist(ra);
    if (i == 3 && !is_sel && avail[i]) ncol = tok::danger(0.9f * ra);
    const float ncap = theme::cap_height(nt.font, nt.px);
    theme::draw_text(dl, nt, ImVec2(std::round(cx + 52.0f * u + dx), std::round(mid + ncap * 0.5f)), ncol, kRows[i]);
    // Right-hand prompt or value (right edge at x 630).
    const float rx = g.pic_min.x + 630.0f * u + dx;
    if (is_sel) {
      const ImU32 oc = tok::void_(ra);
      if (i == 0) {
        theme::draw_glyph(dl, f, theme::Glyph::Start, ImVec2(rx - theme::glyph_width(f, theme::Glyph::Start, u), mid), u, ra,
                          nullptr, oc);
      } else if (i == 1) {
        theme::draw_glyph(dl, f, theme::Glyph::Z, ImVec2(rx - 34.0f * u, mid), u, ra);
      } else if (i == 2) {
        theme::draw_glyph(dl, f, theme::Glyph::C, ImVec2(rx - 28.0f * u, mid), u, ra);
      } else {
        const float gap = 5.0f * u;
        float x = rx - (theme::glyph_width(f, theme::Glyph::L, u) + theme::glyph_width(f, theme::Glyph::R, u) +
                        theme::glyph_width(f, theme::Glyph::A, u) + theme::glyph_width(f, theme::Glyph::Start, u) + 3.0f * gap);
        x += theme::draw_glyph(dl, f, theme::Glyph::L, ImVec2(x, mid), u, ra, nullptr, oc) + 5.0f * u;
        x += theme::draw_glyph(dl, f, theme::Glyph::R, ImVec2(x, mid), u, ra, nullptr, oc) + 5.0f * u;
        x += theme::draw_glyph(dl, f, theme::Glyph::A, ImVec2(x, mid), u, ra) + 5.0f * u;
        theme::draw_glyph(dl, f, theme::Glyph::Start, ImVec2(x, mid), u, ra, nullptr, oc);
      }
    } else if (i == 2) {
      Type lt = theme::role(f, Role::Label, u);
      const char* v = can_camera ? "FREE LOOK" : "LOCKED";
      const float cap = theme::cap_height(lt.font, lt.px);
      theme::draw_text_aligned(dl, lt, ImVec2(rx, std::round(mid + cap * 0.5f)), 1.0f, tok::haze(ra), v);
    }
  }

  // ---- Legend at the blade's foot: the chords, one line each, bottom at y 1020 ----
  {
    struct Line { int kind; const char* text; };
    Line lines[3];
    int n = 0;
    if (can_quit) lines[n++] = {0, "END MATCH"};
    if (snap.match_pause_flags & 2u) lines[n++] = {1, can_restart ? "RETRY" : "HOLD TO HIDE HUD"};
    if (can_camera) lines[n++] = {2, "ROTATE CAMERA"};
    Type lt = theme::role(f, Role::Label, u, 16.0f);
    const float cap = theme::cap_height(lt.font, lt.px);
    for (int i = 0; i < n; ++i) {
      // On 4:3 the console's left plate reaches under the blade: the legend moves up out of its way.
      const float foot = g.is_narrow ? 806.0f : 1006.0f;
      const float mid = g.uy(foot - 40.0f * (float)(n - 1 - i));
      float x = cx;
      if (lines[i].kind == 0) {
        x += theme::draw_glyph(dl, f, theme::Glyph::L, ImVec2(x, mid), u, ca) + 5.0f * u;
        x += theme::draw_glyph(dl, f, theme::Glyph::R, ImVec2(x, mid), u, ca) + 5.0f * u;
        x += theme::draw_glyph(dl, f, theme::Glyph::A, ImVec2(x, mid), u, ca) + 5.0f * u;
        theme::draw_glyph(dl, f, theme::Glyph::Start, ImVec2(x, mid), u, ca);
      } else if (lines[i].kind == 1) {
        theme::draw_glyph(dl, f, theme::Glyph::Z, ImVec2(x, mid), u, ca);
      } else {
        theme::draw_glyph(dl, f, theme::Glyph::C, ImVec2(x, mid), u, ca);
      }
      theme::draw_text(dl, lt, ImVec2(std::round(cx + 202.0f * u), std::round(mid + cap * 0.5f)), tok::mist(ca), lines[i].text);
    }
  }

  // ---- Viewfinder: four 64u brackets, 4u paper, inset 44u, snapping from 1.05 to 1 ----
  {
    float k = 1.0f, a = vis;
    if (!leaving) {
      const mo::Entrance e = mo::enter(st.age, mo::kBase, mo::kSnap);
      k = 1.0f + 0.05f * e.travel;
      a = e.alpha;
    }
    const ImVec2 c((g.pic_min.x + g.pic_max.x) * 0.5f, (g.pic_min.y + g.pic_max.y) * 0.5f);
    const Affine S = Affine::scale_about(c, k, k);
    const float in = 44.0f * u, arm = 64.0f * u, w = std::max(1.0f, std::round(4.0f * u));
    const ImU32 col = tok::paper(a * vis);
    const ImVec2 f0(g.pic_min.x + in, g.pic_min.y + in), f1(g.pic_max.x - in, g.pic_max.y - in);
    auto bracket = [&](ImVec2 corner, float sx, float sy) {
      theme::rect_m(dl, S, ImVec2(std::min(corner.x, corner.x + sx * arm), std::min(corner.y, corner.y + sy * w)),
                    ImVec2(std::max(corner.x, corner.x + sx * arm), std::max(corner.y, corner.y + sy * w)), col);
      theme::rect_m(dl, S, ImVec2(std::min(corner.x, corner.x + sx * w), std::min(corner.y, corner.y + sy * arm)),
                    ImVec2(std::max(corner.x, corner.x + sx * w), std::max(corner.y, corner.y + sy * arm)), col);
    };
    bracket(f0, 1, 1);
    bracket(ImVec2(f1.x, f0.y), -1, 1);
    bracket(ImVec2(f0.x, f1.y), 1, -1);
    bracket(f1, -1, -1);

    // Top right: two pause bars and "PAUSED · FRAME n".
    Type mt = theme::role(f, Role::MonoL, u);
    mt.font = theme::pick_font(f.jb500);
    char frame_txt[40];
    char grouped[24];
    group_digits(grouped, sizeof grouped, snap.match_frame);
    std::snprintf(frame_txt, sizeof frame_txt, " \xC2\xB7 FRAME %s", grouped);
    Type pt = mt;
    const float w1 = theme::text_width(pt.font, pt.px, "PAUSED", TextOpts{});
    const float w2 = theme::text_width(mt.font, mt.px, frame_txt, TextOpts{});
    const float right = g.pic_max.x - 84.0f * u;
    const float mid = g.uy(81.0f);
    const float cap = theme::cap_height(mt.font, mt.px);
    const float tx = std::round(right - w1 - w2);
    const float base = std::round(mid + cap * 0.5f);
    theme::draw_text(dl, pt, ImVec2(tx, base), col, "PAUSED");
    theme::draw_text(dl, mt, ImVec2(tx + w1, base), tok::haze(a * vis), frame_txt);
    const float bw = std::round(7.0f * u), bh = std::round(22.0f * u), gap = std::round(5.0f * u);
    const float bx = std::round(tx - 14.0f * u - bw * 2 - gap), by = std::round(mid - bh * 0.5f);
    dl->AddRectFilled(ImVec2(bx, by), ImVec2(bx + bw, by + bh), col);
    dl->AddRectFilled(ImVec2(bx + bw + gap, by), ImVec2(bx + bw * 2 + gap, by + bh), col);
  }
}

}  // namespace gx::redesigned::pause
