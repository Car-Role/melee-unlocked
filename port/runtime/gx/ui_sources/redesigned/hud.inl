// "Main Stage" match HUD (docs/redesigned-ui/DIRECTION.md 6.10): the 1v1 centre console, the
// four-column layout (free-for-all, teams, and the "Classic columns" setting), the timer, the
// over-fighter tags and the off-screen pointers.
//
// No panel sits behind a plate: the ink outline and the hard shadow carry legibility on every
// stage. Values are always the snapshot's own; only the container reacts to a hit.
// Pure presentation: reads MuRedesignedUiSnapshot, never writes to the game.
// Original clean-room code. SPDX-License-Identifier: GPL-2.0-or-later

namespace gx::redesigned::hud {

namespace mo = gx::redesigned::motion;
using theme::Affine;
using theme::Role;
using theme::TextOpts;
using theme::Type;
namespace tok = theme::tok;

// Host-side presentation settings (F1 Settings > Customize > Redesigned UI).
enum class Layout : int { Console = 0, Columns = 1 };
struct Presentation {
  Layout layout = Layout::Console;
  bool delta_chip = true;
};

struct PlateState {
  bool seen = false;
  uint8_t ckind = 0xFF;
  int damage = 0;
  uint8_t stocks = 0;
  float hit_age = 10.0f;      // since the published damage last rose
  float hit_mag = 1.0f;       // shake amplitude multiplier, clamp(delta / 12, 0.5, 2)
  int chip_total = 0;         // accumulated delta shown in the chip
  float chip_age = 10.0f;     // since the chip appeared
  float chip_quiet = 10.0f;   // since the last hit that fed it
  float split_age = 10.0f;    // since a stock icon split
  int split_count = 0;        // stocks before the loss
  float slash_age = 10.0f;    // port-colour slash across the plate
  mo::Spring close_gap;       // remaining icons closing in, in icon steps
  bool last_stock_shown = false;
  float last_stock_age = 10.0f;
  float fade = 1.0f;          // HUD-fade opacity
  ImVec2 bounds_min{}, bounds_max{};   // last drawn screen bounds (HUD fade test)
};

struct HudState {
  PlateState plate[4];
  uint32_t last_frame = 0;
  int timer_last_sec = -1;
  float timer_tick_age = 10.0f;
  bool active = false;
};

inline void reset(HudState& s) { s = HudState{}; }

// Melee's 640x480 screen coordinates (or [0,1] test coordinates) to [0,1] of the picture, with the
// True Widescreen horizontal factor pulling 4:3 X inward around the centre.
inline void map_screen_coord(float raw_x, float raw_y, float ws_factor, float& out_nx, float& out_ny) {
  const bool pixel_space = (raw_x > 1.5f || raw_y > 1.5f);
  float nx = pixel_space ? (raw_x / 640.0f) : raw_x;
  const float ny = pixel_space ? (raw_y / 480.0f) : raw_y;
  if (pixel_space && ws_factor > 0.1f && std::fabs(ws_factor - 1.0f) > 0.001f) nx = 0.5f + (nx - 0.5f) * ws_factor;
  out_nx = nx;
  out_ny = ny;
}

inline void upper_ascii(char* dst, size_t n, const char* src) {
  if (!dst || n == 0) return;
  size_t i = 0;
  for (; src && src[i] && i + 1 < n; ++i) {
    const unsigned char c = (unsigned char)src[i];
    dst[i] = (c < 0x80u) ? (char)std::toupper(c) : (char)c;
  }
  dst[i] = '\0';
}

// The name a plate shows: the published name, then the host's online name, then the port label.
// A CPU reads "LV n".
inline void plate_name(char* out, size_t n, int port, const MuRuiHudPlayer& hp, const std::string (&online)[4]) {
  if (hp.is_cpu) {
    if (hp.cpu_level >= 1 && hp.cpu_level <= 9) std::snprintf(out, n, "LV %d", (int)hp.cpu_level);
    else std::snprintf(out, n, "CPU");
    return;
  }
  if (hp.name[0]) { upper_ascii(out, n, hp.name); return; }
  if (!online[port].empty()) { upper_ascii(out, n, online[port].c_str()); return; }
  // No tag: the character's name says more than "PLAYER 1" beside a "P1" chip.
  if (hp.char_kind < 26) { std::snprintf(out, n, "%s", theme::fighter_info(hp.char_kind).upper_name); return; }
  std::snprintf(out, n, "PLAYER %d", port + 1);
}

inline int team_of(const MuRedesignedUiSnapshot& s, const MuRuiHudPlayer& hp) {
  return s.match_is_teams ? hp.team : -1;
}

// The fixed hit shake (6.10): -8, +6, -4, +2 u, finished within 180 ms. Not random, so replays
// and captures match.
inline float shake_offset(float age) {
  static const float kT[6] = {0.0f, 0.036f, 0.072f, 0.108f, 0.144f, 0.180f};
  static const float kV[6] = {0.0f, -8.0f, 6.0f, -4.0f, 2.0f, 0.0f};
  if (age <= 0.0f || age >= kT[5]) return 0.0f;
  for (int i = 0; i < 5; ++i) {
    if (age <= kT[i + 1]) return kV[i] + (kV[i + 1] - kV[i]) * (age - kT[i]) / (kT[i + 1] - kT[i]);
  }
  return 0.0f;
}

// ---- Per-frame state update (host dt; never during a frozen pause) ----
inline void update_plate(PlateState& ps, const MuRuiHudPlayer& hp, bool stock_match, float dt) {
  const int dmg = std::max(0, (int)hp.damage);
  const bool swap_zelda_sheik = (ps.ckind == 18 && hp.char_kind == 19) || (ps.ckind == 19 && hp.char_kind == 18);
  if (!ps.seen || (hp.char_kind != ps.ckind && !swap_zelda_sheik)) {
    ps = PlateState{};
    ps.seen = true;
    ps.ckind = hp.char_kind;
    ps.damage = dmg;
    ps.stocks = hp.stocks;
    ps.last_stock_shown = stock_match && hp.stocks == 1;   // joined already on its last stock
    ps.close_gap.snap_to(0.0f);
    return;
  }
  ps.ckind = hp.char_kind;
  ps.hit_age += dt;
  ps.chip_age += dt;
  ps.chip_quiet += dt;
  ps.split_age += dt;
  ps.slash_age += dt;
  ps.last_stock_age += dt;

  if (dmg > ps.damage && !hp.is_ko_respawning) {
    const int delta = dmg - ps.damage;
    ps.hit_age = 0.0f;
    ps.hit_mag = std::clamp((float)delta / 12.0f, 0.5f, 2.0f);
    // The chip accumulates while hits keep arriving within one second of each other.
    if (ps.chip_quiet <= 1.0f && ps.chip_total > 0) ps.chip_total += delta;
    else { ps.chip_total = delta; ps.chip_age = 0.0f; }
    ps.chip_quiet = 0.0f;
  }
  ps.damage = dmg;

  if (stock_match && hp.stocks < ps.stocks) {
    ps.split_count = ps.stocks;
    ps.split_age = 0.0f;
    ps.slash_age = 0.0f;
    // The icons beyond the lost one start one step out and spring back in.
    ps.close_gap.snap_to(1.0f);
  }
  ps.stocks = hp.stocks;
  ps.close_gap.step(0.0f, dt);
  if (stock_match && hp.stocks == 1 && !ps.last_stock_shown) {
    ps.last_stock_shown = true;
    ps.last_stock_age = 0.0f;
  }
}

// ---- Stock icon: disc art at 34u in a 3u void ring, with a hard shadow; the stand-in is the
// ringed disc of the style frames ----
inline void draw_stock_icon(ImDrawList* dl, assets::DiscAssetBank& bank, const MuRuiHudPlayer& hp, ImVec2 c,
                            float size, float u, float alpha) {
  const float r = size * 0.5f, ring = 3.0f * u * (size / (34.0f * u));
  dl->AddCircleFilled(ImVec2(c.x + 4.0f * u, c.y + 4.0f * u), r + ring, tok::void_(0.5f * alpha), 32);
  dl->AddCircleFilled(c, r + ring, tok::void_(alpha), 32);
  ImTextureData* tex = (hp.char_kind != 0xFF) ? bank.stock_icon(hp.char_kind, hp.costume) : nullptr;
  if (tex && tex->Width > 0) {
    // Disc art at a whole multiple of its native size when one lies within 10% of the asked size.
    float s = std::round(size);
    const float k = std::round(size / (float)tex->Width);
    if (k >= 1.0f && std::fabs(k * tex->Width - size) <= 0.1f * size) s = k * (float)tex->Width;
    const ImVec2 p0(std::round(c.x - s * 0.5f), std::round(c.y - s * 0.5f));
    dl->AddImage(tex->GetTexRef(), p0, ImVec2(p0.x + s, p0.y + s), ImVec2(0, 0), ImVec2(1, 1),
                 IM_COL32(255, 255, 255, (int)(255.0f * alpha)));
  } else {
    dl->AddCircleFilled(c, r, tok::paper(alpha), 32);
    dl->AddCircleFilled(c, r - 7.0f * u * (size / (34.0f * u)), tok::ink600(alpha), 32);
  }
}

// Half of a stock icon cut along the slant, for the split on a stock loss.
inline void draw_stock_half(ImDrawList* dl, ImVec2 c, float size, float u, float alpha, bool upper, ImVec2 off) {
  const float r = size * 0.5f + 3.0f * u;
  // A half disc: the circle's points on one side of the slant line through the centre.
  const int n = 24;
  ImVec2 pts[n + 2];
  const float base = std::atan2(1.0f, theme::kTanSlant);   // direction of the slant line (leaning right)
  for (int i = 0; i <= n; ++i) {
    const float a = base + (upper ? 0.0f : 3.14159265f) + 3.14159265f * (float)i / (float)n;
    pts[i] = ImVec2(c.x + off.x + std::cos(a) * r, c.y + off.y - std::sin(a) * r);
  }
  pts[n + 1] = ImVec2(c.x + off.x, c.y + off.y);
  dl->AddConvexPolyFilled(pts, n + 2, tok::paper(alpha));
}

// The digits of a plate, laid out from the anchor: `dir` -1 grows left (right-aligned), +1 right.
struct DigitLayout {
  float width = 0.0f;
  float x0 = 0.0f;            // left of the digit group (layout)
  float pct_x = 0.0f;         // left of the percent sign
  Type digits, pct;
  char text[8] = {0};
};

inline DigitLayout layout_digits(const theme::Fonts& f, float pu, int value, float anchor_x, int dir) {
  DigitLayout d;
  d.digits = theme::role(f, Role::Damage, pu, 140.0f);
  d.pct = theme::role(f, Role::Damage, pu, 66.0f);
  std::snprintf(d.text, sizeof d.text, "%d", std::clamp(value, 0, 999));
  TextOpts o;
  o.tabular = true;
  const float dw = theme::text_width(d.digits.font, d.digits.px, d.text, o);
  const float pw = theme::text_width(d.pct.font, d.pct.px, "%", TextOpts{});
  const float gap = 6.0f * pu;
  d.width = dw + gap + pw;
  d.x0 = dir < 0 ? anchor_x - d.width : anchor_x;
  d.pct_x = d.x0 + dw + gap;
  return d;
}

struct PlateGeometry {
  float anchor_x;   // inner edge (console) or left edge (columns), screen px
  float bottom;     // plate bottom edge, screen px
  int dir;          // -1: content grows left from the anchor; +1: grows right
  bool port_first;  // tag order: port segment before the name (left to right)
  float scale;      // 1.0 console, 0.8 / 0.72 columns
};

// ---- One player's plate ----
inline void draw_plate(ImDrawList* dl, const theme::Fonts& f, assets::DiscAssetBank& bank, PlateState& ps,
                       const MuRedesignedUiSnapshot& snap, int port, const PlateGeometry& G,
                       const std::string (&online)[4], const Presentation& pres, float u) {
  const MuRuiHudPlayer& hp = snap.hud_players[port];
  const int team = team_of(snap, hp);
  const bool cpu = hp.is_cpu != 0;
  const ImU32 pc = theme::port_bright(port, team, cpu);
  const float pu = u * G.scale;
  const float ss = (snap.hud_stock_scale > 0.05f) ? std::clamp(snap.hud_stock_scale, 0.5f, 1.8f) : 1.0f;
  const float ds = (snap.hud_damage_scale > 0.05f) ? std::clamp(snap.hud_damage_scale, 0.5f, 1.6f) : 1.0f;
  const bool stock_match = snap.match_is_stock != 0;
  const bool eliminated = stock_match && hp.stocks == 0 && !hp.alive;
  const bool hide_pct = (snap.hud_pref_flags & MU_RUI_HUD_PREF_HIDE_PERCENTS) != 0;
  float alpha = (eliminated ? 0.28f : 1.0f) * ps.fade;

  // The whole plate leans with the slant about its own bottom edge.
  const Affine M = Affine::shear_about(G.bottom);
  const float x_in = G.anchor_x;
  const float pad = 10.0f * pu;

  // 3. Tag row, 34u high, bottom on the plate's bottom edge.
  char name[40];
  plate_name(name, sizeof name, port, hp, online);
  const float tag_h = 34.0f * pu;
  const float tag_top = G.bottom - tag_h;
  Type port_t = theme::role(f, Role::Title, pu, 24.0f);
  port_t.font = theme::pick_font(f.bc800);
  port_t.tracking = 0.03f * port_t.em;
  Type name_t = theme::role(f, Role::Title, pu, 24.0f);
  name_t.tracking = 0.04f * name_t.em;
  const char* plabel = theme::port_label(port, cpu);
  const float port_w = theme::text_width(port_t.font, port_t.px, plabel, TextOpts{}) + 24.0f * pu;
  char fitted[44];
  TextOpts name_o;
  const float name_px = theme::fit_text(name_t, name, name_o, 200.0f * pu, fitted, sizeof fitted);
  Type name_fit = name_t;
  name_fit.px = name_px;
  name_fit.em = name_t.em * name_px / name_t.px;
  name_fit.tracking = name_t.tracking * name_px / name_t.px;
  const float name_w = theme::text_width(name_fit.font, name_fit.px, fitted, TextOpts{}) + 32.0f * pu;
  const bool last_stock = stock_match && hp.stocks == 1 && !eliminated;
  const float hatch_w = last_stock ? 44.0f * pu : 0.0f;
  const float tag_w = port_w + name_w + hatch_w;
  const float tag_x0 = G.dir < 0 ? x_in - tag_w : x_in;
  // Segments left to right.
  float sx = tag_x0;
  auto seg = [&](float w) { const float a = sx; sx += w; return a; };
  float port_x = 0, name_x = 0, hatch_x = 0;
  if (G.port_first) { port_x = seg(port_w); name_x = seg(name_w); hatch_x = seg(hatch_w); }
  else { hatch_x = seg(hatch_w); name_x = seg(name_w); port_x = seg(port_w); }
  const ImU32 seg_col = cpu ? theme::cpu_grey(alpha) : theme::with_alpha(pc, alpha);
  theme::rect_m(dl, M, ImVec2(port_x, tag_top), ImVec2(port_x + port_w, G.bottom), seg_col);
  theme::rect_m(dl, M, ImVec2(name_x, tag_top), ImVec2(name_x + name_w, G.bottom), tok::ink900(0.94f * alpha));
  theme::rect_m(dl, M, ImVec2(name_x, G.bottom - 3.0f * pu), ImVec2(name_x + name_w, G.bottom), theme::with_alpha(pc, alpha));
  if (last_stock) {
    theme::rect_m(dl, M, ImVec2(hatch_x, tag_top), ImVec2(hatch_x + hatch_w, G.bottom), theme::with_alpha(pc, alpha));
    theme::hatch(dl, ImVec2(hatch_x, tag_top), ImVec2(hatch_x + hatch_w, G.bottom), 6.0f * pu, 13.0f * pu,
                 tok::void_(alpha), G.bottom, Affine{}, 7.0f * pu);
  }
  const float tag_cap = theme::cap_height(port_t.font, port_t.px);
  const float tag_base = std::round(G.bottom - (tag_h - tag_cap) * 0.5f - 1.0f * pu);
  theme::draw_text(dl, port_t, ImVec2(port_x + 12.0f * pu, tag_base), tok::void_(alpha), plabel,
                   TextOpts{}, M, nullptr, true, false);
  const float name_cap = theme::cap_height(name_fit.font, name_fit.px);
  const float name_base = std::round(G.bottom - 3.0f * pu - (tag_h - 3.0f * pu - name_cap) * 0.5f);
  theme::draw_text(dl, name_fit, ImVec2(name_x + 16.0f * pu, name_base), tok::paper(alpha), fitted, TextOpts{}, M,
                   nullptr, true, false);

  // Nana: a second value beside the tag on the outer side.
  if ((snap.hud_pref_flags & MU_RUI_HUD_PREF_NANA_PERCENT) && hp.nana_damage >= 0 && !hide_pct) {
    Type nt = theme::role(f, Role::Damage, pu, 56.0f);
    Type lt = theme::role(f, Role::Label, pu, 14.0f);
    char nb[12];
    std::snprintf(nb, sizeof nb, "%d%%", (int)hp.nana_damage);
    TextOpts no;
    no.tabular = true;
    const float nw = theme::text_width(nt.font, nt.px, nb, no);
    const float lw = theme::text_width(lt.font, lt.px, "NANA", TextOpts{});
    const float gap = 10.0f * pu;
    const float block = lw + 8.0f * pu + nw;
    const bool outer_left = G.port_first ? true : (G.dir > 0 ? false : true);
    const float bx = outer_left ? tag_x0 - gap - block : tag_x0 + tag_w + gap;
    const theme::Ink ink = theme::ink_over_game(3.0f * pu, 3.0f * pu);
    theme::draw_text(dl, lt, ImVec2(bx, std::round(G.bottom - 4.0f * pu)), tok::paper(alpha), "NANA", TextOpts{}, M, &ink,
                     true, false);
    theme::draw_text(dl, nt, ImVec2(bx + lw + 8.0f * pu, G.bottom), theme::damage_color((float)hp.nana_damage, alpha), nb,
                     no, M, &ink, true, false);
  }

  // 2. Damage, the hero. Values are never tweened; only the group reacts.
  const float box_h = 117.6f * pu * ds;
  const float base_y = std::round(G.bottom - tag_h - 11.0f * pu);
  const float digits_top = G.bottom - tag_h - 10.0f * pu - box_h;
  float dig_x0 = x_in, dig_x1 = x_in;
  if (!hide_pct) {
    const bool respawning = hp.is_ko_respawning != 0 && !eliminated;
    const int shown = respawning ? 0 : std::max(0, (int)hp.damage);
    DigitLayout d = layout_digits(f, pu * ds, shown, x_in, G.dir);
    // Every digit's ink is queued from the first frame, so a value never shows without its shadow.
    theme::ink_prewarm(d.digits.font, d.digits.px, "0123456789", 6.0f * pu * ds);
    dig_x0 = d.x0;
    dig_x1 = d.x0 + d.width;
    float dalpha = alpha * (respawning ? 0.28f : 1.0f);
    ImU32 fill = snap.match_is_stamina ? theme::stamina_color((float)hp.damage, 150.0f, dalpha)
                                       : theme::damage_color((float)shown, dalpha);
    Affine G2 = M;
    if (!respawning) {
      const float age = ps.hit_age;
      if (!mo::off() && age < mo::kMicro) fill = tok::paper(dalpha);          // 80 ms flash, digits only
      if (mo::full()) {
        // Punch: 1.16 to 1 over 140 ms on snap, anchored at the baseline on the inner edge.
        const float k = 1.0f + 0.16f * (1.0f - mo::snap(mo::clamp01(age / 0.140f)));
        const float sh = shake_offset(age) * ps.hit_mag * pu;
        const ImVec2 pivot(x_in, base_y);
        G2 = M.after(Affine::translate(sh, 0.0f)).after(Affine::scale_about(pivot, k, k));
      }
      if (hp.hitstun) G2 = G2.after(Affine::translate(0.0f, 1.0f * pu));
    }
    const theme::Ink ink = theme::ink_over_game(6.0f * pu * ds, 6.0f * pu * ds);
    TextOpts dop;
    dop.tabular = true;
    theme::draw_text(dl, d.digits, ImVec2(d.x0, base_y), fill, d.text, dop, G2, &ink, true, false);
    theme::draw_text(dl, d.pct, ImVec2(d.pct_x, base_y), fill, "%", TextOpts{}, G2, &ink, true, false);

    // Delta chip above the outer end of the digits.
    if (pres.delta_chip && ps.chip_total > 0 && ps.chip_quiet < 0.70f + 0.16f && !respawning) {
      float ca = 1.0f, cy_off = 0.0f, cs = 1.0f;
      if (mo::off()) {
        ca = ps.chip_quiet < 0.70f ? 1.0f : 0.0f;
      } else if (mo::reduced()) {
        ca = std::min(mo::clamp01(ps.chip_age / mo::kReducedFade), 1.0f - mo::clamp01((ps.chip_quiet - 0.70f) / mo::kReducedFade));
      } else {
        const float in = mo::clamp01(ps.chip_age / 0.100f);
        const float k = mo::punch(in);
        cy_off = (1.0f - k) * 14.0f * pu;
        cs = 0.8f + 0.2f * k;
        ca = mo::clamp01(in * 1.5f);
        if (ps.chip_quiet > 0.70f) {
          const float out = mo::clamp01((ps.chip_quiet - 0.70f) / 0.160f);
          ca *= 1.0f - out;
          cy_off -= mo::exit(out) * 10.0f * pu;
        }
      }
      if (ca > 0.0f) {
        char cb[12];
        std::snprintf(cb, sizeof cb, "+%d", std::min(ps.chip_total, 999));
        Type ct = theme::role(f, Role::Damage, pu, 30.0f);
        ct.tracking = 0.02f * ct.em;
        const float tw = theme::text_width(ct.font, ct.px, cb, TextOpts{});
        const float cw = tw + 20.0f * pu, ch = 38.0f * pu;
        const float gap = 14.0f * pu;
        const float cx0 = G.dir < 0 ? dig_x0 - gap - cw : dig_x1 + gap;
        const float ctop = digits_top + 2.0f * pu + cy_off;
        const ImVec2 c0(cx0, ctop), c1(cx0 + cw, ctop + ch);
        const ImVec2 mid((c0.x + c1.x) * 0.5f, c1.y);
        const Affine CM = M.after(Affine::scale_about(mid, cs, cs));
        const float ring = 3.0f * pu;
        theme::blade(dl, ImVec2(c0.x - ring, c0.y - ring), ImVec2(c1.x + ring, c1.y + ring), tok::void_(ca * alpha), c1.y + ring, CM);
        theme::blade(dl, c0, c1, tok::paper(ca * alpha), c1.y, CM);
        const float cap = theme::cap_height(ct.font, ct.px);
        theme::draw_text(dl, ct, ImVec2(c0.x + 10.0f * pu, std::round(c1.y - (ch - cap) * 0.5f)), tok::void_(ca * alpha), cb,
                         TextOpts{}, CM.after(Affine::shear_about(c1.y)), nullptr, true, false);
      }
    }

    // The port-colour slash that crosses the plate once on a stock loss (200 ms).
    if (!mo::off() && ps.slash_age < 0.200f && mo::full()) {
      const float t = mo::swift(ps.slash_age / 0.200f);
      const float w = 14.0f * pu;
      const float span = (dig_x1 - dig_x0) + 120.0f * pu;
      const float sx0 = (G.dir < 0 ? dig_x1 + 40.0f * pu - t * span : dig_x0 - 40.0f * pu + t * span) - w * 0.5f;
      theme::blade(dl, ImVec2(sx0, digits_top), ImVec2(sx0 + w, base_y + 6.0f * pu), theme::with_alpha(pc, alpha), base_y, M);
    }
  }

  // 1. Stock row: 40u high above the digits, aligned to the plate's inner edge.
  const float row_cy = digits_top - 2.0f * pu - 20.0f * pu * ss;
  if (stock_match && !eliminated) {
    const float icon = 34.0f * pu * ss;
    const float step = icon + 8.0f * pu * ss;
    const int n = (int)hp.stocks;
    // Icon i counts from the inner edge outwards.
    auto icon_center = [&](float i) {
      const float off = pad + icon * 0.5f + i * step;
      return ImVec2(G.dir < 0 ? x_in - off : x_in + off, row_cy);
    };
    if (n > 5) {
      // One icon, then "x" and the count in title 28u, outlined.
      Type ct = theme::role(f, Role::Title, pu * ss, 28.0f);
      ct.font = theme::pick_font(f.bc800);
      char cb[12];
      std::snprintf(cb, sizeof cb, "x%d", n);
      TextOpts co;
      co.tabular = true;
      const float tw = theme::text_width(ct.font, ct.px, cb, co);
      const float cap = theme::cap_height(ct.font, ct.px);
      const float cx = G.dir < 0 ? (x_in - pad - icon - 8.0f * pu - tw) : (x_in + pad + icon + 8.0f * pu);
      const float icx = G.dir < 0 ? x_in - pad - icon * 0.5f : x_in + pad + icon * 0.5f;
      draw_stock_icon(dl, bank, hp, M(ImVec2(icx, row_cy)), icon, pu * ss, alpha);
      const theme::Ink ink = theme::ink_over_game(3.0f * pu, 3.0f * pu);
      theme::draw_text(dl, ct, ImVec2(cx, std::round(row_cy + cap * 0.5f)), tok::paper(alpha), cb, co, M, &ink, true, false);
    } else {
      const float gap_shift = ps.close_gap.x;   // 1 -> 0 after a loss
      for (int i = 0; i < n; ++i) draw_stock_icon(dl, bank, hp, M(icon_center((float)i + gap_shift)), icon, pu * ss, alpha);
      // The lost icon (the inner one) splits along the slant; its halves drift 14u apart and fade.
      if (ps.split_age < 0.320f && ps.split_count > hp.stocks && !mo::off()) {
        const ImVec2 c = M(icon_center(0.0f));
        if (mo::full()) {
          const float t = mo::swift(ps.split_age / 0.320f);
          const float a = (1.0f - ps.split_age / 0.320f) * alpha;
          const float d = 7.0f * pu * t;
          // Halves move apart along the normal of the slant line.
          const ImVec2 nrm(0.98481f, 0.17365f);
          draw_stock_half(dl, c, icon, pu, a, true, ImVec2(-nrm.x * d, -nrm.y * d));
          draw_stock_half(dl, c, icon, pu, a, false, ImVec2(nrm.x * d, nrm.y * d));
        } else if (ps.split_age < mo::kReducedFade) {
          draw_stock_icon(dl, bank, hp, c, icon, pu * ss, alpha * (1.0f - ps.split_age / mo::kReducedFade));
        }
      }
    }
  }

  // "LAST STOCK", once, above the plate for 600 ms.
  if (last_stock && ps.last_stock_age < 0.600f) {
    Type lt = theme::role(f, Role::LabelL, pu);
    const float a = mo::off() ? 1.0f : std::min(mo::clamp01(ps.last_stock_age / 0.080f), mo::clamp01((0.600f - ps.last_stock_age) / 0.080f));
    const theme::Ink ink = theme::ink_over_game(3.0f * pu, 0.0f);
    const float lw = theme::text_width(lt.font, lt.px, "LAST STOCK", TextOpts{});
    const float ly = std::round(row_cy - 20.0f * pu * ss - 12.0f * pu);
    const float lx = G.dir < 0 ? x_in - pad - lw : x_in + pad;
    theme::draw_text(dl, lt, ImVec2(lx, ly), theme::with_alpha(pc, a * alpha), "LAST STOCK", TextOpts{}, M, &ink, true, false);
  }

  // Screen bounds of the plate (for HUD fade), sheared top included.
  const float top = row_cy - 20.0f * pu * ss;
  const float x_lo = std::min({tag_x0, dig_x0, G.dir < 0 ? x_in - 220.0f * pu : x_in});
  const float x_hi = std::max({tag_x0 + tag_w, dig_x1, G.dir < 0 ? x_in : x_in + 220.0f * pu});
  ps.bounds_min = ImVec2(x_lo, top);
  ps.bounds_max = ImVec2(x_hi + (G.bottom - top) * theme::kTanSlant, G.bottom);
}

// ---- Timer: top centre, BC 700 68u in cells, centiseconds at 40u in mist, 3.5u outline ----
inline void draw_timer(ImDrawList* dl, const theme::Fonts& f, HudState& st, const MuRedesignedUiSnapshot& snap,
                       const theme::SwissGrid& g, float dt, bool frozen) {
  if (snap.timer_hidden || !snap.timer_enabled) return;
  const float u = g.u;
  const int total = std::max(0, (int)snap.timer_seconds);
  const int cs = std::clamp((int)snap.timer_centiseconds, 0, 99);
  char main_txt[16];
  if (snap.timer_shows_hours) std::snprintf(main_txt, sizeof main_txt, "%d:%02d:%02d", total / 3600, (total / 60) % 60, total % 60);
  else std::snprintf(main_txt, sizeof main_txt, "%02d:%02d", std::min(total / 60, 99), total % 60);
  char cs_txt[8];
  std::snprintf(cs_txt, sizeof cs_txt, ".%02d", cs);

  const bool down = !snap.timer_counts_up;
  ImU32 fill = tok::paper();
  ImU32 cs_fill = tok::mist();
  if (down && total < 10) { fill = tok::danger(); cs_fill = tok::danger(); }
  else if (down && total < 60) { fill = tok::warn(); cs_fill = tok::warn(); }

  // Per-second tick under 10 s: 1.12 to 1 over `fast`.
  if (!frozen) st.timer_tick_age += dt;
  if (down && total < 10 && total != st.timer_last_sec && st.timer_last_sec >= 0) st.timer_tick_age = 0.0f;
  st.timer_last_sec = total;
  float k = 1.0f;
  if (down && total < 10 && mo::full()) k = 1.0f + 0.12f * (1.0f - mo::snap(mo::clamp01(st.timer_tick_age / mo::kFast)));

  Type mt = theme::role(f, Role::Title, u, 68.0f);
  mt.tracking = 0.01f * mt.em;
  Type ct = theme::role(f, Role::Title, u, 40.0f);
  ct.tracking = 0.0f;
  TextOpts o;
  o.tabular = true;
  const float mw = theme::text_width(mt.font, mt.px, main_txt, o);
  const float cw = theme::text_width(ct.font, ct.px, cs_txt, o) + 2.0f * u;
  const float total_w = mw + cw;
  const float base = std::round(g.uy(92.0f));
  const float cap = theme::cap_height(mt.font, mt.px);
  const float x0 = std::round(g.cx - total_w * 0.5f - cap * 0.5f * theme::kTanSlant);
  const ImVec2 pivot(g.cx, base - cap * 0.5f);
  const Affine M = Affine::scale_about(pivot, k, k).after(Affine::shear_about(base));
  const theme::Ink ink = theme::ink_over_game(3.5f * u, 3.0f * u);
  theme::draw_text(dl, mt, ImVec2(x0, base), fill, main_txt, o, M, &ink, true, false);
  theme::draw_text(dl, ct, ImVec2(x0 + mw + 2.0f * u, base), cs_fill, cs_txt, o, M, &ink, true, false);
}

// ---- Over-fighter tags and off-screen pointers ----
inline void draw_fighter_tags(ImDrawList* dl, const theme::Fonts& f, const MuRedesignedUiSnapshot& snap,
                              const std::string (&online)[4], const theme::SwissGrid& g, float ws) {
  const float u = g.u;
  const bool nick = (snap.hud_pref_flags & MU_RUI_HUD_PREF_PLAYER_NICKNAMES) != 0;
  for (int i = 0; i < 4; ++i) {
    const auto& hp = snap.hud_players[i];
    if (!hp.present || !hp.alive || hp.is_ko_respawning) continue;
    const int team = team_of(snap, hp);
    const ImU32 pc = theme::port_bright(i, team, hp.is_cpu != 0);
    char label[40];
    if (nick && hp.name[0] && !hp.is_cpu) upper_ascii(label, sizeof label, hp.name);
    else if (nick && !online[i].empty() && !hp.is_cpu) upper_ascii(label, sizeof label, online[i].c_str());
    else std::snprintf(label, sizeof label, "%s", theme::port_label(i, hp.is_cpu != 0));

    Type t = theme::role(f, Role::Title, u, 22.0f);
    t.font = theme::pick_font(f.bc800);
    t.tracking = 0.02f * t.em;
    const float ring = 3.0f * u;
    if (hp.offscreen_edge != MU_RUI_EDGE_NONE) {
      // A 34u port-colour chevron on that edge with the port label inside.
      float nx = 0.5f, ny = 0.5f;
      if (std::isfinite(hp.offscreen_x) && std::isfinite(hp.offscreen_y)) map_screen_coord(hp.offscreen_x, hp.offscreen_y, ws, nx, ny);
      const float h = 34.0f * u;
      Type lt = theme::role(f, Role::Title, u, 18.0f);
      lt.font = theme::pick_font(f.bc800);
      lt.px = theme::font_px(lt.font, lt.em);
      const char* pl = theme::port_label(i, hp.is_cpu != 0);
      const float lw = theme::text_width(lt.font, lt.px, pl, TextOpts{});
      const float body = lw + 16.0f * u, tip = 12.0f * u;
      const float inset = 14.0f * u;
      ImVec2 c(g.pic_min.x + nx * g.W, g.pic_min.y + ny * g.H);
      c.x = std::clamp(c.x, g.safe_x0 + inset + body, g.safe_x1 - inset - body);
      c.y = std::clamp(c.y, g.pic_min.y + inset + h, g.pic_max.y - inset - h);
      // Shape in a local frame pointing +x, then rotated to the edge.
      ImVec2 dirv(1, 0);
      switch (hp.offscreen_edge) {
        case MU_RUI_EDGE_LEFT: dirv = ImVec2(-1, 0); c.x = g.safe_x0 + inset + tip + body * 0.5f; break;
        case MU_RUI_EDGE_RIGHT: dirv = ImVec2(1, 0); c.x = g.safe_x1 - inset - tip - body * 0.5f; break;
        case MU_RUI_EDGE_TOP: dirv = ImVec2(0, -1); c.y = g.pic_min.y + inset + tip + h * 0.5f; break;
        default: dirv = ImVec2(0, 1); c.y = g.pic_max.y - inset - tip - h * 0.5f; break;
      }
      const ImVec2 nrm(-dirv.y, dirv.x);
      auto P = [&](float along, float across) { return ImVec2(c.x + dirv.x * along + nrm.x * across, c.y + dirv.y * along + nrm.y * across); };
      const bool vertical = dirv.y != 0.0f;
      const float half_len = vertical ? h * 0.5f : body * 0.5f, half_w = vertical ? body * 0.5f : h * 0.5f;
      auto shape = [&](float grow, ImU32 col) {
        const ImVec2 pts[5] = {P(-half_len - grow, -half_w - grow), P(half_len + grow * 0.4f, -half_w - grow),
                               P(half_len + tip + grow * 1.4f, 0.0f), P(half_len + grow * 0.4f, half_w + grow),
                               P(-half_len - grow, half_w + grow)};
        dl->AddConvexPolyFilled(pts, 5, col);
      };
      shape(ring, tok::void_());
      shape(0.0f, pc);
      const float cap = theme::cap_height(lt.font, lt.px);
      theme::draw_text(dl, lt, ImVec2(std::round(c.x - lw * 0.5f), std::round(c.y + cap * 0.5f)), tok::void_(), pl,
                       TextOpts{}, Affine{}, nullptr, true, false);
      continue;
    }
    if (!hp.tag_visible || !std::isfinite(hp.tag_x) || !std::isfinite(hp.tag_y)) continue;
    float nx = 0.5f, ny = 0.5f;
    map_screen_coord(hp.tag_x, hp.tag_y, ws, nx, ny);
    ImVec2 tip_pt(g.pic_min.x + nx * g.W, g.pic_min.y + ny * g.H);
    // A fighter at the frame's edge keeps a whole chip: the tag stays inside the safe frame.
    const float edge = 20.0f * u;
    tip_pt.x = std::clamp(tip_pt.x, g.safe_x0 + edge, g.safe_x1 - edge);
    tip_pt.y = std::clamp(tip_pt.y, g.pic_min.y + 50.0f * u, g.pic_max.y);
    char fitted[44];
    const float px = theme::fit_text(t, label, TextOpts{}, 220.0f * u, fitted, sizeof fitted);
    Type tf = t;
    tf.px = px;
    const float tw = theme::text_width(tf.font, tf.px, fitted, TextOpts{});
    const float w = tw + 20.0f * u, h = 28.0f * u;
    const float pt_h = 9.0f * u, pt_w = 7.0f * u;
    const float bx = std::clamp(std::round(tip_pt.x - w * 0.5f), std::round(g.safe_x0 + 6.0f * u), std::round(g.safe_x1 - 6.0f * u - w));
    const ImVec2 b1(bx, std::round(tip_pt.y - pt_h - h));
    const ImVec2 b2(b1.x + w, b1.y + h);
    // Ring, pointer, chip.
    const ImVec2 tri_ring[3] = {ImVec2(tip_pt.x - pt_w - ring, b2.y), ImVec2(tip_pt.x + pt_w + ring, b2.y), ImVec2(tip_pt.x, tip_pt.y + ring * 1.4f)};
    dl->AddConvexPolyFilled(tri_ring, 3, tok::void_());
    theme::blade(dl, ImVec2(b1.x - ring, b1.y - ring), ImVec2(b2.x + ring, b2.y + ring), tok::void_(), b2.y);
    const ImVec2 tri[3] = {ImVec2(tip_pt.x - pt_w, b2.y - 1.0f), ImVec2(tip_pt.x + pt_w, b2.y - 1.0f), tip_pt};
    dl->AddConvexPolyFilled(tri, 3, pc);
    theme::blade(dl, b1, b2, pc, b2.y);
    const float cap = theme::cap_height(tf.font, tf.px);
    theme::draw_text(dl, tf, ImVec2(b1.x + 10.0f * u, std::round(b2.y - (h - cap) * 0.5f)), tok::void_(), fitted, TextOpts{},
                     Affine::shear_about(b2.y), nullptr, true, false);
  }
}

// ---- Layout of all plates ----
inline void draw_plates(ImDrawList* dl, const theme::Fonts& f, assets::DiscAssetBank& bank, HudState& st,
                        const MuRedesignedUiSnapshot& snap, const std::string (&online)[4], const theme::SwissGrid& g,
                        const Presentation& pres, float lift_px) {
  const float u = g.u;
  int ports[4], n = 0;
  for (int i = 0; i < 4; ++i) if (snap.hud_players[i].present) ports[n++] = i;
  if (n == 0) return;
  const float bottom = std::round(g.pic_max.y - 40.0f * u - lift_px);
  if (n == 2 && pres.layout == Layout::Console) {
    // 1v1: two plates back to back at the bottom centre, inner edges 56u either side of centre.
    const PlateGeometry left{g.cx - 56.0f * u, bottom, -1, true, 1.0f};
    const PlateGeometry right{g.cx + 56.0f * u, bottom, +1, false, 1.0f};
    draw_plate(dl, f, bank, st.plate[ports[0]], snap, ports[0], left, online, pres, u);
    draw_plate(dl, f, bank, st.plate[ports[1]], snap, ports[1], right, online, pres, u);
    return;
  }
  // Columns in port order (empty ports leave empty columns), all left-aligned.
  const bool narrow = g.is_narrow;
  const float x0 = narrow ? 60.0f : 150.0f, pitch = narrow ? 345.0f : 440.0f;
  const float scale = (n <= 2) ? 1.0f : (narrow ? 0.72f : 0.8f);
  for (int k = 0; k < n; ++k) {
    const int port = ports[k];
    const PlateGeometry geo{g.ux(x0 + pitch * (float)port), bottom, +1, true, scale};
    draw_plate(dl, f, bank, st.plate[port], snap, port, geo, online, pres, u);
  }
}

// HUD fade: a plate drops to 35% while its own fighter is within its bounds (fast in and out).
inline void update_fade(HudState& st, const MuRedesignedUiSnapshot& snap, const theme::SwissGrid& g, float ws, float dt) {
  const bool pref = (snap.hud_pref_flags & MU_RUI_HUD_PREF_HUD_FADE) != 0;
  for (int i = 0; i < 4; ++i) {
    PlateState& ps = st.plate[i];
    const auto& hp = snap.hud_players[i];
    bool inside = false;
    if (pref && hp.present && hp.alive && std::isfinite(hp.tag_x) && std::isfinite(hp.tag_y)) {
      float nx, ny;
      map_screen_coord(hp.tag_x, hp.tag_y, ws, nx, ny);
      const ImVec2 p(g.pic_min.x + nx * g.W, g.pic_min.y + ny * g.H + 60.0f * g.u);   // the body under the head marker
      inside = p.x >= ps.bounds_min.x && p.x <= ps.bounds_max.x && p.y >= ps.bounds_min.y && p.y <= ps.bounds_max.y;
    }
    const float target = inside ? 0.35f : 1.0f;
    if (mo::off()) { ps.fade = target; continue; }
    const float rate = (1.0f - 0.35f) / mo::kFast;
    ps.fade = ps.fade < target ? std::min(target, ps.fade + rate * dt) : std::max(target, ps.fade - rate * dt);
  }
}

}  // namespace gx::redesigned::hud
