# Live 3D review, phase L-A

2026-11-28. Scope: phase L-A of `live-3d.md` (one fighter in door 1, locked, D3D12, offline VS select). Commits `501443a7`, `2a36b6f6`, `ab5c802d`, `6ebea4da`, `890f2068`. The implementer's evidence is in `captures/rui/live3d/` (taken 14:42; `melee_game.dll` built 14:36, `melee_source.exe` rebuilt 14:46 for the include fix). My own runs are in `captures/rui/live3d_review/` (same executable, hidden, private folders; the scripts are in its `_scripts/`).

**Verdict.** The proof holds: **76**. The engine draws the real fighter, the host cuts it out at the window's resolution, the overlay shows it, and offline it changes nothing a match can see. Seven of the nine criteria pass, one passes after a reword (6), one is not proven (7: the cost of the draw itself was never measured, and by my wall-clock runs it is about 0.5 ms a frame per fighter, three times what section 6 allowed for it). Six items must be fixed before L-B builds four doors on this, and one fault that L-A did not cause must be fixed with them: the Redesigned select changes cursor logic and hit boxes per seat inside console sessions.

## How this was checked

**Read.** Every line of `sourceport/game/shim/mu_live3d.c` and `mu_live3d_abi.c`, `port/runtime/gx/live_view.h`, the five commits' diffs of `gx_core`, `gx_d3d12.cpp`, `menus.inl`, `redesigned_ui.cpp`, `mu_redesigned_ui.h/.c`, the `mncharsel.c` and `lbheap.c` call sites in the patched tree, `tools/live3d_probe.py`. Around them: `h_disc_read` and its layers, `h_console_seed`, `css_join_tick`, `friends_handoff_tick` (`port/app/source_host.cpp`), `mu_rui_css_active`, `mu_rui_sync_css_bounds`, `LObjReplaceAll` and `LObjAmnesia` (`lobj.c`), `lbAnim_8001E6D8`, `ftParts_8007487C`, `resolve_efb`, `execute_copy`, the True widescreen rule in `gx_shader.cpp`.

**Checked with my own code.**

- `nm -u` on `mu_live3d.c.obj`: the complete list of what the module links against.
- The two digest files compared whole, all 2,600 rows and every column, not through `digest_compare.py` (which reads match frames only).
- Pixel statistics of the game-only captures; luminance of the model inside its matte against the portrait.

**Ran, hidden** (63 runs, `captures/rui/live3d_review/`): 1440p; 4:3 in a 16:9 window and in a 4:3 window; True widescreen fitted to 16:10, 21:9 and 32:9; game-only pictures at 4:3, 21:9, 32:9 and with MSAA 8; MSAA 4 and 8; internal resolution forced to x1 at 1080p and x2 at 4K; D3D11; leave the select and come back; wall-clock cost per frame with the feature off, loaded but not drawn, drawn, drawn with Motion Off, and at 4K with MSAA 8; a still-model matte burst under each upscaler. `port_redesigned_ui_test`: all checks pass.

**Looked at** (enlarged crops): `c1_sheet.png`, `c3_swap_sheet.png`, `c9_sheet.png`, Fox and Falco at 1080p, Fox at 1440p, with MSAA 4, at internal x1, and the select at five aspects.

**Could not check here:** DLSS, XeSS and FSR (this build has none of the three: "built without the Streamline SDK", "libxess.dll not found", "FSR is not installed"); Vulkan (the build tree has no shader compiler, the run fell back and stopped; live 3D is off there anyway); HDR; GPU time; a console session joining mid-visit (needs two instances; read, not run).

---

## 1. Score

| Category | Max | Score | One line of evidence |
|---|---|---|---|
| Architecture and fit to the spec | 20 | 17 | Built as 3.1 says. Not done: the symbol allow-list of 5.1 (L6), the host framing table of 3.3, the stand-in for `--render-previews` of section 9, the frame buffer's alpha in the matte. |
| Display-only and netplay rules | 25 | 21 | Digests byte-identical over 2,600 frames, heaps 3 to 5 and seed equal, import list clean. Lost: the render entry point has no session check (L2), one static outside the exclusions (L6). |
| Evidence against the nine criteria | 20 | 16 | 7 pass, 1 passes reworded, 1 not proven. Criterion 3 is proven from the overlay's own debug line; the sheets agree with it. |
| Budget | 10 | 5 | The lines that were measured are far inside. The draw, the largest cost, and the GPU were not measured (L1). |
| Fallbacks and robustness | 10 | 8 | Four forced failures identical to feature-off; D3D11 stays off; re-entry clean. Lost: upscalers neither excluded nor shown to work (L5), a recreated slot texture can show for two frames (L4). |
| Picture | 15 | 9 | The real model, clean matte, seamless 120-frame loop, shadow as specified. Lost: half as bright as the portrait (L7), a soft glow behind it, resampled at 1440p (L3), the old door. |
| **Total** | **100** | **76** | |

No hard cap of DIRECTION section 9 applies: nothing delays an input, and no frame mixes vanilla and redesigned chrome.

---

## 2. The nine criteria (my verdict)

| # | Criterion | Verdict | Basis |
|---|---|---|---|
| Gate 0 | 7 MB free with four doors locked | **Pass** | 15.79 MB free of 21.44 MB, one cell (`gate0.json`; same figure at entry in every run of mine). |
| 1 | It shows | **Pass** | 58% of the rectangle differs from feature-off; alpha covers 29.9%. Falco the same route. I see Fox and Falco, whole, cut out cleanly. |
| 2 | At the window's resolution | **Pass as worded, at 1080p and 4K only in fact** | Texture 324x406 from 960x1200 (1080p), 432x542 from 960x1200 (1440p), 648x812 from 1600x2000 (4K). But at 1440p the rectangle on screen is 432 x 541.33 px starting at y 413.33, so the 542-row texture is resampled; the same at 1200 lines (16:10). And with internal resolution below the door (x1 at 1080p: 320x400 into 324x406; x2 at 4K: 640x800 into 648x812) the resolve enlarges with nearest and uneven rows. See L3 and P1. Criterion reworded in `live-3d.md`. |
| 3 | Input first, never wrong | **Pass** | Press 700, ready 702, shown 702. No frame with a model whose tag is not the door's fighter; the swap sheet shows Fox model, Fox portrait, Falco portrait, Falco model, never Fox under FALCO. Proven from the budget line (`l3show`, `l3kind`, `l3vk`), which is the overlay reporting on itself; the pictures agree. The tag check is fighter and costume, without the sequence (L4). |
| 4 | It lives | **Pass** | 121 of 121 frame pairs change; frame 0 and frame 120 identical; Motion Off: 0 change. Reduced takes the same branch and was not run. |
| 5 | Display-only, by digest | **Pass, and stronger than claimed** | `digest_on.csv` and `digest_off.csv` are the same file, byte for byte: 2,600 frames from boot, seed on every frame (it changes 64 times on the select), through select, stage select and 1,532 match frames. Heaps 3, 4, 5 and seed equal on match frame 0. The model was loaded and on show when the select was left. |
| 6 | No leak | **Fails as worded; passes reworded (ruling 4.1)** | Module blocks all returned after each of 50 take-backs. 148,384 bytes stay in the engine's object pools after the first cycle, 149,440 after the second, then nothing changes for 48 cycles. My re-entry run: heap 0 at the second entry is 15,799,712 bytes, exactly the first entry's, so the scene change returns it. |
| 7 | Budget | **Not proven** | Measured and inside: animation 0.005 ms (target 0.08), load 0.27 ms from a plain ISO (target 1.5), resolve recording 0.008 to 0.017 ms, overlay unchanged. Not measured: the draw. `live3d_sim_us` times `mu_live3d_css_frame` only; `mu_live3d_css_render` (the model's GX commands, on the simulation thread) and their execution on the render thread are in no line. My wall-clock runs put the whole of it at +0.49 ms a frame for one fighter (table in 3.1). GPU time not measured. L1. |
| 8 | Fallbacks | **Pass** | `alloc`, `late`, `mismatch`, `parse`: pixel-identical to feature-off, clean logs. Redesigned UI off: identical with the ini switch on and off. These are forced failures; a real malformed file, a real full heap and a failed texture creation were not exercised. |
| 9 | The picture underneath | **Pass, and at more shapes** | Game-only picture: one colour, (10, 15, 24), inside the picture at 16:9. Mine: the same at 4:3, 21:9 and 32:9 (the select's picture is 73:60 under True widescreen at every shape, and 4:3 without it, so the 320x400 rectangle is always inside it), and with MSAA 8 the on and off pictures are byte-identical. |

---

## 3. Blockers

Fix all of L1 to L6 and X1 before L-B's four doors are built. L7 is due with L-B's first capture sheet.

### 3.1 L1. The draw is not in the budget, and it is the cost

`l3.frame_us` is set in `l3_css_frame` only (`mu_live3d.c:622-704`). `mu_live3d_css_render` (`:724`) is not timed, and nothing times the render thread's work on those draws. `l3res` is only the time to record the resolve.

Wall clock per select frame, hidden fast runs, the difference between 7,700-frame and 1,700-frame runs divided by 6,000 (best of two each):

| Run | ms per frame | Against off |
|---|---|---|
| Feature off, 1080p | 0.492 | |
| Loaded and animated, not drawn (`FAIL=late`), 1080p | 0.496 | +0.004 |
| On, 1080p | 0.985 to 0.996 | **+0.49 to +0.51** |
| On, Motion Off, 1080p | 1.003 | +0.51 |
| Feature off, 4K | 0.492 | |
| On, 4K | 0.989 | +0.50 |
| Off / on, 4K with MSAA 8 | 0.496 / 0.995 | +0.50 |

So one fighter doubles the cost of a select frame, all of it in drawing (the animation is 1% of it), the same at every resolution (it is CPU work), and the same whether the pose moves or not. Section 6 allowed 0.08 ms on the simulation thread and 0.075 ms on the render thread per fighter. Four doors would be about 2 ms a frame.

That is affordable on a menu, but it is not what was budgeted and nobody knew. Required:

1. Budget line gains `l3draw` (simulation thread, inside `mu_live3d_css_render`), `l3rt` (render thread, the commands between a slot's two tagged copies) and `l3gpu` (a timestamp query around the same span and the resolve).
2. Criterion 7 is run again with them, at 1080p and 4K, and with MSAA 8.
3. A still model is drawn once, not every frame (ruling 4.4). Motion Reduced and Off, and the choosing state of decision 12, then cost nothing in steady state.

Section 6 of `live-3d.md` now carries a provisional ceiling (2.0 ms of CPU across both threads for four playing fighters) until these numbers exist.

### 3.2 L2. The session rule is checked in one entry point, and that one is skipped under the join lock

Rule 5.8 is a hard rule. `l3.stopped` is set only in `l3_css_frame` (`mu_live3d.c:641`). `mu_live3d_css_render` checks `l3.on`, `l3.stopped` and the slot, never the session. And in `mnCharSel_Scene_OnFrame` the join lock returns before the live call is reached:

```
mncharsel.c:7075   if (mu_css_join_locked()) { mnCharSel_804D6CF6 = 0; return; }
mncharsel.c:7098   mu_live3d_css_frame(...);
```

So from the moment a join locks the select, the host's game keeps drawing its model every frame and nothing can stop it. Drawing is not free of writes: `HSD_LObj_803668EC` frees and allocates the current-light list nodes in the pools every drawn frame, and drawn frames are not lockstep.

Today this is harmless by luck of the route: `css_join_tick` resets both seats to the boot image before anything is compared. `friends_handoff_tick` does not: it captures the host's live memory at the select (`run.spans`, hash at `source_host.cpp:2090`), and its own log says the imported state is not yet run ("no imported body is run in this milestone"). When it is, this is a desync.

Required: one guard used by both entry points (session, flags, join lock); `mu_live3d_css_render` sets `stopped` itself; the `mu_live3d_css_frame` call moves above the join-lock return. Test: a switch that makes `mu_console_active()` true from frame N (`MELEE_TEST_LIVE3D_SESSION_AT=N`) with a model on show; from frame N no `0xF9` token is sent and heap 0's free size and hash stop changing.

### 3.3 L3. The fighter is resampled at 1440p and at 1200 lines

`live_rect` floors the rectangle in the overlay's 1080-line units (`menus.inl`, `live_rect`), and the overlay is then scaled (1.333 at 1440p, 1.111 at 1200 lines). At 1440p the rectangle is x 324 to 756, y 413.33 to 954.67: 541.33 px high, drawn from a 542-row texture, a third of a pixel off the grid. Every row is a blend of two, and the 1440p crop looks softer than the 1080p one. At 1080p and 4K the scale is whole and the picture is exact.

DIRECTION 3.8: one picture pixel to one screen pixel. Required: snap the rectangle after the scale, in screen pixels, request exactly that size, and draw it at exactly that size. Check: at 1080p, 1200 lines, 1440p and 4K the logged rectangle has whole edges and equals the texture's size.

### 3.4 L4. The tag check has no sequence, and a new texture inherits the old one's freshness

- DIRECTION section 7 asks for kind, costume and sequence; `live-3d.md` 3.1 C named only fighter and costume, and `draw_css` followed it. The two texts disagreed and that was my error, not the implementer's; the stricter one stands and 3.1 C is corrected. The token carries the sequence (one byte) and the snapshot has it; compare the low byte. Without it the same fighter picked again inside two frames shows its previous pose for a frame; harmless today, but L-B draws stills once (4.4) and then the sequence is the only thing that says a picture is current.
- `live_views_begin` recreates the slot texture when the door's size changes and leaves `resolved` and `resolved_frame` as they were (`live_view.h` `set_texture` clears them only for texture 0). If that frame carries no tagged copy, the overlay may draw an uninitialised texture for up to two frames. Clear `resolved` whenever the texture object changes.

### 3.5 L5. DLSS, XeSS and FSR: not excluded, not shown to work

`live_supported()` refuses path tracing, RTX, the Remix layer, DLSS 5, frame generation and Low spec. Under DLSS, XeSS and FSR the frame buffer is drawn at a lower scale with a different sub-pixel offset every frame, and the resolve reads it raw. The expected result is a fighter whose edges crawl. This build has none of the three, so I could not look. Rule 7.3 is "off until proven": add `dlss_active_` to the refusal now, and lift it per upscaler when a twelve-frame matte burst of a still model shows no changing frame (my `_scripts/upscaler.py` does exactly this; with no upscaler it reports 0 of 11).

### 3.6 L6. Two rules of section 5 are kept by hand

- 5.3: module state in static storage is listed in the exclusions. `mu_live3d_match_probe` has `static int on = -1` outside `l3` (`mu_live3d.c:783`). It flips on the first drawn match frame, which is not a lockstep event. Move it into `l3`.
- 5.1: "enforced by review and by a link-time list". There is no list. I made one with `nm -u`; it is clean (no `Fighter_`, `Player_`, `Stage_`, `Ground_`, `Camera_`, `Item_`, `ef*`, `lbAudioAx_`, `HSD_Rand*`, `lbDvd_`, `lbArchive_`). Besides the HSD, GX and OS calls it holds exactly: `ftParts_8007487C`, `lbAnim_8001E6D8`, `viGetCharAnimByIndex`, `gm_GetCurrentGameMode`, five read-only tables (`ftData_803C1F40`, `ftData_803C2360`, `ftData_803C2468`, `ftData_UnkIntPairs`, `CostumeListsForeachCharacter`), `HSD_RandSeedPtr` (read, and restored if changed) and `__assert`. Check that list in as the allow-list and add a build step that fails on any symbol outside it.

### 3.7 L7. The fighter is under-lit (due with L-B's first sheet)

Measured inside the matte, Fox, default costume: mean luminance 68 of 255 against 137 for the portrait it replaces; 30% of the model is under 32 (near black) and 7% is over 160. Fox's lower muzzle and neck are black, and his white muzzle reads grey. The rim does tie him to the door, but as a wash: 12% of the model is tinted red, most of it on the white jacket, where it reads as pink cloth. "The fighter's own colours stay true" (3.4) is not met.

The cause is the rig, not the materials: ambient at 35% of `paper` against materials whose own ambient is low, one key from above and to the side, and a diffuse light used as a rim. Direction for L-B, to be judged from captures: ambient 55 to 60%; the key moved toward the camera so a face turned 25 degrees is lit across; the rim moved further behind so it only catches surfaces near edge-on. Reference test, Fox default on the P1 door: mean luminance 100 or more, under 10% of the model below 32, under 6% of it tinted by the rim.

### 3.8 X1. Not L-A's fault: the Redesigned select desynchronises console sessions

Verified by reading; not reproduced with two instances.

- `mu_rui_css_active()` (`mu_redesigned_ui.c:236`) and `mu_rui_sss_active()` (`:258`) test the host's flags, MEX, `mu_lobby_css()`, the ranked animation and Squad Strike. Neither tests `mu_console_active()`.
- The flags are each seat's own display settings (`gx::redesigned_ui::flags()`, written from the presentation thread each frame; nothing zeroes them in a console session).
- A console session runs the offline VS select (it boots the canonical menus), where `mu_lobby_css()` is false.
- What depends on the result is simulation: `mu_rui_sync_css_bounds` rewrites the 26 icon hit boxes in the game's data (`mu_redesigned_ui.c:517`), and over thirty branches in `mncharsel.c` switch cursor thresholds, the roster test, header and name-tag hits; the stage select's hit test switches the same way.

With the setting on at one seat and off at the other, the two memories differ from the first select frame (the join's full hash refuses), or the same stick input picks different things (the 60-frame digest ends the session). With it on at both, turning it off mid-session at one seat does the same.

Ruling in 4.2. It is the same class of fault as L2 and belongs in the same change.

---

## 4. Rulings

### 4.1 Criterion 6: accepted, reworded. No fix required.

The engine's object pools take pages from heap 0 and never give them back inside a scene; freed objects go to the pool's free list and are used again. That is how every vanilla scene behaves, and the scene change returns everything (measured: entry value identical on the second visit). A fix would mean a private allocator under `HSD_JObjLoadJoint`, which is more risk than the 146 KB is worth.

New wording, now in `live-3d.md`: **No growth.** Over fifty pick and take-back cycles, every block the module allocated is returned (module bytes 0 after each take-back); heap 0's free size with the door empty, against a feature-off run, stops changing by the third cycle; what stays is under 256 KB per door; and heap 0's free size at the next entry to the select equals the first entry's.

Two consequences for L-B: the pools' share is counted against the 6 MB module cap (four doors: files plus about 0.6 MB), and the 1 MB floor is tested again just before `HSD_JObjLoadJoint` with 256 KB added, because a pool that cannot grow asserts instead of refusing.

### 4.2 The console-session desync (X1): fix now, before L-B

Priority: highest on the branch, ahead of all L-B work, because it breaks Friends sessions for anyone who turns the Redesigned select on, and because L-B edits the same guards. It does not count against L-A's score.

Fix: in a console session, with a join pending or locked, and during resimulation, `mu_rui_css_active()` and `mu_rui_sss_active()` return 0. Both seats then run the vanilla select, whole screen (principle 8), with vanilla hit boxes. This is what decision 11 already says for the live fighter, extended to the screen that carries it. Proof: the two-instance console harness with the select on at one seat and off at the other, select and stage select, no digest difference and a matching join hash; and a unit check that the icon bounds equal the vanilla table while a session is active.

It is visible to players (Friends console sessions show the vanilla select), so it is also question 1 for Carl.

### 4.3 What was left unverified, and when each is due

| Item | Now | Due |
|---|---|---|
| GPU time | Not measured. | Before L-B's doors (part of L1). |
| Other aspects | Done in this review: 4:3 in a wide window and in a 4:3 window, 16:10, 21:9, 32:9. It shows and the picture underneath is clean in all. | Closed, except L3. |
| MSAA | Done in this review: 4 and 8 show correctly, edges clean, game-only picture identical to feature-off. | Closed. One polish item (P2). |
| Upscalers | Cannot be run on this build. | Before L-B's doors: refuse them (L5). Lifted per upscaler on a machine that has it. |
| HDR | Not run. The view is 8-bit like every overlay texture, so it should follow the overlay's paper-white; that is an argument, not a capture. | L-B acceptance: one capture beside a portrait. |
| Leaving mid-load | There is no mid-load: a load starts and ends inside one frame. Leaving with a model on show is in the digest run; leaving and coming back is in my `reenter` run (clean, heap equal). | L-B acceptance: START on the lock-in frame itself, when a second door can lock. |
| Console join mid-visit | Read, not run. The guard holds for the reset route and has a hole on the render path (L2). | Before L-B's doors (L2 and its test). |
| `--render-previews` stand-in | Not built. | L-B scope: needed to score the door with no disc. |
| Compressed disc images | Load time measured from a plain ISO only (0.26 to 0.35 ms for 633 KB). | L-B step 0: measure from an RVZ; over 1.5 ms means the host worker of 3.5. |

### 4.4 Still models are drawn once (new rule for L-B)

A model that is not animating (choosing, Motion Reduced, Motion Off) is drawn and resolved when it becomes ready and when the slot texture is recreated, and not again. The overlay keeps showing the texture while its tag (fighter, costume, sequence) equals the door's; the two-frame age rule applies to playing models only. This removes the whole steady cost of L1 from every still fighter, and it is what makes decision 12's choosing state cheap.

### 4.5 Straight alpha, not premultiplied

`live-3d.md` 3.1 B said the resolve writes premultiplied colour. The implementation writes straight colour, which is right for the overlay's blend, and the texture is never filtered because it is drawn one to one (after L3). The spec is corrected. The second half of that sentence (alpha raised by the frame buffer's own alpha) is not built; it stays, as part of the allow-list work, for fighters with parts that write no depth.

---

## 5. The picture

- **It is the real thing.** Model, textures, proportions and the idle pose are the game's. The silhouette is clean at 1080p and 4K, with no dark or light fringe, with and without MSAA.
- **Framing.** Turned 25 degrees toward the name, standing whole. Right for Fox and Falco by the under-12-units rule. In this door the feet sit behind the name bar because the model's rectangle is the old portrait's and reaches under it; in the P2 door the rectangle stands on the bar.
- **Lighting.** L7. Too dark, and the rim is a wash. Fixed P1 red is right for L-A; in L-B the rim colour is the door's and comes from the host.
- **Materials.** Default material classes are fine for these two. Fixed eye textures: acceptable for all of L-B; a fighter that never blinks reads as posed, not as broken. No hair, tail or cloth physics: fine for these two; for capes, dresses, tails and ears it is decided fighter by fighter on the 26-fighter sheet, and a fighter whose rigid pose looks wrong stays on the portrait.
- **Shadow.** `void` at 45%, (8, 8)u, as specified. On this dark door it barely registers; it is made for the port-colour field.
- **The glow.** `draw_css` puts a soft radial glow in the port colour behind the live fighter (`theme::draw_radial_glow`). Principle 7 and 6.5 say no glow. It is the old door's treatment, kept for parity with the portrait; it goes with the old door.
- **The door.** The select on screen is still the retired draft (a two-row strip, floating heroes, translucent name plates), not 6.5. Nothing about the live fighter's place, layer order, port field, halftone or ghost numeral can be scored until P2's doors exist. L-A was not asked to build them.

---

## 6. Polish

- **P1.** Internal resolution below the door: the resolve uses one nearest tap and repeats rows unevenly (visible at x1). Use bilinear taps when the source cell is under one pixel.
- **P2.** With MSAA, `execute_copy` calls `resolve_efb()` for the clear-only copy too: one full-frame resolve per frame for nothing. Skip it for a copy that only clears.
- **P3.** `external_texture` returning 0 (no free heap slot) is never tried again for that texture. Retry on a later frame.
- **P4.** `__assert` is in the import list, through HSD's inline setters (`HSD_JObjSetRotationY` asserts on a joint that uses quaternions). "Never asserts" holds for Fox and Falco by their data. Each fighter added to the allow-list is checked for it; a mod is checked by the parse step or not shown.
- **P5.** `HSD_ArchiveLocateExtern(arc, sym, NULL)` leaves a file's external references null. A model with one would be dereferenced. Refuse a costume file that has any.
- **P6.** The framing numbers live in the game (`l3_fighters`). 3.3 puts the table in the host. Move it when it grows to 26 rows.
- **P7.** The seed check logs and restores in every build. Good; keep it. Add the same for the three persistent heaps' free sizes in test builds.
- **P8.** The probe's "name is correct on frame 0" reads the snapshot's fighter, not the pixels. Add a crop comparison of the name against the Falco and Fox stills.

---

## 7. Recommended scope for L-B

**Step 0, fix-ups (about three days).** L1 to L6, X1, the RVZ measurement, the reworded criteria run again. No new feature until the budget line shows the draw.

**B1, engine (can start on the old door).**

- Four slots, at most one load a frame, costume changes, queueing when two doors change on one frame.
- Stills drawn once (4.4). Choosing state per decision 12, judged by the new budget lines.
- The allow-list: a 26-fighter default-costume sheet; per-fighter rules (the second Ice Climber, Mr. Game & Watch, Zelda and Sheik, Kirby, capes and tails); anything not right stays on the portrait. P4 and P5 per fighter.
- Parts that write no depth (3.6 risk 3): the frame buffer's alpha added to the matte.
- D3D11 and Vulkan resolves; the L-A criteria on each.
- The setting (F1, Redesigned UI: "Live fighters"), the host framing table, the rim colour sent from the host (port, team, CPU grey).
- The symbol allow-list build step; the session test of L2 kept in the suite.
- The stand-in texture for `--render-previews`.

**B2, look (needs P2's doors).**

- The door of 6.5 first: field, halftone, ghost numeral, 300 x 304u window standing on the bottom bar, layer order, no glow.
- Lighting to the L7 test, then every port's own-coloured costume on its own door.
- 4:3, 16:10, 21:9; 1080p, 1200 lines, 1440p, 4K pixel-exact (L3's check).
- HDR capture; upscalers on a machine that has them.

**Acceptance, added to section 8's:** criterion 7 with `l3draw`, `l3rt`, `l3gpu` for four playing doors inside the revised section 6; zero steady cost for four still doors; the L2 session test; heap 0 with four doors on show still over 7 MB free.

---

## 8. Questions for Carl

1. In Friends console sessions, should the Redesigned character select and stage select be switched off for both players (they would see the vanilla screens there) until a setting that is synced between the two seats exists? Recommended: yes. Without it, two players with different settings cannot hold a session.
2. The doors on screen are still the old draft, not the Main Stage doors. Should the live fighter's look (lighting, rim colour per door, placement) wait for the new doors, with only the engine work going ahead now? Recommended: yes.
3. The live fighter is lit at about half the brightness of the portrait it replaces, with a red wash from the rim light. I am directing it brighter and the rim thinner. Say so if you liked the darker look.
