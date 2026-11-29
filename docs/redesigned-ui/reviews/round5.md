# Main Stage review, round 5

2026-11-29. Scope: P0 foundation and P1 match surfaces (HUD, banners, pause). Commits `cf5da64b`, `276716e7`, `ccfc7926`, `bb9d9b2f`, `b60fe47f`. All fourteen capture sets come from one build (`melee_source.exe` built 00:29:26; checked in every `index.json`).

**Verdict.** Not closed. 98, no cap. Five of the six round-4 items are done and proven: the band banners' first frame (F16), the prewarm holding its glyphs (F17), the ink pass inside the measured time (F18), the budget read over every run (F19) and the four-player vertex count (H28). The sixth, the Vulkan lens (H27), shows its picture now, but by making the frame wait 14 to 19 ms for a pipeline in the middle of a match. That is the one thing decision 18 forbids, so it is not accepted (H29). The mask quads that fixed H28 brought four small faults of their own, the largest being soft rims at 1440p and 4K (H30). Two items stand between P1 and 100; section 6 lists them.

The good news for decision 18 is in section 4: measured one run at a time, a HUD frame costs the overlay 0.015 ms (median) and never more than 0.16 ms in 57,044 match frames, and with the overlay on the game's own thread does less work per frame than with it off.

## How this was checked

**Read.** The five commits in full: `banners.inl`, `prewarm.inl`, `redesigned_ui.cpp`, `ink.inl` (the new `RingTiles`), `hud.inl`, `gx_vulkan.cpp` (the wait, the worker, the recipes), `tools/rui_measure.py budget`, `tools/rui_capture.py`. Also `gx_d3d12.cpp` and `gx_d3d11.cpp` for how they treat a pipeline that is not built yet, and `pc_settings.cpp` for the overlay's scale above 1080p.

**Measured with my own code** (not `tools/rui_measure.py`; its `budget.md` was then read as a cross-check and agrees on runs, frames and every check):

- Budget: every `rui-budget` line of every run of the fourteen sets: 1,109 runs, 1,831,462 frames, 968,027 match frames. Each event (banner start, pause, unpause, match start) lined up across runs for its first 40 frames; each frame over 0.5 ms classed by whether its state and vertex count equal the frame before; the ink time and queue on every match frame; the prewarm's glyph count across every restart.
- Lens picture: inside 54u of the fitted ring centre, the share of backdrop pixels, the spread, and the difference from D3D12, in the stills and in every frame of `burst_hud_lens_plate` and `burst_hud_lens_top` on Vulkan and D3D11, with round 4's Vulkan set as the control.
- Ring: centre, colour band and outline from ray profiles in the lens stills of ten sets. Stock rows: the step from icon to icon, exact to the pixel, from the art itself. Rims: raw pixel runs across discs and rings at 1080p, 1440p and 4K, both rounds.
- Regression: every still and burst frame of eight sets diffed against round 4's (1,236 pairs at 4:3, 601 to 637 at 1440x1080, 16:9 and 4K, fewer in the rest), with the stock rows and lens rings separated from everything else; every Vulkan and D3D11 shot and burst frame diffed against D3D12 (750 pairs each).

**Captured myself** (`tools/rui_capture.py`, hidden and fast, the same build):

- `p1_r5_1610_j1`: the 16:10 set again with `--jobs 1` (79 runs, one at a time), because the parallel 16:10 set flagged two frames.
- `p1_r5_vk_j1`: the Vulkan lens shots one at a time on a cold shader cache (37 runs), and `p1_r5_vk_j1_warm`: the same 37 runs as second sessions on the caches the first left.
- `p1_r5_ab_j1`: eight match shots with the overlay on and off, one at a time (15 pairs of runs).

**Looked at** (crops enlarged with code): the three new band banners stepped frame by frame at 4:3, 16:9 and on Vulkan; the lens stills on Vulkan and D3D11; `hud_lens_four` at 16:9, 4:3 and Slippi widescreen; stock rows at 1080p, 1440p and 4K against round 4; the stock loss stepped through its split; the Vulkan burst frames that differ from D3D12.

**Not opened:** the menu, character-select and stage-select stills (not in scope; they changed with the live-3D commits, which are reviewed elsewhere).

---

## 1. Scores

| Surface | Round 4 | Round 5 |
|---|---|---|
| P0 foundation | 99 | **100** |
| Match HUD | 97 | **97** |
| Banners | 100 | **100** |
| Pause | 100 | **100** |
| **Overall** (HUD 25, banners 5, pause 5, P0 at 10) | 98 | **98** (98.3) |

No hard cap applies.

| Category (max) | P0 | HUD | Banners | Pause |
|---|---|---|---|---|
| 1 Legibility and hierarchy (20) | 20 | 20 | 20 | 20 |
| 2 System fidelity (15) | 15 | 15 | 15 | 15 |
| 3 Layout and composition (15) | 15 | 15 | 15 | 15 |
| 4 Motion and responsiveness (15) | 15 | 15 | 15 | 15 |
| 5 Melee identity (10) | 10 | 10 | 10 | 10 |
| 6 State coverage (10) | 10 | 10 | 10 | 10 |
| 7 Craft (10) | 10 | 8 | 10 | 10 |
| 8 Safety and budget (5) | 5 | 4 | 5 | 5 |
| Total | 100 | 97 | 100 | 100 |

The HUD won back three points (the lens picture on every backend, the vertex count) and lost three new ones. One line of evidence per deduction:

- **HUD, safety and budget.** On Vulkan with a cold shader cache the first lens of a session stops the render thread for 14.0 to 19.1 ms (29 runs, one at a time, on a Ryzen 7 7800X3D and an RTX 5090; 9.0 to 29.3 ms in the 60 lens runs of `p1_r5_vk`). It happens inside a match, on the frame a fighter leaves the screen. H29.
- **HUD, craft (2).** The mask quads are built in 1080-high layout units, so at 1440p and 4K they are magnified: across a stock disc's rim at 4K the pixels run 99, 95, 87, 65, 29, 10, 9, 8 where round 4 ran 99, 72, 29, 8 (`pause_fod.png`, y 1700); across the lens ring 15, 29, 59, 117, 207, 255 against 15, 133, 252, 255. And three smaller things from the same change: four-player stock rows at 16:9 step 34, 34, 33 px; the dying stock icon shifts a fraction of a pixel on the frame it splits; the mask table refuses new masks after 48. H30.

---

## 2. Round-4 items

| # | Status | Proof (my measurements) |
|---|---|---|
| F16 band banners prewarmed in Full motion | **fixed** | 182 starts of SUDDEN DEATH (70), COMPLETE (56) and FAILURE (56) in fourteen sets: the first drawn frame costs at most 0.069 ms, at most 0.030 ms above the median of the ten frames after it, and no frame of the first twelve is over 0.5 ms. Six runs per banner in each of the 4:3 1080p, 1440x1080, 16:9, 4K, Vulkan and D3D11 sets, four to six in the others. One at a time (`p1_r5_1610_j1`): at most 0.023 ms. Round 4: 1.2 to 3.2 ms in 9 of 15 runs at 4:3 |
| F17 prewarm holds its glyphs | **fixed** | `pw=1` on the first frame of all 1,064 match starts (round 4: `pw=0` in 121 of 284 at 4:3). 1,077 prewarm restarts after the boot one (a re-key, as at a lock-in): each rasterised 0 glyphs (round 4: 1,241) |
| F18 ink pass inside the budget | **fixed** | `ink_begin_frame` is after `t0`; the line prints `ink=` and `inkq=`. `inkq=0` on all 968,027 match frames, the first included (the "x12" count of `b60fe47f` closed the last one). The ink pass with an empty queue takes under 0.002 ms on 99.96% of match frames |
| F19 budget over every run | **fixed** | `tools/rui_measure.py budget` reads every run, reports events, band banners, the `pw`, `inkq` and restart checks and vertices by lenses; `index.md` links it. Its counts equal mine in every set. It did its job at once: it flagged two frames in the 16:10 set (ruling 3) |
| H27 lens picture on Vulkan and D3D11 | **picture delivered; the way it is delivered is not accepted (H29)** | `hud_lens_plate`, `hud_lens_top`, `hud_offscreen_human` on Vulkan and on D3D11: 53.7%, 61.9%, 50.7% backdrop, spread 52.8, 52.3, 50.8, and 0.00% of pixels different from D3D12 inside the ring. Every ring frame of both lens bursts: 0.0% different, except the first frame of the top lens on Vulkan (0.8%). Round 4's Vulkan set, same code: 0.0 to 5.9% backdrop, 43 to 87% different. This is the first D3D11 set of any round: all 50 stills are within 0.0032% of D3D12 |
| H28 four-player HUD within 3k vertices | **fixed; the masks need a second pass (H30)** | `probe_match_cpu4_brinstar` at 16:9 and at Slippi 16:9: highest HUD-only frame 1,540 with no lens, 1,536 with one, 1,480 with two (round 4: 2,948, 3,128, 3,168). The unit test's worst case (four players, two lenses, four delta chips, stand-in icons) prints 1,100 |

**A correction to round 4.** I wrote that the lens "is empty on Vulkan". Round 4's own Vulkan burst says otherwise: the ring is empty on its first frame (`burst_hud_lens_plate_02`, 0% backdrop) and has its picture from the next (54%). The stills caught the empty frames because a fast run passes several frames in the 20 ms the worker takes. The fault was one or two frames without a picture, once per cold cache. That matters for H29: the cure costs more than the fault did.

**Nothing else regressed.** Against round 4, in eight sets, every difference is in a stock row or a lens ring, except: at most 260 pixels a picture (93 at 4:3) along the slanted stems of large glyphs, where this round is the cleaner one (the outer pixel of the R in READY now falls off 60, 100, 153, 204 where round 4 held 202, 202, 202, 204); and the first frame of `burst_match_ready`, which is the select screen. The pause stills are unchanged outside the stock rows in every set, so P22 and P23 stand as measured in round 4. The lens ring sits at centre y 729.7 to 729.9u (bottom) and 179.2 to 179.5u (top) in all ten sets measured, as in round 4.

**The ring is now its nominal size.** Its colour band runs from 60.68 to 60.73u out to 66.75 to 66.80u in every set (nominal 60.75 to 66.75u); round 4's stroked ring was 0.6u smaller (60.11 to 66.18u). The outer edge is therefore at 69.8u: 799.5 to 799.7u at the bottom, inside the y 800 line, and 109.4 to 109.7u at the top, 0.3 to 0.6u over the y 110 line and still 14u clear of the timer. Within the 4u tolerance; listed, not scored.

---

## 3. Fix list

MUST blocks 100. POLISH blocks 100 too.

### 3.1 P0 foundation

No open items. The menu-frame budget of round 4's ruling 1 is P2's first item, and it is larger than round 4 knew (ruling 4).

### 3.2 Match HUD

| # | Fix | Evidence | Target | Where | |
|---|---|---|---|---|---|
| H29 | **Nothing waits inside a match: the Vulkan lens.** | `p1_r5_vk_j1`: "built a pipeline for a draw of this frame's EFB copy in 14.0 ms" to 19.1 ms, once in each of the 29 runs that show a lens, on the frame `off` first leaves 0. `p1_r5_vk`: 9.0 to 29.3 ms in 60 runs. Second sessions (`p1_r5_vk_j1_warm`): none in 37 runs; the recipes the first session saved (64 to 112 of them) are built at boot in about 11 ms | Table below | `gx_vulkan.cpp` `pipeline()`; `hud.inl` if the stand-in is used; `tools/package_release.py`, `tools/package_linux_release.py` | MUST |
| H30 | **The ring and disc masks are not on the pixel grid.** | Table below | Table below | `ink.inl` `RingTiles`, `ring()`; `hud.inl` stock row, `draw_stock_half` | POLISH |

**H29 targets.** All on Vulkan with a cold shader cache (every capture run is one), captured with `--jobs 1`:

1. The backend builds no pipeline on the render thread between a match's first and last frame. It counts them and prints the count at exit; the count is 0 in every run of the set.
2. In every frame of `burst_hud_lens_plate` and `burst_hud_lens_top` that has a ring, inside 54u of its centre there is either the picture (round 4's H27 test: at least 40% backdrop, spread at least 30, under 2% different from D3D12) or the stand-in of 6.10 (an `ink-900` disc and the fighter's stock icon at 68u). Never the stage. The stills still pass the H27 test.
3. A release's first session shows the picture on the lens's first frame: the packaging warm run passes through an off-screen fighter, so the lens's recipe is in `vk_recipes.shipped.bin` for every sample count and upscaling state the release prewarms. Proof: a fresh user directory seeded with the shipped file, the two lens bursts, no stand-in frame and no pipeline built in the match.
4. D3D12 and D3D11 lens frames stay pixel-identical to this round's.

Two ways to get there, either is fine. Draw the lens with a pipeline that already exists until its own arrives, as D3D12 does for every draw ("approximate shading until the worker delivers", `gx_d3d12.cpp`): then the picture is there from frame one and no stand-in is needed. Or keep the skip that the backend uses for everything else and tell the overlay the lens was skipped, so it draws the stand-in.

**H30 in numbers.**

| Fault | Evidence | Target |
|---|---|---|
| a. Masks are magnified above 1080p. The overlay is laid out in 1080-high units above 1080p and drawn through the framebuffer scale (`pc_settings.cpp`, `g_frame_ui_scale`); glyphs and strokes follow that scale, a hand-made texture does not. `RingTiles` builds at layout size, so a mask is drawn 1.33x at 1440p and 2x at 4K | Pixel runs across a rim, round 4 then round 5. Stock disc, 4K: 99, 72, 29, 8 then 99, 95, 87, 65, 29, 10, 9, 8. Stock disc, 1440p: 99, 88, 20, 8 then 99, 82, 47, 14, 8. Lens ring, 4K: 15, 133, 252, 255 then 15, 29, 59, 117, 207, 255. At 1080p both rounds have one or two blended pixels | A mask is built at its radius times the framebuffer scale and drawn texel for pixel. At 1440p and 4K a row through a stock disc's rim (`pause_fod.png`) and a ray through the lens ring (`hud_lens_plate.png`) have at most two pixels between the two flat values |
| b. Icons are rounded one by one, so the gaps in a row differ | `pause_four.png` at 16:9: steps of 34, 34, 33 px on all four plates (nominal 33.6; round 4 was even at 33.6) | The step is rounded once, in screen pixels, and every icon is placed from it: equal steps within a row in the four-player stills at 16:9, 4:3, 1440p and 4K |
| c. The whole icon is drawn on a rounded centre, its two halves on the unrounded one | `burst_hud_stock_console`, frame 02 against frame 01, over the left half of the dying icon's art: mean difference 25.0 (round 4: 0.10) | Under 1.0: the halves start where the icon stood |
| d. The mask table holds 48 masks for the whole session and never lets one go (`RingTiles::get`; `reset()` runs only when the context is torn down). Each new picture size, stock scale or fighter adds some. After 48, every new ring and disc is a stroked circle again and H28's saving is gone, with no sign of it | Read in the code; not reachable in a capture run | The table never refuses: masks of an old picture size go when the prewarm re-keys, and the least recently used goes when it is full. A unit test asks for 60 radii and then draws the worst four-player frame: still at or under 3,000 vertices |

Kept from this change: the icons on whole pixels. In round 4 each icon of a row sampled its art at a different sub-pixel offset and no two were the same picture; now every icon in a row is identical. That is worth the half pixel.

### 3.3 Banners

No open items. B13 is carried.

### 3.4 Pause

No open items. P21 is carried.

Must not regress: everything section 2 marks fixed, and everything rounds 3 and 4 marked fixed.

---

## 4. Rulings

1. **The Vulkan wait is not accepted.** Decision 18 says no frame of the game is ever later than with every upgrade off. The wait is in the backend, so it happens with the overlay off too, but it did not exist before this round and it was added for this UI. It is 14 to 19 ms on the fastest hardware there is; on a handheld it will be several frames, at the moment a player is launched. It also breaks the backend's own rule, written just above it in the same function: a pipeline that is not built goes to the worker and the draw is skipped, because "compiling it here held the whole frame". The same build shows that rule at work on the same cold cache: the KO blast is missing on its first frame on Vulkan (section 7) and nobody made the frame wait for it. The lens gets the same treatment, plus a stand-in so the ring never frames the bare stage, plus a shipped recipe so a release never needs the stand-in.

2. **Decision 18, restated for the overlay.** The working reading in section 10 becomes this, now in DIRECTION.md section 5:
   - **The floor, measured.** One run at a time (`p1_r5_1610_j1`, 57,044 match frames): a HUD frame costs the overlay 0.015 ms at the median, 0.033 ms at the 99th percentile, 0.134 ms at most. A pause frame: 0.033 and 0.156 ms. A banner frame: 0.017 and 0.141 ms. No match frame is over 0.16 ms. These are the baseline. The ceilings of section 5 stay (0.5 ms on any frame, 0.15 ms for the HUD); a later round that moves a median up by more than a fifth says why, line by line.
   - **Nothing waits.** Inside a match nothing done by or for the overlay may block a frame: no pipeline or shader built on the render thread, no font atlas growth, no outline dilated. What is not ready is skipped and a stand-in is shown.
   - **On against off.** Fifteen pairs of runs, same script, one at a time (`p1_r5_ab_j1`): with the overlay on, the simulation thread's work per frame is lower in every pair, by 0.18 to 0.75 ms (median 0.37): the game step by 0.02 to 0.16 ms, the rest in decoding and submitting the game's own HUD and menus, which are not drawn. So on the simulation thread the overlay is a net saving. The 99th percentile of the same figure is higher in every pair, by 0.25 to 2.85 ms (median 1.15). The overlay's worst match frame is 0.16 ms, so that is not the match: it is the work on menu frames, where the prewarm alone has twenty frames of up to 4.4 ms (ruling 4).
   - **What is still missing.** The snapshot's own time on the simulation thread is not printed (the line has it only for the live fighter). The pair above bounds it from the outside; P2 adds `sim=` to the line, because the select screens publish far more than a match does.

3. **The frames over budget in the parallel sets are the capture machine, and the rule that scores them changes.** The fourteen sets hold 187 match frames over 0.5 ms (0.019%), 180 of them with the state and vertex count of the frame before. The 16:10 set has two at the same place, the 23rd frame of READY, in two runs, which by section 9 as written is scored; the engineer captured the set again and it was clean. One rerun was not evidence in round 4 and it is not now, so I settled it three ways. First, the ink pass with an empty queue is a few instructions, and on 53 match frames it measures 0.05 to 1.5 ms: the machine takes the thread away about a hundred times per second of overlay time. Second, the three sets that ran few games side by side (`four169`, `four43`, `sudden`: 203,642 match frames) have none over 0.5 ms. Third, the same 79 runs one at a time: none over 0.5 ms in 57,044 match frames, the worst 0.156 ms, and no frame of READY's first forty over 0.105 ms in 66 starts. With about thirty stray frames spread over the first 600 frames of 79 matches, two landing on one frame is an even bet. Section 9 now says: the budget is read from sets captured with `--jobs 1`; a parallel set's report is a first look, and what it flags is settled by the serial set, not by a rerun.

4. **The prewarm on menu frames is three times over the menu budget, and it is P2's first job.** Round 4 measured it without the ink pass. With it (F18): in the first 150 frames, 20 to 27 frames over 0.5 ms (median per set; round 4 read 5 to 6), the worst 4.4 to 5.7 ms (4.44 ms one at a time; 3.6 to 5.3 ms of it is outline dilation), and every run has two such frames within four. The budget allows 8 frames, 2.0 ms (3.0 at 4K) and never two within four. Entering character select costs 1.2 ms and stage select 0.7 ms one at a time (1.7 and 1.0 in the parallel sets), inside their allowance. Round 4's ruling stands: this binds from P2 and is not scored in P1. Under decision 18 the fix is not to spread it thinner but to take it off the frame: the dilation is plain arithmetic on a copied bitmap and belongs on a worker thread.

5. **The whole-pixel stock icons stay** (H30, last paragraph), once the step is rounded.

6. **The 3k vertex budget stays where it is.** The HUD now peaks at 1,540. The 1,460 left over is not an allowance for new marks; the Training live panel and the time and coin rows come out of the same 3k and are counted when they are built.

---

## 5. Spec changes made in DIRECTION.md

All marked "round 5".

- **5** Decision 18 restated for the overlay: the measured floor as the baseline, nothing waits inside a match, how on against off is read, the simulation-thread figure that P2 adds.
- **6.10** Stock icons sit on whole screen pixels and the step between them is rounded once. Masks are built in screen pixels. The lens never waits for its pipeline; the stand-in covers the frames before it is ready.
- **9** Budget evidence is read from sets captured one run at a time; a parallel set's report is a first look.
- **10** Decision 18 points to its restatement.

DIRECTION.md is not marked closed and the Phase 2 brief is not written, because P1 did not close.

---

## 6. Is P1 closed at 100?

No. Two blockers, each with its pass conditions in section 3:

1. **H29** (MUST): on Vulkan with a cold cache no pipeline is built on the render thread inside a match; the lens shows its picture or the stand-in, never the stage; the lens's recipe ships.
2. **H30** (POLISH): masks built in screen pixels (at most two blended pixels across a rim at 1440p and 4K), equal steps in a stock row, no shift when a stock icon splits, a mask table that never refuses.

With those delivered on one build, the Vulkan and 16:10 sets captured with `--jobs 1`, the other sets recaptured, and nothing new found, the HUD reaches 100 and P1 closes. P0, banners and pause are at 100 now.

Carried, not blocking as long as they stay listed:

- H22 set score on a real route (ranked-set round).
- B13 COMPLETE and FAILURE on real routes (1-P round). The forced shots of this round time their entrance in every set; the routes are still owed.
- P21 blade slide-out while the camera moves (needs stick state; P2).
- Stamina and Nana on real routes.
- Training live panel restyle (P3).
- The menu frame budget (P2, ruling 4), and `sim=` on the budget line (P2, ruling 2).
- HUD fade at 16:9. Asked for in round 4 and not delivered: `burst_hud_fade_out` fails in the 16:9, 4K and Slippi sets ("anchor ev:unfade never reached") and no run of those sets has a faded plate. Add a 16:9 route where the fighter crosses its own plate; with the next set, this time.
- Decision 8 (where the lens sits below the frame) is still Carl's to answer.

## 7. Seen while checking, outside the overlay

- **Vulkan skips an effect's first frame on a cold cache.** `p1_r5_vk` `burst_hud_stock_console_02` and `burst_hud_lens_plate_17` have no KO blast where D3D12 has it (14.2% of the picture differs); the next frame has it. `burst_match_ready_02` still shows the stage untextured (21.6%), as in round 4. This is the backend's skip rule working as written. D3D12 draws such frames with a stand-in pipeline instead, which is the better behaviour and is what H29 offers for the lens.
- The split halves of a lost stock icon are 16-sided (`draw_stock_half`); beside the mask discs the corners show at 500%. Not new and not scored; worth doing with H30 while the file is open.
