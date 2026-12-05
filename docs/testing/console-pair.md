# Two-copy Friends console session test (`tools/console_pair.py`)

A hands-off test of a real Friends console session between two copies of the game on one machine.
Both copies run hidden, each with its own settings, user, card, replay and data folders and its own
log, and each is driven by its own `--script`. No mouse, keyboard, controller, room, broker, link
helper or network service is involved, and nothing leaves `127.0.0.1`.

It was built for decision 14 of `docs/redesigned-ui/DIRECTION.md` (question 17; review
`docs/redesigned-ui/reviews/live3d-LB0.md`, M1 and ruling 4.2): inside a console session both seats
get the vanilla character and stage select, whatever their own Redesigned UI settings, because the
Redesigned select rewrites the select's hit boxes in game data and lockstep menus need both seats'
memory to be the same. The rig shows it with two processes in one session instead of two separate
runs.

## Running it

Build `melee_source.exe` and `melee_game.dll` as in `docs/build-source-port.md` and copy the DLL and
its `.snapexcl` beside the exe. Then, from the repository root:

```powershell
python tools/console_pair.py --iso "C:/path/to/Super Smash Bros. Melee (USA) (v1.02).iso"
python tools/console_pair.py --case decision14            # one case
python tools/console_pair.py --case decision14 --rollback 1 --fast --out captures/console-pair-rb
```

`--exe` picks another build (default `build-host-full/port/Release/melee_source.exe`). Output goes to
`captures/console-pair/` (git-ignored): one folder per case with `A/` and `B/` (each seat's
`game.log`, `stdout.txt`, `pair.csv`, `script.txt`, `settings.ini`, `command.txt`) and
`summary.json`. The three cases take about three minutes (about 30 s each at the session's 60 fps,
and a second run of any case whose rows differ, to find where). `--fast` lets both copies run
uncapped (about 100 fps). The exit code is 0 when every case passes.

## How the two copies are paired

`MELEE_TEST_CONSOLE_LOOPBACK=<port>,<my UDP port>,<other UDP port>` (tests only, off by default)
makes `melee_source.exe` boot straight into a two-seat console session
(`port/runtime/hle/yougame_console_loopback.h`), through the same `yougame::console::boot` and
`console_begin` a Friends launch uses, before the game's first frame. Only the `SessionLink` is
different: instead of the room, the app broker and the link helper, it is one UDP socket bound to
`127.0.0.1` that accepts datagrams only from the other seat's port on `127.0.0.1`. A service thread
sends this seat's pads and digests, resends whatever the other seat has not acknowledged, sends a
keepalive, and says goodbye when the session ends.

Both seats take the same fixed session from `loopback::config()`: id `loopback-test`, ports 1 and 2,
one seed, one boot clock, input delay 3 and the default card (each seat's card folder is
`YOUGAME_DATA/console/loopback-test/card`, fresh every run). Everything after that is the real
session: the lockstep engine, the frame-0 barrier (a seat waits up to 60 s for the other's first
digest, so the two launches need not be simultaneous), the digest exchange every 60 frames, the
desync and timeout ends, rollback in matches when `MELEE_CONSOLE_ROLLBACK=1`, and the game's own
console rules (`mu_console_active()`), which include decision 14's vanilla select.

The `--script` gives each seat its own pad (`p=1` is the seat's own port, whatever its session
port), sampled once per frame by the engine as a controller would be. The engine sends it to the
other seat, so both games see both pads.

The route: P1 moves its hand onto Fox and P2 onto Falco with the stick, in vanilla geometry, and both
press A; P1 presses START; on the stage select P1's cursor climbs in small steps pressing A until a
stage is picked; the match runs past `--match-frames` (600) with both fighters moving.

## What is compared

Each seat writes `pair.csv` (`MELEE_TEST_CONSOLE_PAIR_LOG`): one row per session frame, at the
boundary the engine digests, with the scene, the match frame, the engine's state digest and three
hashes of game memory: main memory, the image's data and its bss. The memory is the rollback
snapshot's (`state_regions` minus `state_exclusions` minus the sound driver's state), less the host's
API pointer, as the Friends handoff compares it, and less a few process-local words named by symbol
(`PROCESS_LOCAL` in the tool: the C runtime's atexit table, module handle, thread and section tables,
and `doubles_boot_context`, a saved stack pointer). `MELEE_TEST_CONSOLE_PAIR_MEM=<n>` hashes memory
every n-th frame only.

A case that should agree passes when:

- both seats logged `console: frame 0 barrier passed`, and neither logged a start failure, a desync,
  a refused join or setting, a crash, or a session end other than the last seat closing;
- every menu frame (character select, stage select, loading) is identical in all four columns;
- every match frame has the same digest, data and bss, and the engine's own `console: hash` lines
  agree (with `--rollback 1` only the engine's digests decide for the match: a row is what the seat
  presented, possibly on a predicted input that the next correction replaces, so two healthy seats
  can differ there; the rows are still reported);
- the run reached the stage select and match frame 600, on the same stage at both seats;
- the select's hit boxes were the vanilla table at both seats (`rui: css bounds vanilla-saved`, with
  the same hash, and never `redesigned`; `MELEE_TEST_RUI_BOUNDS_LOG`);
- no live fighter was drawn (no `gx: live 3D token 0xF9 seen`, no `l3tok` in the overlay's budget
  lines, every `live3d: enter on=0`);
- the Redesigned overlay drew at a seat exactly when its settings turn it on (`rui-budget` lines),
  which shows each seat really ran with its own settings.

When rows differ, the tool runs the case again with `MELEE_TEST_CONSOLE_PAIR_DUMP=<frames>` (a hash
per 4 KB of main memory and per 256 bytes of data and bss) at the first differing frames and lists
the differing blocks in `summary.json` (`where`), with the library's symbol for data and bss (from
`nm`, which the MinGW toolchain provides).

Inside a console session the game reads no diagnostic switch (the same input on every machine). The
loopback session is the one exception, for three: `MELEE_TEST_RUI_BOUNDS_LOG`,
`MELEE_TEST_LIVE3D_LOG` and the negative case's `MELEE_TEST_RUI_IGNORE_SESSION`
(`console_test_getenv` in `port/app/source_host.cpp`).

## Cases

| Case | Seat A | Seat B | Expect |
|---|---|---|---|
| `decision14` | Redesigned UI on: menus, select, live fighters (HUD and pause off) | Redesigned UI off | agree |
| `control` | off | off | agree |
| `negative` | as `decision14`, plus `MELEE_TEST_RUI_IGNORE_SESSION=1` | off | the rig reports a divergence |

`MELEE_TEST_RUI_IGNORE_SESSION=1` (tests only) makes `mu_rui_session_vanilla()` return 0 at that seat:
it keeps its own select in the session, the fault decision 14 fixes. It proves the rig catches the
fault: seat A applies the Redesigned hit boxes, its data hash differs from frame 0 (at `icons`, the
select's icon table), and the engine ends the session with a desync at frame 120.

## Known differences that are not desyncs

- **Main memory during the match.** In every pair, the control included, one 4 KB block of main
  memory differs on some match frames (89 of about 850 in the standard route) and is identical again
  afterwards. The bytes are the fourth word of an effect joint's rotation (`HSD_JObj.rotate.w`) in
  Euler mode, which the game never reads; its value is left over from earlier stack contents, which
  differ between the two processes. The digest, data and bss stay identical, so match-frame main
  memory is reported (`match.differing.mem1`) but not gated.
- **`doubles_boot_context`** (`shim/mu_doubles_bootstrap.c`) holds a stack address of the process.
  Its file names it in `MU_EXCLUSIONS(doubles_boot, ...)`, but `shim/mu_exclusions.c` does not list
  the `doubles_boot` provider, so rollback snapshots and the Friends handoff's full-memory hash include
  it. The rig leaves it out by symbol; the snapshot set itself is unchanged.

## Not covered

- A guest joining a host already on the character select (the Friends handoff join, `css_join`):
  both seats here are in the session from boot. The join's own full-memory hash covers that path.
- Rooms, the app broker, the link helper, relays and real network conditions: the link is local.
- More than two seats, or routes other than the one above.

## Last results (2026-11-28, Windows, D3D12, lockstep matches)

| Case | Result | Frames | Menu frames identical | Match frames | Engine digests |
|---|---|---|---|---|---|
| `decision14` | PASS | 1498 common, match frame 856 | 642 of 642 | 856: digest, data, bss identical; main memory differs on 89 | 25 compared, 0 differ |
| `control` | PASS | the same | 642 of 642 | the same, the same 89 | 25 compared, 0 differ |
| `negative` | PASS (caught) | 120 (session ended) | 0 of 120: data differs at `icons` from frame 0 | none | desync at frame 120 |

Both agreeing cases: vanilla hit-box hash `CBD0CA03` at both seats, no `redesigned` bounds, no 0xF9
token, `live3d: enter on=0` at both, stage kind 31 at both, the overlay drew 1498 frames at seat A
and none at seat B in `decision14`. `decision14` with `--rollback 1` (this build's default) also
passes: 642 identical menu frames, 26 engine digests equal. Run uncapped (`--fast`), its presented
match rows can differ on predicted frames while every corrected digest agrees, which is why that
mode gates the match on the engine's digests.
