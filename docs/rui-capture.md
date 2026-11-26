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
```

Options: `--out DIR` (default `captures/rui/<timestamp>/`, gitignored), `--surfaces` (ids or
prefixes), `--rui on|off|both`, `--res WxH`, `--aspect 4:3|16:9`, `--exe`, `--iso`, `--jobs`,
`--burst frames:step` (default `30:3`), `--backend d3d12|vulkan|d3d11`, `--no-gif`, `--keep-work`.

Output: `rui/` and `vanilla/` PNGs named `<surface>[_<state>].png`, `contact_sheet.png` (stills,
modes side by side), `bursts_sheet.png`, a filmstrip PNG and a GIF per burst, the burst frames
under `<mode>/frames/`, and `index.json` / `index.md` (file, state shown, simulation frame, scene).
`_work/` keeps each run's command, script, settings and game log.

The harness never changes the player's files. It copies the executable folder to `<out>/_bin`
(so a rebuild can run at the same time), writes a temporary settings file per run, and uses scratch
user, card and replay folders. It reads the ISO in place; the path comes from
`tools/melee_iso.py` (`--iso`, `MELEE_ISO`, or the path the game remembered). It runs
`build-host-full/port/Release/melee_source.exe` by default; it warns when
`build-sourceport-gcc/melee_game.dll` is newer than the copy next to the exe.

## How it works

Runs set `MELEE_TEST_BIG_WINDOW=1`, so the hidden window keeps exactly the client size asked for
(even past the desktop's work area); the overlay is then laid out over the same pixels the capture
reads. Routes can add settings lines with `RUI_SETTING_<key>` entries in their environment.

1. **Probe pass.** It runs each distinct input route once, in parallel, and reads the
   `scene: major MM minor mm (frame N)` lines from the log.
2. **Capture pass.** It runs each shot again with `--capture-sim-frame` (and `--capture-burst` for
   bursts) at an offset from the scene the shot belongs to (`02:00` character select, `02:01` stage
   select, `02:02` match), or at a fixed boot frame for the menus.
3. **Determinism.** `MELEE_TEST_RUI_FIXED_DT=1` (in `port/runtime/gx/redesigned_ui.cpp`) moves the
   Redesigned UI animations forward exactly 1/60 s per drawn frame, so `--fast` runs land on the
   same animation frame every time. Runs also pass `--rng-seed` and `--time-base 1`. Two runs of the
   same build produced pixel-identical images.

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
