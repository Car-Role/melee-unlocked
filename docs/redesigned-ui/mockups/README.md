# Main Stage style frames

Static HTML/CSS pictures of the Redesigned UI, one file per frame, drawn on a fixed 1920 x 1080 canvas (1440 x 1080 for the 4:3 frame). They are the visual side of `../DIRECTION.md`; each frame names its section. They are pictures of the plan, not captures of the game.

**No game art is in here.** Character icons, the avatar and the game's own title scene are neutral stand-ins (bust silhouettes, hatch fields, outlined slots), marked with a small `mono` tag where they are large. The real game decodes that art from the player's own disc at runtime. Tags, ranks and numbers are invented.

**Live-3d round 1** (`../live-3d.md`). Two things on the select screens are no longer disc art but pictures the game's own engine renders on the player's machine, so their stand-ins changed: the door figure is an original faceted mannequin (an inline SVG symbol, `#man`, with its rim light in the door's colour), tagged "LIVE 3D · STAND-IN"; the stage picture is an original flat-shaded blockout of a slab and three platforms (`_blockout.svg`), tagged "STAGE PICTURE · STAND-IN BLOCKOUT". Neither resembles a character or a stage of the game, on purpose.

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
| `hud.html` | 6.9, 6.10 | Match HUD and banners (`#bright`, `#four bright`, `#ready`, `#go`, `#intro`). Built in P1; kept as reference. |
| `pause.html` | 6.11 | Pause. Built in P1; kept as reference. |
| `results.html` | 6.12 | Results. |
| `index.html` | | Contact sheet linking every frame, with the JPEGs in `renders/`. |

The three character-select files hold the same markup and differ only in the class on `<body>` (`s-ready`, `r43`); the layout lives in `_select.css`. Change one, change all three.

Shared files: `_system.css` (tokens, type roles, primitives, the three bundled font families loaded from `port/runtime/gx/ui_sources/redesigned/assets/fonts/`), `_select.css`, `_hud.css`, `_blockout.svg` (the stage-picture stand-in used by `stage-select.html` and `loading.html`), `_stage.js` (fits the frame to the window; `?shot` hides the caption strip and freezes animation for captures).

## Rendering

`render.ps1` renders the eight menu and select frames to PNG with headless Edge or Chrome. It opens no window and touches neither mouse nor keyboard.

```
powershell -File docs\redesigned-ui\mockups\render.ps1                  # all eight
powershell -Command "& docs\redesigned-ui\mockups\render.ps1 -Only title,loading"   # -File would pass the list as one name
```

Output: `captures/rui/mockups/<frame>.png` (that folder is git-ignored). `renders/*.jpg` are copies of those PNGs for `index.html`.

Opened in a browser, a frame scales to the window and plays its entrance once; the strip under the frame says what is a stand-in. The strip is not part of the design and is absent from the PNGs.
