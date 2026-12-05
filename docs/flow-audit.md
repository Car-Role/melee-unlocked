# Flow audit

`tools/flow_audit.py` tests user flows end to end in the real game. It never touches the real mouse
or keyboard. The game runs hidden and reads a generated `--script` of pad input.

The tool does not judge by pictures alone. It reads the game's own state, one line per frame, and
checks it. It also keeps the wall time of every frame, so a stall is a number.

## Usage

```powershell
python tools/flow_audit.py                         # every flow, Redesigned UI on and vanilla
python tools/flow_audit.py --flows css_slot_types  # flows whose id starts with this
python tools/flow_audit.py --rui on --flows probe_ --jobs 8
python tools/flow_audit.py --list                  # flow ids, [60 Hz] and [ctest] marks
python tools/flow_audit.py --ctest                 # the unattended set; exit 1 on a failed check
python tools/flow_audit.py --self-test             # the parser and checks on sample lines (no game)
```

Options: `--out DIR` (default `captures/flow/<timestamp>/`), `--exe`, `--iso`, `--res`, `--jobs`,
`--timeout`, `--env KEY=VALUE` (an extra switch for every run, `MELEE_TEST_*` too, for example
`MELEE_TEST_SLOW_FRAME_MS=17` for the renderer's slow-frame report), `--fast-all` (run the 60 Hz flows unthrottled too), `--no-visual` (skip the picture
pairs), `--signed-in`.

Output: `report.md` and `report.json` (each check with PASS, FAIL, SKIP, KNOWN or XPASS, the frame
time table and the slowest frames), `shots/` and `shots_sheet.png` (the screen after each flow's
input, labelled), `visual/` (picture pairs), and `_work/<mode>/<flow>/` (script, command, game log).

## The trace

`MELEE_TEST_FLOW_TRACE=1` (`port/runtime/host/flow_trace.h`, read through
`host::test_env::getenv`) logs one line per game frame:

```
flow: f=612 rt=613 wall=16.67 sim=13.40 sc=02:00 pad=0100,0000 sf=611 scr=3 mk=0 sel=0 rows=0 op=0 on=0 css=1 p1=0,2,1,9,0,0,00 ...
```

- `f`, `rt`: the game frame and the retrace (the script's clock).
- `wall`: milliseconds since the last frame. `sim`: the game thread's interval.
- `sc`: scene major:minor. `pad`: the buttons P1 and P2's pads gave the game.
- With the Redesigned UI on (the game sends its snapshot only then): `scr` screen, `mk` Melee
  MenuKind, `sel` row, `rows`, `op` online page, `on` signed in, and per door
  `pN=kind,character,locked,CPU level,team,holding coin,slider open + tag list open`
  (kind 0 HMN, 1 CPU, 3 Closed), `sss=` stage select, `mt=` active, paused, Training menu.
- `flow-doors:` (once, when they change): the game's own hit box for each door's kind tab.

In vanilla there is no snapshot, so checks that need it report SKIP. Scene and frame time checks
still run.

## Checks

- State: `reaches`, `scene_order`, `menu_is`, `door_sequence`, `picks_are` (the game's
  `vs cpu: Pn selected` lines).
- Response: `response` and the probe's first-change check count the frames from the press (seen
  in `pad=`) to the first changed state. 0 frames means the same frame.
- Stalls: `no_stall(ms)` fails on a frame of `ms` or more that is more than 3 frames from a scene
  change and past the boot. 60 Hz flows use 34 ms (two refreshes).
- The tool's own screenshot (`--capture-sim-frame N`) reads the picture back on its frame. That costs
  20 to 40 ms, which a player never pays, so `no_stall` skips retraces N + 2 and N + 3.
- Run flows one at a time (`--jobs 1`) to judge frame times. With 5 or 6 games on one GPU, a
  screen's first frame (it creates about 80 textures) can take 100 to 300 ms; alone it takes 15 to 25 ms.
- Pictures: `visible_change` runs the flow twice with `--fast` and `MELEE_TEST_RUI_FIXED_DT=1`,
  with and without one input, and captures the same frame. If too few pixels change, the input
  did nothing a player can see.
- Known bugs: a check with `known="ID"` reports KNOWN while it fails and XPASS once it passes.
  Remove the marker when a fix lands. KNOWN and XPASS do not fail the run.

## Flows

- `boot_menus`, `menu_*`: the boot route and each main submenu (rows, same-frame cursor moves, B).
- `probe_*`: one run per menu row (two levels): A, what opened and how fast, a picture, held B back.
- `stall_*`: the slow openings at 60 Hz.
- `css_slot_types` (60 Hz): the character select PLAYER TYPE list on doors 1 and 2.
- `css_rules_bar`: A on the select's Rules bar opens Custom Rules over the select (same scene); with
  the Redesigned UI the screen must turn to Rules (11), and B must bring back the select (3).
- `match_full`: select, stage select, match, pause, resume, quit, results. On the Redesigned stage
  select the cursor starts on no stage (index 30), so the flow moves it up first. The results
  screen leaves only when every human pad confirms, so the flow presses on pads 1 and 2.
- `training_menu`, `online_pages`, `f1_<page>`.
- `online_signed_out_a`: signed out, A on Ranked must start nothing. With `--signed-in` the flow
  does not press A.

## Safety

- Runs are signed out: `YOUGAME_SLIPPI_USER_JSON` names a missing file, so no run uses this PC's
  Slippi account. `--signed-in` opts in. No flow presses A on an online search row.
- Each run has its own settings, user, card and replay folders, and a private copy of the
  executable folder in `<out>/_bin`.

## ctest

- `port_flow_audit_selftest`: the parser and checks, no game.
- `port_flow_audit_game` (labels `game`, `slow`): `--ctest` against the built `melee_source`.
  It needs `melee_game.dll` beside the exe and a Melee ISO; without them it is skipped (77).
