# Main Stage style frames

Static HTML/CSS pictures of the Redesigned UI, one file per frame, drawn on a fixed 1920 x 1080 canvas (1440 x 1080 for the 4:3 frame). They are the visual side of `../DIRECTION.md`; each frame names its section. They are pictures of the plan, not captures of the game.

**No game art is in here.** Character icons, the avatar and the game's own title scene are neutral stand-ins (bust silhouettes, hatch fields, outlined slots), marked with a small `mono` tag where they are large. The real game decodes that art from the player's own disc at runtime. Tags, ranks and numbers are invented, and no tag is a real player's (Vesper, Nova, Kite and the rest are made up).

**Live-3d round 1** (`../live-3d.md`). Two things on the select screens are no longer disc art but pictures the game's own engine renders on the player's machine, so their stand-ins changed: the door figure is an original faceted mannequin (an inline SVG symbol, `#man`, with its rim light in the door's colour), tagged "LIVE 3D · STAND-IN"; the stage picture is an original flat-shaded blockout of a slab and three platforms (`_blockout.svg`), tagged "STAGE PICTURE · STAND-IN BLOCKOUT". Neither resembles a character or a stage of the game, on purpose.

**Mockup round 2** (`../DIRECTION.md`, same heading). Frames for every surface that had none (online character select, ranked set, VS splash, rank reveal, name entry and connect code, F1 settings, toasts, the Training live panel), and the HUD and pause frames redrawn to what review rounds 1 to 4 settled. The live fighter's stand-in now also lives in `_man.js` (the same mannequin, plus a standing cut), so the new frames do not each carry a copy.

**Mockup round 3, designer A** (answering `../reviews/mockups-r2.md`). The match, the select screens and the screens after the match: every state the review listed as missing is a hash on its frame's file (the list at the top of each file's `<style>` names them; `render.ps1` has one name per state), and one new file, `character-select-states.html` (controls open, `#teams`, `#onep`). Stock icons are now original 24 px pixel glyphs (`.stock.k1` to `.k4` in `_system.css`) and series emblems original flat marks (`_emblems.js`); neither is game art. `toasts.html` loads the real frames underneath it in an `<iframe>`, so it shows toasts over the screens as they are.

## Frames

| File | Section | What it shows |
|---|---|---|
| `title.html` | 6.2 | Title: the game's own scene (stand-in) with one lower third and the signal plate "PRESS START". |
| `main-menu.html` | 6.3 | Main menu, VS. Mode selected: signal plate, peek panel, the 16:9 preview standing on the stage mark, ghost word. |
| `online.html` | 6.4 | Online menu: service tabs, player card, matchmaking console in the OPPONENT FOUND state. |
| `character-select.html` | 6.5 | Character select, singles: P1 locked, P2 hovering with the coin in hand (figure at 55%), a CPU, one open door. Doors show the live 3D fighter. |
| `character-select-ready.html` | 6.5 | The same screen with everyone locked: READY TO FIGHT band in the seam, roster at 55%. |
| `character-select-43.html` | 6.5 | The same screen at 4:3 (1440 x 1080): narrower tiles and doors, names fitted by shrinking. |
| `stage-select.html` | 6.7 | Stage select: a legal stage hovered, its stage picture full-bleed in the upper right, hero block with the section schematic under the name, struck and frozen cards. |
| `loading.html` | 6.1 | Stage load: the READY band's own geometry carrying the stage name, the loader and both name tags, over the chosen stage's picture. |
| `hud.html` | 6.9, 6.10 | Match HUD and banners (`#bright`, `#four bright`, `#ready`, `#go`, `#game`, `#intro`). Built in P1; redrawn in mockup round 2 to the text as it stands after review round 4. |
| `pause.html` | 6.11 | Pause: the command sheet, and `#training`, the Training pause. Built in P1; redrawn in mockup round 2. |
| `results.html` | 6.12 | Results. |
| `online-character-select.html` | 6.6 | Online character select, Slippi-style flow: your door, the console, the opponent's door with their pick hidden. `#searching` is the queue. |
| `ranked-set.html` | 6.8 | Ranked set, stage strike: two facing doors and the set between them, the turn band, five stage cards (idle, hovered, struck by each side). |
| `vs-splash.html` | 6.8 | VS splash: the two doors opened to the full height, the live fighters (stand-ins), the lower third. |
| `rank-reveal.html` | 6.8 | Rank reveal, a promotion: the signal plate under the new rank, the rating and its delta, the ladder, the set. |
| `name-entry.html` | 6.17 | Name entry (four cells, the real tag as preview, saved names, the key grid). `#code` is connect-code entry. |
| `settings.html` | 6.13 | F1 PC settings, the Customize page: rail, rows, every control, an open dropdown under the focus ring. |
| `toasts.html` | 6.14 | Toasts: the stack over a menu; `#match`, the one-line toast under the timer; `#sheet`, a component sheet (every owner, the anatomy). The sheet is not a screen. |
| `training.html` | 6.18 | Training live panel: the mode tag, the three counters in the timer's place, the host's hint. `#bright` is the same on the white stage. |
| `character-select-states.html` | 6.5 | Character select, the states: four ports with the name-tag picker, handicap, a CPU's slider, shared and locked tiles; `#teams`; `#onep`, a 1-P mode. |
| `menu-tree.html` | 6.19 | Submenus: 1-P Mode with a leaf row selected; `#vs`; `#special`, ten rows at the 68u density with a notice. |
| `rules.html` | 6.20 | Custom Rules with the value rail and the ruleset slip; `#additional`; `#items` and `#stages`, the two switch grids. |
| `tournament.html` | 6.21 | Tournament Melee: setup with the bracket drawn live; `#bracket` between two matches. |
| `event-select.html` | 6.22 | Event match select: windowed list, hero, record, the 51-tick ruler; `#locked`. |
| `trophies.html` | 6.23 | Trophies: Gallery (the trophy on the stage mark); `#lottery`; `#collection`. |
| `data.html` | 6.24 | VS. Records; `#sound`, Sound Test; `#options`, the Options menu; `#erase`, the confirm for a destructive row. |
| `online-states.html` | 6.25 | The online menu signed out; `#signin`, the sign-in panel; `#error`, a failed search; `#lost`, connection lost. |
| `disconnect.html` | 6.28 | An online match that stops: the opponent left; `#waiting`; `#desync`. |
| `arena.html` | 6.27 | The arena room in the bars beside the game's own select; `#wide`, one sheet. |
| `settings-pages.html` | 6.29 | F1 settings, the seven pages `settings.html` does not draw: Video, `#audio`, `#game`, `#controls`, `#overlays`, `#gecko`, `#mods`. |
| `controller-config.html` | 6.30 | Controller test: stick scope; `#trigger`, trigger scope. |
| `replay.html` | 6.31 | Replay bar and replay HUD; `#live`, Take over; `#clean`, Clean Replays. |
| `practice-menu.html` | 6.32 | The Practice menu in Training; `#queue`; `#warmup`, the warm-up room. |
| `net-overlay.html` | 6.33 | The host's readouts in a match; `#unstable`; `#bright`. |
| `prompts.html` | 6.34 | Host prompts: Update to play online; `#gecko`; `#reach`; `#soon`. |
| `motion.html` | 4, 6 | Motion strips: eight key frames of a real frame file, each frozen at the printed time with `?at=<ms>` (`_stage.js`). `#banners`, `#lockin`, `#hover`, `#pause`, `#results`, `#splash`, `#rank`. |
| `notices.html` | 6.35 | The game's own notices on the READY band: Challenger approaching; `#unlock`, a new fighter; `#stage`, a 1-P interstitial. |
| `motion-b.html` | 4, 6.19, 6.20, 6.28, 6.34 | Motion strips of designer B's frames, built as `motion.html` is: `#menu`, `#grid`, `#band`, `#prompt`. |
| `index.html` | | Contact sheet linking every frame, with the JPEGs in `renders/`. |

**4:3.** Any of designer A's frames takes `#r43` in its state and is then drawn on the 1440 x 1080 canvas (`hud.html#four bright r43`); each file's own `<style>` ends with its 4:3 block. `character-select-43.html` is the older, separate file for the offline select.

The three character-select files hold the same markup and differ only in the class on `<body>` (`s-ready`, `r43`); the layout lives in `_select.css`. Change one, change all three.

**Mockup round 3, designer B.** The fifteen files above from `menu-tree.html` on. Their shared rules are in three new files: `_menus.css` (the 6.3 skeleton as classes prefixed `m-`), `_host.css` (the 6.13 control set as classes prefixed `h-`, the controls 6.29 adds, and the marks a tool draws over the game, prefixed `g-`) and `_marks.js` (item stand-ins). A frame that sits over another screen loads that screen itself in an `<iframe>` (`main-menu.html` under the settings window, `hud.html` under the replay bar), so an overlay is never drawn over a version of the screen that no longer exists. Emblems and stock icons are designer A's stand-ins.

**Mockup round 3, designer B, part 2.** New states in the files above: `arena.html#turn`, `event-select.html#archives` (Snapshots and Archives), `tournament.html#winnerout`, `settings-pages.html#search`. 4:3 is `#r43` on the same file (`menu-tree`, `rules`, `event-select`, `data`, `online-states`, `settings-pages`, `disconnect`, `practice-menu`, `replay`, `net-overlay`, `prompts.html#reach r43`); the overrides are at the end of each file's style and of `_menus.css`. `_under.js` gives a 4:3 screen loaded as an underlay the one resize it needs.

Shared files: `_system.css` (tokens, type roles, primitives, the three bundled font families loaded from `port/runtime/gx/ui_sources/redesigned/assets/fonts/`), `_select.css` (the roster and the doors; also used by `online-character-select.html`), `_hud.css` (the stand-in game frame and the HUD marks; used by `hud.html`, `pause.html`, `training.html`, `toasts.html` and `name-entry.html`), `_r2.css` (small pieces shared by the round-2 frames; no new token), `_man.js` (the live fighter's stand-in as an SVG symbol), `_blockout.svg` (the stage-picture stand-in used by `stage-select.html`, `loading.html` and `ranked-set.html`), `_stage.js` (fits the frame to the window; mirrors `#state` onto `<body class="s-state">`; `?shot` hides the caption strip and freezes animation for captures).

## Rendering

`render.ps1` renders every frame and every state to PNG with headless Edge or Chrome. It opens no window and touches neither mouse nor keyboard. A name is a file (`vs-splash`) or a file and a state (`hud-four` opens `hud.html#four bright`); the table at the top of the script lists them all.

```
powershell -File docs\redesigned-ui\mockups\render.ps1                  # every frame and state
powershell -Command "& docs\redesigned-ui\mockups\render.ps1 -Only title,loading"   # -File would pass the list as one name
powershell -Command "& docs\redesigned-ui\mockups\render.ps1 -Only hud,pause -Jpg"  # also refresh renders\*.jpg
```

Output: `captures/rui/mockups/<name>.png` (that folder is git-ignored). `renders/*.jpg` are JPEG copies of those PNGs for `index.html`, written by `-Jpg`.

Opened in a browser, a frame scales to the window and plays its entrance once; the strip under the frame says what is a stand-in. The strip is not part of the design and is absent from the PNGs.
