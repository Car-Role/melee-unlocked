# Main Stage review, round 4

2026-11-26. Scope: P0 foundation and P1 match surfaces (HUD, banners, pause). Commits `ded5186e..6ec09af9`. All thirteen capture sets come from one build (`melee_source.exe` built 20:46:37; checked in every `index.json`).

**Verdict.** Not closed. 98, no cap. Three of the four round-3 items are done and hold in every aspect: the lens clamp (H26), the pause right ends (P22) and the CPU DAMAGE sign (P23). The fourth, the glyph prewarm (F15), is done for READY, GO!, GAME!, TIME! and the pause but misses SUDDEN DEATH, COMPLETE and FAILURE: their first drawn frame costs 1.2 to 3.2 ms on 4:3. That frame was reported as scheduling noise. It is not: it repeats at the same frame in nine separate runs. Two more faults were found that round 3 missed (they are not regressions): on Vulkan the lens is an empty ring, and the four-player HUD goes over its vertex budget at 16:9 when a lens is up. Four items stand between P1 and 100; section 6 lists them.

## How this was checked

**Read.** `git diff ded5186e..HEAD` for the shim clamp, `mu_rui_lens_keep_out_y`, `pause.inl`, `prewarm.inl`, `theme.h` (the probe), `ink.inl`, `redesigned_ui.cpp`, and `banners.inl` to find the cause of the banner frame.

**Measured with my own code** (not `tools/rui_measure.py`; that tool was then run as a cross-check and agrees):

- Lens: the ring fitted on its port colour, then pixel profiles walked outward along rays to find where the colour band and the `void` outline end, in the 19 lens stills of 12 sets, and per frame in `burst_hud_lens_four` (16:9, 4:3), `burst_hud_lens_plate` and `burst_hud_lens_top` (4:3, 16:9).
- Pause: the blade edge found in the pixels (the pauser-colour stripe), and each row's right end measured to it, in `pause.png`, `pause_fod.png` and `pause_p1_104.png` of nine sets, with round 3's 1440 and 16:9 sets as controls.
- Budget: every `rui-budget` line of every run of every set, not the index tables: 858 runs, 1,478,077 match frames. Each frame over 0.5 ms was classed by whether its state and vertex count equal the frame before, and the first 40 frames after every banner start, pause and unpause were lined up across runs.
- Regression: all 186 stills and all 47 bursts (36 frames each) of the 4:3 set diffed pixel by pixel against round 3; all 42 Vulkan shots diffed against D3D12.

**Looked at** (crops enlarged with code): the lens stills in 4:3, 16:9, Slippi widescreen, 16:10, 21:9, 4K and Vulkan; `hud_lens_four` in three aspects; `hud_lens_top` in five sets; `pause.png` and `pause_training.png` in 4:3 and 16:9; READY, GO!, GAME!, SUDDEN DEATH and the top-lens burst stepped; the lens over the playfield in `burst_hud_last_stock`, `burst_banner_game`, `burst_hud_eliminated`, `burst_hud_stock_console`, `burst_hud_offscreen`.

**Not opened:** the menu, character-select and stage-select stills (not in scope; their bursts are pixel-identical to round 3). No D3D11 capture exists in any round.

---

## 1. Scores

| Surface | Round 3 | Round 4 |
|---|---|---|
| P0 foundation | 98 | **99** |
| Match HUD | 96 | **97** |
| Banners | 100 | **100** |
| Pause | 97 | **100** |
| **Overall** (HUD 25, banners 5, pause 5, P0 at 10) | 97 | **98** (98.1) |

No hard cap applies.

| Category (max) | P0 | HUD | Banners | Pause |
|---|---|---|---|---|
| 1 Legibility and hierarchy (20) | 20 | 20 | 20 | 20 |
| 2 System fidelity (15) | 15 | 15 | 15 | 15 |
| 3 Layout and composition (15) | 15 | 15 | 15 | 15 |
| 4 Motion and responsiveness (15) | 15 | 15 | 15 | 15 |
| 5 Melee identity (10) | 10 | 10 | 10 | 10 |
| 6 State coverage (10) | 10 | 8 | 10 | 10 |
| 7 Craft (10) | 10 | 10 | 10 | 10 |
| 8 Safety and budget (5) | 4 | 4 | 5 | 5 |
| Total | 99 | 97 | 100 | 100 |

One line of evidence per deduction:

- **P0, budget.** The first drawn frame of SUDDEN DEATH, COMPLETE and FAILURE in Full motion costs 1.2 to 3.2 ms in 9 of 15 runs at 4:3 (D3D12 1080p, 1440x1080, Vulkan and the rerun set), against 0.5 ms. Section 3.1 has the table.
- **HUD, state coverage.** On Vulkan the off-screen lens has no picture: the ring and chip are drawn around the live stage (`p1_r4_vk/rui/hud_lens_plate.png`, `hud_lens_top.png`, `hud_offscreen_human.png`). Inside the ring D3D12 has 54 to 62% black backdrop and a pixel spread of 52; Vulkan has 0 to 6% and, on the dark stage, a spread of 0.1 (nothing there at all). Round 3's Vulkan set has the same fault; I missed it because it was under 1% of the frame.
- **HUD, budget.** Four-player HUD frames reach 3,128 vertices with one lens and 3,168 with two at 16:9 (`p1_r4_slippiws`, run `probe_match_cpu4_brinstar`: 210 of 8,122 HUD frames over 3,000), against a 3k budget. Time is fine (median 0.035 ms). Round 3's set has the same numbers; I missed it there too.

---

## 2. Round-3 items

| # | Status | Proof (my measurements) |
|---|---|---|
| H26 lens out of the HUD band and off the timer | **fixed on D3D12; picture missing on Vulkan (H27)** | Ring centre y 729.9u in all 12 lens stills and constant at 729.8u through all 34 ring frames of `burst_hud_lens_four` (16:9 and 4:3) while the centre moves 32u sideways: no pop. Outline ends 69.3 to 69.5u from the centre, so the outer edge is at 799.2 to 799.4u (tool: 799.0, 4K 799.3). Top: centre 179.1 to 179.4u, the ring's top edge at 110 to 111u in seven sets (tool: 110.0, 4K 110.2); the timer's outline ends at 95u, a 16u gap. Ring against the game's lens picture: 0.01 to 0.25 px in 15 stills, at most 0.13 px over 127 burst frames. The chip docks on the side away from the HUD. The lens and fighter are whole and clear of stocks and digits in `hud_lens_plate` (9 sets) and `hud_lens_four` (4:3, 16:9, Slippi widescreen) |
| P22 pause right ends | **fixed** | Gap of ROTATE, HOLD and the Quit START capsule to the blade edge: 40, 41, 40u at 4:3 (1080p, 1440x1080, Vulkan); 154, 154, 155u at 16:9, 16:10, 21:9 and Slippi 16:9; 154, 154, 154.5u at 4K; 153.75, 154.5, 154.5u at 2560x1440. Spread 0.5 to 1.0u in all nine sets (tool: 0.51 to 1.18u). Same code on round 3's sets: 4.0u at 1440 and 11.0u at the stale 16:9. Edge angle 9.94 to 10.01 degrees |
| P23 CPU DAMAGE sign | **fixed** | `pause_training.png` (16:9): "0" 22 px high, "%" 13 px high (0.59), both on the baseline at y 552; reads "0%" at 4:3 and 16:9 |
| F15 prewarm | **partly fixed; open for the three band banners** | Fixed: first frame of READY at most 0.29 ms (709 starts), GO! at most 0.35 ms (744), GAME! at most 0.42 ms (59), TIME! at most 0.05 ms (20), pause open at most 0.24 ms (294), in every set. Open: section 3.1 |

Nothing regressed. Against round 3 at 4:3, 101 of 186 stills are pixel-identical; the rest differ by the lens position, the percent sign, or under 0.01% of sub-pixel edges. The only burst frames that differ by more than 0.2% show the lens now above the HUD band, or the first frame of a word now carrying its outline (READY frame 02, TIME! frame 02), which is the prewarm working. Vulkan against D3D12: 35 of 42 shots within 0.01%; the other seven are the lens (H27) and a renderer fault outside the overlay, listed in section 7.

---

## 3. Fix list

MUST blocks 100. POLISH blocks 100 too.

### 3.1 P0 foundation

| # | Fix | Evidence | Target | Where | |
|---|---|---|---|---|---|
| F16 | **SUDDEN DEATH, COMPLETE and FAILURE are not prewarmed in Full motion.** | Table below | Table below | `prewarm.inl` `make_state` cases 9 to 11 | MUST |
| F17 | **The prewarm lets go of its glyphs when its key changes.** | At 4:3, after a character locks in, 1,241 glyphs are rasterised a second time in 126 of 329 runs (1440x1080: 30 of 74; Vulkan: 24 of 74), and those matches start with the prewarm unfinished (`pw=0` on the first match frame in 121 of 284, 30 of 74, 24 of 74 runs). Never at 16:9, 16:10, 21:9, 4K or 2560x1440 | `pw=1` on the first match frame in every run of every set. After the boot prewarm, `pwg` never rises by more than 100 on a lock-in unless the resolution, fonts or HUD scales changed | `prewarm.inl` `reset()` clears `keep`, and `add_need` only refills it for glyphs that are new, so after a re-key nothing is held and the atlas drops the bakes the next time it needs room | MUST |
| F18 | **The budget does not measure the ink pass** (ruling 2). | `ink_begin_frame` runs before `t0` in `redesigned_ui.cpp` `draw()`; about 300k distance-transform pixels a frame are outside `us` | `us` covers `ink_begin_frame`. The budget line also prints `ink=` (its time) and `inkq=` (jobs pending). `inkq=0` on every match frame from the first; no match frame over 0.5 ms with the ink time included | `redesigned_ui.cpp`, `ink.inl`, harness | MUST |
| F19 | **The budget proof reads one run per shot.** | The 1.218 ms frame was read as noise from one rerun; the same rerun set holds a 2.213 ms frame at the same place (`p1_r4_sudden`, run `probe_match_idle`) | `tools/rui_measure.py budget <set>` over every run's log: per event (each banner start, pause, unpause, match start) the median and max of its first three frames across runs, the count of match frames over 0.5 ms split into "state and vertex count equal the frame before" and "changed", and the `pw` and `inkq` checks of F17 and F18. `index.md` links its output | `tools/rui_measure.py`, `tools/rui_capture.py` | POLISH |

**F16 in numbers.** Cost of the first frame on which the band is drawn (the frame after the banner's first, in Full motion), every run in the capture sets:

| Banner | 4:3 sets (1080p D3D12, 1440x1080, Vulkan, rerun) | 16:9, 16:10, 21:9, 4K | Reduced and Off (4:3) |
|---|---|---|---|
| SUDDEN DEATH | 2.496, 1.565, 1.218, 1.663, 2.753, 2.213, 3.160 ms; and 0.105, 0.192, 0.198, 0.437 ms | 0.157 to 0.230 ms (8 runs) | 0.010 to 0.025 ms (8 runs) |
| COMPLETE | 1.391 ms; 0.234 ms | not captured | not captured |
| FAILURE | 1.469 ms; 0.157 ms | not captured | not captured |

The frames either side cost 0.01 to 0.06 ms. Of the 116 match frames over 0.5 ms in the whole round (0.008% of 1.48 million), 106 have the same state and vertex count as the frame before them and fall at scattered places, which is what preemption looks like when the harness runs probes side by side. Of the other ten, nine are this frame. Noise does not pick the same frame nine times.

Listed, not scored: three READY starts of 709 have one frame over budget on their third or fourth frame (0.61, 0.82 and 4.80 ms, in three different sets). Each is a single run, so under the rule of F19 they are read as preemption during the stage's own loading; the budget tool should show whether they come back.

Cause, from the code: `banners::draw` takes the animation frame as `min(match_banner_frame, frames shown)`, and frames shown is 0 the first time a banner is seen. The prewarm draws cases 9 to 11 once, so in Full motion the band's reveal is 0 and no text is laid out; the probe records nothing. READY escapes because its case has a second iteration. In Reduced and Off the band is at full reveal on frame 0, so the probe does record the letters, which is why those modes cost 0.01 ms. In Full the new letters at 148u are rasterised on first use (the 0.16 to 0.23 ms seen at 16:9), and at 4:3, where the atlas is fuller (1,786 glyphs prewarmed against 1,501), adding them sometimes makes the atlas grow, which is the 1.2 to 3.2 ms.

Target for F16: the first drawn frame of SUDDEN DEATH, COMPLETE and FAILURE in Full motion costs no more than 0.10 ms above the median of the ten frames after it, and never over 0.5 ms, in each of at least five runs per banner, at 4:3 1080p, 1440x1080, 16:9, 4K and on Vulkan. Add a real or forced COMPLETE and FAILURE burst to the 16:9 and 4K sets. Give every prewarm state that has an entrance a second iteration, or drive the band at its resting frame; then check the same for any other state whose first frame draws nothing.

### 3.2 Match HUD

| # | Fix | Evidence | Target | Where | |
|---|---|---|---|---|---|
| H27 | **The lens is empty on Vulkan.** | `p1_r4_vk/rui/hud_lens_plate.png`: inside 54u of the ring centre every pixel is the stage's `#0A0A0A` (mean 10, 10, 10; spread 0.1); `hud_lens_top.png` shows the fire behind the ring and no Fox. D3D12, same frames: Falco and Fox on a black disc | On every backend the capture tool offers (`d3d12`, `vulkan`, `d3d11`), `hud_lens_plate.png` and `hud_lens_top.png` at 4:3: inside 54u of the ring centre at least 40% of pixels are the black backdrop (max channel 3 or less) and the pixel standard deviation is at least 30; and inside that circle the picture differs from D3D12 in under 2% of pixels at a threshold of 24. If a backend cannot draw the game's lens picture, the overlay fills the ring with an `ink-900` disc and the fighter's stock icon at 68u, sharp-bilinear (DIRECTION.md 6.10, round 4); the target is then that disc and icon, never the stage | `gx_vulkan.cpp` (the magnifier's picture), or `hud.inl` for the stand-in | MUST |
| H28 | **Four-player HUD over 3k vertices with a lens up.** | `p1_r4_slippiws`, run `probe_match_cpu4_brinstar`: highest HUD-only frame 2,948 with no lens, 3,128 with one, 3,168 with two. `hud_lens_four` at 16:9 is 2,944 with one lens and no chips | HUD-only frames at or under 3,000 vertices in that run at 16:9 and Slippi 16:9, with two lenses and four delta chips up. The ring is three circles; fewer segments or one textured quad from the ink cache is enough | `hud.inl` ring | POLISH |

Must not regress: everything in section 2 marked fixed, and everything round 3 marked fixed.

### 3.3 Banners

No open items in what the player sees; the frames are pixel-identical to round 3 apart from the first-frame outline. F16 is scored under P0. B13 is carried.

### 3.4 Pause

No open items. P21 is carried.

---

## 4. Rulings

1. **Prewarm work on menu frames: acceptable for P1; menus get their own budget, binding from P2.** Measured over 858 runs: the boot prewarm finishes 108 to 132 frames after the first menu frame (median per set; about 2 s), with a median of 4 to 7 frames over 0.5 ms; the worst of them is 2.1 ms at 4:3 and 3.9 to 4.0 ms at 16:9, 16:10, 21:9, 4K and 2560x1440 (median across runs; single runs reach 5 to 14 ms, which is preemption). Entering character select costs one frame of 1.6 to 2.0 ms and stage select one of 0.9 to 1.0 ms, as in round 3 (1.6 and 1.1). Round 3's main menu peaked at 0.63 ms. So the prewarm moved 3.2 ms of READY onto a static menu, which is the right trade: nothing is being timed by the player there. But 4 ms is a whole frame at 240 Hz, and character select is a screen where a flick is timed. The budget, now in DIRECTION.md section 5: steady state 0.5 ms on every screen; one-off work may take a menu frame to 2.0 ms at 1080p and 1440p and 3.0 ms at 4K, never more; at most 8 frames over 0.5 ms in the 150 frames after boot, at most 2 on a screen entry and 1 on a lock-in; never two frames over 0.5 ms within four consecutive frames; the font atlas is created at the size the prewarm needs and does not grow after frame 150. Today's 3.9 to 4.0 ms frames fail that. The fix (size the atlas up front, one glyph over 200 px per frame) belongs to P2 with the screens it protects.
2. **Ink dilation: yes, the budget includes it.** The budget is the overlay's cost on the frame, and a distance transform of 300k pixels is the largest single piece of work the overlay can do in a frame. A number that leaves it out proves nothing about the frames where the queue is not empty. Inside a match the queue must be empty: every outline a match can show is in the prewarm. F18.
3. **73:60 and stretched pictures taken as 4:3 for the top keep-out: accepted.** The error moves the 190u window to 173u in the 73:60 picture and widens it when stretched. It cannot cause an overlap: the timer's fill spans 97u left to 94u right of the centre line and its outline ends at y 95u, and the game's own top position, by symmetry with its bottom one (centre near y 905u in round 3's captures), already puts the ring's edge near y 105u, so the top clamp only moves the lens about 4u. A lens between 173u and 190u out sits 4u higher than the rule says and is still 10u clear of the timer. No host API change for this.
4. **The 1.218 ms frame is not noise.** See F16. A single rerun is not evidence either way; F19 makes the next round's proof read every run.
5. **The vertex budget stays at 3k and counts lens marks.** The number was written before the lens ring existed, and the time cost is nil, so I considered moving it. I am not: a budget that moves when it is missed is not a budget, and 170 vertices is a small ask.
6. **The y 800 floor puts the lens on the stage floor. Kept, and put to Carl.** With the camera at its lowest the main platform's top is near y 820u, so a lens clamped to 660 to 800u sits where a fighter stands at the ledge: `burst_hud_last_stock_01` has CP1's lens on the right ledge touching Jigglypuff, `burst_hud_eliminated_01` has CP2's on the main platform. I set that constant and it is delivered as written. The game's own position (centre near y 905u) covers the ledge-hang zone and the HUD instead, so every position costs something; this one keeps both the fighter in the lens and the digits readable. It is a trade a player should choose, so it is now decision 8 in DIRECTION.md section 10. It does not block the close.

---

## 5. Spec changes made in DIRECTION.md

All marked "round 4".

- **3.2** Prewarm: covers every banner in every motion mode; what it rasterised stays held until the match ends; the prewarm and the ink queue are finished before the first match frame.
- **5** Budget: the measured time includes the ink pass; the menu budget of ruling 1; the HUD's 3k vertices count lens marks.
- **6.10** Off-screen fighters: the lens picture is part of the mark on every backend, with the stand-in when a backend cannot draw it; the 4:3 assumption of ruling 3; a pointer to decision 8.
- **9** Budget evidence: every match frame of every run counts; what is read as preemption and what is not.
- **10** Decision 8 for Carl: where the lens sits when its fighter is below the frame.

DIRECTION.md is not marked closed and the Phase 2 brief is not written, because P1 did not close. The menu budget is in section 5 so P2 can start from it.

---

## 6. Is P1 closed at 100?

No. Four blockers, each with its pass condition in section 3:

1. **F16** (MUST): SUDDEN DEATH, COMPLETE and FAILURE prewarmed in Full motion. First drawn frame within 0.10 ms of the frames after it and never over 0.5 ms, five runs per banner, at 4:3 1080p, 1440x1080, 16:9, 4K and Vulkan.
2. **F17 and F18** (MUST), proven by **F19**: `pw=1` and `inkq=0` on the first match frame of every run in every set; no lock-in re-rasterises more than 100 glyphs; `us` includes the ink pass and no match frame is over 0.5 ms in two or more runs at the same event and frame.
3. **H27** (MUST): the lens shows its fighter (or the stand-in) on Vulkan and D3D11: at least 40% black backdrop and a spread of at least 30 inside the ring, under 2% different from D3D12.
4. **H28** (POLISH): four-player HUD frames at or under 3,000 vertices with two lenses, at 16:9 and Slippi 16:9.

With those delivered on one build, the eight aspect sets recaptured, and nothing new found, P0 and HUD reach 100 and P1 closes. Pause and banners are at 100 now.

Carried, not blocking as long as they stay listed:

- H22 set score on a real route (ranked-set round).
- B13 COMPLETE and FAILURE on real routes (1-P round).
- P21 blade slide-out while the camera moves (needs stick state; P2).
- Stamina and Nana on real routes.
- Training live panel restyle (P3).
- The menu frame budget of ruling 1 (P2).
- HUD fade has no 16:9 capture: in `walkoff4+ov:fade` the fighter never crosses its own plate at 16:9, so `burst_hud_fade_in` and `burst_hud_fade_out` exist only at 4:3. Add a 16:9 route with the next set.

## 7. Seen while checking, outside the overlay

- **Vulkan shows the stage untextured on scattered early frames.** `p1_r4_vk` `burst_match_ready` frames 02 and 08 have grey platforms and no backdrop (21.6% of the picture differs from D3D12), frames 07 and 12 partly (4 to 5%); `burst_hud_stock_console` frame 02 has the same (14%). The overlay on those frames is identical. This and H27 look like the same family of Vulkan picture faults; worth one look by whoever owns `gx_vulkan.cpp`.
- `melee_port_crash.dmp` in the repo root is from 16:58, before this round's build. All 858 runs of this round exited 0.
