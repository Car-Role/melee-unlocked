# Live 3D review, phase L-B step 0

2026-11-28. Scope: the fix-ups the L-A review asked for before four doors are built (`live3d-LA.md`, L1 to L6 and X1). Commits `3678e0b4` (X1, L2), `5c22a35f` (L6), `1573b57e` (L1, L3, L4, L5, P2, P3), `ce81cda1` (probe, status). The implementer's evidence is in `captures/rui/live3d/`. My own runs are in `captures/rui/live3d_review/` (names starting `lb0_`; scripts `_scripts/lb0_runs.py`, `lb0_more.py`, `lb0_seats2.py`, `lb0_seats3.py`, `lb0_prof.py`). Both trees were rebuilt first and were already current: `melee_game.dll` 17:12, `melee_source.exe` 17:23, the same binaries the evidence was taken with.

**Verdict: 89.** Five of the seven items are closed and I could not break them: the session guard (L2), the pixel-exact door (L3), the tag and texture freshness (L4), the upscaler refusal (L5) and the import list (L6). Stills are drawn once, exactly. The other two are closed in code but not in proof. The budget lines exist and are honest about what they time, but they time two thirds of the cost: one playing fighter is 0.50 ms a frame by the clock and 0.32 ms by the lines. And the console-session fix (X1) is right by reading, but the test that would prove it (one seat with the Redesigned select on against one with it off) was not made, and the test switch that exists cannot make it. Two small faults are new in this step. Five items, M1 to M5, take it to 100.

No hard cap of DIRECTION section 9 applies. I captured the frames around a session's start: two whole Redesigned frames, then whole vanilla frames, none mixed (`lb0_flip_sheet.png`).

## How this was checked

**Read.** The four commits' diffs whole; `mu_live3d.c` whole as it now stands; `mu_rui_session_vanilla`, `mu_rui_css_active`, `mu_rui_sss_active`, `mu_rui_sync_css_bounds`; the call site in the patched `mncharsel.c` and the same hunk in `melee-native.patch`; `h_console_seed`, `h_console_origin`, `css_join_tick` (`source_host.cpp`); `live_view.h`; `live_span`, `read_live_timers`, `live_views_begin`, `live_supported` and where `dlss_active_` is set (`gx_d3d12.cpp`); `game_flags`, `screen_flags`, `effective_flags` (`redesigned_ui.cpp`); `live_rect`, `live_view_current` (`menus.inl`); the import checker and its list; `tools/live3d_probe.py`.

**Ran.** `port_redesigned_ui_test` (all checks pass), `port_gpu_resource_test` (pass), `test_check_live3d_imports.py` (3 pass), and the import checker against the object by hand: 77 undefined symbols, 77 on the list, none outside it.

**Ran, hidden** (66 runs):

- Wall clock per select frame: off, loaded but not drawn, on, Motion Off, Motion Reduced, four draws.
- The budget lines from five of my own runs, and the backend's whole-frame GPU figure from the log.
- First draw of Fox, of Falco, and of Fox again.
- Motion Off and Reduced with a take-back and a second lock of the same fighter; Fox to Falco with Motion Off.
- The door at 1080p, 1200 lines, 1440p, 900p, 768p, 4:3 and 21:9.
- Criterion 5 (digest, seed, heaps 3 to 5) with a still model.
- A ten-frame burst across a session's start.
- A seat pair: the same inputs and seed with the select on and with it off, both inside a test session.
- Seven control runs to find what heap 0's hash on the select follows.

**Looked at.** The 1440p crop beside the 1080p one; the still model; the burst across the session's start; the vanilla select after it.

**Could not check here.** DLSS, XeSS and FSR (not in this build). A real console session between two copies of the game: no hands-off rig for it exists (ruling 4.2). Where exactly the unmeasured 0.18 ms sits: the backend's profile line is not printed on this path.

---

## 1. Score

| Category | Max | L-A | Now | One line of evidence |
|---|---|---|---|---|
| Architecture and fit to the spec | 20 | 17 | 18 | The import list is a build step; one guard, two entry points. Lost: the game's flag read now takes a lock shared with the render thread, in matches too (M3); nothing tells the game when the host cannot hold a picture (M4). |
| Display-only and netplay rules | 25 | 21 | 22 | L2 and L6 closed. The digest is identical with a still model as well. Lost: X1 is not proven between two seats (M1). |
| Evidence against the criteria | 20 | 16 | 18 | Criteria 2, 6 and 7 run again, 20 runs, all results on file. Lost: the session check cannot begin before the select's first frame; the still-path digest, the mixed-frame burst and the smaller window sizes are mine, not the probe's (M5). |
| Budget | 10 | 5 | 7 | Both threads and the GPU are timed and a still fighter costs nothing. Lost: the lines add up to 0.32 ms where the clock says 0.50 (M2). |
| Fallbacks and robustness | 10 | 8 | 9 | L4 and L5 closed, P3 closed. Lost: a slot texture that cannot be made is retried and drawn for every frame, for ever (M4). |
| Picture | 15 | 9 | 15 | L3 closed at seven window sizes. Scored on step 0's scope only: see below. |
| **Total** | **100** | **76** | **89** | |

**What Picture's 15 means.** Decision 15 puts the fighter's look (lighting, the glow, the door itself) after the Main Stage doors. Those cost four of the six points Picture lost in L-A. They cannot be earned or lost in step 0, so they are left out of this score and come back, open, in L-B's look phase. 100 for step 0 means the fix-ups are done and four doors may be built on them. It does not mean the fighter looks right: he is still as dark as L-A found him.

---

## 2. The L-A items

| Item | Verdict | Basis |
|---|---|---|
| **L1** draw in the budget | **Partly closed** | The lines exist (`l3draw`, `l3rt`, `l3gpu`, `l3rtd`), criterion 7 was run at 1080p, 4K and 4K with MSAA 8, and stills are drawn once. My runs reproduce every figure: 0.006, 0.148, 0.165 to 0.18, 0.017 ms. But the clock disagrees with their sum. M2. |
| **L2** session guard | **Closed** | `l3_may_run` is the only gate and both entry points use it. The frame call is above the join lock's return, in the tree and in the patch. From the test session's frame: no token, no draw, module bytes and heap 0's free size constant, state none. |
| **L3** pixel-exact door | **Closed** | Whole edges, and the texture exactly the rectangle's size, at 324x406 (1080p, 1200 lines, 21:9), 433x541 (1440p), 649x812 (4K, theirs), 270x338 (900p), 231x288 (768p), 243x304 (4:3). The 1440p crop is as sharp as the 1080p one. |
| **L4** tag and freshness | **Closed** | The sequence byte is compared. A second lock of the same fighter and costume shows the portrait until the new sequence's copy lands (view sequence 1, then 3; never the old picture under the new sequence). A resized or recreated texture holds nothing until resolved into (unit tests). |
| **L5** upscalers | **Closed by refusal** | `dlss_active_` is set for every DLSS, XeSS and FSR mode, the native-resolution ones included, and `live_supported` refuses it. Not run: no upscaler in this build. Each is lifted only by a still-model matte burst on a machine that has it. |
| **L6** rules kept by hand | **Closed** | The static is inside `l3`. The list is checked in; a PRE_LINK step stops the link on any other symbol; the object and the list agree exactly. |
| **L7** lighting | **Deferred, open** | Decision 15. Ruling 4.3. |
| **X1** console sessions | **Fixed; proof open** | Both functions return 0 in a session, with a join pending or locked, in a join boot. Read against `css_join_tick`: the lock is set on a frame boundary before any request is handled, and both seats replay from the boot image with the session already on. The overlay draws nothing of its own on a vanilla select (0 vertices on the select and the stage select). Not shown: that a seat with the select on and a seat with it off hold the same memory. M1. |
| P2, P3 | Closed | A clear-only copy resolves no multisampled buffer; a missing heap slot is asked for again. |
| P1, P4 to P8 | Open | As listed in the L-A review; P4 to P6 belong to L-B's engine work. |

---

## 3. Blockers

All five are small. None needs a design change.

### 3.1 M1. X1 is not proven between two seats

What I asked for in the L-A review (4.2) was two seats with different settings and no difference between them. What was built is one seat that turns into a session on select frame N. That shows the module stops. It does not show the two seats agree.

I ran the pair with the switch that exists (`lb0_runs.py seats`): the same inputs and seed, a session from select frame 1, the select on at one seat and off at the other.

- The state digest is identical over all 2,601 rows, the picks are the same, heap 0's free size is the same on every frame, the hit boxes go back to the vanilla table, and the overlay draws no select.
- Heap 0's contents differ on all 173 select frames, from the first.

The second result does not show a desync, and I could not make it show one. The switch counts the select's own frames, so the scene is still entered with the Redesigned select active; the select's set-up runs the redesigned branches and leaves different bytes behind. A real session is on before the scene is entered. But the test cannot tell those two cases apart, so it proves nothing either way.

Two more things the control runs showed, both needed to build the right test:

- Heap 0's hash on the select is a sound comparison. It is identical between two runs of the same seat, and between seats that differ in window size, aspect, overlay style, or the Redesigned UI's master switch alone.
- It is not identical between a seat with the Redesigned menus on and a seat with them off, even with the select off at both (173 of 173 frames, sizes equal). So the pair must differ in the select's setting only. See 6.1.

Required:

1. A switch that makes `mu_rui_session_vanilla()` true from the first frame of the process (`MELEE_TEST_RUI_SESSION=1`), in `mu_redesigned_ui.c`, where the rule lives. The frame-N switch stays for the mid-visit case.
2. A probe check, `seats`. Two hidden runs, identical but for `redesigned_ui_select` (1 at seat A, with live fighters on; 0 at seat B), session from boot, the vanilla route: P1 Fox, P2 Falco, START, a stage chosen on the vanilla stage select, 600 match frames. My run reached the stage select and stopped there; the script must put the cursor on a stage.
3. Pass, all of:
   - the two digest files are the same file;
   - heap 0's hash is equal on every select frame and every stage-select frame (the hash line is printed on the stage select too);
   - the hit-box hash is the vanilla table's and "redesigned" is never logged at seat A;
   - heaps 3, 4, 5 and the seed are equal on match frame 0;
   - seat A sends no `0xF9` token and its overlay draws 0 vertices on both screens;
   - seat A's captures of the select and the stage select are pixel-identical to seat B's.
4. A unit test beside `sourceport/game/tests/squad_lineup.c`, which already stubs `mu_console_active`: with each of the three session conditions true in turn, both functions return 0 and `mu_rui_sync_css_bounds` leaves the vanilla table.

### 3.2 M2. A third of the draw's cost is in no line

Wall clock per select frame, hidden fast runs, the difference between 7,700-frame and 1,700-frame runs over 6,000 frames, best of three:

| Run | ms per frame | Against off | The lines say |
|---|---|---|---|
| Off | 0.360 | | |
| Loaded and animated, not drawn | 0.366 | +0.005 | 0.006 |
| On, playing | 0.860 | **+0.50** | 0.32 |
| On, Motion Off | 0.356 | 0.00 | 0.00 |
| On, Motion Reduced | 0.357 | 0.00 | 0.00 |
| Four draws of the model | 1.893 | **+1.53** | 1.15 |

The still figures are exact: ruling 4.4 of the L-A review is met, and I counted one drawn frame per lock.

The playing figure is the same +0.50 ms the L-A review measured, and the lines account for 0.32 of it. 0.18 ms for one fighter and 0.38 ms for four are in no line. It is CPU, not GPU: the backend's whole-frame GPU time goes from 0.06 to 0.08 ms (0.09 for four), which agrees with `l3gpu`. By reading, the likely place is the render side's work on those draws outside the span between the two tagged copies: `select_frame_geometry` runs over the whole frame before the command loop, and closing and executing the command list grows with it. I could not confirm that, because `--profile` prints no backend line on this path.

The step-0 report gave 0.32 ms as the cost of a fighter. It is the cost of the timed spans. The clock was in the L-A review and was not run again.

Required:

1. Find the remainder and put it in a line: widen `l3rt`, or add the backend's whole-frame CPU time to the budget line so on minus off can be read from it.
2. A probe check, `wall`: the table above. Pass: for one playing fighter and for four draws, the lines' sum is within 10% or 0.03 ms of the clock's difference, whichever is larger; a still fighter is within 0.01 ms of off.

### 3.3 M3. Reading the flags now takes a lock on the simulation thread, in matches too

`h.redesigned_ui_flags` was one atomic load. It is now `game_flags()`, which calls `gx::live_view::redraw_mask()` whenever the live-fighter flag is set, and that takes the registry's mutex. The render thread and the overlay take the same mutex every frame.

The flag is set on every screen, not only on the select (`effective_flags` has no screen in it). And every `mu_rui_*_active()` call reads the flags: over thirty call sites in the select's cursor code, and the HUD's dozen or so per player in a match (`ifstock.c`, `ifstatus.c`, `iftime.c`, `ifmagnify.c`). So a select-screen feature has put a lock that another thread holds on the match's simulation path. It is uncontended almost always and costs nanoseconds; when the holder is preempted, the simulation waits.

Required: the game's read is one atomic load again. The redraw bits are kept in an atomic that the host writes where the picture's state changes (`expect`, `note_resolve`, `set_texture`, `invalidate`). A unit test holds the registry's mutex on another thread and shows `game_flags()` returns.

### 3.4 M4. When the host cannot hold a picture, the game is never told

`live_views_begin` handles a failed `CreateCommittedResource` by leaving the slot without a texture. Next frame it tries again, and every frame after. The game still reports the model ready, so the overlay still expects it, so the redraw bit stays set, so the game draws the model on every frame, playing or still, and nothing can show it. The same holds when the overlay's descriptor heap never has a free slot, and for the forced `mismatch` failure with a still model.

Section 7.5 names this case: the slot texture cannot be created, the door keeps the portrait, quietly. Quietly now costs the whole draw, for the rest of the visit, plus a failing allocation a frame.

Required:

1. A bound. After 8 consecutive frames in which a wanted slot has no texture, or a redraw request went unanswered, the host gives the slot up for the visit: it stops asking and stops retrying, and the game is told (the live flag cleared is enough; the module then stops through its own guard).
2. A test switch, `MELEE_TEST_RUI_LIVE3D_FAIL=texture`, that fails the creation on the host. Pass: the capture is identical to feature-off, no draw and no token after the eighth frame, the clock within 0.01 ms of off, a clean log.

### 3.5 M5. The reviewer's checks are still the reviewer's

The L-A review said these become probe checks in L-B. Step 0 added five; these are still only in `_scripts/`:

- Criterion 5 with a still model (`lb0_more.py digest_still`). It passes: 2,601 identical rows, 1,532 match frames, heaps 3 to 5 and the seed equal, one drawn frame. It must be in the probe because the still path is the only one in which the host's state decides when the game draws.
- The burst across a session's start, every frame wholly one select or the other (`lb0_more.py flip`). It passes.
- The door at 900p, 768p, 4:3 and 21:9 (`lb0_runs.py res`). They pass.
- Still and Reduced with a second lock of the same fighter; Fox to Falco with Motion Off (`lb0_runs.py still`, `swapstill`). They pass.
- `seats` (M1), `wall` (M2), the failed texture (M4).

`summary.json` lists every one, and `rvz` is removed from the probe (ruling 4.4).

---

## 4. Rulings

### 4.1 The per-fighter budget: a revised allowance, no reduction required

The 0.155 ms a fighter of round 1 was an estimate made before anything was built. It is retired. What a fighter costs is what the engine costs to draw him: the same calls and the same pipelines as in a match, where four of them, a stage and the effects hold 60 Hz with room. On the Redesigned select the game draws nothing else. Four playing fighters make the select frame about 1.9 ms of CPU on the reference machine, a ninth of a 60 Hz frame and a quarter of a 144 Hz one.

A cheaper draw path for the select alone would be a second path that has to follow the looks, the mods and MSAA for ever, to save time nobody will see. I do not ask for one.

Section 6 now reads, in the clock's terms, because the clock is what a player's frame is made of:

- **One playing fighter: 0.6 ms of CPU a frame over feature-off, all threads. Four: 2.0 ms.** The provisional ceilings of the L-A review become the allowance. Measured: 0.50 ms and 1.53 ms (four draws of one model).
- **The lines must explain the clock** to within 10% (M2). A line that leaves a third out cannot catch a regression.
- **A still fighter: nothing.** Measured: nothing.
- **GPU: 0.6 ms at 1080p and 1.5 ms at 4K for four doors, MSAA 8 included.** Measured for one: 0.017 ms, 0.038 ms at 4K, 0.19 ms at 4K with MSAA 8, where nearly all of it is the full-frame resolve.
- **The load: 1.5 ms.** Measured: 0.26 ms median, 0.44 ms worst.

Three conditions go with it, all for L-B's engine work (B1), none for step 0:

1. **Four real doors.** The four-draw switch repeats one model inside one span. It has one resolve, one set of textures and Fox's 102 draws. B1 measures four doors with four different fighters, and again with the four heaviest on the allow-list. With MSAA each door's copy resolves the whole frame buffer, so four doors at 4K with MSAA 8 will be near 0.75 ms of GPU, not the 0.24 ms the switch shows.
2. **If four doors miss 2.0 ms or the GPU line, in this order:** draw a playing fighter on every second frame (the idle pose moves slowly; this halves everything and costs a day); resolve only the copied rectangle of a multisampled buffer (`ResolveSubresourceRegion`) or resolve once for all doors; keep the host's decoded form of a model's display lists between frames, keyed by the list's address and vertex format, since the meshes never change and only the matrices do (this helps matches too); walk the model once for the three passes instead of three times.
3. **The first draw of a fighter.** Measured on the render thread: 8.1 ms for Fox, 4.5 ms for Falco, once per fighter and costume, and nothing the second time (the textures stay in the host's cache). Section 6 allows one such frame on a lock-in and it stands. It does not extend to hovering: when the choosing state of decision 12 loads on hover, a hover must not put a frame over 4 ms on the render thread. Either the fighter's textures are decoded off the frame, or the load waits until the hand has rested on the tile for 8 frames.

### 4.2 The two-instance console proof

There is no hands-off rig for it. `tools/yougame_fake/e2e.py` pairs two games through the stand-in site, but over the Slippi-protocol path, where the select is local. The console engine's tests run in one process against a fake link, and several build only on Linux and macOS. So it was not skipped; it does not exist.

Ruling, in two parts.

- **Required now, for 100: the seat pair of M1.** It is the claim itself. Lockstep means the same inputs give the same memory at both seats, and each seat is deterministic, so two hidden runs with the same inputs are the two seats. It needs no network, it runs in under a minute, and it compares more than a session does (heap 0 on every frame, not a digest every sixty).
- **Not required for step 0: a session between two processes.** What it adds is the timing of the real conditions, and I have read those: the join lock is set at the top of a frame before any request is handled, and both seats replay from the boot image with the session already on. A join that still went wrong fails safe, because the full-memory hash refuses it. It is required before the Redesigned select is called safe online, which is P2's sign-off and question 1 for Carl.

How it is done when it is built: a loopback `SessionLink` behind a test switch (two processes on this machine, one port each), driven like `tools/p2p_pair.py`: both hidden, the same script, the select on at the host only, the guest joining on the select. Pass: the join's hash matches, no digest difference through the select, the stage select and 600 match frames, and both logs are clean.

### 4.3 L7 stays deferred

Decision 15 stands: the look waits for the Main Stage doors. Tuning three lights against the retired door, with a glow behind the fighter that is itself going, would be done twice. L7 is not scored in step 0 and is due with the first capture sheet of L-B's look phase. The reference test of `live-3d.md` 3.4 does not change (Fox, default costume, P1 door: mean luminance 100 or more, under 10% below 32, under 6% tinted by the rim).

### 4.4 Compressed disc images: accepted, closed

The game never reads one. `melee_source.exe` stops on an RVZ ("no readable file table"; `captures/rui/live3d/rvz_dbg`), and the launcher unpacks RVZ, WIA and CISO to a full ISO when one is picked. The load is always from a plain image: 0.26 ms median over ten runs, 0.44 ms worst. The host worker of 3.5 is not needed and is struck.

The read is still synchronous, and from a cold disc it will be slower than this. It reads the same two files the game's own preload reads on the same lock-in, so it adds no new kind of hitch.

### 4.5 The session test's wording: accepted

I asked that heap 0's free size and hash stop changing from frame N. With X1 fixed the vanilla select runs from frame N and changes heap 0 itself, so the hash cannot stop. The implementer compared when it changes against a feature-off run. That is nearly empty as a test (118 changes in 119 frames at both), but the direct evidence is enough: from N, no token, no draw, module bytes constant, heap 0's free size constant, state none. The hash comparison moves to M1's seat pair, where it means something.

### 4.6 The redraw bits: accepted, with two limits

A still fighter drawn once needs a way to be drawn again when the host loses its picture, and four flag bits are the smallest way. It is a good design: it heals itself after a dropped frame, a resize or a recreated texture, and my runs show exactly one drawn frame per lock.

It does change rule 5.5, which said the game reads one flag. The game now reads the feature flag, the still flag and four redraw bits, and the redraw bits follow the host's GPU state. That is acceptable because live fighters are offline only, a redraw bit can only cause a draw, and the digest is identical with it (M5's first check). The rule is reworded in `live-3d.md`. The two limits are M3 (one atomic) and M4 (a bound).

### 4.7 A still fighter shows the first frame

`live-3d.md` 3.4: Reduced and Off hold the first frame. Today a fighter that is playing when Motion is changed freezes on the frame he had reached, and the picture of that frame stays. It is harmless now. It becomes a rule in B1, where taking a coin back turns a playing fighter into a choosing one: on the change to still, the pose returns to frame 0 and is drawn once.

---

## 5. Polish

- **P1, P4 to P8** of the L-A review: open, as they were.
- **P9.** `mu_live3d_css_render` sets `drawn` even when `HSD_CObjSetCurrent` fails. Set it only after a draw.
- **P10.** `check_live3d_imports.py` strips every leading underscore before comparing (`lstrip("_")`), so `__assert` would also match a listed `assert`. Strip at most one.
- **P11.** `l3_may_run` asks the session twice (`l3_session_ok`, then `mu_rui_css_active` inside `l3_flags_ok`). Harmless; one is enough.
- **P12.** At 4K the rectangle is 649 px wide where 1080p's is 324: the floor is taken after the scale, so the door is one pixel off twice the 1080p layout. Invisible. Leave it, and expect it in pixel comparisons.
- **P13.** `MELEE_TEST_LIVE3D_SESSION_AT` lives in the live module but switches the whole select. After M1 the session switch is in `mu_redesigned_ui.c` and the module only reads it.

---

## 6. Found on the way, outside step 0

Not scored. Both belong to the Redesigned UI's own phases, and both are the same kind of fault as X1: a seat's display setting reaching memory that lockstep compares.

### 6.1 The Redesigned menus leave heap 0 different on the next screen

With the Redesigned menus and title on and the select off, heap 0 on the vanilla character select differs in content from a seat with the whole Redesigned UI off: all 173 frames, the same sizes. With only the master switch on, or only a different window size, aspect or overlay style, it is identical. The digest and the picks are the same in every case.

The likely cause is harmless: the redesigned menu skips the vanilla menu's draws, a scene change rebuilds heap 0 without clearing it, and the select's unwritten bytes are whatever the menu left. Sessions do not compare heap contents after the join, and a join replays from the boot image with drawing off. But it is a guess. Someone on the menus' phase should confirm it (clear heap 0 at the scene change under a test switch and compare again) before the menus are called safe online.

### 6.2 The hit boxes' "applied" flag is outside the memory it describes

Read, not run. `g_rui.css_bounds_applied` is in the snapshot exclusions; the 26 hit boxes are in the game's data. A join resets the data to the boot image and leaves the flag. If the join is abandoned before a select frame runs, the flag says "redesigned" over vanilla boxes, and the Redesigned select will not apply its own until the option is toggled. Fix in P2: no flag; compare the table against the wanted one on each call and write when it differs.

---

## 7. The list for 100

Step 0 is 100 when all of this is true and the probe shows it. Nothing else is required.

1. **M1.** `MELEE_TEST_RUI_SESSION=1` exists; probe check `seats` passes all six conditions of 3.1; the unit test of 3.1 item 4 passes.
2. **M2.** The budget line accounts for the clock: probe check `wall` passes for one playing fighter and for four draws (lines within 10% or 0.03 ms of on minus off), and for a still fighter (within 0.01 ms of off).
3. **M3.** The game's flag read is one atomic load; the unit test of 3.3 passes.
4. **M4.** The host gives a slot up after 8 frames without a picture and the game stops; `MELEE_TEST_RUI_LIVE3D_FAIL=texture` passes as in 3.4.
5. **M5.** The probe runs `digest_still`, `flip`, the four extra sizes, `still`, `swapstill`, `seats`, `wall` and the failed texture; `summary.json` lists them; `rvz` is gone.
6. Everything that passes today still passes: the nine criteria, the session check, `port_redesigned_ui_test`, `port_gpu_resource_test`, `native_live3d_imports`.
7. `live-3d.md` section 6 carries the measured figures from item 2 in place of today's 0.32 ms.

Not on the list, by ruling: a cheaper draw (4.1), the two-process session (4.2), L7 (4.3), the polish items, and section 6.

---

## 8. Questions for Carl

1. **A real two-copy Friends test of the select fix.** Nothing on this machine can run a Friends console session between two copies of the game without hands. I am accepting a single-machine comparison for now (two hidden runs, one with the Redesigned select on and one with it off, which must end with identical memory). A true two-copy test needs a small test rig, about two to three days. Should it be built before the Redesigned select reaches players, or now? Recommended: before release, not now. Until then, a wrong fix would show up as a Friends join being refused, not as a broken match.
