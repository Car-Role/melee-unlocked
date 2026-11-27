# Main Stage review, round 3

2026-11-26. Scope: P0 foundation and P1 match surfaces (HUD, banners, pause). Commits `e949b2bf..5b8b86a0`.

**Verdict.** Not closed. 97, no cap. Every round-2 MUST landed and holds when stepped frame by frame, with one exception: the lens keep-out was delivered as the fallback (draw order), and the new captures show what that costs. Four items stand between P1 and 100; they are listed in section 6.

## How this was checked

Stepped at 60 Hz from `captures/rui/p1_r3/rui/frames/` (crops enlarged with code, not the contact sheets): `burst_hud_stock` 01 to 21, `burst_hud_stock_columns`, `burst_hud_last_stock` 01 to 22, `burst_hud_eliminated`, `burst_hud_fade_in`, `burst_hud_fade_out`, `burst_hud_lens_plate`, `burst_hud_hit_large`, `burst_match_ready`, `burst_match_go`, `burst_banner_game`, `burst_banner_game_reduced`, `burst_banner_sudden`, `burst_pause_open_fod`, `burst_pause_close_fod`, `burst_pause_training_open`, `burst_pause_training_cursor`.

Measured with code: frame-0 strength of GO!, GAME!, TIME! and SUDDEN DEATH in Reduced and Off; the GAME! underline and chip; the Slippi widescreen ring against the lens; the pause right ends against the blade edge; Training name and value cap heights; the budget tables; the Vulkan comparison.

Not stepped: `burst_hud_stock_console`, `burst_hud_stock_off`, `burst_hud_stock_reduced`, `burst_hud_hit*` other than large, `burst_hud_timer_*`, `burst_pause_open` and `burst_pause_close` on the dark stage (the Fountain of Dreams pair was stepped instead), `burst_pause_open_off`, `burst_pause_open_reduced`. The 16:10 and 21:9 sets were not opened. Nothing below rests on them.

---

## 1. Scores

| Surface | Round 2 | Round 3 |
|---|---|---|
| P0 foundation | 92 | **98** |
| Match HUD | 86 | **96** |
| Banners | 90 | **100** |
| Pause | 82 | **97** |
| **Overall** (HUD 25, banners 5, pause 5, P0 at 10) | 87 | **97** |

**No hard cap applies.** One finding came close and needed a ruling: live Training play shows the game's own Training panel over the redesigned plates (`hud_training_live.png`). See ruling 4.

| Category (max) | P0 | HUD | Banners | Pause |
|---|---|---|---|---|
| 1 Legibility and hierarchy (20) | 20 | 19 | 20 | 20 |
| 2 System fidelity (15) | 15 | 15 | 15 | 14 |
| 3 Layout and composition (15) | 14 | 13 | 15 | 13 |
| 4 Motion and responsiveness (15) | 15 | 15 | 15 | 15 |
| 5 Melee identity (10) | 10 | 10 | 10 | 10 |
| 6 State coverage (10) | 10 | 10 | 10 | 10 |
| 7 Craft (10) | 10 | 9 | 10 | 10 |
| 8 Safety and budget (5) | 4 | 5 | 5 | 5 |
| Total | 98 | 96 | 100 | 97 |

One line of evidence per deduction:

- **P0.** Lay: the rule for a mark entering the HUD band was met by draw order only (H26). Budget: first-use glyph rasterising costs 3.2 ms on READY's first frame, 0.9 ms on GO!'s frame 0 and 0.6 to 0.9 ms on pause open (`p1_r3/index.md`; 3.65 ms at 1440p), against a 0.5 ms target.
- **HUD.** L, Lay, C: a bottom-edge lens sits under its own plate. A stock icon lands on the lens fighter's face and the digit covers the body (`burst_hud_fade_out` 12 to 30, P4 in four-player; `hud_lens_plate.png` in 4:3, 16:9 and Slippi widescreen, where Falco is behind P2's "0%"). In four-player the plates span the bottom edge, so every fall below the stage does this.
- **Banners.** None found.
- **Pause.** Lay: at 1440p the right ends sit 37, 39 and 41u inside the edge (`p1_r3_1440/rui/pause.png`), a 4u spread against a 2u limit; the 16:9, 4K, 16:10 and 21:9 sets predate the fix. F: CPU DAMAGE prints a bare number (ruling 3).

---

## 2. Round-2 items

| # | Status | Proof |
|---|---|---|
| F9 split-colour text under a moving plate | fixed | `burst_pause_training_cursor` 03, 04: "ITEM" is `void` inside the plate and `mist` outside it; no frame has invisible text |
| F10 layer order | fixed | `burst_pause_close` 08: the timer is over P2's chip |
| F11 slanted wipes | fixed | `burst_match_ready` 03 to 05 (band, hairlines and the "RE" cut all lean); `burst_match_go` 05, 07; `burst_banner_sudden` 04 |
| F12 signals at full strength in Reduced and Off | fixed | measured: GO! has the same 67k full-`signal` pixels on frames 02 to 06 in both modes; TIME! and SUDDEN DEATH are constant from frame 02; GAME! is whole on 02 |
| F13 HUD fade strip | fixed | `burst_hud_fade_in` 03 to 06 (P4 down within about 6 frames), `burst_hud_fade_out` 10 (back) |
| F14 TR kerning | fixed | `previews_r3/16_kerning_300u.png` |
| H16 stock loss | fixed | `burst_hud_stock` 02 to 21: the outermost icon splits in place, the other three do not move, halves gone by 21; same in `burst_hud_last_stock` and `burst_hud_stock_columns` |
| H17 chip over timer | fixed | as F10; `mx4_ys_0.png` |
| H18 last-stock cap | fixed | `burst_hud_eliminated_00`, `burst_hud_last_stock` 02 onward: rail and far band, reads as one comb on black |
| H19 lens in the HUD band | **fallback only; not accepted** | `hud_lens_plate.png`, `burst_hud_fade_out` 12 to 30. See H26 and ruling 1 |
| H20 Training plates | fixed | `hud_training_live.png`, `pause_training.png` (4:3 and 16:9): live digits, blue "CPU" segment |
| H21 slash | fixed | `burst_hud_stock` 02 to 13: stops at the group's far edge, shortens over 11 to 13 |
| H22 set score | drawn as two columns (override); real route carried | `hud_set_score.png` |
| H23 NANA outline | fixed | `hud_nana.png` |
| H24 LAST STOCK | fixed | `burst_hud_last_stock` 02 to 22: `paper`, outlined, above the stock row |
| H25 delta chip follows the punch | fixed | `burst_hud_hit_large` 02 |
| B10 GO! in Reduced | fixed | as F12; `burst_match_go_reduced`, `burst_match_go_off` |
| B11 READY wipe | fixed | as F11 |
| B12 winner mark | fixed | measured 16u underline and 44u chip at 16:9 and 4K, 12u and 34u at 4:3; "CP3", "P1", "BLUE" readable in `banner_game_gray.png`, `banner_game_cpu_ov_gray.png` |
| B13 COMPLETE, FAILURE real routes | carried | |
| P12 content outside the blade | fixed | `burst_pause_open_fod` 02 to 06, `burst_pause_close_fod` 01 to 07: words travel with the blade and are never on the bare picture, on the bright stage |
| P13 edge through plate digits | fixed | `pause_p1_104.png` (4:3, 1440p, Slippi 16:9), `pause_cpu.png`, `pause_teams.png` |
| P14 bottom brackets | fixed | `pause_cpu.png`, `pause_columns.png`, `pause_four.png`, `pause_teams.png` (raised); `pause_p1_104.png`, `pause_none.png` (low, nothing near) |
| P15 Training cursor | fixed | as F9 |
| P16 Training wording and legend | fixed | `p1_r3_training_ref/sheet_*.png` against `p1_r3_training_ref_rui/sheet_a.png`; `training-wording.md`. My memory of FIXED was wrong; the game prints Free |
| P17 host hint | fixed | `pause_training.png`: only the readout at top right |
| P18 glyph captions | fixed | `pause.png`: solid `void` START capsule on the Continue plate |
| P19 right ends | fixed at 1080p; **open at 1440p** | measured gaps to the edge: 41, 42, 41u (4:3, D3D12 and Vulkan), 155, 155, 155u (Slippi 16:9); 37, 39, 41u at 1440p; 145, 149, 155u in the stale 16:9 set |
| P20 Training values | fixed | value cap height 22u beside 32u names at 16:9 and 26u names at 4:3 |
| P21 blade slide-out | carried | |
| Ruling 4, Slippi widescreen | passed | `p1_r3_slippiws/rui/stage_fod_offscreen.png`: the lens disc edge sits 56.7 to 57.5 px from the ring centre at all 36 sampled angles, centre offset 0.1 px. On Brinstar the fighter fills the disc and the fit is not usable. Within 2u; the constant stays |

Nothing regressed. The matrix (`matrix_four_rui.png`) is as round 2. Vulkan against D3D12: 37 shots compared, worst changed fraction 0.8% on a burst sheet whose game picture differs.

---

## 3. Fix list

MUST blocks 100. POLISH blocks 100 too.

### 3.1 P0 foundation

| # | Fix | Evidence | Target | Where | |
|---|---|---|---|---|---|
| F15 | **First-use glyph rasterising inside the match.** | `index.md` max column: `burst_match_ready` 3.19 ms and 8651 vertices, `burst_match_go` 0.91 ms, `burst_pause_open` 0.58 to 0.89 ms, `burst_banner_time` 0.52 to 0.69 ms | Rasterise every match glyph while the stage loads. No frame from READY to results over 0.5 ms; the max column proves it at 1080p, 1440p and 4K. | font atlas warm-up at match load | POLISH |

### 3.2 Match HUD

| # | Fix | Evidence | Target | Where | |
|---|---|---|---|---|---|
| H26 | **Lens under its own plate.** | `burst_hud_fade_out` 12 to 30; `hud_lens_plate.png` at 4:3, 16:9, Slippi widescreen | Clamp the lens centre in the shim to two constant lines (no plate rects needed): ring outer edge never below y 800 along the whole bottom edge; ring outer edge never above y 110 while the centre is within 190u of the centre line. Draw order stays as the safety net. Captures: `hud_lens_plate` and the four-player walk-off at 4:3 and 16:9 with the whole ring and fighter clear of stocks and digits; one lens at top centre clear of the timer (still owed from round 2). | `ifmagnify.c` shim clamp; `hud.inl` ring follows the published centre | MUST |

Must not regress: everything in section 2 marked fixed.

### 3.3 Banners

No open items. B13 is carried.

### 3.4 Pause

| # | Fix | Evidence | Target | Where | |
|---|---|---|---|---|---|
| P22 | **Right ends at 1440p, and stale aspect sets.** | `p1_r3_1440/rui/pause.png`: 37, 39, 41u. `p1_r3_169`, `p1_r3_4k`, `p1_r3_1610`, `p1_r3_219` predate `5b8b86a0` | Recapture all five sets on one final build. Right ends of ROTATE, HOLD and the Quit START capsule within 2u of one line parallel to the edge at every resolution. If 1440p still shows 4u, the label width is being measured at a different pixel size from the one drawn. | `pause.inl` rows; harness | MUST |
| P23 | **CPU DAMAGE value has no sign.** | `pause_training.png`, `sheet_a.png` | Ruling 3: "0%" to "999%", sign at 0.6 of the value size. | shim value string or `pause.inl` | POLISH |

---

## 4. Rulings

1. **Lens fallback: not acceptable for the close.** Round 2 allowed the fallback only if the lens could not be moved safely. The reason given this round is that the clamp needs the overlay's plate rects inside the game. It does not: the HUD band is the same height in every layout, so one constant (ring never below y 800) does the job, and one more keeps it off the timer. The fallback keeps digits readable, which is why it stays as the safety net, but it hides the one thing the lens exists to show.
2. **Training values at 32u unscaled on 4:3: confirmed.** Measured 22u cap against 26u names. The value is bright `paper` beside a `mist` name and is the thing being changed; it should not shrink.
3. **CPU damage: with the percent sign.** The game prints the number alone, and ruling 1 of round 2 said to use the game's words. A unit is not a word. Everywhere else in this UI damage carries its sign, the plate next to the menu changes as the value changes, and a bare "0" under a bare "1" (NO. OF CPUS) says nothing about which is which. Sign at 0.6 of the value size, as on the plate.
4. **Training live panel: a listed gap, not a cap.** `hud_training_live.png` shows the game's "TRAINING MODE" mark and its Speed, Enemy, Damage, Consecutive Hits and Total Damage boxes over the redesigned plates. Read strictly that is vanilla and redesigned chrome in one frame. I am not applying the cap, for two reasons: 6.16 already leaves other modes' HUD extras vanilla, and the panel shows nothing the redesigned HUD also shows (the cap was written for two rings and two percents). It was my omission not to list it. It is now in 6.16 and is restyled in P3 with the host's Training hint. If a redesigned element ever duplicates one of those boxes, the cap applies.

---

## 5. Spec changes made in DIRECTION.md

All marked "round 3".

- **3.2** Prewarm: match glyphs are rasterised at stage load; no match frame over 0.5 ms.
- **6.10** Off-screen fighters: keep-out rewritten as two constant lines (bottom y 800, top y 110 near the centre) clamped in the shim; draw order kept as the safety net only.
- **6.11** Training values stay 32u on 4:3; CPU DAMAGE carries a percent sign; pointer to `training-wording.md` and the FREE camera value. Right ends within 2u at 1080p, 1440p and 4K.
- **6.16** Training live panel listed as a vanilla mode extra until P3, with the condition under which a listed extra does not trigger the mixed-chrome cap.

---

## 6. Is P1 closed at 100?

No. Four items, all small:

1. **H26** (MUST): clamp the lens out of the HUD band and off the timer; three captures.
2. **P22** (MUST): right ends within 2u at 1440p; recapture 16:9, 4K, 16:10, 21:9 and 1440p on one final build.
3. **P23** (POLISH): percent sign on CPU DAMAGE.
4. **F15** (POLISH): prewarm match glyphs; max column under 0.5 ms.

With those four delivered and nothing new found in the new strips, HUD, pause and P0 reach 100 and P1 closes. Banners are at 100 now.

Carried to later rounds, not blocking the close as long as they stay listed:

- H22 set score on a real route (ranked-set round).
- B13 COMPLETE and FAILURE on real routes (1-P round).
- P21 blade slide-out while the camera moves (needs stick state; P2).
- Stamina and Nana on real routes.
- Training live panel restyle (P3, ruling 4).
