# Redesigned UI: live 3D on the select screens

live-3d round 1, 2026-11-27. Owner: Carl. Audience: the engineer who builds it and the reviewer who scores the captures.

This is the feasibility study and the buildable spec for two decisions Carl has made:

- **Option 3, live 3D fighters.** The selected fighter, rendered by the game's own engine at the window's resolution, in each character-select door: lit in the port colour, posed, with its idle animation. Later the VS splash and the results winner.
- **Option 4, live stage previews.** The real stage, rendered by the engine at the window's resolution, as the stage-select preview and behind the loading band.

Option 1 (disc art enlarged at load, commit a4136a47, `port/runtime/gx/ui_sources/redesigned/upscale.inl`) is done. It is the fallback whenever 3 or 4 cannot show.

**Live-3d L-A review** (2026-11-28). Phase L-A is built and reviewed: `reviews/live3d-LA.md`, 76 of 100, the proof holds. Changed here, each marked "live-3d L-A review": 2.5, 3.1 B and C, 3.4, 3.5, 5 (rules 10 to 12), 6, 7.3, 7.4, 8 (status, criteria 2, 6 and 7, L-B's step 0) and 9.

**Live-3d L-B0 review** (2026-11-28). Step 0 is reviewed: `reviews/live3d-LB0.md`, 89 of 100. L2 to L6 are closed. L1 and X1 are closed in code and open in proof: the budget lines time 0.32 ms of the 0.50 ms a playing fighter costs by the clock, and X1 has not been shown between two seats. Five items, M1 to M5, remain; the review's section 7 is the whole list. Changed here, each marked "live-3d L-B0 review": 3.5, 5 (rules 5, 13 and 14), 6, 7.5, 8 and 9.

**L-B step 0, the L-B0 review's list** (2026-11-28, built). M1 to M5 are in; evidence in `captures/rui/live3d/` (`summary.json`, the step's runs under `before_d18/`). What changed, and what was measured:

- M1: `MELEE_TEST_RUI_SESSION=1` (`SH/mu_redesigned_ui.c`) makes the session rule true from the process's first frame; `MELEE_TEST_LIVE3D_SESSION_AT=N` moved there too and only counts the select's frames in the module (P13). Probe check `seats`: two hidden runs that differ only in `redesigned_ui_select` (seat A on, with the live fighter; seat B off), the vanilla route through a stage picked on the vanilla stage select and 692 match frames. Identical digest files (1,801 rows); heap 0's hash equal on all 173 select frames and all 230 stage-select frames (the heap line is now printed on the stage select too); the hit-box hash the vanilla table's, "redesigned" never logged at seat A; heaps 3 to 5 and the seed equal on match frame 0; no `0xF9` token and 0 overlay vertices at seat A on both screens; the captures of both screens pixel-identical. The control (seat A without the session) differs from seat B on every select frame, so the comparison can see a difference. With the session on from the start heap 0 was equal without any further change: the difference the reviewer saw came from the select's set-up running its Redesigned branches before the old switch took effect. Unit test `native_rui_session` (`sourceport/game/tests/rui_session.c`, the shipping functions extracted): each of a console session, a join pending or locked, a join boot, a resimulation and both test switches makes both screens vanilla and leaves the vanilla hit boxes.
- M2: the budget line carries the frame's whole cost: `l3simf` (the simulation thread's own work, without the hand-over), `l3sub` (the hand-over: the frame queue's push, or the whole render when the renderer runs on the simulation thread, as in every automated run), `l3dec` (its GX decode outside the hand-over) and `l3rtf` (the backend's whole frame, overlay included). Probe check `wall`. Where the reviewer's unlined 0.18 ms sat: on the simulation thread, not the render side. One playing fighter, 1080p, against off: `l3simf` +0.253 ms, of which the module's spans (`l3sim + l3draw`) are 0.164 and the rest (+0.089) is the frame's end: the vertex decoder's wait at the hand-over, the texture snapshots and the draws' bookkeeping, which `l3draw` could not see because the decoder runs on its own thread; `l3rtf` +0.188 ms, of which `l3rt` is 0.173 and 0.015 is the frame outside the span; the hand-over around the render +0.015. Section 6 has the figures.
- M3: the game's flag read is one atomic load (`live_view::game_flags()`): the live views fold the seat's flags, the redraw bits and the give-up into one word wherever they change. Unit test: `game_flags()` returns while another thread holds the views' mutex.
- M4: a wanted slot with no texture, or a redraw request unanswered, for 8 game frames is given up for the visit: its texture is no longer made, the game loses the live flag and the module stops through its own guard; leaving the select lifts it. `MELEE_TEST_RUI_LIVE3D_FAIL=texture`: given up within the select's first 10 frames, the module stopped on its 12th, no draw and no token, the capture identical to feature-off, the clock within 0.002 ms of off, nothing in the log feature-off does not print but the one give-up line. Unit tests for both bounds and the reset.
- M5: the probe runs `seats`, `wall`, `texture`, `digest_still`, `flip` (now with a second burst of the game's own picture: on every frame the overlay's layer and the game's agree, one switch), `sizes` (900p, 768p, 4:3, 21:9), `still` and `swapstill`; `summary.json` lists them; `rvz` is gone.
- Polish: P9 (drawn only after a draw), P10 (one leading underscore), P11 (the session asked once), P13 (above).

**Decision 18, the first optimisation pass** (2026-11-29, built; not reviewed). DIRECTION decision 18 replaces the L-B0 allowance with zero impact. Done:

- **Half the draws.** A playing pose moves two animation frames on every second select frame, at the animation's speed, and the model is drawn only on those frames; a still one as before. A loop restarts on frame 0, so an animation of L frames repeats every L + (L & 1) select frames (Fox: 120). A view's age now counts game frames, not presents, so the pose held over two frames stays current at any refresh rate.
- **The resolve of the copied rectangle only.** With MSAA a live copy resolves its rectangle of the frame buffer (`ResolveSubresourceRegion`, the depth pass scissored), not the whole frame.
- **The first draw off the frame.** The textures a fighter's first draw needs are decoded and their resources made on a worker thread. Until they are ready the slot is not resolved, the door keeps the portrait and the host asks for no redraw (`live_view` pending, not counted towards the 8-frame give-up). Measured: the render thread's worst lock-in frame 9.3 ms before, 2.1 to 2.3 ms after for Fox, the same as feature-off's worst on those frames (2.1 ms); Falco 5.6 ms before, 1.0 to 1.1 ms after. The model now shows 3 frames after the lock-in at 60 Hz (criterion 3, run paced).
- **One word for the game, no lock** (M3), and nothing allocated on a frame's path: the prescan of a slot's textures runs only until its model has drawn complete under its tag.

Measured (`tools/live3d_probe.py wall`; hidden runs, the simulation thread draws each frame; the clock is the host's own retrace-to-retrace time, the median of consecutive pairs of frames, on minus off in each of five rounds, the median of rounds). The machine was shared with another session's capture runs (three `melee_source.exe` at once) while the "after" figures were taken; the rounds moved by up to 0.1 ms, so the figures are good to about 0.03 ms. "Before" is the close of step 0 (section 6), measured on a quiet machine with means; that binary could not be run again (Windows Defender blocked it, `Trojan:Win32/Bearfoos.A!ml`, a machine-learning heuristic on our own build).

| Against feature-off, per select frame | Before: clock | Before: simulation / render | After: clock | After: simulation / render | GPU, live spans before / after |
|---|---|---|---|---|---|
| One playing fighter, 1080p | +0.46 to +0.51 ms | +0.253 / +0.188 ms | +0.23 ms | +0.118 / +0.090 ms | 0.018 / 0.018 ms |
| Four draws of the model | +1.53 ms | +0.692 / +0.786 ms | +0.73 ms | +0.353 / +0.395 ms | 0.032 / 0.031 ms |
| A still fighter | +0.001 ms | 0 / 0 | +0.007 ms (Motion Off +0.008, Reduced +0.0065) | within noise | 0 |
| One playing fighter, 4K, MSAA 8 | +0.57 ms | +0.259 / +0.195 ms | +0.24 ms | (split within noise) | 0.190 / 0.125 ms; whole frame +0.18 / +0.04 ms |

The lines explain the clock exactly now that both are read from the same frames (difference 0.5 µs or less). On a frame that draws, the draw costs what it did (`l3draw` 0.15 ms, `l3rt` 0.17 ms); half the frames draw. Frame timing in the real configuration (`pacing`: the render thread, 60 Hz, not --fast): no frame past the 60 Hz deadline with the feature off, on, or four draws (worst simulation work 8, 16 and 7 ms, the 16 ms one a single spike); the presentation's intervals were dominated by the other session's load (worst 87 ms with the feature off) and do not yet show whether there is a difference. Both need a run on a quiet machine.

What is left, line by line, and why it is not lower yet:

- **Simulation thread, about 0.12 ms a frame for one playing fighter** (0.24 ms on each drawing frame): on a drawing frame the camera callback takes 0.15 ms (the module walks the model, its joints' matrices and 102 draws in three passes, and the host parses the commands into draws, each draw's state copied into the frame and its textures compared with their last snapshot), and the frame's end 0.075 ms more (mostly the vertex decoder's wait at the hand-over). It is on the simulation thread because the game's GX stream is single and the model is the game's own object. To take it off: (a) draw the model in the simulation thread's idle time after a frame's hand-over, into the next frame's stream (the frame is then not later by it; it needs the module's GX state to be left as the game expects at a frame's start); or (b) keep each pose's picture once drawn (a loop of 60 poses: 32 MB a door at 1080p, 126 MB at 4K), after which a playing fighter costs nothing on any thread. (b) is a video-memory trade, for the director.
- **Render thread, about 0.09 ms a frame** (0.18 ms on each drawing frame): executing the 102 draws (constants, pipeline, textures) and the resolve. The host's decoded display lists kept between frames (the review's third item) would save the vertex decode on the decoder thread and its wait, not this; it is not done: the vertex arrays the lists index are game memory the native game writes without the host seeing, so a kept decode must compare them every frame, which costs most of what it saves. Walking the model once for the three passes (the fourth item) saves nothing measurable: `HSD_JObjDispAll` stops at the root for a pass with no member.
- **GPU, 0.018 ms a frame at 1080p, 0.125 ms at 4K with MSAA 8** on drawing frames, for the draws and the resolve.
- **The first draw**: the simulation thread's lock-in frame is 0.6 to 1.3 ms longer than feature-off's (the load, 0.2 to 0.3 ms, and the first snapshot of 1.6 MB of textures); the render thread's is not.
- **The overlay** is unchanged by the live fighter (within 0.01 ms); the Redesigned select's own overlay cost (about 0.05 ms a frame) is outside this pass.

**L-B step 0** (2026-11-28, built; reviewed, see above). X1, L1 to L6 are in; L7 waits for the new doors (decision 15). What changed against this text, and the measurements:

- X1 and L2: `mu_rui_css_active()` and `mu_rui_sss_active()` are 0 in a console session, with a join pending or locked (a join boot too) and during resimulation; the overlay draws nothing of its own on a select the game runs vanilla. The live module has one guard (`l3_may_run`) in both entry points, and the select's frame call sits above the join lock's return. Test switch `MELEE_TEST_LIVE3D_SESSION_AT=N`; `tools/live3d_probe.py session`.
- L1: the budget line carries `l3draw`, `l3rt`, `l3gpu` (and `l3tok`, `l3seq`, `l3anim`, `l3rtd`). Measured, Fox playing, median of 20 runs at 1080p: `l3sim` 0.006 ms, `l3draw` 0.150 ms, `l3rt` 0.165 ms (102 draws), `l3gpu` 0.017 ms; 0.32 ms of CPU a fighter, twice the 0.155 ms allowance, inside the 0.6 ms ceiling. (Live-3d L-B0 review: these lines are the timed spans only. By the clock one playing fighter is 0.50 ms a frame and four draws are 1.53 ms; see section 6.) Four draws of the model (`MELEE_TEST_LIVE3D_DRAW_REPEAT=4`, one span: close to, not the same as, four doors): 1.15 to 1.17 ms of CPU, inside 2.0 ms. 4K: the same CPU, GPU 0.036 to 0.038 ms; 4K with MSAA 8: GPU 0.19 ms (four draws 0.24 ms). A still model is drawn once: Motion Off, 0 draws over 178 steady frames. The host asks for a still model again through `MU_RUI_FLAG_LIVE3D_REDRAW0 << slot` when its picture is missing, recreated or of another tag (the game now reads these bits besides the flag, 5.5). The first draw of a fighter costs the render thread about 8 ms once (texture decode): the one frame over 4 ms section 6 allows per lock-in.
- L3: the rectangle is snapped to whole screen pixels after the overlay's scale and the texture is exactly its size (1080p 324 x 406, 1200 lines 324 x 406, 1440p 433 x 541, 4K 649 x 812).
- L4: the sequence byte is compared; a resized or recreated slot texture holds no picture until a copy lands in it.
- L5: DLSS, XeSS and FSR switch the live view off (`dlss_active_`); not run, this build has none of them.
- L6: the static is in `l3`; `shim/mu_live3d.imports` is checked by a PRE_LINK step (`sourceport/tools/check_live3d_imports.py`).
- 3.5, compressed images: the game never reads one. `melee_source.exe` refuses an RVZ ("no readable file table"); the launcher unpacks RVZ, WIA and CISO to a full ISO when one is picked. The load is therefore always from a plain image: 0.26 ms median, 0.44 ms worst over 10 runs.
- Snapshot version 6 appends `live3d_draw_us`.

Nothing in this round was built or run. Every claim about the code cites the file read. File sizes were read from the file table of the NTSC 1.02 disc on this machine. Every time, memory and heap figure that is not a file size is an **estimate** and is marked so; phase A exists to replace the estimates with measurements.

Paths: `M/` is `sourceport/extern/melee/src/melee/`, `B/` is `sourceport/extern/melee/src/sysdolphin/baselib/`, `SH/` is `sourceport/game/shim/`, `GX/` is `port/runtime/gx/`.

Contents: 1 Verdict · 2 What the code says · 3 Option 3 · 4 Option 4 · 5 Netplay rules · 6 Budgets · 7 Fallback rules · 8 Phases · 9 Capture route · 10 Open questions

---

## 1. Verdict

| | Feasible? | How | Size |
|---|---|---|---|
| **3. Live fighter in the door** | **Yes.** | The game draws a plain model (no Fighter object) into a corner of its own frame buffer and copies it out, the way Classic mode's intro already does. The host turns that copy into a texture the overlay draws inside the door. | Medium to large: about 4 to 6 engineer-weeks for all doors, all fighters and three backends. Phase A (one fighter, one door, D3D12, offline) is about one week. |
| **3, later: VS splash, results winner** | **Yes**, on the same mechanism. | VS splash: the same model module, two slots. Results: the vanilla results scene already draws the winner; tag those draws and reuse the texture path. | Small each, once the door works. |
| **4. Live stage inside the stage select** | **No, not at reasonable cost.** | A stage cannot be unloaded inside a scene, its start-up code draws random numbers and expects a match around it, and the stage select runs online. | Not recommended. |
| **4, best achievable: stage pictures** | **Yes.** | A second, hidden copy of the game renders each stage once with the real engine, stage only, at the window's resolution, and saves the pictures. The stage select shows them. The main game is never touched. | Medium: about 2 to 3 weeks. |
| **4, optional later: stage live feed** | **Yes, out of process only.** | The same hidden copy stays alive on the stage select and streams the hovered stage through a shared texture. | Large: 4 weeks or more, per backend. Decide after the pictures ship. |

In one line: **the fighter can be truly live and in-process; the stage should be engine-rendered but out of process.**

---

## 2. What the code says

### 2.1 How a frame is made (host)

- The game writes GX commands; `GX/gx_core.cpp` decodes them into a `Frame`: draws, EFB copies and their order (`struct Frame`, `struct EfbCopy`, `struct FrameCommand`, `GX/gx_core.h:184-287`). A copy to a texture is recorded by `BP_TRIGGER_EFB_COPY` (`gx_core.cpp:917-940`).
- Each backend replays the frame into one internal render target, the EFB, at `640 x 528` times an integer scale (`EFB_WIDTH`, `EFB_HEIGHT`, `gx_core.h:27`; `D3D12Backend::create_efb`, `gx_d3d12.cpp:1787`). With no override the scale is `ceil(window height / 480)` (`pick_scale`, `gx_d3d12.cpp:1770-1781`): x3 at 1080p, x3 at 1440p, x5 at 4K.
- **A second render target already exists in effect.** An EFB-to-texture copy keeps a GPU texture at the internal resolution, keyed by the copy's destination address: `D3D12Backend::execute_copy` (`gx_d3d12.cpp:4635-4725`, map `efb_copies_`), `D3D11Backend::execute_copy` (`gx_d3d11.cpp:1742`), Vulkan `copy` (`gx_vulkan.cpp:2566`). Colour, depth (`is_depth`, as R32F) and alpha-keeping (`efb_alpha`) copies are all handled. A copy with the clear bit clears only its own rectangle (`clear_efb`, `gx_d3d12.cpp:4619`).
- The game can speak to the host inside the command stream with private one-byte tokens: `0xF1` draw owner, `0xF2` skinned, `0xF3` to `0xF6` render semantics, `0xF7` stage map tag, `0xF8` the online select's under-hand mark (`gx_core.cpp:1158-1185`; sent from `B/gobj.c:136-172` and `M/mn/mncharsel.c:77-99`). `0xF9` is free.
- The overlay is Dear ImGui, drawn after the game picture: `gx::redesigned_ui::draw` is called from `GX/pc_settings.cpp:6773`; the draw data is rendered by `PcSettingsUI::draw` (`pc_settings.cpp:13490`). On D3D12 it is the stock `imgui_impl_dx12` with our own descriptor heap and slot allocator (`pc_settings.cpp:3965-3986`), so any GPU texture can be given a slot and passed to `ImDrawList::AddImage` as an `ImTextureID`. D3D11 takes a shader resource view; Vulkan takes `ImGui_ImplVulkan_AddTexture`.

Conclusion: no new render target, viewport system or render pass is needed for the fighter. The missing pieces are a tag on one EFB copy, a small resolve blit, and a texture handle for ImGui.

### 2.2 How the select screens are built (game)

- Both are ordinary minor scenes: `GS_CSS` and `GS_SSS` in `M/gm/gmscdata.c:122-135`. A scene change rebuilds the main heap (heap 0) and the object system (`gm_801A4014`, `gm_801A4BD4` in `M/gm/gmscene.c:248`; `lbHeap_80015900`, `M/lb/lbheap.c:82`).
- Character select: `mnCharSel_Scene_OnEnter` (`mncharsel.c:6957`) loads `MnSlChr.usd` (3.81 MB), `MnExtAll.usd` (1.31 MB) and a sound bank into heap 0; `mnCharSel_802640A0` (`:5661`) builds one camera whose render callback draws GX links 0 to 4 (`gxlink_prios = 0x1F`, `:5774-5782`), lights on link 0, the menu on link 1, coins on 2, hands on 3. **Door portraits are 2D**: a texture-animation frame (`mnCharSel_8025D5AC`, `:1266`).
- Stage select: `mnStageSel_Scene_OnEnter` (`M/mn/mnstagesel.c:1277`) loads `MnSlMap.usd` (0.64 MB). The preview is a flat model whose animation frame is set to `50 x preview index` (`fn_8025A090`, `:991`). **There is no 3D stage on the stage select.**
- With the Redesigned UI on, the camera callbacks are already replaced: `mu_css_camera_render` (`mncharsel.c:77-87`) and `mu_rui_sss_camera_render` (`mnstagesel.c:1041-1052`) erase to `(10, 15, 24)` and draw no links. Everything vanilla vanishes at once; there is no per-object hide. A live model therefore needs its own camera object, which is convenient: it is the only thing the game draws.

### 2.3 How vanilla shows a fighter outside a match

- **Classic mode's intro is the precedent.** `fn_801852FC` (`M/gm/gm_1832.c:684-705`) draws each fighter in turn and copies the frame buffer into 380 x 400 RGB5A3 and Z24X8 textures with `HSD_ImageDescCopyFromEFB` (`B/tobj.c:1661`), allocated at `gm_1832.c:905-910`. The results screen does the same (`fn_80179990`, `M/gm/gm_1798.c:146-224`), and Pokemon Stadium's screen copies the whole picture (`grStadium_801D2D78`, `M/gr/grpstadium.c:1275`). All of these already work in the port through the copy path of 2.1.
- Those scenes use a **demo Fighter**: `Player_80036F34` to `ftDemo_CreateFighter` (`M/ft/ftdemo.c:61-138`). It needs the whole fighter runtime first: `Camera_Init`, `mpColl_80041C78`, `Ground_801C0378`, `Stage_802251E8(St_Kind_Dummy)`, `Item_80266FA8`, `efLib_Init`, `efAsync_LoadSync`, `Fighter_800679B0` (which loads `PlCo.dat`) and `Player_InitAllPlayers` (`fn_80186634`, `gm_1832.c:1295-1316`; `vi0102.c:113-175`). It runs five per-frame procs (animation, update, map, collision, dynamics), can call `HSD_Randi` and play sounds (`M/ft/fighter.c:1832, 3035-3046`), and writes animation pointers into the shared fighter data (`ftData_80085B98`, `M/ft/ftdata.c:1763-1794`, writes `ft_data->x14[i].x14`).
- **No code shows a fighter as a plain model.** The nearest thing is on the host: `port/runtime/host/skin_thumbnail.cpp` (`render_costume_picture`, `:360`) parses a costume file and rasterises the rest pose on the CPU for the settings screen.
- But the pieces a plain model needs are free functions that do not take a Fighter:
  - the model: `HSD_JObjLoadJoint(costume joint)` (what `Fighter_UnkUpdateCostumeJoint_800686E4` does, `fighter.c:658-672`);
  - which meshes are the high-detail set: `ftParts_8007487C(FtPartsDesc*, FtPartsVis*, costume, DObjList*, DObjList*)` (`M/ft/ftparts.c:515-550`);
  - the animation: `lbAnim_8001E6D8(HSD_JObj*, FigaTree*, FigaTrack*, s8)` once per bone (`M/lb/lbanim.h:27`), walked in tree order as `ftAnim_8006F954` does (`M/ft/ftanim.c:725-760`), then `HSD_JObjAnimAll` each frame.
- Every fighter has a small idle animation file made for the intro scenes: `PlXxDViWaitAJ.dat`, listed in `vi_animation_table` (`M/vi/vi.c:10-25`).

### 2.4 What the data weighs (read from the disc's file table)

| File | What | Size |
|---|---|---|
| `PlXx.dat` | Fighter data, 26 playable | 0.11 to 0.36 MB, about 0.2 MB typical |
| `PlXxNr.dat` | One costume: model and textures | 0.11 to 0.81 MB (Peach), about 0.4 MB typical |
| `PlXxAJ.dat` | Full animation bank | 1.0 to 2.2 MB. **Not needed.** |
| `PlXxDViWaitAJ.dat` | Idle animation only | 3 to 25 KB; all 26 together 0.24 MB |
| `PlCo.dat` | Common fighter data | 0.15 MB. **Not needed** for a plain model. |
| `GrXx.dat` | One stage | up to 2.3 MB; the six legal stages 0.45 to 1.5 MB |
| `MnSlChr.usd`, `MnSlMap.usd` | The select screens themselves | 3.81 MB, 0.64 MB |

So one fighter in a door costs one `PlXx.dat`, one costume file and one idle file: **0.37 to 1.1 MB, typically 0.6 MB.**

- Heaps: 0 is the scene heap, rebuilt at every scene change; 3 (Stay, 5.0 MB), 4 (AllM, 6.3 MB) and 5 (AllA, 9.4 MB) persist (`M/lb/lbheap.c:22-28`). The port's main memory is 40 MB, not the console's 24 (`MEM1_SIZE`, `port/app/source_host.cpp:204`), so heap 0 is roomier than on a console. How much is free on the character select is not known; phase A measures it first.
- Disc reads are synchronous on the simulation thread: `SH/mu_dvd.c:49-60` to `host::disc_read` (`port/runtime/host/host.cpp:571-584`), a seek and a read under a mutex. From a plain ISO on an SSD half a megabyte is well under a millisecond once warm (estimate); compressed images (RVZ, WIA) cost more and must be measured.
- Vanilla already preloads the fighters on the character select, but only once a coin is placed: `mnCharSel_Scene_OnFrame` writes each placed door's fighter and colour into the preload cache and calls `lbDvd_80018254` (`mncharsel.c:7077-7163`), which loads `PlXx.dat` and the costume into heap 4 and the animation bank into heap 5 (`ftData_800855C8`, `M/ft/ftdata.c:1584-1615`). The stage select preloads the stage only on exit (`mnstagesel.c:1866-1871`).
- **The preload cache is not safe to borrow.** `lbDvd_GetPreloadedArchive` (`M/lb/lbdvd.c:433-503`) is not a read: it raises the entry's priority, waits for it, and parses it in place. And the cache frees an entry when a coin is taken back, under any model still pointing into it. This is why section 3 loads private copies.

### 2.5 What netplay depends on

There are two online systems and they differ.

- **Slippi-protocol online** (`SH/mu_online.c`, `SH/mu_slippi_css.c`, `SH/mu_slippi_sss.c`). The select screens are local. Only the picks travel (`mu_slippi_sss_lock_in`, `mu_slippi_sss.c:109-155`). The match seed is set explicitly at match start (`*HSD_RandSeedPtr = mu_online.rng_offset`, `mu_online.c:1914-1915`) and overwritten every frame (`sync_rng_proc`, `:1703-1715`). Rollback exists only inside a match. Desync detection compares fighter fields only (`compute_checksum`, `:472-499`).
- **YouGame console sessions** (Friends). The whole session runs in lockstep, menus included (`menus_lockstep`, `port/runtime/hle/yougame_console_engine.h:56`). Every 60 menu frames both seats compare a digest that includes the random seed (`mu_state_snapshot_words`, `SH/mu_snapshot.c:208-269`); a mismatch ends the session. A guest joining on the character select is checked with a **hash of all of main memory** (`port/app/source_host.cpp:4367-4373`). Here any object, allocation or random draw that one seat makes and the other does not is fatal.
- Rollback snapshots copy all of main memory plus `.data` and `.bss` (`mu_snapshot_ranges`, `SH/mu_exclusions.c:57-100`). They are local and only taken in a match.
- The network runs on its own thread for Slippi (`slippi_net.cpp`); a slow menu frame delays only the local screen. In a console session a slow frame stalls both seats but cannot desynchronise them, because game time is virtual (`yougame_console_engine.cpp:477-505`).
- The Redesigned UI's contract today: the game publishes `MuRedesignedUiSnapshot` (version 4, `port/runtime/abi/mu_redesigned_ui.h:20`) once per drawn frame from `gmscene.c:497`, never during resimulation (`SH/mu_redesigned_ui.c:824`); nothing is written back.

One thing found on the way, outside this feature: with the redesigned character select on, `mu_rui_sync_css_bounds` rewrites the icon hit boxes in game memory (`SH/mu_redesigned_ui.c:515-556`) and the flag is per user. The redesigned select is already kept off in the Friends lobby (`mu_lobby_css()`, `mu_redesigned_ui.c:245`); whether every console session goes through that check was not verified. It should be, before P2 is called online-safe.

Live-3d L-A review: verified by reading, and it does not. A console session runs the offline VS select, where `mu_lobby_css()` is false; `mu_rui_css_active()` and `mu_rui_sss_active()` (`mu_redesigned_ui.c:236, 258`) never ask `mu_console_active()`; and over thirty branches of `mncharsel.c` (cursor thresholds, the roster test, header and name-tag hits) and the stage select's hit test follow them, from each seat's own display setting. Two seats with different settings desynchronise. Ruling: both functions return 0 in a console session, with a join pending or locked, and during resimulation; this is fixed before phase L-B starts (`reviews/live3d-LA.md`, X1 and 4.2).

---

## 3. Option 3: live fighter in the door

### 3.1 Recommended architecture

**The game draws a plain model into its own frame buffer and copies it out; the host resolves the copy to a door-sized texture; the overlay draws that texture in the door.** Three parts.

**A. Game side: one new shim file, `SH/mu_live3d.c`, and three call sites.**

- A *slot* is one fighter on show. Four slots on the character select, one per door.
- A slot holds private data, all in heap 0, all gone at scene exit:
  - `PlXx.dat`, the costume file and `PlXxDViWaitAJ.dat`, loaded with `lbArchive_LoadArchive` (`M/lb/lbarchive.c:78`, heap 0, synchronous);
  - the model from `HSD_JObjLoadJoint` on the costume's joint symbol (name from the costume table, `ftData_803C2360`, `ftdata.c:1394`);
  - the high-detail mesh set chosen with `ftParts_8007487C` and applied with `ftParts_80074D7C(FtPartsVis*, int, DObjList*)` (`ftparts.c:688`), which needs no Fighter either;
  - the idle animation applied bone by bone with `lbAnim_8001E6D8`, with a local copy of the "skip this part" test (`ftParts_8007506C`, `ftparts.c:800`, reads a global table; the module reads the same table from its own `PlXx.dat`).
- It creates **no Fighter object**. It calls nothing from `Player_*`, `Stage_*`, `Ground_*`, `Camera_*`, `Item_*`, `efLib_*`, `efAsync_*`, `lbAudioAx_*`, `HSD_Rand*` or `lbDvd_*`. Section 5 turns this list into a test.
- One camera object, created in `mnCharSel_802640A0` after the lights (`mncharsel.c:5797`), with its own `HSD_CObj` (perspective, 20 degree field of view) and its own lights. Its render callback runs after the select's camera has erased the screen. For each ready slot it:
  1. sets the viewport and scissor to a fixed rectangle of the frame buffer, 320 x 400 native pixels at (0, 0);
  2. loads the slot's lights (3.4) and draws the slot's model, three passes, as `HSD_GObj_80390ED0(gobj, 7)` does for one GX link (links 5 to 8, one per slot; the select's own camera never draws them);
  3. sends token `0xF9` with `slot, fighter, costume, sequence` (five bytes);
  4. copies the rectangle out with the clear bit set (`GXSetTexCopySrc`, `GXSetTexCopyDst`, `GXCopyTex`), to a 32-byte dummy block it owns. The port never writes guest memory for a copy; the address is only a key.
- `mu_live3d_css_frame()` is called from `mnCharSel_Scene_OnFrame` just before `lbDvd_80018254()` (`mncharsel.c:7163`), where the doors' fighters are known. It compares each door's fighter, colour and coin state (`vs.start.players[i]`, `mnCharSel_804A0BD0[i]->x5`) with its slot and frees, loads or keeps. At most one load per frame.
- `mu_rui_publish_frame` (`SH/mu_redesigned_ui.c:815`) reports each slot (3.3).
- All of it is behind a new flag, `MU_RUI_FLAG_LIVE3D 0x00000080`, read once at scene entry, and behind the session rules of section 5.

**B. Host side: tag, resolve, hand over.**

- `GX/gx_core.cpp`: decode token `0xF9` beside `0xF8` (`:1173`); the next `EfbCopy` gets `live_slot`, `live_kind`, `live_costume`, `live_seq` (new fields, `gx_core.h:184`).
- Each backend, in its copy function: a copy with `live_slot >= 0` does not go into the address map. It runs a **live-view resolve**: one blit from the EFB colour and depth rectangle into a per-slot RGBA8 texture whose size is the door's size in screen pixels. The shader box-filters the supersampled source and writes straight colour (live-3d L-A review: not premultiplied; the overlay blends straight alpha, and the texture is never filtered because it is drawn one texel to one screen pixel) with alpha taken from depth (anything drawn is opaque; the cleared background is transparent), raised by the EFB's own alpha where the pixel format keeps one (not built in L-A; due with the allow-list in L-B). When the source cell is smaller than a destination pixel (internal resolution set below the door's size) the taps are bilinear, never one nearest tap (live-3d L-A review). This is where anti-aliasing of the silhouette comes from: at 1080p the source is 960 x 1200 for a 300 x 304 destination.
- `GX/gx_backend.h`: two calls. `set_live_view_size(slot, w, h)` from the overlay; `live_view(slot, LiveView*)` returning the texture as an `ImTextureID`, its size, the tag bytes and its age in presented frames.
- ImGui handle: D3D12 takes a slot from the allocator at `pc_settings.cpp:3973` and creates a view of the slot texture; D3D11 passes the view; Vulkan calls `ImGui_ImplVulkan_AddTexture` once per slot texture.
- D3D12 first (`execute_copy`, `gx_d3d12.cpp:4635`), then D3D11 (`gx_d3d11.cpp:1742`) and Vulkan (`gx_vulkan.cpp:2566`).

**C. Overlay: draw it.**

- `menus::draw_css` (`GX/ui_sources/redesigned/menus.inl:837`) asks for slot `i` when it draws door `i`. If the view's tag equals the door's fighter, costume and sequence in the snapshot (live-3d L-A review: the sequence was missing from this sentence, though DIRECTION section 7 has it; the low byte the token carries is compared), and it is no older than two presented frames, it draws the model (3.4). A still model (choosing, Motion Reduced or Off) is drawn and resolved once, when it becomes ready and whenever the slot texture is recreated; for it the age rule does not apply and the tag alone says the picture is current (live-3d L-A review). The door's rectangle is snapped to whole screen pixels after the overlay's scale, and the view is requested and drawn at exactly that size (live-3d L-A review: at 1440p and at 1200 lines L-A drew a 542-row texture into 541.33 pixels). Otherwise it draws today's portrait (`DiscAssetBank::csp_portrait`, `assets.inl:641`). Section 7 lists every case.
- Cost to the overlay: two textured quads per door.

### 3.2 Why this and not the others

| Alternative | Why not |
|---|---|
| **Demo Fighter on the select screen** (what Classic's intro does) | It needs the stage, camera, item, effect and player systems started on a menu, writes into shared fighter data, can draw random numbers and play sounds. Every one of those is a way to change what a match or a lockstep session sees. The plain model needs none of them. It remains the right tool where vanilla already uses it: the results screen. |
| **Borrow the preload cache's copy of the fighter** | Zero extra memory, but `lbDvd_GetPreloadedArchive` changes the cache, and the cache frees entries under us. Private copies cost about 0.6 MB a door and remove the whole class of fault. Revisit only if heap 0 is short (phase A, gate 0). |
| **Host draws the game's tagged draws into its own render target** | Cleaner in theory, but it needs target switching in the middle of a frame in three backends, with their pipeline caches, MSAA, upscalers and looks. The copy path already exists in all three and already runs for the results screen. |
| **Host-side model renderer** (grow `skin_thumbnail.cpp` into an animated GPU renderer) | Touches no game memory at all, so it would be safe even in lockstep sessions. But it is a second implementation of the engine's materials, lighting, skinning and animation, times three backends, and it would not match the game's own look or the active look and costume mods without constant care. Large, and it does nothing for stages. |
| **Leave a hole in the overlay and let the game draw the fighter in place** (the old P5 note) | The overlay is drawn over the game picture, so the fighter would sit under the port field and the halftone, not over them. A texture can be placed in the right layer. |

### 3.3 Snapshot additions (version 5)

Appended to `MuRuiCssPort` (`port/runtime/abi/mu_redesigned_ui.h:388`):

- `live_state`: 0 none, 1 loading, 2 ready, 3 failed (the door keeps the portrait).
- `live_kind`, `live_costume`, `live_seq`: what the slot shows; `live_seq` rises on every change.
- `live_anim`: 0 holding the first frame, 1 playing.

Camera framing comes from a host table (`GX/ui_sources/redesigned/tables.inl`, 26 rows: look-at height, distance, yaw), sent to the game with the flags. It is display data.

### 3.4 The look (what the engineer builds, what the reviewer checks)

- **Where.** A rectangle 300u wide and 304u high (the field's full height), 10u in from the field's right edge, bottom on the bottom bar. At 4:3 it is flush right. It replaces the portrait; nothing else in the door moves.
- **Layer order in the field**, bottom to top: port gradient, halftone, ghost numeral, **model shadow, model**, series label and name, `micro` flash. The name is always in front of the model.
- **Framing.** Three-quarter view, turned 25 degrees toward the name. Tall fighters are cut at the knee by the bottom bar with the head about 20u under the top bar; fighters under 12 world units tall (the round and the small) stand whole on the bottom bar. The model never leaves the field and never covers the costume pips.
- **Light.** Key light `paper` from the name's side and above; ambient at 35%; **rim light in the door's colour** from behind on the far side: the port's bright colour, the team's colour in teams, CPU grey on a CPU door. The rim is how "port-colour lit" is done; the fighter's own colours stay true. Live-3d L-A review: at 35% ambient the fighter came out at half the portrait's brightness (Fox: mean luminance 68 of 255 against 137, 30% of the model under 32) and the rim tinted 12% of it. L-B retunes the rig (ambient 55 to 60%, the key nearer the camera, the rim further behind) to this reference test, Fox in the default costume on the P1 door: mean luminance 100 or more inside the matte, under 10% of it below 32, under 6% of it tinted by the rim.
- **Separation.** A hard shadow: the model's silhouette in `void` at 45%, offset (8, 8)u, clipped to the field. It is one more quad with the same texture and a `void` tint. A red fighter on the red door must still read; acceptance is a capture of each port colour's own-coloured costume.
- **Choosing** (coin in hand): the model holds the first frame of its idle pose at 55% opacity. **Locked**: full opacity and the idle animation plays; the field flashes `paper` for `micro` as today. Lock-in is therefore visible in motion as well as in the word LOCKED.
- **Motion setting.** The idle animation is ambient: Reduced and Off hold the first frame. Nothing about the model tweens in or out; it is there or the portrait is.
- **Input first.** On the frame a selection changes, the name changes and the door shows the portrait. The model replaces it when ready (target: within three presented frames at 60 Hz). No frame may show a model that is not the door's fighter.
- **Looks.** The model is drawn by the same pipelines as a match, so the active look applies to it. That is intended.
- **No disc, or any fallback of section 7:** the door is exactly today's door.

### 3.5 Memory and load time

| Item | Where | Amount |
|---|---|---|
| Files per slot | Heap 0 | 0.37 to 1.1 MB, typ. 0.6 MB (file sizes, measured) |
| Model, meshes, animation objects per slot | Heap 0 and HSD object pools | 0.1 to 0.25 MB (estimate) |
| Four doors, typical / worst | Heap 0 | about 3 MB / 5.4 MB (four Peaches) |
| Slot texture | VRAM | door pixels x 4 bytes: 0.4 MB at 1080p, 1.5 MB at 4K, per door |
| Fighter textures in the host's cache | VRAM | the same ones a match would load |

- Live-3d L-A review, measured (Fox, one door): files 633,152 bytes in heap 0; about 149 KB more stays in the engine's object pools after the first load and is reused by later loads (it does not grow, and the scene change returns it); the load takes 0.26 to 0.35 ms from a plain ISO; heap 0 has 15.79 MB free of 21.44 MB with four doors locked and the feature off (gate 0). The pools' share counts against the module cap, and the heap floor is tested again, with 256 KB added, just before the model is built.
- Module cap: 6 MB of heap 0. A load that would pass the cap, or leave heap 0 with under 1 MB free, is refused and the door keeps the portrait (7.5).
- Load on a selection change (estimates): disc read under 1 ms warm from a plain ISO; parse and model build 0.2 to 1 ms; first draw on the render thread decodes 10 to 20 textures and may compile pipelines once (the pipeline cache and `GX/prewarm.h` exist for this). The frame the load lands on is the "one frame on a lock-in" of the menu budget; see section 6.
- ~~If compressed disc images push the read past the budget, phase B moves the read to a host worker that fills a block the module owns and flips `live_state` on a frame boundary.~~ Live-3d L-B0 review: struck. The game never reads a compressed image: `melee_source.exe` stops on one, and the launcher unpacks RVZ, WIA and CISO to a full ISO when one is picked. The load is always from a plain image (0.26 ms median, 0.44 ms worst over ten runs), and it reads the same files the game's own preload reads on the same lock-in.
- Live-3d L-B0 review, the first draw: the first time a fighter and costume are drawn, the render thread decodes their textures in that frame (measured: 8.1 ms for Fox, 4.5 ms for Falco; nothing the second time, the textures stay in the host's cache). That is the one frame section 6 allows on a lock-in. It is not allowed on a hover: when choosing loads on hover (L-B), either the textures are decoded off the frame or the load waits until the hand has rested on the tile for 8 frames.

### 3.6 Risks, ranked

1. **Per-fighter oddities of the plain model.** The Fighter code does things at load that a plain model skips: the per-fighter `ftData_OnLoad`, items held or hidden, Mr. Game & Watch's flat drawing, the Ice Climbers' second climber, Kirby, Zelda and Sheik. Expect a handful of fighters to need a rule each. *Mitigation:* an allow-list; a fighter not on it shows the portrait. The list grows from a 26-fighter capture sheet (phase B). The feature ships useful before the list is complete.
2. **Heap 0 room on the character select** is unmeasured. *Mitigation:* gate 0 of phase A; the cap; the preload-cache route as plan B.
3. **The matte.** Depth-made alpha drops parts that do not write depth (some hair cards, glows). *Mitigation:* add the EFB's alpha where present; check on the capture sheet; per-fighter exception if needed.
4. **Render modes.** Path tracing, RTX, the Remix layer, DLSS 5 and frame generation keep per-present history and treat copies specially (`gx_d3d12.cpp:6030-6040`). *Mitigation:* live 3D is off in those modes (7.3) until each is proven.
5. **Sub-frame presentation and the threaded backend.** A copy belongs to a game frame; the overlay may draw with a snapshot one frame newer or older. *Mitigation:* the tag check in 3.1 C; it is the acceptance test "never a wrong fighter".
6. **True Widescreen and ultrawide** patch projection for some draws (`gx_shader.cpp:749-819`). The model's camera must be left alone. *Mitigation:* tagged draws skip the patch; a capture at 16:9, 4:3 and 21:9.
7. **Costume and model mods** of unusual size or structure. *Mitigation:* the cap, the allow-list and a parse check before the model is built; failure is `live_state = 3`, never an assert.
8. **A first-time shader compile** hitching the render thread on first lock-in. *Mitigation:* prewarm the fighter pipelines while the menu is up; measure.

### 3.7 VS splash and results winner (later)

- **VS splash** (`SH/mu_slippi_splash.c`): the same module with two slots and a larger rectangle. The scene is local and display-only on both online systems' terms once section 5 holds for the door.
- **Results** (`M/gm/gm_1798.c`): the vanilla scene already creates the winner as a demo Fighter with its victory pose and draws it. Do not add a model: let the vanilla draw through. The results camera sends token `0xF9` and one copy, and the overlay places the texture on the winner blade. No new game object, no new random draw. This waits for the results block of DIRECTION section 7.

---

## 4. Option 4: stage previews

### 4.1 Why not live, in process

- **A stage cannot be unloaded inside a scene.** Loading goes `Stage_802251E8` to `Ground_801C0754` to `grDatFiles_801C6038`, then `Stage_8022524C` to `Ground_801C0800`, which builds collision, items, particles and the stage's objects (`M/gr/stage.c:556-627`, `M/gr/ground.c:518-580`). There is no teardown; the scene change is the teardown. Every hover would need a scene change, on a screen that runs online.
- **Stage start-up is not display-only.** Stage code calls `HSD_Randi` freely (for example `M/gr/grcastle.c:710-1500`), starts item and collision systems and expects the camera and match globals. The intro scenes that show a stage (`vi0102.c`, `vi0401.c`) each load exactly one, for the life of the scene.
- **Memory.** A stage is 0.45 to 2.3 MB of files plus its objects, on top of the stage select's own data, with no way to give it back.
- **The stage select is the most netplay-sensitive menu**: the Slippi lock-in and the ranked strike flow run on it.

Each of these can be attacked. Together they make the feature large, fragile and impossible to prove safe online. Not recommended.

### 4.2 Recommended: stage pictures

**A second, hidden copy of the game renders each stage once with the real engine and saves the picture. The stage select shows the pictures.** The main process's game state, heap, random numbers and timing are untouched, so this is safe offline, on Slippi and in console sessions alike.

**The producer: `melee_source.exe --stage-photos <cache dir>`.**

- A new host mode on existing switches: `--hidden`, `--fast`, `--no-music`, `--volume 0`, `--match <stage>:<fighter>` and `--capture-sim-frame` (`port/app/main.cpp:2073-2158, 2349`), run from a private settings, save and replay folder exactly as `tools/rui_capture.py` already does (`rui_capture.py:853-870`). It opens no window, no audio device and no network socket.
- It boots into a match on the stage, lets the stage settle for a fixed number of frames with a fixed seed, and captures one frame in which the host keeps **only the stage's draws**. The host already knows them: the game tags every stage object's draws with token `0xF7` (`B/gobj.c:150-160`, `SH/mu_stage_scenery.c`). Fighters, effects, shadows and the HUD are simply not drawn.
- Camera: a booth camera, set by a shim hook that exists in photo mode only. It starts from the game's fixed camera (`Camera_SetModeToFixed`, `M/cm/camera.h:98`: front-on, slightly above) and then places the stage for the stage select itself: the ledge line centred on (1330, 322) of the 1920 x 1080 canvas at 4.4u per world unit, or smaller for a stage that does not fit the clear area (DIRECTION 6.7). The picture is therefore the finished full-bleed frame, one picture pixel to one screen pixel, and deterministic. The hook is harmless by construction: it runs in a process that plays no match anyone sees.
- Output per stage: one PNG of the 16:9 frame at the main window's resolution (capped at 2560 x 1440; larger windows scale it with the existing Lanczos path; a 4:3 window uses the same file at 0.75), a quarter-size copy cropped on the stage for the cards, and a small sidecar with the scale used. Pokemon Stadium gets a second picture for its frozen form.
- Cache key: disc hash, the set of active stage and texture mods, the look, the aspect, the resolution class and a format version. Any change invalidates the affected pictures.
- Disk (estimate): 2 to 3 MB a stage as PNG, about 90 MB for 29 stages at 1080p, under 200 MB at the cap.

**The scheduler (main process).**

- Starts the producer only when all of these hold: the pictures are missing or stale; the game is on a menu; no match is running; no online session of either kind is open. Lowest process priority.
- Stops it at once when a match or an online session starts.
- A row in F1 Settings shows progress ("Stage pictures 12 / 29") and has "Rebuild".

**The consumer (overlay).**

- `assets::DiscAssetBank` (`GX/ui_sources/redesigned/assets.inl`) gains a stage-picture source in front of `stage_preview` (`:667`). Files are decoded on the worker thread the enlarger already uses (`upscale.inl`); the disc art shows until the picture is ready, so no frame waits.
- `menus::draw_sss` and `draw_sss_full_bg_layer` (`menus.inl:1684, 352`) draw the picture full-bleed for the hovered stage, the quarter-size copy in each card, and the full picture behind the loading band. Layout: DIRECTION 6.7 and 6.1 (live-3d round 1).
- Hover changes swap the picture on frame 0. Up to three full pictures stay in VRAM (about 25 MB at 1080p, 44 MB at 1440p); the 29 card copies cost about 15 MB.

**What it is not.** It is the real stage, drawn by the real engine at the window's resolution, but it does not move. The overlay adds the existing 4% breathing of DIRECTION 4.5.

### 4.3 Optional steps after the pictures

- **Two planes.** The stage tag already separates scenery from the play plane (`mu_stage_map_tag`, bit `0x80`). The producer can save two layers and the overlay can drift them a few u apart. Small, and it reads as depth.
- **Live feed.** The producer stays alive while the stage select is open (offline or online: it is another process), runs the hovered stage, and shares its frame through a shared GPU texture (D3D12 and D3D11 shared handles; Vulkan external memory). The picture shows first and the feed replaces it when the stage is up (an estimate of 0.3 to 1.5 s per stage change). This is the only route to a truly live stage. It costs a second copy of the game in memory (to be measured; several hundred MB), GPU time for a second scene, and transport work per backend. Large. Decide after seeing the pictures in place.

### 4.4 Risks, ranked

1. **A second process of the game.** Single-instance guards, the Discord link, crash reports, antivirus and file locks all assume one. *Mitigation:* the capture harness already runs hidden copies daily on the development machine; the photo mode reuses its isolation (private folders, no network, no audio) and adds a quiet failure path: no pictures, option 1 art stays.
2. **Stage-only filtering misses or over-removes.** Backgrounds drawn outside tagged stage objects, or stage effects tagged as effects. *Mitigation:* a contact sheet of all 29 pictures is the acceptance test; per-stage frame number and include rules live in one table.
3. **Stages that need something to happen** (Stadium's transformations, moving stages). *Mitigation:* a fixed frame and seed per stage; moving stages are photographed at their start.
4. **Stale pictures after a mod change.** *Mitigation:* the cache key; "Rebuild".
5. **GPU contention on weak machines** while the producer runs. *Mitigation:* lowest priority, one stage at a time, menus only, and it runs once.
6. **Disk use.** *Mitigation:* the resolution cap; the cache lives beside the shader cache and is safe to delete.

---

## 5. Netplay rules (how the fighter stays display-only)

The stage pictures need no rules: they are another process. These are for `SH/mu_live3d.c`.

1. **No simulation objects.** No Fighter, no Player block, no stage, camera, item or effect system, no sound call. Only `HSD_JObj` trees, one `HSD_CObj`, `HSD_LObj`s and archives the module loaded itself. Enforced by review and by a link-time list: the file may reference only the functions named in 3.1 A.
2. **No random numbers.** The module never calls `HSD_Rand`, `HSD_Randi` or `HSD_Randf`. A debug build asserts that `*HSD_RandSeedPtr` is unchanged across `mu_live3d_css_frame` and the camera callback; a release build restores it.
3. **Scene heap only.** Every allocation is in heap 0 or the HSD object pools, both rebuilt at the scene change. Nothing in heaps 3, 4 or 5, nothing in the preload cache, no call into `lbDvd_*`. Module state in static storage is listed with `MU_EXCLUSIONS` as `redesigned_ui` is (`SH/mu_redesigned_ui.c:133`).
4. **No timing dependence.** The scene's flow never waits for a model. No frame is added, skipped or delayed. Loads are bounded by section 6 and refused past it.
5. **One-way data.** The game reads flags and one framing table from the host; it reports state through the snapshot. The host never writes game memory. Live-3d L-B0 review: the flags are the feature flag, the still flag (Motion Reduced or Off) and four redraw bits, one per door (`MU_RUI_FLAG_LIVE3D_REDRAW0 << slot`), which the host sets while it holds no current picture of a still fighter. The redraw bits follow the host's GPU state, so they are the one input here that is not a setting. They are allowed because live fighters are offline only, a redraw bit can only cause a draw, and the digest is identical with a still fighter as with a playing one.
6. **The picture under the overlay is unchanged.** The model's rectangle is cleared by its own copy; the frame the game presents is the erase colour everywhere, as today.
7. **Never during resimulation** (`mu_online_resim_active()`), although none happens on this screen.
8. **Session rules.**
   - Offline: on.
   - **YouGame console sessions and Friends rooms: off, always.** Menus are lockstep there and a joining guest is checked with a full memory hash; one seat's heap 0 must equal the other's. The flag reads as zero whenever `menus_lockstep` is true or `mu_lobby_css()` is. This is a hard rule, not a phase.
   - Slippi-protocol online select: the screen is local, the seed is replaced at match start and heap 0 is rebuilt, so the rules above are sufficient in principle. It stays off until phase C proves it by test.
9. **Clean Replays**: the flag is zero with the rest of the Redesigned UI (`redesigned_ui.cpp:318-319`).
10. **Every entry point checks the session** (live-3d L-A review). The frame call and the camera callback share one guard (session rules, flags, join lock), and either one stops the module. L-A checked in the frame call only, and the select's frame function returns before reaching that call while a join is locked, so the camera callback kept drawing. Drawing writes game memory (the light list is rebuilt in the pools every drawn frame), and drawn frames are not lockstep.
11. **The import list is the rule** (live-3d L-A review). Beyond the HSD, GX and OS calls it uses today, `mu_live3d.c` may link against exactly `ftParts_8007487C`, `lbAnim_8001E6D8`, `viGetCharAnimByIndex`, `gm_GetCurrentGameMode`, the read-only tables `ftData_803C1F40`, `ftData_803C2360`, `ftData_803C2468`, `ftData_UnkIntPairs` and `CostumeListsForeachCharacter`, and `HSD_RandSeedPtr`. The list is checked in, and a build step fails on any other symbol (`nm -u` on the object).
12. **No static outside the exclusions** (live-3d L-A review), test switches included.
13. **Reading the flags never waits** (live-3d L-B0 review). The game reads its flags on every `mu_rui_*_active()` call, in matches too. The read is one atomic load. The host keeps the redraw bits in an atomic it writes where a picture's state changes; the game's read takes no lock that the render thread or the overlay can hold. (Step 0 computed the bits under the live views' mutex on every read.)
14. **The host gives up, and says so** (live-3d L-B0 review). When a door's slot has had no texture, or a redraw request has gone unanswered, for 8 consecutive frames, the host stops asking and stops retrying for the rest of the visit and clears the live flag, and the module stops through its own guard. A still fighter is never drawn more than 8 times for a picture that does not arrive.

What cannot be made safe: turning it on in a lockstep session for one seat only. Making it identical on both seats (a synced setting) is possible but is new session protocol; not proposed.

---

## 6. Budgets

DIRECTION section 5 budgets the overlay: 0.5 ms and 15k vertices a frame, with the menu allowances for one-off work. Live 3D adds work in two other places, so it gets its own lines. All targets are for the reference machine of the capture harness and are confirmed or revised by phase A.

| Where | Steady state | One-off |
|---|---|---|
| Overlay (existing budget) | +8 vertices and under 0.01 ms per door. The 0.5 ms and 15k limits do not move. | None. The model's arrival costs the overlay nothing. |
| Simulation thread, `mu_live3d` | 0.08 ms per ready slot, 0.3 ms for four. | 1.5 ms on the frame a slot loads; at most one load per frame; at most one such frame per lock-in. |
| Render thread | 0.3 ms for four slots (draw decode and four resolve blits). | First draw of a fighter: texture decode, to be measured; no more than one frame over 4 ms per lock-in. |
| GPU | 0.6 ms at 1080p, 1.5 ms at 4K, four slots. | None. |
| Stage picture | One full-screen quad; 0 ms extra on the overlay. | Decode on the worker; the swap frame stays inside the 0.5 ms. |

Live-3d L-A review. Measured in L-A, one fighter: animation 0.005 ms a frame (inside 0.08); load 0.27 ms (inside 1.5); recording the resolve 0.008 to 0.017 ms; overlay unchanged. **Not measured in L-A: the draw.** `live3d_sim_us` timed the animation step only; the model's GX commands (simulation thread, in the camera callback) and their execution (render thread) were in no line, and the GPU was not timed. The reviewer's wall-clock runs put the whole of it at +0.49 ms a frame for one fighter, the same at 1080p and 4K and the same with the pose held. Until measurements replace them, these stand in for the table's simulation and render rows:

- The budget line gains `l3draw` (simulation thread, the camera callback), `l3rt` (render thread, the commands between a slot's two tagged copies) and `l3gpu` (a timestamp query over the same span and the resolve).
- Provisional ceiling: 2.0 ms of CPU a frame across both threads for four fighters that are playing; 0.6 ms for one.
- A still fighter (choosing, Motion Reduced or Off) is drawn once (3.1 C) and costs nothing in steady state. (Decision 18: a fighter's first lock-in in a session may draw once more, when its textures, made off the frame, are ready.)
- If four playing fighters cannot hold 2.0 ms on the reference machine, the idle animation is drawn on every second frame before anything else is cut.
- The GPU targets of the table stand and are confirmed or revised by `l3gpu`, also with MSAA 8, where each tagged copy forces a full-frame resolve.

Live-3d L-B0 review. Measured in step 0 and confirmed by the reviewer's runs: `l3sim` 0.006 ms, `l3draw` 0.15 ms, `l3rt` 0.165 ms, `l3gpu` 0.017 ms at 1080p (0.038 ms at 4K, 0.19 ms at 4K with MSAA 8), 102 draws for Fox; the load 0.26 ms; a still fighter one drawn frame and then nothing. The wall clock, per select frame against feature-off: +0.005 ms loaded and not drawn, **+0.50 ms playing**, 0.00 ms still (Motion Off and Reduced), **+1.53 ms for four draws of the model**. So the lines explain 0.32 of 0.50 ms; the rest is CPU on the render side outside the span between a slot's two tagged copies (review M2). The simulation and render rows of the table are replaced by this:

- **One playing fighter: 0.6 ms of CPU a frame over feature-off, all threads. Four: 2.0 ms.** The provisional ceilings above are now the allowance. The 0.08 ms and 0.075 ms a fighter of round 1 are retired: a fighter costs what the engine costs to draw him, the same as in a match, and a cheaper path for the select alone is not asked for.
- **The lines explain the clock.** For one playing fighter and for four, `l3sim + l3draw + l3rt` (and any line added for the remainder) is within 10% or 0.03 ms of the wall clock's on minus off, whichever is larger. A still fighter is within 0.01 ms of off.
- **Measured at the close of step 0** (M2; `tools/live3d_probe.py wall`, `captures/rui/live3d/before_d18/wall.json`; hidden runs, the simulation thread draws each frame; the clock is 7,700 minus 1,700-frame runs, best of five, interleaved). Per select frame against feature-off:

| | Clock | Lines (`l3simf + l3sub`) | Simulation thread own (`l3simf`) | Render (`l3rtf`) | GPU, whole frame | GPU, live spans (`l3gpu`) |
|---|---|---|---|---|---|---|
| One playing fighter, 1080p | +0.456 to +0.513 ms (two runs) | +0.452 to +0.457 ms | +0.253 ms | +0.188 ms | +0.02 ms | 0.018 ms |
| Four draws of the model | +1.53 ms | +1.50 ms | +0.692 ms | +0.786 ms | +0.04 ms | 0.032 ms |
| A still fighter (Motion Off; Reduced the same) | +0.001 ms | +0.001 ms | 0.000 ms | +0.001 ms | 0 | 0 |
| One playing fighter, 4K, MSAA 8 | +0.569 ms | +0.463 ms | +0.259 ms | +0.195 ms | +0.18 ms | 0.190 ms |

  The lines held the clock within the tolerance for four draws (-0.036 ms) and for a still fighter; for one fighter the two clock runs differed by 0.057 ms from each other while the lines moved by 0.005, so the clock of runs without the budget line is no steadier than about 0.05 ms here. The check now compares the lines with the clock of the same runs (the budget line on in both), and still reports the clock without it.
- **A still fighter costs nothing** in steady state, and is drawn again only on the host's request (5.5), at most 8 times unanswered (5.14).
- **GPU: 0.6 ms at 1080p, 1.5 ms at 4K, four doors, MSAA 8 included.** With MSAA every door's copy resolves the whole frame buffer, so four doors are four resolves; the four-draw switch has one.
- **Four real doors are measured in L-B**, with four different fighters and with the four heaviest on the allow-list. If they miss 2.0 ms or the GPU line, in this order: a playing fighter is drawn on every second frame; a multisampled buffer is resolved for the copied rectangle only, or once for all doors; the host keeps its decoded form of a model's display lists between frames; the model is walked once for the three passes.
- **One frame over 4 ms on the render thread per lock-in** stands for the first draw of a fighter (3.5). A hover gets none.

- `MELEE_TEST_RUI_BUDGET=1` (`redesigned_ui.cpp:533`) gains `live3d_sim_us`, `live3d_slots`, `live3d_resolve_us` on its line, and `tools/rui_measure.py budget` reads them with the same rule as today: the median over at least 20 runs of each run's worst frame per event.
- A lock-in may therefore cost, once: the overlay's existing one frame over 0.5 ms, plus one simulation frame up to 1.5 ms of module time. Neither may repeat within four frames.
- The producer process is outside every budget because it never runs during a match and is not the game the player is in; its only limit is that menu frames of the main process stay inside theirs while it runs (checked in phase D).

---

## 7. Fallback rules: when option 1 art shows instead

The door shows the enlarged disc portrait, exactly as today, whenever any of these holds. The stage select shows the enlarged disc preview whenever its picture is missing.

1. **Off.** The setting is off, the Redesigned select is not active (`mu_rui_css_active()` is 0: MEX builds, lobby, Squad Strike, ranked animation), or Clean Replays is on.
2. **Session.** A console session or Friends room, always. The Slippi online select until phase C passes.
3. **Renderer.** A backend without the live-view resolve (D3D11 and Vulkan until phase B); path tracing, RTX, the Remix layer, DLSS 5, frame generation; low-spec mode; DLSS, XeSS and FSR until each has passed a still-model matte burst with no changing frame (live-3d L-A review: they draw at a lower scale with a moving sub-pixel offset, and no build with them was at hand). The backend reports "no live view" and the game is told through the flag, so it creates nothing.
4. **Not ready or not matching.** `live_state` is not 2; the texture's tag differs from the door's fighter, costume or sequence; a playing model's texture is more than two presented frames old; the slot texture was recreated and has not been resolved into since (live-3d L-A review); the screen is leaving.
5. **Memory.** The load would pass the 6 MB module cap or leave heap 0 under 1 MB; an object pool is exhausted; the slot texture cannot be created (out of video memory). Checked before allocating. A refusal sets `live_state = 3` and never asserts. Live-3d L-B0 review: a texture the host cannot create, or an overlay heap with no free slot, is the host's refusal, and the game must hear of it: after 8 frames without a picture the host gives the slot up for the visit and clears the live flag (5.14). Step 0 retried and drew on every frame for ever.
6. **Fighter.** Not on the allow-list; Random; a locked fighter; an empty or closed door.
7. **Data.** The costume file fails the parse check (a malformed mod).
8. **Stage pictures.** Missing, stale, still decoding, or the producer failed for that stage.

A fallback is silent. It is never an error state on screen, and a door never changes size or layout because of it.

Test switches: `MELEE_TEST_RUI_NO_LIVE3D=1` (never create slots); `MELEE_TEST_RUI_LIVE3D_FAIL=alloc|late|mismatch|parse` (force each failure); `MELEE_TEST_RUI_NO_STAGE_PHOTOS=1`. Live-3d L-B0 review adds `MELEE_TEST_RUI_LIVE3D_FAIL=texture` (the host cannot create the slot texture) and `MELEE_TEST_RUI_SESSION=1` (the select screens act as in a console session from the first frame of the process; `MELEE_TEST_LIVE3D_SESSION_AT=N` remains for a session that starts mid-visit).

---

## 8. Phases

| Phase | Scope | Size |
|---|---|---|
| **L-A Proof** | One fighter in door 1, locked state, D3D12, offline VS select, 1080p. Fox and Falco only (the harness can already select them). **Built and reviewed 2026-11-28: 76, the proof holds (`reviews/live3d-LA.md`).** | About 1 week |
| **L-B Doors** | Step 0 (live-3d L-A review, about three days): review items L1 to L6 and X1, the load measured from a compressed image, criteria 2, 6 and 7 run again. **Step 0 built and reviewed 2026-11-28: 89 (`reviews/live3d-LB0.md`); M1 to M5 close it.** Then: four doors, choosing and locked, costumes, teams and CPU doors, 4:3, the 26-fighter allow-list, D3D11 and Vulkan, the setting, the budget lines. The engine work can start on today's door; the look (lighting, rim colour per door, placement) needs P2's doors. | 2 to 3 weeks |
| **L-C Online and after** | Slippi online select proven by test; VS splash; results winner. | 1 to 2 weeks |
| **L-D Stage pictures** | Producer mode, scheduler, cache, stage select and loading band layout, cards. Independent of A to C; can run in parallel. | 2 to 3 weeks |
| **L-E Optional** | Two-plane pictures; stage live feed. | Small; large |

### Phase L-A: the smallest end-to-end proof

Scope: `SH/mu_live3d.c` with one slot; the three call sites in `mncharsel.c`; token `0xF9` and the `EfbCopy` fields; the resolve blit and `live_view` on D3D12 only; snapshot version 5; the door draw in `menus.inl`; the test switches; the harness surfaces of section 9.

**Gate 0, before any drawing:** log heap 0's free size on the VS character select with four doors locked. Under 7 MB free: stop and re-plan around the preload cache.

Pass criteria, all measured hands-off:

1. **It shows.** `css_live3d_p1` at 1920 x 1080 on D3D12: inside the door's model rectangle the picture differs from the same shot taken with `MELEE_TEST_RUI_NO_LIVE3D=1`, and the model's alpha covers between 15% and 60% of the rectangle (`rui_measure.py live3d`).
2. **It is at the window's resolution.** At 1080p, 1200 lines, 1440p and 4K, with the internal resolution on auto, the door's rectangle has whole edges in screen pixels, the slot texture is exactly that size, and the source rectangle is at least as large. (Live-3d L-A review: was "the texture is at least the rectangle's size at 1080p, 1440p and 4K", which L-A met while resampling at 1440p.)
3. **Input first, never wrong.** In `burst_css_live3d_lockin` every frame shows either the portrait or the model of the door's fighter; the name is correct on frame 0; the model is up within three presented frames of `live_state = 2`. Switching Fox to Falco never shows Fox under Falco's name.
4. **It lives.** Over 60 frames of the locked burst the silhouette changes and the first and last loop frames match; with Motion: Off it does not change.
5. **Display-only, by digest.** A scripted run (select, stage select, 600 match frames, fixed `--rng-seed`) produces the same `--state-digest` file with the feature on and off (`tools/digest_compare.py`), the same seed on match frame 0, and the same hash of heaps 3, 4 and 5 on match frame 0.
6. **No growth.** Over fifty pick and take-back cycles, every block the module allocated is returned (module bytes 0 after each take-back); heap 0's free size with the door empty, against a feature-off run, stops changing by the third cycle; what stays is under 256 KB per door; and heap 0's free size at the next entry to the select equals the first entry's. (Live-3d L-A review: was "No leak: return heap 0's free size to its starting value exactly". The engine's object pools keep their pages until the scene change, as they do for every vanilla object; L-A measured 149 KB, constant from the second cycle to the fiftieth, and returned in full at the scene change.)
7. **Budget.** The lines of section 6 hold over 20 runs; the count of menu frames over 0.5 ms is no higher than with the feature off, except the one allowed per lock-in. (Live-3d L-A review: not proven in L-A, because the draw and the GPU were not measured. It is run again in L-B's step 0 with `l3draw`, `l3rt` and `l3gpu`.)
8. **Fallbacks.** Each `MELEE_TEST_RUI_LIVE3D_FAIL` value yields a capture identical to the feature-off door and a clean log. With `--rui off` the picture is byte-identical with and without the flag.
9. **The picture underneath.** A debug dump of the presented game picture (before the overlay) is the erase colour in every pixel.

L-A does not need: hover loads, costumes other than the default, other ports, other backends, online.

### Later phases, acceptance in brief

- **L-B step 0, added by the live-3d L-B0 review** (the review's section 7 is the full list): the seat pair (two hidden runs that differ only in the Redesigned select's setting, in a session from boot: identical digest, identical heap 0 on every select and stage-select frame, vanilla hit boxes, identical captures); the wall clock explained by the budget lines; the flag read without a lock; the host's give-up after 8 frames, with the `texture` failure identical to feature-off; criterion 5 run with a still fighter; a burst across a session's start with no mixed frame; the door pixel-exact at 900p, 768p, 4:3 and 21:9 as well.
- **L-B, added by the live-3d L-B0 review:** four real doors inside section 6 (four different fighters, and the four heaviest); no hover puts a frame over 4 ms on the render thread; a fighter that becomes still returns to the first frame of his pose and is drawn once; before the Redesigned select is called safe online, a console session between two processes over a loopback link (the select on at the host only, the guest joining on the select: matching join hash, no digest difference through 600 match frames).
- **L-B, added by the live-3d L-A review:** criterion 7 for four playing doors inside section 6 as revised, and no steady cost for four still doors; the session test (a session made active on frame N with a model on show: from N no `0xF9` token is sent, and heap 0's free size and hash stop changing); heap 0 still over 7 MB free with four doors on show; the lighting reference test of 3.4; one HDR capture beside a portrait; START pressed on the lock-in frame.
- **L-B:** a 26 x default-costume capture sheet with each fighter either correct or on the portrait by rule; each port's own-coloured costume reads against its door; 4:3 and 21:9 captures; the L-A criteria on D3D11 and Vulkan; a state differing between backends is scored on the worst (DIRECTION section 9).
- **L-C:** 200 scripted Slippi-protocol sessions (the existing two-instance harness: `--online-test`, `--p2p-*`, `--state-digest`) with the feature on at one seat and off at the other, zero digest differences; the console-session flag check proven by a test that asserts no slot is ever created with `menus_lockstep` true.
- **L-D:** a contact sheet of every stage's picture with no fighter, HUD or effect pixel; `sss_hover` and `sss_confirm` captures with pictures present and with `MELEE_TEST_RUI_NO_STAGE_PHOTOS=1`; main-process menu frames inside budget while the producer runs; deleting the cache mid-session leaves option 1 art and no error.

---

## 9. Hands-off capture route

Nothing here moves the mouse, sends a key or shows a window. It is `tools/rui_capture.py` as it runs today (`melee_source.exe --hidden --fast --script ...`, private folders).

New surfaces:

| Surface | Kind | What |
|---|---|---|
| `css_live3d_p1` | still | P1 locked on Fox; the model in door 1 |
| `css_live3d_p1_falco` | still | The same, Falco (a second fighter proves the tag check) |
| `burst_css_live3d_lockin` | burst | Lock-in on Fox, 60 frames from the press |
| `burst_css_live3d_swap` | burst | Take back, move to Falco, lock in |
| `css_live3d_fail_alloc` and the other three | still | Each forced failure |
| `sss_photo_hover`, `sss_photo_confirm` (L-D) | still | Stage select and loading band with pictures |

Commands for L-A:

```
python tools/rui_capture.py --rui on --backend d3d12 --res 1920x1080 ^
    --surfaces css_p1_locked,css_live3d_p1,css_live3d_p1_falco,burst_css_live3d_lockin,burst_css_live3d_swap
python tools/rui_capture.py --compare captures/rui/live3d_off captures/rui/live3d_on
python tools/rui_measure.py live3d captures/rui/live3d_on
python tools/rui_measure.py budget captures/rui/live3d_on
python tools/digest_compare.py <off.csv> <on.csv>
```

- The reference "off" set is the same run with `MELEE_TEST_RUI_NO_LIVE3D=1`.
- `redesigned_ui_test --render-previews` gets a synthetic slot texture (the mannequin of the style frames) so the door layout can be scored with no disc. (Live-3d L-A review: not built in L-A; it is in L-B's scope.)
- Live-3d L-A review: L-A's checks are `tools/live3d_probe.py` (gate 0 and the nine criteria, results in `captures/rui/live3d/`), which stands in for the `rui_capture.py` and `rui_measure.py` commands above. The reviewer's extra runs (aspects, MSAA, internal resolution, re-entry, wall-clock cost, upscalers) are in `captures/rui/live3d_review/_scripts/`; they become probe checks in L-B. Live-3d L-B0 review: step 0 added `resolution`, `leak`, `budget`, `session` and `rvz` to the probe. The reviewer's step-0 runs are `_scripts/lb0_runs.py` (`seats`, `wall`, `first`, `still`, `swapstill`, `res`) and `lb0_more.py` (`digest_still`, `flip`); they join the probe to close step 0, and `rvz` leaves it.
- The style frames: `mockups/character-select.html`, `character-select-ready.html`, `character-select-43.html`, `stage-select.html`, `loading.html`, rendered by `mockups/render.ps1` (headless).

---

## 10. Open questions for Carl

1. **Stage previews are pictures, not live.** This study recommends engine-rendered stage pictures (4.2) and prices the live feed as an optional later step (4.3). Confirm, or ask for the live feed to be planned now.
2. **A second, hidden copy of the game** makes the pictures, on menus only, once per disc and mod set. Confirm that a background helper process is acceptable.
3. **Friends rooms and console sessions never show live fighters** (rule 5.8). Confirm, or ask for a synced setting to be priced.
4. **Choosing shows a still model at 55%, locked brings it to life.** This needs the fighter's files on hover (about 0.6 MB and a disc read per change of tile, bounded by the cap). The cheaper variant shows the model only once locked. Recommendation: build locked first (L-A), add choosing in L-B and judge it by the budget.
5. **The stage select's top half is recomposed** so the stage can be seen: the schematic moves under the stage name as a section drawing and loses its blast-zone frame (DIRECTION 6.7). Confirm from the new style frame, `mockups/stage-select.html`.

The same five are decisions 9 to 13 in DIRECTION section 10.
