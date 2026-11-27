# Main Stage review, round 2

2026-11-26. Scope: P0 foundation and P1 match surfaces (HUD, banners, pause). Commits `14853ad8..ad3f1561`.

Evidence read at full size: `captures/rui/p1_r2` (stills, the six-stage matrix, and the 60 Hz frames in `rui/frames/` stepped one by one for hit, stock loss, last stock, elimination, timer tick, READY, GO!, GAME!, pause open and close, Training cursor), `p1_r2_169`, `p1_r2_219`, `p1_r2_vk/compare_d3d12/compare.json`, `previews_r2/16_kerning_300u.png`, and `match.inl`, `hud.inl`, `pause.inl` where a capture needed explaining. Not read by me this round: `p1_r2_4k`, `p1_r2_1610`, `p1_r2_1440`, `p1_r2_vk4k`, the grayscale contact sheet. Nothing below rests on them.

**Verdict.** A large step. The vanilla magnifier is gone and the cap with it. Every round-1 code MUST landed, the harness now shows motion at 60 Hz, and the matrix proves the digits on all six stages. It is not at 100. The 60 Hz frames that I asked for are exactly what exposed the remaining faults: the stock-loss animation draws a live icon on top of the dying one, the pause words sit outside the blade while it slides, the Training cursor makes the next row's name invisible for three frames, an over-fighter chip covers the timer, and GO! in Reduced motion starts at about a quarter strength.

---

## 1. Scores

| Surface | Round 1 | Round 2 |
|---|---|---|
| P0 foundation | 84 | **92** |
| Match HUD | 78 | **86** |
| Banners | 74 | **90** |
| Pause | 70 | **82** |
| **Overall** (HUD 25, banners 5, pause 5, P0 at 10) | 78, capped 70 | **87** |

**No hard cap applies.** The "vanilla and redesigned chrome in one frame" cap is released: `stage_fod_offscreen.png`, `stage_brinstar_offscreen.png` and `hud_offscreen_human.png` show one mark per fighter. Two things come close to a cap and are listed as the first MUSTs so they do not become one: GO! at partial strength on frame 0 in Reduced (the "delays a value" class, B10), and the host's practice hint drawn over the pause readout in Training (P17).

| Category (max) | P0 | HUD | Banners | Pause |
|---|---|---|---|---|
| 1 Legibility and hierarchy (20) | 19 | 17 | 19 | 16 |
| 2 System fidelity (15) | 13 | 13 | 13 | 14 |
| 3 Layout and composition (15) | 14 | 13 | 14 | 11 |
| 4 Motion and responsiveness (15) | 13 | 12 | 13 | 11 |
| 5 Melee identity (10) | 10 | 10 | 9 | 9 |
| 6 State coverage (10) | 9 | 8 | 8 | 8 |
| 7 Craft (10) | 9 | 8 | 9 | 8 |
| 8 Safety and budget (5) | 5 | 5 | 5 | 5 |
| Total | 92 | 86 | 90 | 82 |

One line of evidence per deduction:

- **P0.** L: nothing says which layer wins when two over-game marks meet (chip over timer). S: wipes cut on a vertical edge, against principle 6. Lay: no rule for marks entering the HUD band. M: a cursor plate crossing a row has no text rule; Reduced fades in a signal. St: HUD fade has no capture; seven HUD states come from a display override. C: "TRAINING" has a loose T-R pair.
- **HUD.** L: P3's chip covers the timer digits (`mx4_ys_0.png`, `burst_pause_close` frames 05 to 11). S: Training CPU plate is gray and both Training percents are ghosted (`pause_training.png`). Lay: the lens sits on P2's stock icons (`hud_offscreen_human.png`). M: stock loss draws the next icon over the splitting one for about 15 frames (`burst_hud_stock` 04 to 18); the slash stops in mid-air and pops. St: HUD fade not captured; set score reads as a column of dots, not a score. C: the last-stock cap is four loose bars on a dark stage (`burst_hud_eliminated_00`); "NANA" has no outline.
- **Banners.** L: the GAME! underline is 10 px under a 320u word and merges with Final Destination's orange line (`banner_game.png`). S and M: READY's band enters and leaves on a vertical cut (`burst_match_go` 04 to 07). St: the winner cannot be told in grayscale (two port colours of similar value); COMPLETE and FAILURE are forced renders. C: none found.
- **Pause.** L: glyph captions are about 8 px tall at 1080p; the blade's coloured edge runs through plate digits (`pause_cpu.png` "34%", `p1_r2_169/pause_p1_104.png`). Lay: the bottom-left bracket runs through P1's tag in columns and four-player (`pause_cpu.png`, `pause_columns.png`); the host hint overlaps the readout in Training. M: on open and close the title and plate are drawn outside the blade (`burst_pause_open` 02 to 04, `burst_pause_close` 04 to 07); the Training cursor hides the target row's name for 3 frames (`burst_pause_training_cursor` 01 to 03). St: Training wording is a guess; a real menu shows no controls. C: button right ends do not sit on one line.

---

## 2. Round-1 MUSTs

| # | Status | Proof |
|---|---|---|
| F1 60 Hz bursts | fixed | `rui/frames/*`, 36 frames, trigger at frame 02 |
| F2 outline primitive | fixed | tags in `mx4_fod_0.png`, `mx4_ys_0.png` |
| F3 kerning | fixed, one pair left (TR) | `16_kerning_300u.png` |
| F4 Vulkan | fixed | `compare.json`: changed fraction 0.0 on the compared shots |
| F5 aspects | fixed | `p1_r2_219/rui/pause.png` (1610 and 1440 present, not read by me) |
| F6 budget | fixed | `index.md`: HUD worst 0.062 ms, 2436 vertices |
| F7 `enter_value` | partly | PAUSED and Continue are at alpha 1 on frame 0, but see P12 and F9 |
| F8 stock sampling | fixed | `hud_five_stocks.png` |
| H1 CPU identity | fixed in VS; **not in Training** | `stage_fod_offscreen.png`; `pause_training.png` shows a gray CPU segment |
| H2 port segment inner | fixed | `hud_damage.png` |
| H3 tag outline | fixed | matrix |
| H4 one off-screen mark | fixed, cap released | `stage_fod_offscreen.png` |
| H5 delta chip in the notch | fixed (left edge on the percent sign, 8u above it) | `hud_set_score.png`, `burst_hud_hit_large` |
| H6 last-stock cap | partly | closed band exists; still reads as bars on dark, see H18 |
| H7 eliminated at 28% | fixed | `burst_hud_eliminated` 07 onward |
| H8 60 Hz evidence | fixed except HUD fade | flash 5 frames, settle by frame 8, slash 12 frames, tick visible |
| H9 states | shown by override, accepted for P1 | `hud_nana`, `hud_many_stocks`, `hud_hide_pct`, `hud_hours`, `hud_three_digit` |
| H10 matrix | fixed | `matrix_four_rui.png`, `matrix_console_rui.png` |
| H11 `hp_max` | fixed (override) | `hud_stamina.png` |
| H12 set score | drawn (override); design revised, see H22 | `hud_set_score.png` |
| H13, H14, H15 | fixed | `burst_hud_last_stock_30`, `mx4_fod_0`, `burst_hud_hit_02` |
| B1 missing banners | fixed (SUDDEN DEATH real; COMPLETE, FAILURE forced) | `banner_sudden.png`, `banner_*_ov.png` |
| B2 GAME! burst | fixed | `burst_banner_game` 02 |
| B3 outline 14u rule | fixed, counters open | `burst_match_go` 08 |
| B4 CPU winner colour | fixed | `banner_game.png` (amber for CP3) |
| B5 TIME! alone | fixed | `banner_time.png` |
| B6 GO! timing | fixed: 1.7x on its frame 0, at rest by frame 6 to 7, fades from 23, gone on 30 | `burst_match_go` 02 to 32 |
| B7, B8 READY | fixed | `burst_match_ready` |
| B9 Reduced exit | fixed (gone on 30); new fault on entry, B10 | `burst_match_go_reduced` |
| P1 command sheet | fixed | `pause.png` |
| P2 4:3 blade | fixed (about 400u bottom, 600u top) | `pause.png` |
| P3, P4 | fixed | `pause_zretry.png`, `pause.png` |
| P5 HUD over blade | captured; the rule I wrote is not good enough, see P13 | `pause_p1_104.png`, `pause_four.png` |
| P6 states | fixed; close strip shows a fault, P12 | `pause_none`, `pause_p2`, `pause_cpu`, `pause_teams`, `pause_camlock` |
| P7 Training pause | built; wording, legend and cursor open | `pause_training.png` |
| P9, P10, P11 | fixed | `pause.png`, `pause_fod.png` |

Nothing regressed.

---

## 3. Fix lists

Units are u on the 1080-high picture. MUST blocks 100. POLISH blocks 100 too but not the mid 90s.

### 3.1 P0 foundation

| # | Fix | Evidence | Target | Where | |
|---|---|---|---|---|---|
| F9 | **Text on a moving plate.** Text colour switches on frame 0 while the plate is still travelling, so the target row is `void` on `ink` (invisible) and the old row is `mist` on port colour. | `burst_pause_training_cursor` 01 to 03 | Draw each row's text twice with clip rects: plate style inside the plate's current rect, resting style outside it. No frame may show `void` text off the plate. This is the rule for every cursor in P2 and P3. | `theme.h` helper, `pause.inl` `draw_training_rows` | MUST |
| F10 | **Layer order over the game** is not defined. | `match.inl` 59 to 61 draws the timer, then fighter chips, then plates | Bottom to top: lens rings and docked chips, over-fighter chips, timer, plates, delta chips, banners, pause. A chip never covers the timer or a plate. | `match.inl` | MUST |
| F11 | **Wipes cut on a vertical edge.** | `burst_match_go` 04, 05, 07; `burst_match_ready` 04 | Every wipe's moving edge leans 10 degrees, same sign as the blades. A shared `wipe_rect_slanted()`. | `theme.h`, `banners.inl` | MUST |
| F12 | **Reduced motion fades signals in.** | `burst_match_go_reduced` 02 to 05 | In Reduced and Off, anything that carries a signal or a value is at alpha 1 on its frame 0. Reduced may fade decoration only. | `motion.h`, `banners.inl` | MUST |
| F13 | HUD fade has no capture. | implementer note | One 60 Hz strip of a fighter walking behind a plate: 35% reached within `fast`, back within `fast`. | harness | MUST |
| F14 | Kerning: T-R in "TRAINING". | `16_kerning_300u.png` | TR -0.03em; add "TRAINING" row labels and values to the sheet. | `theme.h` `kern_pair` | POLISH |

### 3.2 Match HUD

| # | Fix | Evidence | Target | Where | |
|---|---|---|---|---|---|
| H16 | **Stock loss draws two icons in one slot.** The first icon splits while the other three slide left over its halves; for about 250 ms the slot holds a smeared double icon. | `burst_hud_stock` 04 to 18 (crop x 310 to 480, y 885 to 930) | The lost icon is the one furthest from the plate's anchor edge. No icon moves. Halves drift 14u apart along the slant and reach alpha 0 by frame 19 (320 ms). Spec changed. | `hud.inl` stock row, `draw_stock_half` | MUST |
| H17 | **Chip over the timer.** | `mx4_ys_0.png`; `burst_pause_close` 05 to 11 (Falco on the respawn platform, a common place) | F10. The timer is drawn after the chips. | `match.inl` 59 to 60 | MUST |
| H18 | **Last-stock cap is loose bars on dark stages.** The closing band is the same width as a stripe and the outline is black on black. | `burst_hud_eliminated_00` plates 1, 2, 4; `banner_game.png` | The tag's 3u port-colour bottom edge runs on under the cap to its far end, and the far band is 8u. Stripes hang from a rail, so it reads as one comb on any stage. | `hud.inl` cap | MUST |
| H19 | **Lens in the HUD band.** A lens on the bottom edge lands on stock icons and can land on digits. | `hud_offscreen_human.png` | Ruling 2 below. | `ifmagnify.c`, `hud.inl` | MUST |
| H20 | **Training plates are wrong.** Both percents are drawn as respawn ghosts while the fighters are live, and the CPU segment is gray with the character as its name. | `pause_training.png`, both aspects | Live digits at full strength; CPU segment in the port colour reading "CPU", name "LV n" (or the character if Training has no level). Find why `is_ko_respawning` is set or the damage is read as absent in scene 1C. | shim Training path, `hud.inl` 389 | MUST |
| H21 | **Slash ends in mid-air.** It travels 170u, past the percent sign, and disappears at full strength on frame 13. It has no outline. | `burst_hud_stock` 02 to 13 | Travel from the plate's anchor edge to the far edge of the digit group and no further; over its last 4 frames its length shrinks to 0 from the bottom (no alpha fade). 3u `void` outline. | `hud.inl` slash | POLISH |
| H22 | **Set score reads as dots.** One mixed column does not say who has how many. | `hud_set_score.png` | Spec changed: two columns either side of the centre line, each with `ceil(best_of / 2)` slots, hollow until won, filled in that side's port colour, bottom-up. Carried to the ranked-set round (needs a real route). | `hud.inl` | carried |
| H23 | "NANA" label has no outline. | `hud_nana.png` | 2u `void` outline, as the pause readout. | `hud.inl` Nana | POLISH |
| H24 | "LAST STOCK" label is `danger` on the picture and sits close to the stock row. | `burst_hud_last_stock` 07 to 35 | `paper` text with the 3u outline; `danger` is P1's hue and reads as P1's. Bottom edge 8u above the stock row. | `hud.inl` | POLISH |
| H25 | Delta chip on the trigger frame overlaps the top-right of the last digit while the digits are at 1.16x. | `burst_hud_hit_large_02` | The chip's position follows the scaled digit group, so the gap to the digit never closes. | `hud.inl` chip | POLISH |

Must not regress: everything in the matrix, the tag, the timer, the hit feedback timings, the lens ring.

### 3.3 Banners

| # | Fix | Evidence | Target | Where | |
|---|---|---|---|---|---|
| B10 | **GO! in Reduced starts at about 25% strength** and is full only on frame 4. GO! is the start signal. | `burst_match_go_reduced` 02 to 06 | Alpha 1 on frame 0 at scale 1 (F12). The exit may fade. Same check for GAME!, TIME!, SUDDEN DEATH in Reduced and Off. | `banners.inl` | MUST |
| B11 | **READY band wipes on a vertical cut**, in and out. | `burst_match_go` 04 to 07, `burst_match_ready` 04 | F11: slanted leading and trailing edges. | `banners.inl` READY | MUST |
| B12 | **The winner mark is too weak and is colour only.** 10 px under the word, lost on FD's orange line; amber and blue cannot be told apart in grayscale. | `banner_game.png`, `banner_game_ov.png` | Underline 16u at 400u type (13u at 320u). A tag-style port chip (the winner's port label, "CP3", or the team name) docked at the underline's left end, 44u high, outlined. Spec changed. | `banners.inl` GAME! | MUST |
| B13 | COMPLETE and FAILURE are forced renders. | `banner_*_ov.png` | Real routes (Target Test clear, Event fail). Carried to the 1-P round. | harness | carried |

### 3.4 Pause

| # | Fix | Evidence | Target | Where | |
|---|---|---|---|---|---|
| P12 | **Content outside the blade.** On open, PAUSED and the Continue plate are on the bare game on frame 0 and half off the blade on frames 1 and 2. On close, the words stay in place and fade over live play while the blade leaves. | `burst_pause_open` 02 to 04, `burst_pause_close` 04 to 07 | Content is clipped to the blade's current shape on every frame; nothing is drawn right of the edge. The blade starts its slide 40% in, so frame 0 already shows the edge and the start of the words at alpha 1. On close, content leaves with the blade. | `pause.inl` `draw_heading`, rows | MUST |
| P13 | **The coloured edge runs through plate digits.** | `pause_cpu.png` (amber edge under an amber "34%"), `pause_teams.png`, `p1_r2_169/pause_p1_104.png` | In the HUD band (below y 820) the 14u edge is drawn in `void`, cut on a horizontal. Spec changed. | `pause.inl` blade | MUST |
| P14 | **Bottom-left bracket collides with P1's plate** in 4:3 columns and four-player. | `pause_cpu.png`, `pause_columns.png`, `pause_teams.png` | When any plate's rect comes within 12u of a bottom bracket, both bottom brackets rise so their corner sits at y 800. Spec changed. | `pause.inl` viewfinder | MUST |
| P15 | **Training cursor hides the target row.** | `burst_pause_training_cursor` 01 to 03 | F9. | `pause.inl` | MUST |
| P16 | **Training wording is unverified**, and the menu shows no controls. | `pause_training.png` | Ruling 1. Add one legend line at the blade's foot, above y 800: stick glyph "SELECT", left-right glyph "CHANGE", A "CONFIRM" (Reset, Exit), START "CLOSE", `label` size, glyphs at 1.0. | shim, `pause.inl` | MUST |
| P17 | **Host practice hint over the readout.** | `pause_training.png` top right | Ruling 3. | host overlay | MUST |
| P18 | **Glyph captions are too small.** START inside its capsule is about 8 px at 1080p; on the Continue plate it is a thin `void` outline on port colour. | `pause.png` at 145% | Glyphs at 1.0 on 4:3 as well (0.85 withdrawn); capsule caption cap height at least 12u; the Continue capsule is a solid `void` capsule with port-colour text. | `pause.inl`, glyph draw | MUST |
| P19 | Button right ends are ragged: 698, 693, 675, 647 px against a slant that predicts 698, 686, 674, 662. | `pause.png` | Right ends on one line parallel to the blade edge, within 2u. | `pause.inl` rows | POLISH |
| P20 | Training values are 22u beside 40u row names; the value is the thing being changed. | `pause_training.png` | Values in BC 800 32u; arrows 14u. | `pause.inl` | POLISH |
| P21 | Blade slide-out while the camera moves is still not possible (no stick state). | spec 6.11 | Publish stick state. Carried to the P2 round. | shim | carried |

---

## 4. Rulings

1. **Training wording.** Not mine to invent and not yours: the values must be the game's own words, transcribed from its textures. Capture the vanilla Training menu once per value (cycle every option with Redesigned UI off) and commit the sheet as `previews`-style evidence. Rules for the transcription: the game's order and the game's words, set in our caps; abbreviations spelled out ("CP" becomes "CPU"); speeds as the game prints them, not "X1". I expect the action list to read STAND, WALK, EVADE, JUMP, ATTACK, HUMAN and the camera list NORMAL, ZOOM, FIXED, which would make "STOP", "CPU" and "FREE" wrong, but that is my memory, so the capture decides. A value called "CPU" under a row called "CPU ACTION" is not acceptable whatever the capture says; if the game's word is that vague, use "NORMAL AI".
2. **Lens in the HUD band: yes, a rule.** The lens keeps out of two rects: every plate (stock row to tag, grown by 12u) and the timer (grown by 12u). Preferred: the shim clamps the game's lens centre so the ring clears the rect on the nearest side (for the bottom edge that means ring bottom at y 800 or above); this is display only. If the lens cannot be moved safely, the fallback is draw order: plates, stock rows and the timer draw above the lens and its chip. In both cases the docked chip goes on the side away from the HUD. Capture: `hud_offscreen_human` with the lens x inside P2's plate.
3. **Host practice hint: hide it** while `match_paused` and Redesigned UI is on. The pause already says how to leave. Restyling it for live Training play belongs to 6.15, not to this round.
4. **Lens radius constant: acceptable for P1**, with one condition before sign-off: a capture with Slippi's widescreen option on. If ring and lens differ by more than 2u there, publish the radius (and the x scale) from the game instead of measuring it.

---

## 5. Spec changes made in DIRECTION.md

All marked "round 2".

- **4.7** Reduced and Off never fade a signal or a value in; alpha 1 on frame 0.
- **6.9** Wipe edges lean 10 degrees. GAME!: underline 16u, with the winner's port chip docked at its left end.
- **6.10** New layer order. Stock loss: the outermost icon is lost and nothing moves; the slash stops at the digit group. Last-stock cap: rail and 8u band. Off-screen pointers rewritten as built (lens ring and docked chip) with the keep-out rule. Set score: two columns. "LAST STOCK" in `paper`.
- **6.11** Content clipped to the blade; blade starts 40% in. Edge in `void` inside the HUD band. Bottom brackets rise when a plate is near. Glyphs at 1.0 on 4:3. Training: wording from the game, legend line, split-colour text under the moving plate, values at 32u, host hint hidden.

---

## 6. Captures still missing

1. HUD fade strip (F13).
2. Stock loss after H16, at 60 Hz, console and columns; one at 2 stocks to 1 so the cap and the split are in one strip.
3. Pause open and close after P12, on Fountain of Dreams as well (words over a bright picture is where the fault would show).
4. Training: vanilla menu sheet for every value (ruling 1); cursor strip after F9; Training plates live (H20); 16:9 and 4:3.
5. Lens: bottom edge over a plate (ruling 2); Slippi widescreen (ruling 4); a lens at the top centre against the timer.
6. GO!, GAME!, TIME!, SUDDEN DEATH frame 0 in Reduced and Off (B10).
7. GAME! with the winner chip for P1, a CPU and a team, plus a grayscale copy (B12).
8. Pause with a three-digit P1 at 16:9 and 4:3 after P13; four-player and columns after P14.
9. Real routes still owed, carried: stamina, set score, COMPLETE, FAILURE.

---

## 7. Is P1 ready to close?

No. One more round. The remaining work is small and well bounded: about a dozen MUSTs, most of them a few lines each (draw order, clip rects, a slanted wipe, an alpha), and two that need thought (the lens keep-out and the Training wording).

Carried into the P2 round without blocking P1's close, provided they stay listed: set score on a real route (H22), COMPLETE and FAILURE on real routes (B13), blade slide-out while the camera moves (P21), real routes for stamina and Nana. Everything else in section 3 must be fixed and captured for 100.

What 100 looks like next round: every MUST above fixed, the captures in section 6 delivered, and nothing new found when I step the new strips frame by frame. HUD and banners can reach it in one round. Pause reaches it only if the Training menu is transcribed from the game.
