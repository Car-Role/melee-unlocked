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
  bool lens_stand_in = false;   // the renderer skips the game's lens picture this frame (6.10, round 5)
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
  int split_count = 0;        // stocks before the loss (the lost icon is the outermost, index count - 1)
  float slash_age = 10.0f;    // port-colour slash across the plate
  bool last_stock_shown = false;
  float last_stock_age = 10.0f;
  float fade = 1.0f;          // HUD-fade opacity
  ImVec2 bounds_min{}, bounds_max{};   // last drawn screen bounds (HUD fade test, pause brackets)
  // The delta chip, laid out with the plate and drawn in its own pass above every plate (6.10
  // layer order, round 2).
  struct Chip {
    bool on = false;
    Affine m;
    ImVec2 c0, c1;
    float alpha = 0.0f, pu = 1.0f, ch = 0.0f;
    char text[12] = {0};
  } chip;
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
    // A CPU with no level (Training's) is named by its character: "CPU | CPU" says nothing.
    if (hp.cpu_level >= 1 && hp.cpu_level <= 9) std::snprintf(out, n, "LV %d", (int)hp.cpu_level);
    else if (hp.char_kind < 26) std::snprintf(out, n, "%s", theme::fighter_info(hp.char_kind).upper_name);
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

// A port's chip label: "P1" to "P4", "CPU", or "CP1" to "CP4" when two or more CPUs play.
inline void chip_label(char* out, size_t n, const MuRedesignedUiSnapshot& s, int port) {
  int cpus = 0;
  for (int i = 0; i < 4; ++i) if (s.hud_players[i].present && s.hud_players[i].is_cpu) ++cpus;
  const bool cpu = port >= 0 && port < 4 && s.hud_players[port].is_cpu;
  if (cpu && cpus >= 2) std::snprintf(out, n, "CP%d", port + 1);
  else std::snprintf(out, n, "%s", theme::port_label(port, cpu));
}

// The team colours' names (3.1: red, blue, green).
inline void team_name(char* out, size_t n, int team) {
  static const char* kNames[3] = {"RED", "BLUE", "GREEN"};
  std::snprintf(out, n, "%s", (team >= 0 && team < 3) ? kNames[team] : "TEAM");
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
    // The lost icon is the outermost one, so no other icon moves (round 2, H16).
    ps.split_count = ps.stocks;
    ps.split_age = 0.0f;
    ps.slash_age = 0.0f;
  }
  ps.stocks = hp.stocks;
  if (stock_match && hp.stocks == 1 && !ps.last_stock_shown) {
    ps.last_stock_shown = true;
    ps.last_stock_age = 0.0f;
  }
}

// ---- Stock icon (3.8): disc art at 34u on a hard void disc that shows 3u around the art, with a
// (3, 3) void hard shadow. One rule for every icon: the disc follows the art's own coverage (never
// more than the icon's half size) and the art is clipped to the disc's inner circle. Sampled
// sharp-bilinear: enlarged with nearest to the next whole multiple, then drawn down bilinear.
// The stand-in is the ringed disc of the style frames ----
inline void draw_stock_icon(ImDrawList* dl, assets::DiscAssetBank& bank, const MuRuiHudPlayer& hp, ImVec2 c,
                            float size, float u, float alpha) {
  const float k_u = size / (34.0f * u);           // the icon's own scale (stock scale, columns)
  const float ring = 3.0f * u * k_u;
  int k = 1;
  float cov = 0.0f;
  ImTextureData* tex = nullptr;
  if (hp.char_kind != 0xFF) {
    // The native size is 24 px; the enlargement is the whole multiple at or above the drawn size.
    k = std::clamp((int)std::ceil(size / 24.0f - 0.01f), 1, 8);
    tex = bank.stock_icon(hp.char_kind, hp.costume, k, &cov);
  }
  const float half = size * 0.5f;
  float art_r = half;
  if (tex && tex->Width > 0 && cov > 0.0f) art_r = std::min(half, cov * size / ((float)tex->Width / (float)k));
  const float disc = art_r + ring;
  // On whole screen pixels (6.10, round 5): the discs are masks drawn texel for pixel, and the art
  // samples the same texels in every icon of a row. The stock row passes centres already on them.
  c = theme::snap_px(c);
  theme::disc(dl, theme::snap_px(ImVec2(c.x + ring, c.y + ring)), disc, tok::void_(tok::kHardShadow * alpha));
  theme::disc(dl, c, disc, tok::void_(alpha));
  if (tex && tex->Width > 0) {
    // The square inscribing the disc's inner circle, with its UVs cut to match: a full rounding of
    // that square is the circle the art is clipped to.
    const float f = art_r / size;
    dl->AddImageRounded(tex->GetTexRef(), ImVec2(c.x - art_r, c.y - art_r), ImVec2(c.x + art_r, c.y + art_r),
                        ImVec2(0.5f - f, 0.5f - f), ImVec2(0.5f + f, 0.5f + f),
                        IM_COL32(255, 255, 255, (int)(255.0f * alpha)), art_r, ImDrawFlags_RoundCornersAll);
  } else {
    theme::disc(dl, c, half, tok::paper(alpha));
    theme::disc(dl, c, half - 7.0f * u * k_u, tok::ink600(alpha));
  }
}

// Half of a stock icon cut along the slant, for the split on a stock loss.
inline void draw_stock_half(ImDrawList* dl, assets::DiscAssetBank& bank, const MuRuiHudPlayer& hp, ImVec2 c, float size,
                            float u, float alpha, bool upper, ImVec2 off) {
  // The icon's own disc and art, cut along the slant line through its centre: the void disc half,
  // then the art half mapped from the same icon square (no stand-in white blob).
  const float ring = 3.0f * u * (size / (34.0f * u));
  int k = 1;
  float cov = 0.0f;
  ImTextureData* tex = nullptr;
  if (hp.char_kind != 0xFF) {
    k = std::clamp((int)std::ceil(size / 24.0f - 0.01f), 1, 8);
    tex = bank.stock_icon(hp.char_kind, hp.costume, k, &cov);
  }
  const float half = size * 0.5f;
  float art_r = half;
  if (tex && tex->Width > 0 && cov > 0.0f) art_r = std::min(half, cov * size / ((float)tex->Width / (float)k));
  const int n = 32;   // as round as the mask discs beside it (review round 5, section 7)
  const float base = std::atan2(1.0f, theme::kTanSlant);   // direction of the slant line (leaning right)
  auto half_disc = [&](float r, ImVec2* pts) {
    for (int i = 0; i <= n; ++i) {
      const float a = base + (upper ? 0.0f : 3.14159265f) + 3.14159265f * (float)i / (float)n;
      pts[i] = ImVec2(c.x + off.x + std::cos(a) * r, c.y + off.y - std::sin(a) * r);
    }
    pts[n + 1] = ImVec2(c.x + off.x, c.y + off.y);
  };
  ImVec2 pts[n + 2];
  // A textured fan over the half: UVs from each point's place in the (un-offset) square of `span`.
  auto fan = [&](ImTextureRef t, float span, ImU32 col) {
    dl->PushTexture(t);
    dl->PrimReserve(n * 3, n + 2);
    const ImDrawIdx first = (ImDrawIdx)dl->_VtxCurrentIdx;
    for (int i = 0; i < n + 2; ++i) {
      const ImVec2 q(pts[i].x - off.x, pts[i].y - off.y);
      dl->PrimWriteVtx(pts[i], ImVec2(0.5f + (q.x - c.x) / span, 0.5f + (q.y - c.y) / span), col);
    }
    for (int i = 0; i < n; ++i) {
      dl->PrimWriteIdx((ImDrawIdx)(first + n + 1));
      dl->PrimWriteIdx((ImDrawIdx)(first + i));
      dl->PrimWriteIdx((ImDrawIdx)(first + i + 1));
    }
    dl->PopTexture();
  };
  // The void half is cut from the same disc mask the whole icon was drawn with (round 5, H30): on the
  // split's first frame the halves are the icon, rim for rim, and the two cut edges meet without a seam.
  c = theme::snap_px(c);
  const float fb = theme::ink_detail::ui_fb_scale();
  int side = 0;
  if (ImTextureData* m = theme::ink_detail::ring_tiles().get(0.0f, (art_r + ring) * fb, 0, 0, &side)) {
    half_disc(art_r + ring + 1.5f / fb, pts);   // past the mask's antialiased rim
    fan(m->GetTexRef(), (float)side / fb, tok::void_(alpha));
  } else {
    half_disc(art_r + ring, pts);
    dl->AddConvexPolyFilled(pts, n + 2, tok::void_(alpha));
  }
  half_disc(art_r, pts);
  if (!tex || tex->Width <= 0) {
    dl->AddConvexPolyFilled(pts, n + 2, tok::paper(alpha));
    return;
  }
  fan(tex->GetTexRef(), size, IM_COL32(255, 255, 255, (int)(255.0f * alpha)));
}

// The digits of a plate, laid out from the anchor: `dir` -1 grows left (right-aligned), +1 right.
struct DigitLayout {
  float width = 0.0f;
  float x0 = 0.0f;            // left of the digit group (layout)
  float pct_x = 0.0f;         // left of the percent sign
  Type digits, pct;
  char text[8] = {0};
  const char* suffix = "%";   // "HP" in stamina
};

inline DigitLayout layout_digits(const theme::Fonts& f, float pu, int value, float anchor_x, int dir,
                                 const char* suffix = "%") {
  DigitLayout d;
  d.suffix = suffix;
  d.digits = theme::role(f, Role::Damage, pu, 140.0f);
  d.pct = theme::role(f, Role::Damage, pu, 66.0f);
  std::snprintf(d.text, sizeof d.text, "%d", std::clamp(value, 0, 999));
  TextOpts o;
  o.tabular = true;
  const float dw = theme::text_width(d.digits.font, d.digits.px, d.text, o);
  const float pw = theme::text_width(d.pct.font, d.pct.px, d.suffix, TextOpts{});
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
  // A CPU keeps its port (or team) colour in a match; the label "CPU" carries the fact (3.1).
  const ImU32 pc = theme::port_bright(port, team, false);
  const float pu = u * G.scale;
  const float ss = (snap.hud_stock_scale > 0.05f) ? std::clamp(snap.hud_stock_scale, 0.5f, 1.8f) : 1.0f;
  const float ds = (snap.hud_damage_scale > 0.05f) ? std::clamp(snap.hud_damage_scale, 0.5f, 1.6f) : 1.0f;
  const bool stock_match = snap.match_is_stock != 0;
  // Out of stocks: the fighter may still exist (asleep) after the last fall.
  const bool eliminated = stock_match && hp.stocks == 0 && (!hp.alive || hp.is_ko_respawning);
  const bool hide_pct = (snap.hud_pref_flags & MU_RUI_HUD_PREF_HIDE_PERCENTS) != 0;
  float alpha = (eliminated ? 0.28f : 1.0f) * ps.fade;

  ps.chip.on = false;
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
  // The whole tag (both segments and the last-stock cap) carries a 3u hard void outline (6.10).
  const float ring = 3.0f * pu;
  theme::rect_m(dl, M, ImVec2(tag_x0 - ring, tag_top - ring), ImVec2(tag_x0 + tag_w + ring, G.bottom + ring), tok::void_(alpha));
  theme::rect_m(dl, M, ImVec2(port_x, tag_top), ImVec2(port_x + port_w, G.bottom), theme::with_alpha(pc, alpha));
  theme::rect_m(dl, M, ImVec2(name_x, tag_top), ImVec2(name_x + name_w, G.bottom), tok::ink900(0.94f * alpha));
  theme::rect_m(dl, M, ImVec2(name_x, G.bottom - 3.0f * pu), ImVec2(name_x + name_w, G.bottom), theme::with_alpha(pc, alpha));
  if (last_stock) {
    // Last-stock cap (round 2, H18): a 44u port-colour comb. 5u void stripes on an 11u pitch hang
    // from the tag's 3u port-colour bottom edge, which runs on under the cap as a rail, and a solid
    // 8u band closes it at the far end (away from the name), so it reads as one piece on any stage.
    theme::rect_m(dl, M, ImVec2(hatch_x, tag_top), ImVec2(hatch_x + hatch_w, G.bottom), theme::with_alpha(pc, alpha));
    const bool far_right = G.port_first;
    const float band = 8.0f * pu, stripe = 5.0f * pu, pitch = 11.0f * pu, rail = 3.0f * pu;
    for (int i = 0; i < 4; ++i) {
      // Stripe i ends one band (plus i pitches) in from the far end.
      const float d1 = band + (float)i * pitch, d0 = d1 + stripe;
      if (d0 > hatch_w) break;
      const float a = far_right ? hatch_x + hatch_w - d0 : hatch_x + d1;
      theme::rect_m(dl, M, ImVec2(a, tag_top), ImVec2(a + stripe, G.bottom - rail), tok::void_(alpha));
    }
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
    const bool outer_left = G.dir < 0;
    const float bx = outer_left ? tag_x0 - gap - block : tag_x0 + tag_w + gap;
    const theme::Ink ink = theme::ink_over_game(3.0f * pu, 3.0f * pu);
    // The label carries a 2u void outline, as the pause readout does (round 2, H23).
    theme::Ink link = theme::ink_over_game(std::max(1.0f, 2.0f * pu), 0.0f);
    link.shadow_col = 0;
    theme::draw_text(dl, lt, ImVec2(bx, std::round(G.bottom - 4.0f * pu)), tok::paper(alpha), "NANA", TextOpts{}, M, &link,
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
    // Stamina shows the remaining HP out of the published starting HP, with the ramp inverted.
    const bool stamina = snap.match_is_stamina != 0;
    const auto& ext = snap.hud_ext[port];
    const float hp_max = (snap.snapshot_version >= 4 && ext.hp_max > 0) ? (float)ext.hp_max : 150.0f;
    const float hp_now = (snap.snapshot_version >= 4 && ext.hp >= 0) ? (float)ext.hp : (float)hp.damage;
    const int shown = respawning ? 0 : stamina ? (int)hp_now : std::max(0, (int)hp.damage);
    DigitLayout d = layout_digits(f, pu * ds, shown, x_in, G.dir, stamina ? "HP" : "%");
    // Every digit's ink is queued from the first frame, so a value never shows without its shadow.
    theme::ink_prewarm(d.digits.font, d.digits.px, "0123456789", 6.0f * pu * ds);
    dig_x0 = d.x0;
    dig_x1 = d.x0 + d.width;
    float dalpha = alpha * (respawning ? 0.28f : 1.0f);
    ImU32 fill = stamina ? theme::stamina_color(hp_now, hp_max, dalpha)
                                       : theme::damage_color((float)shown, dalpha);
    Affine G2 = M;
    float punch_k = 1.0f;
    if (!respawning) {
      const float age = ps.hit_age;
      if (!mo::off() && age < mo::kMicro) fill = tok::paper(dalpha);          // 80 ms flash, digits only
      if (mo::full()) {
        // Punch: 1.16 to 1 over 140 ms on snap, anchored at the baseline on the inner edge.
        const float k = 1.0f + 0.16f * (1.0f - mo::snap(mo::clamp01(age / 0.140f)));
        punch_k = k;
        const float sh = shake_offset(age) * ps.hit_mag * pu;
        const ImVec2 pivot(x_in, base_y);
        G2 = M.after(Affine::translate(sh, 0.0f)).after(Affine::scale_about(pivot, k, k));
      }
      if (hp.hitstun) G2 = G2.after(Affine::translate(0.0f, 1.0f * pu));
    }
    theme::Ink ink = theme::ink_over_game(6.0f * pu * ds, 6.0f * pu * ds);
    // The respawn ghost keeps a clean edge: fill at 28%, outline at 60% (H13).
    if (respawning) ink.alpha = 0.60f * alpha;
    TextOpts dop;
    dop.tabular = true;
    theme::draw_text(dl, d.digits, ImVec2(d.x0, base_y), fill, d.text, dop, G2, &ink, true, false);
    theme::draw_text(dl, d.pct, ImVec2(d.pct_x, base_y), fill, d.suffix, TextOpts{}, G2, &ink, true, false);

    // Delta chip in the notch above the percent sign (6.10): its left edge on the percent sign's
    // left edge, its bottom 8u above the sign's top, growing away from the digits. Plate space, so
    // it shears with the plate. Its corner follows the punch of the digit group (round 2, H25), so
    // the 8u gap never closes; it never takes the shake. Drawn by draw_delta_chips, above plates.
    ps.chip.on = false;
    if (pres.delta_chip && ps.chip_total > 0 && ps.chip_quiet < 0.70f + 0.16f && !respawning) {
      float ca = 1.0f, cy_off = 0.0f, cs = 1.0f;
      if (mo::off()) {
        ca = ps.chip_quiet < 0.70f ? 1.0f : 0.0f;
      } else if (mo::reduced()) {
        // A value is never shown faded in: it is there on its first frame and fades out.
        ca = 1.0f - mo::clamp01((ps.chip_quiet - 0.70f) / mo::kReducedFade);
      } else {
        // Punch on scale from 0.6, at full opacity from frame 0 (H15).
        const float in = mo::clamp01(ps.chip_age / 0.100f);
        cs = 0.6f + 0.4f * mo::punch(in);
        if (ps.chip_quiet > 0.70f) {
          const float out = mo::clamp01((ps.chip_quiet - 0.70f) / 0.160f);
          ca = 1.0f - out;
          cy_off = -mo::exit(out) * 10.0f * pu;
        }
      }
      if (ca > 0.0f) {
        char cb[12];
        std::snprintf(cb, sizeof cb, "+%d", std::min(ps.chip_total, 999));
        Type ct = theme::role(f, Role::Damage, pu, 30.0f);
        ct.tracking = 0.02f * ct.em;
        const float tw = theme::text_width(ct.font, ct.px, cb, TextOpts{});
        const float cw = tw + 20.0f * pu, ch = 38.0f * pu;
        // The percent sign's ink box.
        const ImFontGlyph* pg = theme::find_glyph(d.pct.font, theme::baked(d.pct.font, d.pct.px), d.pct.px, (unsigned char)d.suffix[0]);
        const float pct_left = d.pct_x + (pg ? pg->X0 : 0.0f);
        const float pct_top = base_y - theme::ascent(d.pct.font, d.pct.px) + (pg ? pg->Y0 : 0.0f);
        // The corner on the scaled digit group: the punch scales about the baseline on the anchor.
        const float ax = x_in + (pct_left - x_in) * punch_k;
        const float ay = base_y + (pct_top - 8.0f * pu - base_y) * punch_k + cy_off;
        const ImVec2 c0(ax, ay - ch), c1(ax + cw, ay);
        // Grows from its bottom-left corner (the corner nearest the digits).
        ps.chip.on = true;
        ps.chip.m = M.after(Affine::scale_about(ImVec2(c0.x, c1.y), cs, cs));
        ps.chip.c0 = c0;
        ps.chip.c1 = c1;
        ps.chip.alpha = ca * alpha;
        ps.chip.pu = pu;
        ps.chip.ch = ch;
        std::snprintf(ps.chip.text, sizeof ps.chip.text, "%s", cb);
      }
    }

    // The port-colour slash that crosses the digit group once on a stock loss (200 ms, round 2
    // H21): from the plate's anchor edge to the group's far edge and no further, with a 3u void
    // outline; over its last four frames it shortens to nothing from the bottom instead of fading.
    if (ps.slash_age < 0.200f && mo::full()) {
      const float t = mo::swift(ps.slash_age / 0.200f);
      const float w = 14.0f * pu;
      const float from = x_in, to = G.dir < 0 ? dig_x0 + w * 0.5f : dig_x1 - w * 0.5f;
      const float cx = from + (to - from) * t;
      const float y_top = digits_top, y_bot = base_y + 6.0f * pu;
      const float keep = mo::clamp01((0.200f - ps.slash_age) / (4.0f / 60.0f));
      const float yb = y_top + (y_bot - y_top) * keep;
      if (yb > y_top + 0.5f)
        theme::blade_outlined(dl, ImVec2(cx - w * 0.5f, y_top), ImVec2(cx + w * 0.5f, yb), theme::with_alpha(pc, alpha), 3.0f * pu,
                              base_y, M);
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
    // On screen: the first icon on a whole pixel and the step rounded once, so every icon of the row is
    // the same picture with equal gaps, and a lost icon splits from exactly where it stood (round 5).
    const ImVec2 first_px = theme::snap_px(M(icon_center(0.0f))), next = M(icon_center(1.0f)), first = M(icon_center(0.0f));
    const ImVec2 step_px = theme::snap_px(ImVec2(next.x - first.x, next.y - first.y));
    auto icon_at = [&](int i) { return ImVec2(first_px.x + (float)i * step_px.x, first_px.y + (float)i * step_px.y); };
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
      draw_stock_icon(dl, bank, hp, icon_at(0), icon, pu * ss, alpha);
      const theme::Ink ink = theme::ink_over_game(3.0f * pu, 3.0f * pu);
      theme::draw_text(dl, ct, ImVec2(cx, std::round(row_cy + cap * 0.5f)), tok::paper(alpha), cb, co, M, &ink, true, false);
    } else {
      for (int i = 0; i < n; ++i) draw_stock_icon(dl, bank, hp, icon_at(i), icon, pu * ss, alpha);
      // The lost icon is the outermost one (round 2, H16): it splits along the slant where it stood,
      // its halves drift 14u apart and fade over 320 ms, and no other icon moves.
      if (ps.split_age < 0.320f && ps.split_count > hp.stocks && ps.split_count <= 5 && !mo::off()) {
        const ImVec2 c = icon_at(ps.split_count - 1);
        if (mo::full()) {
          const float t = mo::swift(ps.split_age / 0.320f);
          const float a = (1.0f - ps.split_age / 0.320f) * alpha;
          const float d = 7.0f * pu * t;
          // Halves move apart along the normal of the slant line.
          const ImVec2 nrm(0.98481f, 0.17365f);
          draw_stock_half(dl, bank, hp, c, icon, pu * ss, a, true, ImVec2(-nrm.x * d, -nrm.y * d));
          draw_stock_half(dl, bank, hp, c, icon, pu * ss, a, false, ImVec2(nrm.x * d, nrm.y * d));
        } else if (ps.split_age < mo::kReducedFade) {
          draw_stock_icon(dl, bank, hp, c, icon, pu * ss, alpha * (1.0f - ps.split_age / mo::kReducedFade));
        }
      }
    }
  }

  // "LAST STOCK", once, above the plate for 600 ms (round 2, H24): paper with the 3u outline
  // (danger would read as P1's colour), its bottom 8u above the stock row. A signal: at full
  // strength on its first frame; only the exit fades.
  if (last_stock && ps.last_stock_age < 0.600f) {
    Type lt = theme::role(f, Role::LabelL, pu);
    const float a = mo::off() ? 1.0f : mo::clamp01((0.600f - ps.last_stock_age) / 0.080f);
    theme::Ink ink = theme::ink_over_game(3.0f * pu, 0.0f);
    ink.shadow_col = 0;
    const float lw = theme::text_width(lt.font, lt.px, "LAST STOCK", TextOpts{});
    const float ly = std::round(row_cy - 20.0f * pu * ss - 8.0f * pu);
    const float lx = G.dir < 0 ? x_in - pad - lw : x_in + pad;
    theme::draw_text(dl, lt, ImVec2(lx, ly), tok::paper(a * alpha), "LAST STOCK", TextOpts{}, M, &ink, true, false);
  }

  // Screen bounds of the plate (for HUD fade), sheared top included.
  const float top = row_cy - 20.0f * pu * ss;
  const float x_lo = std::min({tag_x0, dig_x0, G.dir < 0 ? x_in - 220.0f * pu : x_in});
  const float x_hi = std::max({tag_x0 + tag_w, dig_x1, G.dir < 0 ? x_in : x_in + 220.0f * pu});
  ps.bounds_min = ImVec2(x_lo, top);
  ps.bounds_max = ImVec2(x_hi + (G.bottom - top) * theme::kTanSlant, G.bottom);
}

// ---- Delta chips: their own pass, above every plate (6.10 layer order) ----
inline void draw_delta_chips(ImDrawList* dl, const theme::Fonts& f, const HudState& st) {
  for (int i = 0; i < 4; ++i) {
    const PlateState::Chip& c = st.plate[i].chip;
    if (!c.on || c.alpha <= 0.0f) continue;
    const float pu = c.pu, ring = 3.0f * pu;
    theme::rect_m(dl, c.m, ImVec2(c.c0.x + ring, c.c0.y + ring), ImVec2(c.c1.x + 2.0f * ring, c.c1.y + 2.0f * ring),
                  tok::void_(tok::kHardShadow * c.alpha));
    theme::rect_m(dl, c.m, ImVec2(c.c0.x - ring, c.c0.y - ring), ImVec2(c.c1.x + ring, c.c1.y + ring), tok::void_(c.alpha));
    theme::rect_m(dl, c.m, c.c0, c.c1, tok::paper(c.alpha));
    Type ct = theme::role(f, Role::Damage, pu, 30.0f);
    ct.tracking = 0.02f * ct.em;
    const float cap = theme::cap_height(ct.font, ct.px);
    theme::draw_text(dl, ct, ImVec2(c.c0.x + 10.0f * pu, std::round(c.c1.y - (c.ch - cap) * 0.5f)), tok::void_(c.alpha), c.text,
                     TextOpts{}, c.m, nullptr, true, false);
  }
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
// The lens ring's two masks (6.10): 3u void, 6u port colour, 3u void around a lens picture of radius
// `r`, the colour ring just outside the picture's rim.
struct LensRing { float void_in, void_out, band_in, band_out; };
inline LensRing lens_ring(float r, float u) { return {r - 3.0f * u, r + 9.0f * u, r, r + 6.0f * u}; }
// Builds one quarter-pixel phase of the lens ring's masks for this picture (the match prewarm makes all
// sixteen on menu frames; a lens moves, so any phase can be drawn in the match).
inline void warm_lens_ring(const theme::SwissGrid& g, int phase) {
  const LensRing L = lens_ring(MU_RUI_LENS_RADIUS_480 * g.H / 480.0f, g.u);
  theme::ring_warm(L.void_in, L.void_out, phase);
  theme::ring_warm(L.band_in, L.band_out, phase);
}

// Two passes for the 6.10 layer order (round 2): `lenses` draws the off-screen lens rings and their
// docked chips (the bottom layer), otherwise the over-fighter chips (above the lenses, under the
// timer and the plates).
inline void draw_fighter_tags(ImDrawList* dl, const theme::Fonts& f, const MuRedesignedUiSnapshot& snap,
                              const std::string (&online)[4], const theme::SwissGrid& g, float ws, bool lenses = false,
                              assets::DiscAssetBank* bank = nullptr, bool stand_in = false) {
  const float u = g.u;
  const bool nick = (snap.hud_pref_flags & MU_RUI_HUD_PREF_PLAYER_NICKNAMES) != 0;
  int cpus = 0;
  for (int i = 0; i < 4; ++i) if (snap.hud_players[i].present && snap.hud_players[i].is_cpu) ++cpus;
  for (int i = 0; i < 4; ++i) {
    const auto& hp = snap.hud_players[i];
    if (!hp.present || !hp.alive || hp.is_ko_respawning) continue;
    const int team = team_of(snap, hp);
    const ImU32 pc = theme::port_bright(i, team, false);   // a CPU keeps its port colour (3.1)
    // The port label: "CPU", or "CP1" to "CP4" when two or more CPUs play.
    char plabel[8];
    if (hp.is_cpu && cpus >= 2) std::snprintf(plabel, sizeof plabel, "CP%d", i + 1);
    else std::snprintf(plabel, sizeof plabel, "%s", theme::port_label(i, hp.is_cpu != 0));
    char label[40];
    if (nick && hp.name[0] && !hp.is_cpu) upper_ascii(label, sizeof label, hp.name);
    else if (nick && !online[i].empty() && !hp.is_cpu) upper_ascii(label, sizeof label, online[i].c_str());
    else std::snprintf(label, sizeof label, "%s", plabel);

    Type t = theme::role(f, Role::Title, u, 22.0f);
    t.font = theme::pick_font(f.bc800);
    t.tracking = 0.02f * t.em;
    const float ring = 3.0f * u;
    // One mark per off-screen fighter (H4): the game draws only its lens picture, and the ring and
    // the docked port chip are ours.
    const MuRuiHudPlayerExt* ext = snap.snapshot_version >= 4 ? &snap.hud_ext[i] : nullptr;
    const bool has_lens = ext && ext->lens_r > 0.0f && std::isfinite(ext->lens_x) && std::isfinite(ext->lens_y);
    if (has_lens != lenses) continue;
    if (has_lens) {
      float nx = 0.5f, ny = 0.5f;
      map_screen_coord(ext->lens_x, ext->lens_y, ws, nx, ny);
      const ImVec2 c(g.pic_min.x + nx * g.W, g.pic_min.y + ny * g.H);
      const float r = ext->lens_r * g.H / 480.0f;
      const float band = 6.0f * u, edge = 3.0f * u;
      // The renderer cannot draw the game's lens picture this frame (its pipeline is still being built
      // on a cold shader cache): an ink-900 disc and the fighter's stock icon at 68u, never the bare
      // stage (6.10, round 5).
      if (stand_in) {
        theme::disc(dl, theme::snap_px(c), r, tok::ink900());   // its rim is under the ring's void band
        if (bank) draw_stock_icon(dl, *bank, hp, c, 68.0f * u, u, 1.0f);
      }
      // 3u void, 6u port colour, 3u void: the colour ring sits just outside the picture's rim. One
      // textured quad per band (review round 4, H28).
      const LensRing L = lens_ring(r, u);
      theme::ring(dl, c, L.void_in, L.void_out, tok::void_());
      theme::ring(dl, c, L.band_in, L.band_out, pc);
      // The port chip docks on the ring, overlapping it by 4u, on the side away from the HUD
      // (round 2): above it for a lens on the bottom edge or low in the frame, where the chip would
      // otherwise reach into the HUD band (below y 800); under it everywhere else, which keeps it
      // off the timer for a lens at the top.
      Type ct = theme::role(f, Role::Title, u, 20.0f);
      ct.font = theme::pick_font(f.bc800);
      ct.tracking = 0.04f * ct.em;
      const float tw = theme::text_width(ct.font, ct.px, plabel, TextOpts{});
      const float cw = tw + 20.0f * u, chh = 26.0f * u;
      const float outer = r + band + edge;
      const bool above = ext->lens_edge == MU_RUI_EDGE_BOTTOM || c.y + outer - 4.0f * u + chh > g.uy(800.0f);
      const float top = above ? c.y - outer + 4.0f * u - chh : c.y + outer - 4.0f * u;
      const ImVec2 b0(std::round(c.x - cw * 0.5f), std::round(top)), b1(b0.x + cw, b0.y + chh);
      theme::blade_outlined(dl, b0, b1, pc, ring);
      const float cap = theme::cap_height(ct.font, ct.px);
      theme::draw_text(dl, ct, ImVec2(b0.x + 10.0f * u, std::round(b1.y - (chh - cap) * 0.5f)), tok::void_(), plabel,
                       TextOpts{}, Affine::shear_about(b1.y), nullptr, true, false);
      continue;
    }
    if (hp.offscreen_edge != MU_RUI_EDGE_NONE) {
      // A 34u port-colour chevron on that edge with the port label inside.
      float nx = 0.5f, ny = 0.5f;
      if (std::isfinite(hp.offscreen_x) && std::isfinite(hp.offscreen_y)) map_screen_coord(hp.offscreen_x, hp.offscreen_y, ws, nx, ny);
      const float h = 34.0f * u;
      Type lt = theme::role(f, Role::Title, u, 18.0f);
      lt.font = theme::pick_font(f.bc800);
      lt.px = theme::font_px(lt.font, lt.em);
      const char* pl = plabel;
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
    // 1v1: two plates back to back at the bottom centre, inner edges 56u either side of centre. The
    // port segments sit at the inner edges (P1 reads NAME | P1, P2 reads P2 | NAME), so the two
    // chips face each other and never move when a name changes length.
    const PlateGeometry left{g.cx - 56.0f * u, bottom, -1, false, 1.0f};
    const PlateGeometry right{g.cx + 56.0f * u, bottom, +1, true, 1.0f};
    draw_plate(dl, f, bank, st.plate[ports[0]], snap, ports[0], left, online, pres, u);
    draw_plate(dl, f, bank, st.plate[ports[1]], snap, ports[1], right, online, pres, u);
    // Set score (6.10, round 2): 14u diamonds in two columns either side of the centre line, each
    // with ceil(best_of / 2) slots filled bottom-up in that side's port colour as games are won,
    // hollow (2u paper 40% outline) until then.
    if (snap.snapshot_version >= 4 && snap.set_best_of > 0) {
      const int slots = std::clamp(((int)snap.set_best_of + 1) / 2, 1, 5);
      const float d = 14.0f * u, pitch = 22.0f * u;
      const float y_bot = bottom - 17.0f * u;   // the tag row's middle
      for (int side = 0; side < 2; ++side) {
        const int port = ports[side];
        const int won = std::min((int)snap.hud_ext[port].set_games_won, slots);
        const float dx = (side == 0 ? -1.0f : 1.0f) * 16.0f * u;
        for (int k = 0; k < slots; ++k) {
          const float y = y_bot - pitch * (float)k;
          const ImVec2 c(g.cx + dx + (bottom - y) * theme::kTanSlant, y);
          theme::diamond(dl, c, d + 6.0f * u, tok::void_());
          if (k < won) theme::diamond(dl, c, d, theme::port_bright(port, team_of(snap, snap.hud_players[port]), false));
          else theme::diamond_outline(dl, c, d - 2.0f * u, tok::paper(0.4f), std::max(1.0f, 2.0f * u));
        }
      }
    }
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
