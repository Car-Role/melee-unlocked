// "Main Stage" pause (docs/redesigned-ui/DIRECTION.md 6.11). Melee's pause is a camera, so the
// signature is a viewfinder: four brackets snap around the frozen frame while one blade in the
// pauser's port colour slides in from the left. The HUD stays above the scrim, frozen.
//
// Melee's pause is not a menu: START continues, L R A START ends the match, the stick moves the
// camera, Z hides the HUD or retries. So the blade carries a command sheet: each row is an action
// with its own buttons beside it, nothing looks selectable, and rows the game does not allow are
// left out. The Training pause is the exception: a real menu with a cursor (training_sheet).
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
  mo::Spring training_cursor;      // the Training menu's highlight plate, in rows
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
  // The tag when there is one, else the character: the chip beside it already says the port (P9).
  if (hp.name[0] && !hp.is_cpu) hud::upper_ascii(name, sizeof name, hp.name);
  else if (hp.char_kind < 26) std::snprintf(name, sizeof name, "%s", theme::fighter_info(hp.char_kind).upper_name);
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

// The blade's geometry (6.11) in u from the picture's left edge. Its edge leans with the slant, so
// its x depends on the height. 16:9: 760u at mid-height (665u at the bottom edge, 855u at the top).
// 4:3: 400u at the bottom edge (590u at the top), content from x 60 at 0.8 scale, glyphs at 0.85.
// The Training pause is 900u wide at mid-height (wider on 4:3 too: it is a menu, not a sheet).
struct Sheet {
  float s = 1.0f;          // content scale
  float gs = 1.0f;         // glyph scale
  float bottom_x = 665.0f; // edge x at the picture's bottom edge
  float content_x = 110.0f;
  float btn_x = 630.0f;    // buttons right-aligned here (and never closer than 40u to the edge)
  float plate_x = 690.0f;  // the Continue plate's right end (and never closer than 24u to the edge)
  float chip_y = 178.0f, title_y = 315.0f, title_u = 150.0f;
  float rows_y = 362.0f, row_h = 84.0f;
  float edge_x(float y_u) const { return bottom_x + (1080.0f - y_u) * theme::kTanSlant; }
};
inline Sheet sheet_for(const theme::SwissGrid& g, bool training) {
  Sheet k;
  if (g.is_narrow) {
    k.s = 0.8f; k.gs = 0.85f; k.bottom_x = 400.0f; k.content_x = 60.0f;
    k.btn_x = 1e9f; k.plate_x = 1e9f;
    k.chip_y = 172.0f; k.title_y = 292.0f; k.title_u = 120.0f; k.rows_y = 330.0f; k.row_h = 68.0f;
  }
  if (training) {
    k.bottom_x = (g.is_narrow ? 480.0f : 805.0f);   // 900u at mid-height; 4:3 keeps the frame's centre clear
    k.btn_x = g.is_narrow ? 1e9f : 770.0f;
    k.plate_x = g.is_narrow ? 1e9f : 830.0f;
    // Eight rows must end above the HUD band (nothing on the blade below y 820u).
    k.chip_y = g.is_narrow ? 166.0f : 170.0f;
    k.title_y = g.is_narrow ? 256.0f : 268.0f;
    k.title_u = g.is_narrow ? 92.0f : 110.0f;
    k.rows_y = g.is_narrow ? 292.0f : 300.0f;
    k.row_h = g.is_narrow ? 62.0f : 64.0f;
  }
  return k;
}

// The blade itself, sheared about the picture's bottom edge, sliding in from the left. Returns the
// horizontal slide (px) the content shares.
inline float draw_blade(ImDrawList* dl, const PauseState& st, const theme::SwissGrid& g, const Sheet& K, ImU32 pc,
                        float vis, bool draw) {
  const float u = g.u;
  const bool leaving = !st.was_paused;
  const float reach = (g.safe_x0 - g.pic_min.x) + (K.bottom_x + 1080.0f * theme::kTanSlant + 160.0f) * u;   // far enough to leave the frame
  float slide = 0.0f;
  if (!leaving) slide = -reach * mo::enter(st.age, mo::kBase, mo::kSnap).travel;
  else if (mo::full()) slide = -reach * mo::exit(mo::clamp01(st.out_age / kLeave));
  if (!draw) return slide;
  const float top = g.pic_min.y - 40.0f * u, bot = g.pic_max.y + 40.0f * u;
  // Content sits in the 16:9 safe frame (3.3); the blade itself bleeds to the picture's left edge.
  const float bx0 = std::min(g.pic_min.x, 0.0f) - 400.0f * u + slide, bx1 = g.safe_x0 + K.bottom_x * u + slide;
  const Affine B = Affine::shear_about(g.pic_max.y);
  theme::rect_m(dl, B, ImVec2(bx1 + 14.0f * u, top), ImVec2(bx1 + 26.0f * u, bot), tok::void_(0.5f * vis));
  theme::rect_m(dl, B, ImVec2(bx1, top), ImVec2(bx1 + 14.0f * u, bot), theme::mul_alpha(pc, vis));
  theme::rect_m(dl, B, ImVec2(bx0, top), ImVec2(bx1, bot), tok::ink900(0.95f * vis));
  theme::blueprint_grid_m(dl, ImVec2(bx0, top), ImVec2(bx1, bot), ImVec2(g.pic_min.x - 400.0f * u + slide, top), u,
                          0.5f * vis, B);
  return slide;
}

// Pauser chip, "FOX PAUSED" and the display word, all at full opacity from frame 0 (P11).
inline void draw_heading(ImDrawList* dl, const theme::Fonts& f, const MuRedesignedUiSnapshot& snap, const theme::SwissGrid& g,
                         const Sheet& K, float cx, float vis, ImU32 pc, int pauser, const char* word) {
  const float u = g.u, su = u * K.s;
  const auto* php = pauser >= 0 ? &snap.hud_players[pauser] : nullptr;
  char chip_label[8];
  if (php && php->is_cpu) std::snprintf(chip_label, sizeof chip_label, "CPU");
  else std::snprintf(chip_label, sizeof chip_label, "%s", php ? theme::port_label(pauser, false) : "--");
  const float cw = theme::draw_chip(dl, f, chip_label, ImVec2(cx, g.uy(K.chip_y)), su, theme::mul_alpha(pc, vis), tok::void_(vis));
  char who[48];
  pauser_name(who, sizeof who, snap, pauser);
  Type lt = theme::role(f, Role::LabelL, su);
  const float cap = theme::cap_height(lt.font, lt.px);
  theme::draw_text(dl, lt, ImVec2(std::round(cx + cw + 14.0f * su), std::round(g.uy(K.chip_y - 14.0f * K.s) + cap * 0.5f)),
                   tok::mist(vis), who);
  Type t = theme::role(f, Role::DisplayXL, u, K.title_u);
  TextOpts o;
  o.kern = true;
  theme::draw_text(dl, t, ImVec2(cx, std::round(g.uy(K.title_y))), tok::paper(vis), word, o);
}

// The Training pause (6.11): the same blade, wider, with the game's options as rows that carry
// their values in the 6.3 slider style. This one is a real menu: the plate follows the cursor.
inline void draw_training_rows(ImDrawList* dl, const theme::Fonts& f, PauseState& st, const MuRedesignedUiSnapshot& snap,
                               const theme::SwissGrid& g, const Sheet& K, float cx, float vis, ImU32 pc, ImU32 pdeep, float dt) {
  const float u = g.u, su = u * K.s;
  const int n = std::clamp((int)snap.training_row_count, 0, 8);
  const int cur = std::clamp((int)snap.training_cursor, 0, std::max(0, n - 1));
  const float plate_row = st.training_cursor.step((float)cur, dt);
  auto X = [&](float x_u) { return g.safe_x0 + x_u * u; };
  {
    const float row_top = g.uy(K.rows_y + K.row_h * plate_row), row_h = K.row_h * u;
    const float px0 = g.pic_min.x - 150.0f * u;
    const float px1 = std::min(X(K.plate_x), X(K.edge_x(K.rows_y + K.row_h * (plate_row + 1.0f)) - 24.0f));
    const float mid = row_top + row_h * 0.5f;
    theme::blade(dl, ImVec2(px0 + 8.0f * u, row_top + 8.0f * u), ImVec2(px1 + 8.0f * u, row_top + row_h + 8.0f * u),
                 theme::mul_alpha(pdeep, vis), mid + 8.0f * u);
    theme::blade(dl, ImVec2(px0, row_top), ImVec2(px1, row_top + row_h), theme::mul_alpha(pc, vis), mid);
  }
  for (int i = 0; i < n; ++i) {
    const float row_top_u = K.rows_y + K.row_h * (float)i, mid_u = row_top_u + K.row_h * 0.5f;
    const float mid = g.uy(mid_u);
    const bool sel = i == cur;
    const mo::Entrance e = mo::enter(st.age, mo::kBase, mo::kSnap, mo::stagger(i));
    const float ra = (sel ? 1.0f : e.alpha) * vis;
    const float dx = -22.0f * u * e.travel;
    const float rx = std::min(X(K.btn_x), X(K.edge_x(mid_u) - 40.0f)) + dx;
    char label[20], value[24];
    hud::upper_ascii(label, sizeof label, snap.training_labels[i]);
    hud::upper_ascii(value, sizeof value, snap.training_values[i]);
    const bool action = (snap.training_row_is_action >> i) & 1u;
    // Value in the slider style: chevrons either side of the value, right-aligned at rx.
    float vw = 0.0f;
    if (!action && value[0]) {
      Type vt = theme::role(f, Role::Title, su, 30.0f);
      vt.font = theme::pick_font(f.bc800);
      const float tw = theme::text_width(vt.font, vt.px, value, TextOpts{});
      const float chev = 9.0f * su, pad = 14.0f * su;
      vw = tw + 2.0f * (chev + pad);
      const ImU32 vc = sel ? tok::void_(ra) : tok::paper(ra);
      const ImU32 cc = sel ? tok::void_(ra) : tok::haze(ra);
      const float x0 = rx - vw;
      auto chevron = [&](float x, float dir) {
        const ImVec2 p[3] = {ImVec2(x, mid - chev), ImVec2(x + dir * chev, mid), ImVec2(x, mid + chev)};
        dl->AddTriangleFilled(p[0], p[1], p[2], cc);
      };
      chevron(x0 + chev, -1.0f);
      chevron(rx - chev, 1.0f);
      const float cap = theme::cap_height(vt.font, vt.px);
      theme::draw_text(dl, vt, ImVec2(std::round(x0 + chev + pad), std::round(mid + cap * 0.5f)), vc, value);
    } else if (sel) {
      const float gw = theme::glyph_width(f, theme::Glyph::A, u * K.gs);
      theme::draw_glyph(dl, f, theme::Glyph::A, ImVec2(rx - gw, mid), u * K.gs, ra);
      vw = gw;
    }
    Type nt = sel ? theme::role(f, Role::DisplayL, u, 56.0f * K.s) : theme::role(f, Role::DisplayM, u, 46.0f * K.s);
    nt.tracking = 0.0f;
    char fitted[24];
    Type nf = nt;
    nf.px = theme::fit_text(nt, label, TextOpts{}, (rx - vw - 24.0f * u) - (cx + dx), fitted, sizeof fitted);
    const float ncap = theme::cap_height(nf.font, nf.px);
    theme::draw_text(dl, nf, ImVec2(std::round(cx + dx), std::round(mid + ncap * 0.5f)), sel ? tok::void_(ra) : tok::mist(ra),
                     fitted);
  }
}

// Drawn in two layers so the frozen HUD sits between them: `back` is the blade itself, the rest is
// the blade's content, the viewfinder and the readout.
inline void draw(ImDrawList* dl, const theme::Fonts& f, PauseState& st, const theme::SwissGrid& g, bool back, float dt = 0.0f) {
  const float vis = leave_alpha(st);
  if (vis <= 0.0f) return;
  const MuRedesignedUiSnapshot& snap = st.last;
  const float u = g.u;
  const bool training = snap.match_is_training_pause != 0 && snap.training_row_count > 0;
  const Sheet K = sheet_for(g, training);
  const float su = u * K.s;
  const int pauser = training ? 0 : ((snap.match_pauser >= 0 && snap.match_pauser < 4) ? snap.match_pauser : -1);
  const int team = (pauser >= 0 && snap.match_is_teams) ? snap.hud_players[pauser].team : -1;
  // A CPU pauser keeps its port colour (3.1); with no pauser the edge and plate are paper.
  const ImU32 pc = pauser >= 0 ? theme::port_bright(pauser, team, false) : tok::paper();
  const ImU32 pdeep = pauser >= 0 ? theme::port_deep(pauser, team, false) : tok::void_(tok::kHardShadow);
  const bool leaving = !st.was_paused;
  auto X = [&](float x_u) { return g.safe_x0 + x_u * u; };

  const float slide = draw_blade(dl, st, g, K, pc, vis, back);
  if (back) return;

  // Values and the primary action are at full opacity from the first frame and only travel (F7,
  // P11); the other rows may fade in.
  const mo::Entrance ev = leaving ? mo::Entrance{} : mo::enter_value(st.age, mo::kBase, mo::kSnap);
  const float lead = -22.0f * u * ev.travel;
  const float cx = X(K.content_x) + lead;
  (void)slide;
  draw_heading(dl, f, snap, g, K, cx, vis, pc, pauser, training ? "TRAINING" : "PAUSED");

  if (training) {
    draw_training_rows(dl, f, st, snap, g, K, X(K.content_x), vis, pc, pdeep, dt);
  } else {
    // ---- Rows: only the actions the game allows, each with its own buttons ----
    enum Kind { Continue, Camera, ZRow, Quit };
    Kind rows[4];
    int n = 0;
    rows[n++] = Continue;
    if (snap.match_pause_flags & 4u) rows[n++] = Camera;
    if ((snap.match_pause_flags & 2u) || snap.match_pause_z_is_retry) rows[n++] = ZRow;
    if (snap.match_pause_flags & 1u) rows[n++] = Quit;
    const bool z_retry = snap.match_pause_z_is_retry != 0;
    const float gu = u * K.gs;
    for (int i = 0; i < n; ++i) {
      const float row_top_u = K.rows_y + K.row_h * (float)i;
      const float mid_u = row_top_u + K.row_h * 0.5f;
      const float row_top = g.uy(row_top_u), row_h = K.row_h * u, mid = g.uy(mid_u);
      const bool primary = rows[i] == Continue;
      const mo::Entrance e = leaving ? mo::Entrance{} : mo::enter(st.age, mo::kBase, mo::kSnap, mo::stagger(i));
      const float ra = (primary || leaving) ? vis : e.alpha * vis;
      const float dx = primary ? lead : -22.0f * u * e.travel;
      const float rx = std::min(X(K.btn_x), X(K.edge_x(mid_u) - 40.0f)) + dx;   // the buttons' right edge
      const float gap = 6.0f * gu;
      const ImU32 bcol = primary ? tok::void_(ra) : tok::mist(ra);
      if (primary) {
        // The primary action: a plate in the pauser's colour with a (8, 8) deep shadow. It never moves.
        const float px0 = std::min(g.pic_min.x, 0.0f) - 150.0f * u + dx;
        const float px1 = std::min(X(K.plate_x), X(K.edge_x(row_top_u + K.row_h) - 24.0f)) + dx;
        theme::blade(dl, ImVec2(px0 + 8.0f * u, row_top + 8.0f * u), ImVec2(px1 + 8.0f * u, row_top + row_h + 8.0f * u),
                     theme::mul_alpha(pdeep, vis), mid + 8.0f * u);
        theme::blade(dl, ImVec2(px0, row_top), ImVec2(px1, row_top + row_h), theme::mul_alpha(pc, vis), mid);
      }
      // Buttons right-aligned at rx, an optional label after them.
      auto glyph_row = [&](const theme::Glyph* gl, int count, const char* label) {
        Type lt = theme::role(f, Role::Label, su);
        float w = 0.0f;
        for (int k = 0; k < count; ++k) w += theme::glyph_width(f, gl[k], gu) + (k ? gap : 0.0f);
        const float lw = label ? theme::text_width(lt.font, lt.px, label, TextOpts{}) + 10.0f * su : 0.0f;
        float x = rx - w - lw;
        for (int k = 0; k < count; ++k) {
          const bool outlined = gl[k] == theme::Glyph::L || gl[k] == theme::Glyph::R || gl[k] == theme::Glyph::Start;
          x += theme::draw_glyph(dl, f, gl[k], ImVec2(x, mid), gu, ra, nullptr, outlined ? bcol : 0) + gap;
        }
        if (label) {
          const float cap = theme::cap_height(lt.font, lt.px);
          theme::draw_text(dl, lt, ImVec2(std::round(rx - lw + 10.0f * su), std::round(mid + cap * 0.5f)),
                           primary ? tok::void_(ra) : tok::haze(ra), label);
        }
        return w + lw;
      };
      const char* name = "CONTINUE";
      Type nt = theme::role(f, Role::DisplayM, u, 56.0f * K.s);
      ImU32 ncol = tok::mist(ra);
      float bw = 0.0f;
      switch (rows[i]) {
        case Continue: {
          const theme::Glyph gl[1] = {theme::Glyph::Start};
          bw = glyph_row(gl, 1, nullptr);
          nt = theme::role(f, Role::DisplayL, u, 68.0f * K.s);
          ncol = tok::void_(ra);
          break;
        }
        case Camera: {
          const theme::Glyph gl[1] = {theme::Glyph::C};
          bw = glyph_row(gl, 1, "ROTATE");
          name = "CAMERA";
          break;
        }
        case ZRow: {
          const theme::Glyph gl[1] = {theme::Glyph::Z};
          bw = glyph_row(gl, 1, z_retry ? nullptr : "HOLD");
          name = z_retry ? "RETRY" : "HIDE HUD";
          break;
        }
        case Quit: {
          const theme::Glyph gl[4] = {theme::Glyph::L, theme::Glyph::R, theme::Glyph::A, theme::Glyph::Start};
          bw = glyph_row(gl, 4, nullptr);
          name = "QUIT MATCH";
          ncol = tok::danger(ra);
          break;
        }
      }
      nt.tracking = 0.0f;
      // A name shrinks to fit before it comes within 24u of its buttons.
      const float nx = X(K.content_x) + dx;
      char fitted[24];
      Type nf = nt;
      nf.px = theme::fit_text(nt, name, TextOpts{}, (rx - bw - 24.0f * u) - nx, fitted, sizeof fitted);
      const float ncap = theme::cap_height(nf.font, nf.px);
      theme::draw_text(dl, nf, ImVec2(std::round(nx), std::round(mid + ncap * 0.5f)), ncol, fitted);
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

    // Top right: two pause bars and "PAUSED · FRAME n", with a 2u void outline: they sit on the
    // frozen picture beyond the blade (P10).
    Type mt = theme::role(f, Role::MonoL, u);
    mt.font = theme::pick_font(f.jb500);
    char frame_txt[40];
    char grouped[24];
    group_digits(grouped, sizeof grouped, snap.match_frame);
    std::snprintf(frame_txt, sizeof frame_txt, " \xC2\xB7 FRAME %s", grouped);
    const float w1 = theme::text_width(mt.font, mt.px, "PAUSED", TextOpts{});
    const float w2 = theme::text_width(mt.font, mt.px, frame_txt, TextOpts{});
    const float right = g.pic_max.x - 84.0f * u;
    const float mid = g.uy(81.0f);
    const float cap = theme::cap_height(mt.font, mt.px);
    const float tx = std::round(right - w1 - w2);
    const float base = std::round(mid + cap * 0.5f);
    theme::Ink ink = theme::ink_over_game(std::max(1.0f, 2.0f * u), 0.0f);
    ink.shadow_col = 0;
    theme::draw_text(dl, mt, ImVec2(tx, base), col, "PAUSED", TextOpts{}, Affine{}, &ink);
    theme::draw_text(dl, mt, ImVec2(tx + w1, base), tok::mist(a * vis), frame_txt, TextOpts{}, Affine{}, &ink);
    const float bw = std::round(7.0f * u), bh = std::round(22.0f * u), gap = std::round(5.0f * u);
    const float o = std::max(1.0f, std::round(2.0f * u));
    const float bx = std::round(tx - 14.0f * u - bw * 2 - gap), by = std::round(mid - bh * 0.5f);
    dl->AddRectFilled(ImVec2(bx - o, by - o), ImVec2(bx + bw + o, by + bh + o), tok::void_(a * vis));
    dl->AddRectFilled(ImVec2(bx + bw + gap - o, by - o), ImVec2(bx + bw * 2 + gap + o, by + bh + o), tok::void_(a * vis));
    dl->AddRectFilled(ImVec2(bx, by), ImVec2(bx + bw, by + bh), col);
    dl->AddRectFilled(ImVec2(bx + bw + gap, by), ImVec2(bx + bw * 2 + gap, by + bh), col);
  }
}

}  // namespace gx::redesigned::pause
