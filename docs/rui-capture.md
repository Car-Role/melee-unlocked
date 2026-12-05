# Redesigned UI screenshot harness

`tools/rui_capture.py` captures every reachable Redesigned UI surface from the built Source Port,
hands-off. It never touches the real mouse or keyboard. The game runs `--hidden --fast` and is
driven by a generated `--script` plus the game's own test hooks. Captures read the presented back
buffer, so the Dear ImGui overlay (the Redesigned UI and the F1 panel) is in every image.

## Usage

```powershell
python tools/rui_capture.py                          # Redesigned UI on + vanilla, 1920x1080, 4:3
python tools/rui_capture.py --rui on --surfaces css,pause --res 1280x960
python tools/rui_capture.py --all                    # also hud_low_time (~60 s longer)
python tools/rui_capture.py --list                   # shot ids and what each shows
python tools/rui_capture.py --compare captures/rui/A captures/rui/B   # before/after sheet
python tools/rui_capture.py --rui on --res 2560x1080 --aspect fit --surfaces hud_damage,match_ready,pause,banner_game_ov
python tools/rui_capture.py --rui on --backend vulkan --surfaces hud_damage,pause,banner_game_ov
python tools/rui_capture.py --rui on --aspect slippi --res 1920x1080 --surfaces hud_offscreen_human,hud_lens_plate
python tools/rui_capture.py --rui off --surfaces train_ref --out captures/rui/p1_r3_training_ref
```

Options: `--out DIR` (default `captures/rui/<timestamp>/`, gitignored), `--surfaces` (ids or
prefixes), `--rui on|off|both`, `--res WxH`, `--aspect 4:3|16:9|fit`, `--exe`, `--iso`, `--jobs`,
`--burst frames:step` (default `36:1`: 36 frames at 60 Hz), `--backend d3d12|vulkan|d3d11`, `--no-gif`,
`--keep-work`, `--package`.

`--aspect 4:3` draws the game at 4:3 with gutters (1440x1080 is native 4:3 with none), `16:9` uses
True widescreen at 16:9, `fit` widens True widescreen to the window's own shape (1728x1080 for
16:10, 2560x1080 for 21:9), and `slippi` runs the Slippi 16:9 code instead (`--widescreen`).

Output: `rui/` and `vanilla/` PNGs named `<surface>[_<state>].png`, `contact_sheet.png` (stills,
modes side by side), `bursts_sheet.png`, a filmstrip PNG and a GIF per burst, the burst frames
under `<mode>/frames/`, and `index.json` / `index.md` (file, state shown, simulation frame, scene,
and the overlay's CPU time and vertex count over the captured frames). Bursts are laid out 12 frames
to a row (200 ms at 60 Hz), labelled from their trigger (`f0`). With the legibility matrix in the
run there are `matrix_four_rui.png` and `matrix_console_rui.png` (six stages by 0 / 60 / 120 / 180%),
and `contact_sheet_gray.png` is the contact sheet in grayscale.
`_work/` keeps each run's command, script, settings and game log.

The harness never changes the player's files. It copies the executable folder to `<out>/_bin`
(so a rebuild can run at the same time), writes a temporary settings file per run, and uses scratch
user, card and replay folders. It reads the ISO in place; the path comes from
`tools/melee_iso.py` (`--iso`, `MELEE_ISO`, or the path the game remembered). It runs
`build-host-full/port/Release/melee_source.exe` by default; it warns when
`build-sourceport-gcc/melee_game.dll` is newer than the copy next to the exe. The Redesigned UI's HD
art cache is the run's own `<out>/_work/hd-cache` (shared by its runs), never the player's
`%LOCALAPPDATA%\MeleeUnlocked\Cache`, unless `MELEE_RUI_HD_CACHE_DIR` names another.

`--package` tests a release folder as players get it: `--exe` points at the extracted package's
`melee_source.exe`, and every run starts in the copied folder (its working directory there, not the
repository), so the fonts and other files come from the package's own `ui_sources/` and a file
missing from the package shows up as missing.

## How it works

Runs set `MELEE_TEST_BIG_WINDOW=1`, so the hidden window keeps exactly the client size asked for
(even past the desktop's work area); the overlay is then laid out over the same pixels the capture
reads. Routes can add settings lines with `RUI_SETTING_<key>` entries in their environment.

1. **Probe pass.** It runs each distinct input route once, in parallel, and reads the
   `scene: major MM minor mm (frame N)` lines from the log.
2. **Capture pass.** It runs each shot again with `--capture-sim-frame` (and `--capture-burst` for
   bursts) at an offset from the scene the shot belongs to (`02:00` character select, `02:01` stage
   select, `02:02` match), or at a fixed boot frame for the menus.
3. **Events and budget.** Every run sets `MELEE_TEST_RUI_BUDGET=1`: the overlay prints one
   `rui-budget` line per drawn frame (simulation frame, banner, pause, timer, damage, stocks,
   off-screen marks, CPU time, vertices). A shot can anchor on an event in the probe's lines instead
   of a scene: `ev:banner=5` (GAME! appears), `ev:hit=1#2` (port 2's second damage rise), `ev:stock`,
   `ev:last`, `ev:elim`, `ev:pause`, `ev:unpause`, `ev:t<=9`, `ev:off>=30` (a mark that stays 30
   frames), `ev:fade` / `ev:unfade` (a plate lowered by HUD fade / back at full; the `fd=` mask on
   the budget line). Bursts start at the event minus 2, so the event is the third frame.
   `index.md` gives each shot's mean and max over its frames, and a "match max" over its match
   frames only (a burst that starts on the stage select also holds that frame). The budget line's
   `pw=` is 1 once the match glyph prewarm is done (`prewarm.inl`), and `pwg=` counts the glyphs
   it has rasterised.
4. **Determinism.** `MELEE_TEST_RUI_FIXED_DT=1` (in `port/runtime/gx/redesigned_ui.cpp`) moves the
   Redesigned UI animations forward exactly 1/60 s per drawn frame, so `--fast` runs land on the
   same animation frame every time. Runs also pass `--rng-seed` and `--time-base 1`. Two runs of the
   same build produced pixel-identical images. With it the title's random pick is off: the title
   shows start screen A unless `MELEE_TEST_RUI_TITLE=A|B|C4a|C5a|D|E` names another (fixed seed;
   the `title_screen_*` shots set it; `MELEE_TEST_RUI_TITLE_FIGHTER=<ckind>` picks the first fighter
   on C4a and C5a). A screen whose art is not in the HD cache by its visit shows
   B instead, so the art screens' shots want a warm cache.

`MELEE_TEST_RUI_SNAP` (in `port/runtime/gx/redesigned_ui.cpp`) forces display-only fields on the
overlay's copy of the snapshot, for states a scripted match cannot reach on demand: damage
(`dmg=0,60,120,180`), stocks, CPU flags, teams, names, Nana, stamina, the timer (hours, counting
up), hide percents, nicknames, HUD fade, a set score, a banner (`banner=sudden`, its frames counted
from its first frame), the pauser and pause flags, and scripted hits (`hits=1:3@360`). The game
itself is untouched. Shots that use it say so in their description.

The test hooks used are `MELEE_TEST_CSS_HAND` (holds P1's hand in place), `MELEE_TEST_CSS_CHAR`
(starts a hand on a fighter), `MELEE_TEST_VS_STAGE=31` (match on Battlefield),
`MELEE_TEST_NAMETAGS`, `MELEE_SETTINGS_TAB`, `--pc-settings-open` and
`MELEE_TEST_SETTINGS_SHOT`. The Redesigned select tests the puck (tip), not the hand, so the
harness computes hand positions from the geometry in `port/runtime/abi/mu_redesigned_ui.h`. To move
P2's hand, it generates stick input from the movement formula in `mncharsel.c`:
`0.0002 * (s^2 - 200)` per frame, with the stick clamped to 80.

## Surfaces

Captured in both modes:

- Online menu (Slippi page, and the other page after Z)
- 1-P, main, VS, Trophies, Options and Data menus
- Title screen
- F1 panel (home and Video) and the standalone settings window
- Character select:
  - Empty
  - P1 hovering Fox
  - P1 locked on Fox
  - P2 switched to CPU on Falco
  - P2's CPU level slider grabbed
  - Teams toggled
  - Rules pressed
  - Name tag list open
- Stage select: default hover, after X (strike), and confirm/fade-out
- Match: Ready, HUD early, HUD after damage, pause, results. The low-time HUD needs `--all`.
- Main Stage match states: the 1v1 HUD with Classic columns (`hud_columns`), a four-player
  free-for-all (`hud_four`) and teams (`hud_teams`, P1 turns Teams on and P2 switches to blue),
  both with P3 and P4 joined as level 9 CPUs through `--match`; hit feedback (`burst_hud_hit`) and
  GO with Motion: Reduced (`burst_match_go_reduced`). With `--all`, four level 9 CPUs play a whole
  match for the stock losses, last stock, GAME! and its burst (`hud_cpu4_*`, `banner_game`), and the
  8:00 timer runs out for TIME! (`banner_time`).
- Bursts: main menu to VS, entering the character select, P1 lock-in, entering the stage select,
  stage confirm, Ready to GO, and opening pause
- Review round 1 (`docs/redesigned-ui/reviews/round1.md` section 5): 60 Hz bursts of READY in,
  GO! in and out (Full, Reduced, Off), GAME!, TIME!, SUDDEN DEATH (a real 4-stock tie at time-out),
  +3 / +24 / +5 +7 hits (Full, Reduced, Off), a stock loss (Full, Reduced, Off), the last stock,
  an elimination, the timer crossing 60 s and 10 s, pause open (Full, Reduced, Off) and close, a
  fighter going off screen; stills of the legibility matrix (`mx4_*`, `mx2_*`), three-digit
  damage, five and more stocks, Nana, hide percents, stamina, hours, counting up, nicknames, set
  score, a human off screen, forced COMPLETE / FAILURE / SUDDEN DEATH / GAME! over live frames, and
  the pause with no pauser, P2, a CPU, teams, Z retry, camera locked, Z held, four players,
  columns, three-digit damage and on Fountain of Dreams.
- Review round 3: Fox Fire Foxes out of the top of the frame over its centre (`hud_lens_top`,
  `burst_hud_lens_top`, route `offtop`): the lens clamped clear of the timer. Four idle humans with
  P4 falling below the bottom edge (`hud_lens_four`, `burst_hud_lens_four`): the lens clamped above
  the HUD band, at any aspect. Any match route can
  be moved to another stage with `+stg_<stage>`.

## Known gaps

- Vanilla positions (General Codes start each hand on its door's HMN button) are approximate.
  In vanilla mode:
  - `css_cpu_slider` does not grab the slider.
  - `css_teams` does not toggle Teams.
  - `sss_confirm` does not pick a stage, because the vanilla cursor starts on no stage.

  The vanilla shots are there for comparison.
- These surfaces are not reached:
  - Online character select and matchmaking (offline; the harness never connects)
  - 1-P, Training and Event character selects
  - Classic and other single-player modes
  - The Esc menu (`MELEE_TEST_ESC_MENU` would add it)
- Results is the Melee results screen. The Redesigned UI does not draw it.
- Training is reached with `MELEE_TEST_GOTO_MAJOR=300:28` from the boot and the vanilla select screens
  (the Redesigned select is turned off for that route): `pause_training` and its bursts. The first START
  on the Training select is not taken while P1's hand holds its coin, so the route presses A first.
- HUD fade is captured with four idle humans in the columns: P4 runs off the right edge and falls
  behind its own plate (`burst_hud_fade_in`, `burst_hud_fade_out`, 4:3). At 16:9 the fall misses the
  plate, so those shots are 4:3 only.
- The vanilla Training menu reference (`train_ref_*`, opt-in by name): one still per value of every
  row, for the wording in `docs/redesigned-ui/training-wording.md`.
- Vulkan needs `dxcompiler.dll` beside the game. The harness copies it from
  `port/third_party/dxc/bin/` into its private `_bin` when the build tree lacks it, and gives each
  Vulkan run its own `--shader-cache`: Vulkan keeps a start marker there and falls back to Direct3D 12
  after two starts that did not finish, which parallel runs sharing one folder trip.
- Menu shots use fixed boot frames from the Slippi-default boot (online menu first). If the boot
  sequence changes, update the frames in `route_boot` and check `menu_*` in the contact sheet.

## Adding a surface

1. If the shot needs new input, add or extend a route function (`route_boot`, `route_css`,
   `route_sss` or `route_match`) with a new `variant`. Use the `Script` helpers: `press`, `at` and
   `move`. Sections are `abs` (boot), `css` (from the character select on) and `match`
   (retraces from GO). Put test hooks in `env`.
2. Add a row to `SHOTS` with:
   - `name` and `state`
   - route and variant
   - anchor: `abs`, a scene `MM:mm`, `+MM:mm` (the scene after it), or `env:NAME`
   - offset
   - `still` or `burst`
   - a one-line description
3. Run `python tools/rui_capture.py --rui both --surfaces <id> --keep-work` and check the image. If
   the timing is off, read `_work/<mode>/<id>/game.log`.
