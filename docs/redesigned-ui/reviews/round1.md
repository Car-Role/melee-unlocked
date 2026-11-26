# Main Stage review, round 1

2026-11-26. Scope: P0 foundation and P1 match surfaces (HUD, banners, pause). Menus and select screens are not scored.

Evidence read: `captures/rui/p1_final` (4:3 in 1920x1080), `p1_final_169`, `p1_final_4k`, `previews_p1`, the burst frames in `p1_final/rui/frames/`, the mockup renders, and the code in `port/runtime/gx/ui_sources/redesigned/`.

**Verdict.** This is a real product surface, not a draft. Type is crisp at 1080p and 4K, the digits hold on every stage of the matrix, the 16:9 pause is close to a pixel match of the style frame, and the motion library is correct. It is not at 100. The biggest problems are, in order: the pause pretends to be a menu when Melee has no pause cursor (my spec's fault, now fixed in the spec); the 4:3 pause blade covers 60% of the frame and hides the fighters; CPUs lose their identity (four gray plates that look alike); the game's own off-screen magnifier ring is on screen next to ours; and there is no 60 Hz evidence for most of the motion.

---

## 1. Scores

| Surface | Score | Self-score |
|---|---|---|
| P0 foundation (type, tokens, primitives, motion, harness) | **84** | n/a |
| Match HUD (console, columns, 4P, teams) | **78** | ~90 |
| Banners | **74** | ~90 |
| Pause | **70** | ~91 |
| **Overall, uncapped** (HUD 25, banners 5, pause 5, P0 at 10) | **78** | |
| **Overall, with hard cap** | **70** | |

The cap is "vanilla and redesigned chrome visible in one frame": the game's gray magnifier ring and arrow are drawn beside our off-screen chip in `stage_fod_cpu4.png` and `stage_brinstar_cpu4.png` (HUD fix H4). Fixing H4 removes the cap.

Category points (rubric section 9):

| Category (max) | P0 | HUD | Banners | Pause |
|---|---|---|---|---|
| 1 Legibility and hierarchy (20) | 18 | 17 | 17 | 15 |
| 2 System fidelity (15) | 13 | 12 | 12 | 13 |
| 3 Layout and composition (15) | 13 | 12 | 13 | 9 |
| 4 Motion and responsiveness (15) | 11 | 9 | 9 | 11 |
| 5 Melee identity (10) | 9 | 9 | 8 | 8 |
| 6 State coverage (10) | 8 | 6 | 4 | 4 |
| 7 Craft (10) | 8 | 8 | 7 | 7 |
| 8 Safety and budget (5) | 4 | 5 | 4 | 3 |
| Total | 84 | 78 | 74 | 70 |

One line of evidence per deduction:

- **P0.** L: PAUSED shows a loose P-A pair (`pause.png`). S: tags are drawn without the 3u outline primitive that section 3.5 requires. Lay: only 16:9 and 4:3 exist; 16:10 and ultrawide are untested. M: the harness keeps every third frame, so no strip is at 60 Hz. St: Vulkan has no capture. C: stock art is scaled by a non-integer ratio at 1080p. Sa: no vertex or time numbers reported against the section 5 budget.
- **HUD.** L: four identical gray "CPU LV 9" plates (`hud_cpu4_mid.png`); tags have no outline. S: CPU gray replaces port and team colour; last-stock cap is bars on nothing. Lay: delta chip floats 20u off the plate; port segment on the wrong side. M: shake, scale-settle, stock split, slash, LAST STOCK label, timer tick, HUD fade have no 60 Hz evidence. St: Nana, more than five stocks, hide-percents, stamina, set score, off-screen pointer for a human are not captured. C: vanilla magnifier beside our chip; eliminated tag stays at full strength.
- **Banners.** L: GO! and GAME! outline closes the counters at 320u. S: outline is 22u where the system ratio gives 14u. Lay: TIME! repeats a timer that can only read zero. M: `burst_banner_game` never shows GAME!; GO! is sampled at 50 ms steps. St: SUDDEN DEATH, COMPLETE and FAILURE have no image at all (they are not in `previews_p1` either). C: GAME! underline is gray for a CPU winner.
- **Pause.** L: a selected row with three unreachable rows under it; Restart as gray mud. Lay: on 4:3 the blade covers the left 60% and the fighters (`p1_final/rui/pause.png`), its edge runs 16u from P1's percent sign, and the legend reads as rows 5 to 7. M: no strip of the close. St: training pause is vanilla; no-pauser, CPU-pauser, teams, Z-retry not captured. Sa: honesty of the control surface (a menu that is not one).

---

## 2. Fix lists

Positions are in u on the 1080-high picture. "MUST" blocks 100. "POLISH" does not block a surface from the mid 90s but blocks 100 too.

### 2.1 P0 foundation

| # | Fix | Evidence | Target | Where | |
|---|---|---|---|---|---|
| F1 | Motion strips are sampled every third frame. Nothing shorter than 150 ms can be judged. | `bursts_sheet.png` ("every 3 frames"), `tools/rui_capture.py` line 679 | Default `--burst 36:1`: 36 consecutive frames at 60 Hz, first kept frame is the trigger frame minus 2. Sheet shows 12 frames per row. | `tools/rui_capture.py` | MUST |
| F2 | Tags and chips over the game have no outline primitive. | `stage_fod_hit.png`, `stage_ps_cpu4_late.png` (gray chip on gray floor) | A `blade_outlined()` helper: the blade grown by 3u on every side in `void`, hard edge, drawn under the blade. Used by HUD tags, the last-stock cap, the delta chip, the GAME! underline. | `theme.h` | MUST |
| F3 | Kerning table misses pairs that show at 120u and above. | `pause.png` "PAUSED": the P-A gap is about twice the A-U gap | Add PA -0.05em, AU -0.01, AT/TA -0.04, AY/YA -0.05, LY -0.04, RA -0.02, UA -0.02. Check every banner and pause word at 300u in a preview sheet. | `theme.h` `kern_pair` | MUST |
| F4 | Vulkan was never captured (missing `dxcompiler.dll`, fell back to D3D12). The dynamic-font work is unproven on one of three backends. | index notes | One Vulkan run of `hud_damage`, `pause`, `banner_game` at 1080p and 4K, compared to D3D12 with a pixel diff under 1% of pixels. | harness, packaging | MUST |
| F5 | Only two aspect cases exist (`is_narrow` at 1.55, `is_ultrawide` at 1.85). | `theme.h` 189-190 | Captures at 16:10 (1728x1080) and 21:9 (2560x1080). HUD and banners stay in the 16:9 safe frame; READY band and pause blade bleed to the window edge. | `theme.h` grid, harness | MUST |
| F6 | No budget numbers. | none | Print overlay CPU ms and vertex count per shot into `index.md`. Match HUD under 0.15 ms and 3k vertices; any screen under 0.5 ms and 15k. | host, harness | MUST |
| F7 | `enter()` gives alpha 0 on the trigger frame. Correct for decoration, wrong for anything that carries a value. | `motion.h` `enter` | Add `enter_value()` that starts at alpha 1 and animates travel only. Menus (P2, P3) must use it for the selected row and for values. | `motion.h` | POLISH (will be MUST in P2) |
| F8 | Stock art sampling at 1080p is a non-integer nearest or bilinear scale; pixels are uneven next to vector type. | `hud_damage.png` stock row at 300% | Sharp-bilinear as now written in section 3.8. At 4K (3x) the art is already right. | `hud.inl` `draw_stock_icon`, `assets.inl` | POLISH |

Things in P0 that will hurt P2 and P3 if left:

- F7 above: every menu row would fade in from nothing on the frame the input lands.
- The grid has one bit for "narrow". Character select needs the published rects, not a second hard-coded layout.
- `fit` shrinks to 60% and then stops. Menus need the ellipsis step after it, and a capture with a 28-character name.
- Registration marks, halftone, the perspective floor and the wireframe ring exist only in previews. They need one real capture each before P3 builds on them.

### 2.2 Match HUD

| # | Fix | Evidence | Target | Where | |
|---|---|---|---|---|---|
| H1 | **CPUs lose their identity.** Segment, over-fighter chip and GAME! underline are all `cpu` gray. Four CPUs are four identical plates; in teams the team is a 3u line. | `hud_cpu4_mid.png`, `hud_teams.png` (columns 3 and 4), `stage_*_cpu4.png` | Segment and over-fighter chip in the port colour (team colour in teams), label "CPU", name "LV n". Chip reads "CP1" to "CP4" when two or more CPUs play. `cpu` gray is not used in a match. | `hud.inl` 277, 522-540; `theme::port_bright` callers | MUST |
| H2 | **Port segment is on the outer side** in the console. Its position changes with the length of the name. | `hud_damage.png`: "P1 FOX" and "FALCO P2" | Inner side: `FOX | P1` and `P2 | FALCO`, port chips at x 904 and 1016, facing each other. Columns stay port-first. (Decision 1.) | `hud.inl` `PlateGeom::port_first`, line 275 | MUST |
| H3 | **Tags have no outline.** Principle 4 says the outline carries legibility; a P3 amber segment on Yoshi's or Brinstar yellow has nothing. | `stage_ys_cpu4.png`, `stage_brinstar_cpu4.png`, `stage_ps_cpu4_late.png` | 3u hard `void` outline round the whole tag (F2). Add a P3 and a P4 human to the matrix on Yoshi's Story and Brinstar to prove it. | `hud.inl` `draw_plate` | MUST |
| H4 | **Vanilla magnifier ring and arrow are on screen** next to our chip, and the two do not line up (two lenses, one chip on Brinstar). | `stage_fod_cpu4.png` top right, `stage_brinstar_cpu4.png` left | One mark per off-screen fighter. Hide the game's ring and arrow, keep its lens picture, and draw ours: 3u `void` plus 6u port-colour ring on the lens, port chip docked under it overlapping the ring by 4u. The shim publishes lens centre and radius. If the ring cannot be hidden, say so and I will rule; do not ship both. | game shim, `hud.inl` 540-600 | MUST (releases the cap) |
| H5 | **Delta chip floats** 20u beyond the percent sign at the top of the digits. It widens the plate and reads as a sticker. | `hud_damage.png`, `hud_four.png`, `burst_hud_hit_02.png` | In the notch above the percent sign: left edge on the percent sign's left edge, bottom edge 8u above its top, 3u `void` outline, (3, 3) shadow. Plate space, so it shears. Check "+7", "+15", "+114". | `hud.inl` 351-400 | MUST |
| H6 | **Last-stock cap** is four bars with nothing round them; on a dark stage they float, on a bright one they vanish. | `hud_cpu4_late.png`, `stage_ys_cpu4_late.png` column 4 | Port-colour blade 44u, 5u `void` stripes on an 11u pitch, closed by a solid 5u band at the far end, inside the tag outline. | `hud.inl` 282-283 | MUST |
| H7 | **Eliminated plate**: digits drop to 28% but the tag stays at 100%. | `hud_cpu4_late.png` columns 2 and 4 | Tag, outline and digits all at 28%. | `hud.inl` 240, tag alpha path | MUST |
| H8 | **No 60 Hz evidence** for: flash 80 ms, scale 1.16 to 1 in 140 ms, shake (-8, +6, -4, +2), chip punch and exit, stock split 320 ms, slash 200 ms, icons closing, LAST STOCK 600 ms, timer tick, HUD fade. | `burst_hud_hit` has 3 useful frames | One burst each at 60 Hz (F1): hit, stock loss, last stock, timer under 10 s, HUD fade. Then Reduced and Off for hit and stock loss. | harness | MUST |
| H9 | **States with no capture**: Nana percent, more than five stocks, hide percents, stamina, human off-screen pointer, nickname tags, 3-digit damage in the console, timer with hours, counting-up timer. | none | One still each. Three-digit console at "104%" and "187%" for both players. | harness, `--match` options | MUST |
| H10 | **Matrix is not the matrix.** Section 6.10 asks for 0, 60, 120 and 180% on six stages. | `stage_*` shots are whatever the CPUs reached | A debug damage override in the harness: all four plates at 0 / 60 / 120 / 180 on each stage, one sheet of 24 cells. | harness | MUST |
| H11 | Stamina assumes 150 HP. | implementer note | Publish `hp_max` in the snapshot (section 7 already lists `hp`). | shim, `hud.inl` 330 | MUST |
| H12 | Set-score diamonds are not drawn. | implementer note | Publish `set_games_won`, `set_best_of`; draw as specified. Until the data exists this is a noted gap, not a deduction. | shim | MUST for 100 |
| H13 | The "0%" at 28% during respawn is noise on bright floors. | `stage_dl_cpu4_late.png` column 1 | Keep 28% for the fill, keep the outline at 60%, so the ghost has a clean edge. | `hud.inl` 329 | POLISH |
| H14 | Stock disc: fine on bright, but the art overflows the disc by 2 to 3 px at the ears. | `stage_fod_hit.png` at 300% | Disc radius = art half-diagonal coverage plus 3u, or clip the art to the disc. One rule for all 26 icons. | `draw_stock_icon` | POLISH |
| H15 | Chip entry frame is gray (alpha about 35%) rather than small. | `burst_hud_hit_01.png` | `punch` on scale from 0.6, alpha 1 from frame 0. A value is never shown faded. | `hud.inl` 359 | POLISH |

What is right and must not regress: digits, ramp, outline and shadow on all six stages; the timer; console and column positions (measured 60 + 345k and 150 + 440k, within 5u); the tag join and underline; 4K sharpness.

### 2.3 Banners

| # | Fix | Evidence | Target | Where | |
|---|---|---|---|---|---|
| B1 | **SUDDEN DEATH, COMPLETE, FAILURE have no image.** They are not in `previews_p1` and not in game. | folder listing | Three preview stills at 1080 and 1440, and SUDDEN DEATH in game (a 1-stock tie by timeout). | preview test, harness | MUST |
| B2 | **`burst_banner_game` never shows GAME!** All ten frames are before the banner. | `burst_banner_game.png` | Trigger on `match_banner == GAME`, frame -2 to +34 at 60 Hz. Same for TIME!. | harness line 413 | MUST |
| B3 | **Outline too heavy.** At 22u visible on 320u type the counters of G, A and O close and the word sits in one black slab. | `burst_match_go_03.png`, `banner_game.png` at 150% | 14u at 400u type (11u at 320u); shadow (14, 14) unchanged. (Decision 2.) | `banners.inl` 106, 164 | MUST |
| B4 | **CPU winner underline is gray.** | `banner_game.png` | The winner's port colour, team colour in teams. Blade with 3u `void` outline, 16u below the baseline. (Decision 3.) | `banners.inl` 206-211 | MUST |
| B5 | **TIME! shows "00:00.00" beneath it.** It can never read anything else, and the top timer is 300u above it saying the same. My spec; removed. | `banner_time.png` | TIME! alone, no underline, no digits. | `banners.inl` 150-158 | MUST |
| B6 | GO! entrance and exit need 60 Hz proof: 1.7 at frame 0, 1.0 by frame 7, hold to 22, gone by 30 with a 60u slide. | `burst_match_go` (50 ms steps) | 36-frame strip; measure the glyph height on frames 0 to 7. | harness | MUST |
| B7 | READY: the fighters' entry effects show through the band at 90% and sit behind the letters R and Y. | `match_ready.png` | Band `ink-900` at 94%. | `banners.inl` READY | POLISH |
| B8 | READY tracking-close (0.4em to 0.14em in 12 frames) is not evidenced. | none | 60 Hz strip from the banner's first frame. | harness | MUST |
| B9 | GO! in Reduced still holds at full strength on the last sampled frame (27). | `burst_match_go_reduced` | Gone by frame 30 in every mode; show frames 28 to 34. | `banners.inl` 125 | POLISH |

### 2.4 Pause

| # | Fix | Evidence | Target | Where | |
|---|---|---|---|---|---|
| P1 | **It is not a menu.** `match_pause_cursor` is always 0 (the shim only ever resets it), yet the screen shows a selected row, index numbers and three rows the player cannot reach. Pressing down does nothing. | `pause.png`; `mu_redesigned_ui.c` 637, 833 | Command sheet, as section 6.11 now reads: no indices; Continue on a fixed port-colour plate with START; Camera with C; Hide HUD (or Retry) with Z; Quit Match in `danger` with L R A START; buttons right-aligned at x 630 on every row, always visible. Rows the game does not allow are not drawn. The legend block is deleted. | `pause.inl` rows and legend | MUST |
| P2 | **4:3 blade covers the frame.** 800u wide on a 1440u frame: it hides both fighters and P1's plate sits on it with the port edge 16u from the percent sign. | `p1_final/rui/pause.png` | 400u at the bottom edge, 590u at the top. Content from x 60, scaled 0.8 (PAUSED 120u, rows 68u, names 46u and 56u, glyphs 0.85). Buttons right-aligned 40u inside the edge at each row. Edge clears the timer (starts x 622) by 30u and a two-digit plate by 80u. | `pause.inl` 100-110 and all `cx`, `rx` | MUST |
| P3 | **Restart at 35%.** | `pause.png` | Not drawn. In modes where Z retries, the Z row reads "RETRY". (Decision 4.) | `pause.inl` 132-140 | MUST |
| P4 | **Legend under the rows** on 4:3 reads as rows 5 to 7 (36u gap, same left edge). | `pause.png` | Gone with P1. | | MUST |
| P5 | **HUD against the blade is unspecified** for three-digit damage, columns and four players. | arithmetic: a "104%" console plate starts at x 654 in 16:9, the blade edge is at about 690 there | Plates and timer always draw above the blade; nothing on the blade below y 820. Capture: 16:9 with P1 at 104%, 4P paused, columns paused. | `redesigned_ui.cpp` draw order (already two-layer) | MUST |
| P6 | **States not captured**: no pauser (`paper` edge), CPU or P2/P3/P4 pauser, teams, Z-retry mode, camera locked, Z held (HUD hidden), unpause strip. | none | One still each; a 60 Hz strip of the close (100 ms). | harness | MUST |
| P7 | **Training pause is vanilla.** In scope for P1. | implementer note | Publish the option list and values; draw as 6.11. If the data cannot land this round, it stays a listed gap and the surface cannot pass 95. | shim, `pause.inl` | MUST for 100 |
| P8 | Blade width wording. The text said "760u at its base"; the style frame and the build are 760u at mid-height. | `p1_final_169/rui/pause.png` against `renders/pause.jpg` | Keep the build. Spec text corrected. | none | done in spec |
| P9 | "PLAYER 1 PAUSED" repeats the chip beside it. | `pause.png` | With no name tag: chip, then "PAUSED BY PLAYER 1" is no better. Print the character: "FOX PAUSED". | `pause.inl` `pauser_name` | POLISH |
| P10 | "PAUSED · FRAME 421": "FRAME" is `haze` at 16u on the live picture with no outline. | `pause.png` top right | 2u `void` outline on the readout and the pause bars, or draw it after the scrim only (it is already over the scrim; check on Fountain of Dreams). Add a bright-stage pause capture. | `pause.inl` readout | POLISH |
| P11 | First paused frame shows the content at alpha 0. | `burst_pause_open_03.png` | "PAUSED" and the Continue plate at alpha 1 on frame 0 (travel only); the other rows may fade. | `pause.inl` with F7 | POLISH |

---

## 3. Decisions on the four questions

1. **Tag port segment: inner side.** The mockup is right and my text was wrong. In the console the port segment sits at the plate's inner edge (P1 `NAME | P1`, P2 `P2 | NAME`). The two chips face each other at fixed positions and names grow outward. In columns the port segment is first (left). Spec updated.
2. **GO! outline: neither.** 22u visible is too heavy and 11u is what a CSS stroke happened to give. The rule is "outline equals shadow offset", as on the damage digits (6u and (6, 6)). So **14u visible at 400u**, scaling with the type (11u at the 4:3 size). Spec updated.
3. **CPU winner underline and CPU plates: port colour** (team colour in teams). Gray stays for the character-select door only. The label "CPU" carries the fact; the colour carries the identity. Spec updated.
4. **Restart in VS pause: hide it.** More than that: the pause is no longer a list with a cursor. See P1.

---

## 4. Spec changes made in DIRECTION.md

All marked in the text as round 1 revisions.

- **3.1** CPU gray is for the select-screen door only; in a match a CPU keeps its port or team colour.
- **3.8** Stock icons: 34u on a hard `void` disc with a (3, 3) hard shadow; sharp-bilinear sampling rule.
- **1 (table)** Pause: "one blade, one command sheet".
- **6.9** GO! outline 14u, defined as visible width equal to the shadow offset, scaling with the type. GAME! underline: port colour for CPU winners, outlined blade, 16u below the baseline. TIME!: the timer digits beneath are removed.
- **6.10** Tag: port segment at the anchor edge (inner in the console); 3u `void` outline on the whole tag; CPU segment in port colour. Delta chip: in the notch above the percent sign, outlined. Last-stock cap: closed, 5u stripes on 11u. Eliminated: the whole plate at 28%. Over-fighter CPU chips: port colour, "CP1" to "CP4" when there are several.
- **6.11** Rewritten: command sheet with no cursor; rows carry their own buttons; no legend; unavailable rows not drawn; the cursor behaviour kept only behind a future `match_pause_has_cursor`; blade-out while the camera moves (needs stick state); blade width stated at mid-height; HUD-over-blade rule; a full 4:3 layout (400u base, 0.8 content scale).

Not changed, but flagged for a decision next round: the off-screen pointer (6.10) once H4 shows what the shim can hide.

---

## 5. Captures the harness is missing

Motion (all at 60 Hz, every frame, 36 frames, starting 2 frames before the trigger):

1. Hit feedback: small hit (+3), large hit (+24), two hits inside one second (chip accumulates).
2. Stock loss; last stock (the cap and the "LAST STOCK" label); elimination.
3. Timer crossing 60 s and 10 s, with the per-second tick.
4. READY in; READY to GO!; GO! out. GAME! in. TIME! in. SUDDEN DEATH in.
5. Pause open and pause close.
6. Hit, GO! and pause open again in Reduced and in Off.

Stills:

7. The real matrix: six stages by 0 / 60 / 120 / 180%, console and four-player, with P3 and P4 as humans on Yoshi's Story and Brinstar.
8. Console at three digits for both players (104% and 187%), and with five stocks, and with more than five.
9. Nana percent; hide percents; stamina; hours timer; counting-up timer; nickname tags; a human off screen; HUD fade with a fighter behind a plate.
10. SUDDEN DEATH, COMPLETE, FAILURE (preview and, where possible, in game).
11. Pause: no pauser, P2 pauser, CPU pauser, teams, Z-retry mode, camera locked, Z held, four-player, columns, P1 at 104%, and one on Fountain of Dreams.
12. Aspect: 16:10 and 21:9 for `hud_damage`, `match_ready`, `pause`, `banner_game`. Native 1440x1080 (no gutters) for the same four.
13. Backend: Vulkan for `hud_damage`, `pause`, `banner_game` at 1080p and 4K.
14. Budget: CPU ms and vertex count per shot in `index.md`.
15. A grayscale copy of the contact sheet (principle 3 is tested in grayscale).

---

## 6. What 100 looks like next round

P1, P2, H1 to H7, B3 to B5 fixed in code; F1 and the capture list above delivered; no vanilla ring on screen. With those and nothing new found at 400%, HUD and banners can reach the mid 90s in round 2. Pause needs the training menu data and set score needs the snapshot fields before either surface can be signed at 100.
