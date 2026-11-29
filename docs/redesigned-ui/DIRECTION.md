# Redesigned UI: direction "Main Stage"

Round 1, 2026-11-26. Owner: Carl. Audience: the implementing engineer and the reviewer who scores captures.

**Order of authority.** Principles (section 2) beat tokens (3) beat per-surface specs (6). The style frames in `mockups/` are the visual truth for anything this text leaves open; where text and frame disagree on a number, the text wins and the frame gets fixed. If a spec cannot be met without breaking a principle, stop and ask.

**Units.** All sizes are in `u`, where `1u = picture_height / 1080`. Positions are given on a 1920x1080 canvas; section 3.3 says how they move at other aspect ratios.

Contents: 1 Point of view · 2 Principles · 3 Tokens · 4 Motion · 5 Effects and their price · 6 Surfaces · 7 Data the snapshot must add · 8 Phases · 9 Scoring rubric · 10 Decisions for Carl

**Live-3d round 1** (2026-11-27). Carl chose live 3D fighters in the doors and engine-rendered stages on the stage select. The feasibility study and the build spec are in `live-3d.md`; this document carries the design side. Changed here, each marked "live-3d round 1": 1 (the table), 3.8, 4.5, 5, 6.1, 6.5, 6.7, 6.8, 6.12, 7, 8 and 10.

**Live-3d L-A review** (2026-11-28). Phase L-A (one live fighter in door 1) is built and reviewed: `reviews/live3d-LA.md`, 76 of 100, the proof holds. Changed here, each marked "live-3d L-A review": 3.8, 5, 6.5, 7, 8 and 10 (decisions 14 to 16).

**Live-3d L-B0 review** (2026-11-28). The fix-ups before four doors (L-B step 0) are built and reviewed: `reviews/live3d-LB0.md`, 89 of 100; five small items remain. Changed here, each marked "live-3d L-B0 review": 5, 7, 8 and 10 (question 17).

**Mockup round 2** (2026-11-28). Style frames now exist for every surface that had none: online character select, ranked set, VS splash, rank reveal, name entry and connect code, F1 settings, toasts and the Training live panel; the HUD and pause frames are redrawn to what review rounds 1 to 4 settled. Carl's brief was "go bolder if wanted", inside the principles. No principle and no token changed. Changed here, each marked "mockup round 2": 1 (the table), 6.6, 6.8, 6.10 and 6.11 (frames only), 6.13, 6.14, 6.16, new 6.17 and 6.18, 7, 9 and 10 (questions 19 to 24).

**Mockup round 3, designer A** (2026-11-29). The frames were scored in `reviews/mockups-r2.md` (mean 89.5). This round answers it for the match, the select screens and the screens after the match: the missing states are drawn, the frames that contradicted the text are made true, series emblems and pixel stock icons are in, and three motion conflicts are settled in favour of the principles. Changed here, each marked "mockup round 3": 3.8, 4.2, 6.1, 6.2, 6.3, 6.4, 6.5, 6.6, 6.7, 6.8, 6.9, 6.10, 6.11, 6.12, 6.14, 6.17, 6.18 and 10 (questions 25 to 28). No principle and no token changed.

**Mockup round 3, designer A, second pass** (2026-11-29). Added: the 4:3 frame of every surface in A's scope (21 renders at 1440 x 1080; `#r43` on any of those files), seven motion strips (`mockups/motion.html`), the HUD's preference states and the gutter layout, stage select confirmed, ranked set picked and timeout. Changed here, marked "mockup round 3": 4:3 notes written for 6.1, 6.12 and 6.14 (they had none) and corrected in 6.7, 6.8, 6.13 and 6.17; 6.9 (GO! is 320u on every aspect); 6.10; and question 29.

**Mockup round 3, designer B** (2026-11-29). The same review listed whole surfaces with no frame. This round draws them: the menus under the main menu (submenus, rules and the two switches, Tournament Melee, event match, trophies, records, sound test, options and the confirm), the online menu's other states with the sign-in panel, an online match that stops, the arena room, the seven other pages of F1 settings with four new controls, the controller test, the replay bar, the Practice menu and warm-up, the readouts in a match and the host's prompts. Changed here, each marked "mockup round 3": 6.15, 6.16, new 6.19 to 6.34 and 10 (questions 29 to 33). No principle and no token changed. Part 2 of the same round added what part 1 left in the text: 4:3 frames (`#r43`) for eleven of these surfaces, Snapshots and Archives, Winner Out, settings search, the arena's "your turn", the notices and interstitials (new 6.35) and four motion strips (`mockups/motion-b.html`); each section says so in its last line.

---

## 1. Point of view

### The mood: Main Stage

Melee as it looks on the main stage of a major: a dark arena, indigo air, one hot yellow signal, and the players' port colours as the only stage lights. The graphic language is Melee's own 2001 vocabulary (blueprint grids, wireframes, the yellow selection bar, forward-leaning italics, the coin) rebuilt with 2026 broadcast discipline: flat, hard-edged, typographic, and fast.

In one line: **Y2K blueprint, broadcast discipline.**

Why it is right for this game:

- It is Melee's identity, not a borrowed one. The vanilla menus are indigo space, grid lines, wireframe previews and a yellow selected row. We keep those four things and throw away the bevels, glows and lens flares.
- It survives a stream. Solid colour, heavy type and hard shadows compress cleanly. Thin lines and soft translucency do not.
- It needs no art we cannot ship. Everything is type, flat geometry and procedural texture. Disc art is used small and treated. (Live-3d round 1: where the game's own engine can draw the thing itself, a fighter in a door or a stage behind the stage select, we show that at the window's resolution in place of disc art. It is still the player's own disc, drawn on the player's own machine.)
- It costs nothing in the engine. Every screen can be built with `ImDrawList` alone (section 5).

### Two moods rejected

**A. Obsidian Glass** (the current draft: dark slate, glass cards, hairlines, crimson accent). Rejected because (1) glass only looks like glass with a real backdrop blur, which is engine work on three backends, and the fallback is grey boxes; (2) it is the anonymous premium-dark look of 2016 to 2022 and says nothing about Melee; (3) its hairlines and low-contrast translucency are the first things a video encoder destroys; (4) its crimson accent collides with port 1.

**B. Punk-zine maximalism** (Persona 5, 2XKO, Hi-Fi Rush). Rejected because (1) it lives on bespoke illustration and hand-made texture, and we may ship neither Nintendo art nor a team of illustrators; (2) it is somebody else's signature; (3) players pass through these menus thousands of times and Atlus's own designers acknowledge the overstimulation complaints; (4) it fights the game's sci-fi tone.

### Minimal where it counts, maximal where it counts

| Surface | Minimal (never negotiable) | Maximal (the one beat) |
|---|---|---|
| Match HUD | No panels in the playfield. Digits, stocks, one name tag per player. Nothing moves unless something happened. | Hit reaction on the digits; stock break. |
| Match intro | Gone within 500 ms of GO. | GO! at 400u in signal yellow. |
| Pause | One blade, one command sheet, the frozen frame stays visible. | Viewfinder brackets snapping around the frame. |
| Character select | Vanilla roster geometry, vanilla hit zones, no decoration on tiles. | Port-colour doors with a 300u ghost numeral and the fighter alive in them (live-3d round 1); READY TO FIGHT band. |
| Stage select | Legal stages first, one block of facts. | Blueprint schematic of the hovered stage, drawn on, beside the stage itself (live-3d round 1). |
| Menus | One list, one highlight object, one description. | The signal plate; the next-screen wireframe. |
| Results | One winner, one table. | The winner blade: a full-height port-colour slash. |
| Online | Status always says what is happening and for how long. | Opponent-found reveal. |
| Ranked set, VS splash, rank reveal (mockup round 2) | One band says who acts, on what, and for how long. | The two doors opened to the full height of the frame (VS splash); the signal plate under a new rank (rank reveal). |
| Name entry (mockup round 2) | One field, one grid of keys. | None beyond the plate on the key. The preview is the real tag. |
| Training panel (mockup round 2) | No boxes in the playfield. Digits over a tag, like the plates. | The hit count in the timer's place. |
| Settings, toasts | Tokens only. No signature. | None. They are tools. |

---

## 2. Principles

Each one is written so a reviewer can pass or fail it from a capture.

1. **Input first.** State changes on the same frame as the input that caused it. Animation decorates a change that has already happened. Test: step any transition frame by frame; on frame 0 the new selection, value or screen is already readable and already accepts input.
2. **Numbers never tween.** Damage, stocks, timer, scores and CPU level always show the true current value. Test: no captured frame shows an intermediate or blended digit.
3. **Colour has an owner.** Port colours belong to players. Signal yellow belongs to the system. A component uses one or the other, never both as equals. Semantic colours (ok, warn, danger, frost) never appear without a shape or word beside them. Test: desaturate the capture; every state is still distinguishable.
4. **Outline carries legibility.** Anything drawn over the live game is readable because of its ink outline and hard shadow, not because of its fill colour. Test: the HUD passes on the brightest stage and the darkest stage with the same assets.
5. **Geometry is muscle memory.** Where the game hit-tests a cursor, we draw exactly where it hit-tests. Vanilla positions are kept unless a move makes selection measurably faster. Test: overlay the published hit rects on the capture; visuals and rects agree within 2u.
6. **One slant.** Every leaning edge and every leaning glyph leans 10 degrees forward. Nothing leans back, nothing uses a second angle (the stage-strike slash is the single exception). Test: measure.
7. **Flat and hard.** No soft shadows, no glows, no bevels, no gradients inside controls. Depth comes from overlap, scrims and hard offset shadows. Gradients are allowed only in backdrops and port-colour fields. Test: zoom to 400%; edges are crisp.
8. **Whole screens only.** A screen is either fully redesigned or fully vanilla. No frame may show vanilla chrome and redesigned chrome together. Test: any capture.

---

## 3. Tokens

### 3.1 Colour

Ink (indigo-biased neutrals):

| Token | Hex | Use |
|---|---|---|
| `void` | `#05060F` | Outlines, hard shadows, text on bright fills, letterbox |
| `ink-900` | `#0A0C1C` | Screen base, name tags, bars |
| `ink-800` | `#10132B` | Panels, tiles |
| `ink-700` | `#181C3D` | Raised or hovered panel, empty tracks |
| `ink-600` | `#242A57` | Disabled fill, empty pips |
| `ink-500` | `#39407A` | 1u borders, fine grid |
| `blueprint` | `#5B6CFF` | Wireframes, coarse grid, schematic strokes. Structure only, never focus. |
| `haze` | `#8E97C9` | Tertiary text, captions (6.4:1 on `ink-900`) |
| `mist` | `#C5CBEA` | Secondary text, unselected rows |
| `paper` | `#F4F6FF` | Primary text, inverted plates, the cursor |

System voice:

| Token | Hex | Use |
|---|---|---|
| `signal` | `#FFD60A` | Navigation focus in system screens, primary call to action, GO!, READY TO FIGHT |
| `signal-deep` | `#C99A00` | Hard shadow under a signal plate |
| `signal-ink` | `#161200` | Text on signal |

Player voices (bright for marks and text, deep for the far end of a field gradient):

| Port | Bright | Deep |
|---|---|---|
| P1 / red team | `#FF4757` | `#B3152A` |
| P2 / blue team | `#3F8CFF` | `#1549B8` |
| P3 | `#FFC53D` | `#A66F00` |
| P4 / green team | `#35D07F` | `#0F7A45` |
| CPU | `#9BA3BD` | `#4A5068` |

Text on any bright port colour is `void`. Port colour is never the only cue: the port label (P1 to P4, CPU) is always printed.

The CPU gray is for a slot with nobody in it yet: the character-select door of a CPU. **In a match a CPU keeps the colour of its port (or its team)**; only its label changes to "CPU". Four CPUs must never look alike (revised in review round 1).

Semantic: `ok #2EE6A6` (connected, locked in, positive delta) · `warn #FF9F1C` (unstable, low time) · `danger #FF3D57` (error, destructive, struck, blast zone) · `frost #5CE1FF` (frozen stage, neutral information).

Ownership rules:

- System screens (title, menu tree, online menus, stage select, settings): focus is `signal`.
- Player-scoped components (doors, coins, cursors, HUD plates, pause, winner): focus is that player's port colour. Signal does not appear inside them.
- The two call-outs that address everyone (READY TO FIGHT, GO!) are `signal`. P3's amber sits next to them without confusion because P3 is always labelled.
- `danger` and P1 share a hue. Danger is therefore always paired with a word or a slash, and never used as a field.

Damage ramp (fill colour of the digits; linear RGB interpolation between stops):

| Percent | 0 | 40 | 80 | 110 | 150 | 200+ |
|---|---|---|---|---|---|---|
| Hex | `#F4F6FF` | `#FFE08A` | `#FF9E4B` | `#FF6B3D` | `#F0283C` | `#D61F3A` |

The ramp never goes darker than `#D61F3A`. Stamina mode uses the same ramp inverted on remaining HP.

Scrims: over gameplay `void` at 58%; under text on art, a linear `void` gradient from 92% to 0%.

### 3.2 Typography

Bundle these static TTFs (all SIL OFL 1.1; copy each upstream `OFL.txt` into `docs/licenses/` and list them in `third-party-ui-attribution.md`). Upright cuts only: obliques are synthesised by shearing vertices at the system slant, so glyph stems are exactly parallel to panel edges.

| Family | Weights to ship | Role |
|---|---|---|
| Barlow Condensed | 600, 700, 800, 900 | Display, headings, all numerals |
| Barlow | 500, 600, 700 | Body, labels, hints |
| JetBrains Mono | 500, 700 | Annotation, connect codes, file names |

Why these: DIN-lineage numerals stay distinct when small, outlined and compressed; Barlow is a near relative of the Bahnschrift the draft used, so the character carries over while every platform now renders the same font; a mono with a slashed zero makes connect codes unambiguous and gives the blueprint annotation its voice.

Roles at 1080p (size / line height in u; tracking in em):

| Role | Font | Size / LH | Tracking | Case | Slant | Used for |
|---|---|---|---|---|---|---|
| `display-xxl` | BC 900 | 400 / 0.84 | 0 | upper | yes | GO!, GAME! |
| `display-xl` | BC 800 | 150 to 300 / 0.82 | -0.01 | upper | yes | Winner name, stage name, PAUSED |
| `damage` | BC 800 | 140 / 0.84 | cells | n/a | yes | HUD percent (1v1). 4P: 112 |
| `display-l` | BC 800 | 92 / 0.86 | 0 | upper | yes | Selected menu row |
| `display-m` | BC 700 | 72 / 0.9 | 0.005 | upper | yes | Unselected menu row, door character name (78) |
| `heading` | BC 700 | 40 to 48 / 1 | 0.01 | upper | yes | Panel titles |
| `title` | BC 700 | 28 to 34 / 1 | 0.02 to 0.06 | upper | optional | Rules values, tabs, tags, tile names (19 to 24) |
| `label-l` | Barlow 600 | 18 / 1 | 0.10 | upper | no | Eyebrows |
| `label` | Barlow 600 | 14 to 16 / 1 | 0.14 (0.08 at 16) | upper | no | Captions, hints |
| `body` | Barlow 500 | 20 / 28 | 0 | sentence | no | Descriptions |
| `body-s` | Barlow 500 | 16 / 22 | 0 | sentence | no | Toast text |
| `mono` | JBM 500 | 13 / 16 | 0.06 | upper | no | Breadcrumbs, indices, annotation |
| `mono-l` | JBM 500 | 16 / 20 | 0.04 | as typed | no | Connect codes |

Rules:

- **Slanted type is for things that act or move** (titles, choices, live numbers). **Upright type is for things that inform** (body, labels, annotation).
- **Tabular cells.** Every number that can change is drawn digit by digit in fixed cells of `0.47em`, each glyph centred in its cell. ImGui applies no OpenType features, so `tnum` is not available; keep and reuse `draw_text_tabular`.
- **Scaling.** Size in pixels is `round(size_u * u)`. Floor: 12 px for mono, 13 px for labels, 15 px for body. Below 900 px picture height, `label` and `mono` step up one size and tracking drops by 0.02.
- **Fit, never truncate player-authored text.** Character names, tags and stage names shrink to fit their box, down to 60% of nominal, before any ellipsis.
- **No kerning exists** in the rasteriser. Apply tracking per role as above; for `display-xl` and larger, add a hand pair table for the worst offenders (AV, TA, LT, FO) at -0.03em.
- **Rendering.** With dynamic fonts available (section 5), request each role at its exact pixel size. Without, bake a ladder at 13, 16, 20, 28, 40, 72, 140 and 300 px and always scale down, never up.
- **Prewarm** (round 3). Every glyph a match can show (READY, GO!, GAME!, TIME!, SUDDEN DEATH, COMPLETE, FAILURE, PAUSED, the damage and timer digits, the pause rows) is rasterised while the stage loads, not on first use. No frame between READY and the results may cost the overlay more than 0.5 ms. Round 4: this holds for every banner in every motion mode (a banner whose first frame draws nothing is still prewarmed at its resting frame); what the prewarm rasterised stays held until the match ends, whatever else changes on the way there (a character locking in, a rule change); and the prewarm and the ink queue are both finished before the first match frame. The prewarm's own cost falls on menu frames and is held to the menu budget of section 5.

### 3.3 Space, grid, aspect ratios

- Base unit 8u. Component padding is 8, 16 or 24u. Gaps inside a group are 8 to 12u; between groups 24 to 32u.
- Menu-class screens: 64u side margins, 44u top, 36u bottom; footer hint bar 40u high on a 1u `paper` 14% rule.
- Select screens: 110u side margins, shared by header, roster, doors and footer, giving a 1700u content width.
- **16:9** is the reference.
- **16:10**: the extra height goes to backdrop above and below; nothing rescales.
- **4:3** (1440 x 1080): side margins become 60u. Right-hand "peek" panels narrow to their text column and drop their decorative wireframe and ghost word. Select-screen tiles and doors narrow with the frame (their rects come from the game, section 6.5). Display type above 150u scales by 0.8.
- **Ultrawide**: all layout stays inside the centred 16:9 safe frame; only backdrops and full-bleed blades extend to the window edge. The HUD never leaves the safe frame.
- Keep `theme::SwissGrid` and its `pt(nx, ny)` mapping; replace its 12.35% rail with the margins above.

### 3.4 Shape

- **Slant** `S = 10 degrees` (`tan S = 0.1763`), top leaning right. Applied as a vertex shear about the element's baseline.
- **Blade**: a parallelogram with both vertical edges slanted. The only decorative container. Tiles, tabs, tags, plates, bars and bands are all blades.
- **Plate**: an axis-aligned rectangle. Used for panels that hold upright text or tables.
- **Corner radius**: 0 on blades, 0 on plates. Circles only for coins, stock icons, button glyphs and the cursor ring.
- **Strokes**: hairline 1u (never below 1 physical px), structural 2u, emphasis 3 to 4u, port edge 6 to 14u.
- **Diamond**: a 45-degree square, 8 to 16u. The status mark (online, locked, set pips).
- **Registration marks**: 22u crosses, `haze` at 55%, 24u in from each corner of every menu-class screen.

### 3.5 Depth

- **Hard shadow**: a copy of the shape in `void` at 55%, offset (6u, 6u); (10u, 10u) under plates; (12 to 14u) under `display-xl` and larger. Under signal the shadow is `signal-deep`; under a port plate it is the port's deep colour.
- **Outline** for anything over the live game: `void`, outside the glyph, 6u on `damage`, 3.5u on the timer, 3u on tags and coins. Implement as 12 offset copies on a circle, or a stroked glyph pass if FreeType is enabled.
- **Scrim** layers, not blur. A panel is `ink-800` at 92 to 95% with a 1u inner top line of `paper` at 10%.
- **Glass** is not part of this direction. If the optional blur (section 5) is ever built it may sit behind the pause scrim and nowhere else, and the UI must still pass review with it off.

### 3.6 Texture (all procedural)

- **Blueprint grid**: 64u cells in `ink-500` at 22%, every fourth line in `blueprint` at 20%. Static. On every menu-class backdrop at 35 to 55% layer opacity.
- **Perspective floor**: a 128u grid, `blueprint` at 42%, pitched 58 degrees, fading out by 82% of its height, drifting toward the viewer at 9u per second. Menu tree only.
- **Stage mark** (the wireframe ring; mockup round 1): concentric circles and a crosshair, `blueprint`, 50% opacity, rotating 4 degrees per second, **lying on the perspective floor** (same pitch, same vanishing point) under the preview of 6.3. It is drawn in floor space, 500u across with 3u and 5u strokes, so it lands on screen as an ellipse about 350u wide. Upright behind the text it cut through every line of the peek panel; on the floor it reads as the mark the preview stands on. Menu tree only.
- **Halftone**: `void` dots at 55%, 10u pitch, dot radius 28% of pitch, masked by a gradient. Only on port-colour fields. It adds print texture and hides the softness of upscaled disc portraits.
- **Hatch**: 6u `void` stripes on a 13u pitch, leaning with the slant. Means "limited": last stock, locked, empty slot.
- **Ghost type**: a word or numeral at 300 to 1200u, outlined 2u in `blueprint` at 16 to 24%, or filled `void` at 16 to 20% on a port field. Ghost type never sits behind body text or a table (mockup round 1).

### 3.7 Glyphs

Controller prompts are original vector shapes: A (`ok` circle, 28u), B (`danger` circle, 24u), X and Y (`mist` kidney shapes), Z (`blueprint` bar), L and R (outlined shoulder shapes), START and keyboard keys (outlined capsules). The letter is always printed; colour is secondary. Prompts sit left of their label, 10u gap.

### 3.8 Disc art

Portraits, stock icons and stage previews come from the player's disc and are small.

- Character portraits are shown at no more than 2x native in an unslanted clip with a slanted mask, over a port-colour field, under the halftone. The character's **name** is the hero, set in `display-m` or larger.
- Stock icons are 34u, each on a hard `void` disc that shows 3u around the art, with a (3, 3) `void` 55% hard shadow. Sampling: at an integer ratio of the native size use nearest; otherwise scale up with nearest to the next integer multiple and then down with bilinear (sharp-bilinear). Never plain bilinear up, never uneven nearest pixels.
- Stage previews used full-bleed are deliberately upscaled with bilinear filtering and graded with the two scrim gradients; treat them as atmosphere, not as pictures.
- Menu art (portraits at 3x, select-screen head icons and stage previews at 4x) is enlarged once at load, on a worker thread, with Lanczos-3 on premultiplied colour plus a light unsharp mask and a firmer alpha edge (`upscale.inl`). The native texture shows until the enlarged one is ready, so no frame waits. Stock icons are pixel art and are not enlarged this way. Test switches: `MELEE_TEST_RUI_NO_UPSCALE=1`, `MELEE_TEST_RUI_UPSCALE_SYNC=1`.
- **Engine pictures** (live-3d round 1; `live-3d.md`). Two things are no longer disc art when the engine can draw them: the fighter in a character-select door (a live model, 6.5) and the stage behind the stage select, its cards and the loading band (a stage picture, 6.7). They are drawn at the window's resolution, one picture pixel to one screen pixel, and are never enlarged, sharpened or halftoned. Live-3d L-A review: at every window size, not only where the overlay's scale is whole; the picture's rectangle is snapped to screen pixels after the scale (L-A resampled the fighter at 1440p and at 1200 lines). The enlarged disc art of the bullet above is their fallback, shown whenever a picture is missing or not allowed (`live-3d.md` section 7); the layout is the same either way.
- With no disc, draw the neutral stand-ins used in the style frames (bust silhouette, ringed disc, platform bar). Never an empty box.
- **Series emblems** (mockup round 3). The emblem is disc art, drawn in one flat colour (the text colour of its place), never in its own colours and never enlarged past 2x. It appears in four places: before the series label in a door (24u; 6.5, 6.6, 6.8), before the series label on the VS splash (30u), before "WINNER" on the results blade (40u), and, as a preference that is off by default, behind the damage digits (132u, `paper` 16%; 6.10). In the style frames the emblems and the stock icons are original marks and original 24 px pixel glyphs (`_emblems.js`, `.stock.k1` to `.k4`); none is the game's.
- HD texture packs, when present, replace the disc art through the existing path and need no layout change.

---

## 4. Motion

### 4.1 Curves and springs

| Name | Definition | Use |
|---|---|---|
| `snap` | `cubic-bezier(0.16, 1, 0.3, 1)` | Entrances, wipes, anything answering an input |
| `swift` | `cubic-bezier(0.2, 0, 0, 1)` | Moves between two resting states, draw-on strokes |
| `exit` | `cubic-bezier(0.4, 0, 1, 1)` | Everything leaving |
| `punch` | `cubic-bezier(0.34, 1.56, 0.64, 1)` | Coin drop, stock pop, delta chip. About 10% overshoot. |
| `linear` | linear | Scrim fades, countdown bars |
| `spring-ui` | stiffness 600, damping 40, mass 1 (ratio 0.82) | The highlight plate following selection |
| `spring-heavy` | stiffness 320, damping 30, mass 1 (ratio 0.84) | Large panels following a value |

Springs are integrated with a fixed 1/240 s substep or solved in closed form so behaviour is identical at 60, 120 and 240 Hz. All timing uses host wall-clock `dt`, clamped to 100 ms, except match banners, which are driven by the game's own frame counter so they stay locked to the announcer.

### 4.2 Durations

| Class | Time | Examples |
|---|---|---|
| `instant` | 0 | Every value, every selection state, cursor position |
| `micro` | 80 ms | Press flash, hit flash |
| `fast` | 120 ms | Hover lift, scrim fade, highlight travel, GO! punch |
| `base` | 180 ms | Element entrance, plate wipe, blade slide |
| `slow` | 260 ms | Whole-screen entrance budget, winner blade |
| `signature` | up to 700 ms | Schematic draw-on, results bars, GO! lifetime. Never gates input. |

Exits run at 60% of the matching entrance. Nothing a player triggers more than once a second may exceed `fast`. Mockup round 3: a `signature` that follows a cursor (the schematic's draw-on, 6.7) starts only once the cursor has rested on its target for `fast`; while the cursor moves the thing is shown complete.

### 4.3 Stagger

24 ms per item, in reading order, capped at six steps (144 ms). The seventh item onward enters with the sixth. Rows of a grid stagger by row, not by cell.

### 4.4 Choreography

- **Entering a screen**: backdrop is already there (it never animates in). Chrome (breadcrumb, footer) appears on frame 0. Primary content slides 28u along its reading axis and fades, `base` + stagger. Secondary panels follow 60 ms later, `slow`. The highlight plate wipes in from its leading edge with `scaleX 0 to 1`.
- **Leaving a screen**: content drops to 0 opacity over 80 ms while a single `void` blade sweeps the frame along the slant (`slow` total). The next screen's entrance plays under the tail of the sweep. If the game has already switched scenes, skip the exit and play only the entrance. Starting a new transition snaps the current one to its end.
- **Selection change**: text of the newly selected row takes its selected style on frame 0. The plate travels with `spring-ui`. Nothing cross-fades.
- **Confirm**: the pressed element flashes `paper` for `micro`, then the screen exit begins.
- **Value change in a slider or toggle**: value text swaps on frame 0; the track fill follows with `swift` over `fast`.

### 4.5 Ambient

Allowed: perspective floor drift, wireframe ring rotation, a 4% scale breathing of full-bleed stage art over 9 s, the matchmaking scan bar, toast life bars, and (live-3d round 1) the idle animation of a locked fighter in its door. Nothing ambient ever runs on the match HUD, on a selected control, or on text.

### 4.6 Never animate

Damage value, stock count, timer digits, score, CPU level, handicap, cursor and coin position while held (drawn 1:1 from the snapshot), selection state, prompt visibility, anything during rollback resimulation (the snapshot is not published then; hold the last presented state).

### 4.7 Reduced motion and safety

A three-way setting in F1 Settings > Customize > Redesigned UI: **Motion: Full / Reduced / Off**.

- Reduced: no shake, no overshoot, no parallax or ambient motion, no travel; every transition becomes an 80 ms opacity change. Hit feedback keeps only the 80 ms flash.
- Off: everything is instant.
- Round 2: in Reduced and Off, anything that carries a signal or a value (GO!, GAME!, TIME!, SUDDEN DEATH, a damage value, a selected row) is at full opacity on its frame 0. The 80 ms opacity change is for decoration and for exits only.
- Round 2, all modes: when a cursor plate travels across rows, each row's text is drawn in the plate's style inside the plate's current rect and in its resting style outside it (two clipped draws). Text never takes the plate's colours before the plate is under it.
- Always, in every mode: no full-screen flash; no element larger than 5% of the frame changes luminance more than three times a second; hit flash is confined to the digits.

---

## 5. Effects and their price

"Overlay" means `ImDrawList` only. "Engine" means work in the D3D11, D3D12 and Vulkan backends.

| Effect | Where | How | Price |
|---|---|---|---|
| Blades, plates, hairlines, diamonds, hatch | Everywhere | Convex quads and lines | Overlay, cheap |
| Sheared (oblique) text | All slanted roles | `AddText`, then shear the vertices just emitted | Overlay, cheap |
| Outlined text | HUD, tags, banners | 12 offset copies under the fill | Overlay, cheap (about 13x glyph quads for a handful of glyphs) |
| Hard shadows | Everywhere | Second copy, offset | Overlay, cheap |
| Tabular digits | All live numbers | Existing `draw_text_tabular` | Overlay, done |
| Blueprint grid, floor, ring | Menu backdrops | Lines; floor is a projected line set | Overlay, cheap |
| Halftone | Port fields | Generate one small RGBA dot tile at startup, draw tiled with a gradient vertex alpha | Overlay, cheap |
| Wipes and masks | Entrances, banners | Clip rects; slanted wipes by growing a blade | Overlay, cheap |
| Springs, timelines, stagger | Motion | New small header, no dependencies | Overlay, cheap |
| Crisp type at any size | Everything | ImGui 1.92 dynamic fonts need `RendererHasTextures`; set only in the D3D11 path today | **Engine, medium** (enable texture updates in D3D12 and Vulkan ImGui backends). Fallback: baked ladder, cheap. |
| Gutter HUD when pillarboxed | Match | Lift the picture clip rect for the HUD pass | Overlay, cheap to medium |
| Stage schematic from live collision | Stage select | Publish line segments from the stage's collision data | Game shim, medium. Fallback: hand table for the seven legal stages, cheap. |
| Backdrop blur | Pause only | Scene copy, dual-Kawase down and up (4+4 half-res passes), sampled as a texture | **Engine, expensive** (three backends, plus FSR/DLSS/RTX paths). Not required. |
| SDF or MSDF text | Giant type | Custom atlas and shader | Engine, medium. Not required once dynamic fonts work. |
| Live 3D fighter in the door (live-3d round 1) | Character select; later VS splash, results | The game draws a plain model (no Fighter object) into a corner of its frame buffer and copies it out; the host resolves the copy to a door-sized texture; the overlay draws it as one image. `live-3d.md` section 3. | **Game shim plus engine, medium to large.** No longer a stretch: phases L-A to L-C. Fallback: the enlarged portrait. |
| Stage picture (live-3d round 1) | Stage select, its cards, loading band | A second, hidden copy of the game renders each stage once, stage only, at the window's resolution, and caches the pictures; the overlay draws one image. `live-3d.md` section 4. A stage that moves live inside the stage select is not feasible in process. | **Host, medium** (phase L-D). Fallback: the enlarged preview. |

Performance budget: the whole overlay stays under 0.5 ms CPU and 15k vertices per frame on any screen; the match HUD under 0.15 ms and 3k vertices.

Round 4:

- **What the time covers.** Everything the overlay does on the frame's thread: the ink pass (outline dilation), the draw and the prewarm. The budget line prints the ink pass's time and its pending jobs beside the total. Inside a match the ink queue is empty.
- **The HUD's 3k vertices count lens marks** (rings and their docked chips), in the worst case of four players, two lenses and four delta chips.
- **Menu frames** (every screen that is not a match; binding from P2). Steady state is the 0.5 ms above. One-off work (the glyph and outline prewarm, disc art loads, a screen's first frame) may take a frame over it within these limits: no frame over 2.0 ms at 1080p and 1440p, or 3.0 ms at 4K; at most 8 frames over 0.5 ms in the 150 frames after boot, at most 2 on a screen entry and 1 on a lock-in; never two frames over 0.5 ms within four consecutive frames. The font atlas is created at the size the prewarm needs and does not grow after frame 150. A glyph over 200 px is rasterised on a frame of its own.
- **How it is read.** Each figure is the median across at least 20 runs of that run's worst frame for the event (boot, a screen entry, a lock-in), per screen; see section 9 for what counts as preemption.

Round 5 (decision 18, restated for the overlay; `reviews/round5.md` ruling 2):

- **The floor is the baseline.** Measured one run at a time, a HUD frame costs the overlay 0.015 ms at the median, 0.033 ms at the 99th percentile and 0.134 ms at most; a pause frame 0.033 and 0.156 ms; a banner frame 0.017 and 0.141 ms. No match frame is over 0.16 ms. The ceilings above stay (0.5 ms on any frame, 0.15 ms and 3k vertices for the HUD). A later round that moves one of these medians up by more than a fifth justifies it line by line.
- **Nothing waits inside a match.** Between a match's first and last frame nothing done by or for the overlay may hold a frame: no pipeline or shader built on the render thread, no font atlas growth, no outline dilated, no texture made for a size the prewarm could have known. What is not ready is skipped and its stand-in is shown (6.10 for the lens).
- **On against off.** The same script with the overlay on and off, one run at a time, read from the engine's `perf:` line. In round 5 the simulation thread did less work per frame with the overlay on in all fifteen pairs (median 0.37 ms less, because the game's own HUD and menus are not drawn). A round that reverses that sign in a match has broken decision 18.
- **The simulation thread.** From P2 the budget line prints `sim=`, the snapshot's own time on the simulation thread; a few microseconds in a match, and stated per screen.
- **Menu frames.** With the ink pass measured, the boot prewarm puts 20 to 27 frames over 0.5 ms and one of 4.4 to 5.7 ms on the first 150 frames, about three times the allowance above. P2 takes that work off the frame's thread (the outline dilation first); it does not spread it thinner.

Live-3d round 1:

- **The overlay's budget does not move.** A live fighter costs the overlay two textured quads per door (the model and its hard shadow); a stage picture is one quad. The 0.5 ms, the 15k vertices and the menu allowances stand.
- **The 3D work has its own lines**, because it runs elsewhere: on the simulation thread 0.08 ms per fighter on show and 1.5 ms on the one frame a fighter loads; on the render thread 0.3 ms for four fighters; on the GPU 0.6 ms at 1080p and 1.5 ms at 4K. They are targets until phase L-A measures them (`live-3d.md` section 6), and they are printed on the same budget line and read the same way.
- **Nothing waits for a picture.** A model or a stage picture that is not ready is not a loading state: the fallback art is on screen and the picture replaces it on a later frame.

Live-3d L-A review:

- **What L-A measured.** One fighter: 0.005 ms a frame of animation, 0.27 ms on the frame it loads, under 0.02 ms to record its resolve; the overlay's own time and vertices did not move. All inside the lines above.
- **What it did not.** The drawing of the model, on either thread, and the GPU. The reviewer's wall-clock runs put the drawing at about 0.5 ms a frame for one fighter, at any resolution, moving or still. The simulation and render lines above are therefore suspended: the budget line must time the draw on both threads and on the GPU, and until it does the ceiling is 2.0 ms of CPU a frame for four fighters that are playing (`live-3d.md` section 6).
- **A still fighter is drawn once.** Choosing, Motion Reduced and Motion Off hold one picture; it is not drawn again until it changes. Only a playing idle animation has a steady cost.

Live-3d L-B0 review:

- **What a fighter costs.** By the clock, one playing fighter adds 0.50 ms of CPU to a select frame and four add about 1.5 ms; the GPU adds 0.02 ms at 1080p and 0.04 ms at 4K; a still fighter adds nothing. The budget line as built explains 0.32 of the 0.50 ms and must explain all of it.
- **The allowance.** One playing fighter: 0.6 ms of CPU a frame over the same screen without him, all threads. Four: 2.0 ms. GPU for four: 0.6 ms at 1080p, 1.5 ms at 4K, MSAA included. The per-thread figures of round 1 (0.08 ms and 0.075 ms a fighter) are retired: the fighter is drawn by the engine's own path, as in a match, and that is what it costs. No cheaper path is asked for; if four real doors miss the allowance, the idle animation is drawn on every second frame first (`live-3d.md` section 6).
- **The first time a fighter is drawn** the render thread decodes his textures in that frame (8 ms for Fox, once). A lock-in may have that frame. A hover may not.

---

## 6. Surfaces

Each entry gives layout, hierarchy, states and the signature. Style frames are named where they exist. 4:3 notes say only what changes.

### 6.1 Loading and transitions

- Between screens: the `void` blade sweep of 4.4. No logo, no spinner.
- Stage load after confirm (`sss_loading`). Frame: `mockups/loading.html`. Mockup round 1 moved the band: it used to sit at the chosen card's height and then jump to the READY banner's position; it is now **the READY band itself** (6.9: 200u high at y 440, full width plus bleed, `ink-900` 90%, 2u `paper` edges, the same port-colour end-caps), so from confirm to GO one object stays put and only its words change.
  - On confirm the stage-select content (hero block, schematic, cards, tools, footer) leaves in 80 ms; the full-bleed preview of the chosen stage stays, under a `void` 58% scrim and the grid. The band wipes in from the left (`base`, `snap`), its moving edge on the slant.
  - Live-3d round 1: the preview is the chosen stage's **stage picture** (6.7), exactly where stage select was showing it, so the stage itself stands above the band (its ledge line at y 322) and only the scrim arrives. The picture does not breathe here. Without a picture the enlarged disc preview stays, as before.
  - In the band, left at x 196: the stage name in `display-xl` 150u, `paper`, (12, 12) shadow. Right, ending at x 1724: `mono` "LOADING STAGE" with the legality word at the far end of the line, and under it a 320u, 8u-high indeterminate scan bar (`signal`, 26% wide, 1.4 s, `swift`) on an `ink-600` track.
  - Mockup round 3: the two name tags above the band are gone. **The match's HUD is already in place**: the plates of 6.10 at their match positions, reading what a match reads before GO (0%, every stock, the timer at its start). From confirm to GO three things stay put: the picture, the band and the plates. More than two sides: columns, and `paper` end-caps on the band. Under the band, one `mono` line at y 664: mode left, rules right. Frames: `loading.html`, `#ready`, `#four`, `#online`.
  - The picture and its scrim run to the bottom edge; nothing under the band is flat ink (mockup round 3).
  - An online load reads "CONNECTING" with the opponent's code and ping in place of "LOADING STAGE" and the legality word; the line under the band names the set and the game.
  - 4:3 (mockup round 3; there was no note): the band is the READY band and is the same at every aspect; the stage name is 120u from x 136 and the loader ends at x 1304; the plates follow 6.10.
  - When the game reports the stage ready the name and the loader are replaced by "READY" on the same frame; the band does not move, resize or re-wipe.
- Anything longer than 400 ms must show the scan bar and a noun ("LOADING STAGE", "CONNECTING"). A bare spinner is never enough.

### 6.2 Title

Frame: `mockups/title.html`. Mockup round 1 replaced the outlined 34u prompt and its 220u rule with one lower third: thin outlined type over the game's brightest scene was the weakest thing in the set, and a solid plate needs no outline.

- The game's own title scene keeps rendering. The overlay adds one lower third and nothing else: no grid, no registration marks, nothing thin over the scene.
- Mockup round 3: **the game's own "PRESS START" prompt is hidden while the plate shows** (the shim skips that one draw; the logo, the scene and the copyright line are untouched), so one prompt is on screen and principle 8 holds. If a build cannot hide it, the title stays vanilla, whole.
- Entrance, when the intro movie ends or the title is reached: the band wipes in from the left (`base`, `snap`) and the plate wipes from its leading edge 60 ms later. START is accepted from frame 0.
- Band: full width, y 830 to 874 (44u), `ink-900` 92%, 1u `paper` 10% top line, (0, 6) `void` 55% shadow. Left at x 64, `mono`: "MELEE UNLOCKED" in `paper`, an 18u rule, the version in `haze`. Right, ending at x 1856, `mono`: online diamond and state in `paper`, the tag in `haze`.
- Plate: the signal plate of 6.3 (same blade, same two `signal-ink` bars, same (10, 10) `signal-deep` shadow), 600 x 104u, centred at y 800 to 904, so it breaks out of the band by 30u above and below. "PRESS START" in BC 800 68u, tracking 0.06em, `signal-ink`.
- The bottom 150u of the picture are never covered: the game's own copyright line stays readable.
- States: idle (every 3 s a 40u `paper` 35% bar crosses the plate along the slant, `swift` 600 ms, clipped to the plate); pressed (the plate is `paper` with `void` type and a `void` 55% shadow for `micro`, then the exit sweep; frame `#pressed`); offline or signed out (the band's right text reads "OFFLINE" behind a hollow diamond, then where to sign in; frame `#offline`); intro movie playing (`title_intro_active`): overlay hidden. The frame `#bright` is the acceptance case: the plate and band over the scene's brightest frame.
- Signature: the plate. It is the first thing the player sees and the object that selects every menu row afterwards. The rest of the title belongs to the game.
- 4:3: the plate is 520u wide; the band's right text drops the tag.

### 6.3 Main menu tree

Frame: `mockups/main-menu.html`. Applies to Main, 1-P, VS, Regular Match, Stadium, Special Melee, Trophies, Options, Data, and the online pages (6.4).

Layout:

- Breadcrumb `mono` at (64, 44): root in `paper`, path in `haze`, 18u rules between. Status `mono` top right: online diamond, tag, version.
- Eyebrow at (64, 196): 56u `signal` rule and the menu's name in `label-l`.
- List from y 240, rows 112u (100u when the menu has more than six rows, 84u for eight). Each row: `mono` index at x 64, name at x 132.
- Selection plate: one `signal` blade, 900u wide from x -80, row height, with a (10, 10) `signal-deep` shadow and two `signal-ink` bars (10u and 4u) near its right end.
- Peek panel at (980, 236), 876u wide, stacked top to bottom on the plain grid (nothing but the grid is ever behind it): `mono` position ("02 / 05") in `signal`; title in `heading` 48u; description in `body` (max 560u); a rule (120u `paper` then `paper` 14%); then the destination's own rows in two columns of `title` 26u with letter indices, filled column by column, three rows of 50u. For a leaf item the list is replaced by its current value or a one-line summary. The text block ends by y 580.
- Preview (the next-screen wireframe; mockup round 1): a 568 x 320u blueprint miniature of the destination, in the picture's own 16:9 shape, at (1270, 632), standing on the stage mark (3.6) on the floor. `ink-900` 78% fill, 2u `blueprint` border, (14, 14) hard shadow, turned 22 degrees about its right edge so its left edge recedes toward the floor's vanishing point. Inside: the destination drawn in 1.5u `blueprint` (header bar, roster grid and doors for VS with two doors in P1 and P2 colour; a list for menus; a reticle and strip for stage select). Caption on one `mono` line above it, y 600: "FIG. 02" in `blueprint`, the row's name in `mist`, a 1u rule, "PREVIEW". This is the vanilla menu's preview panel, redrawn. It was a 300 x 380u portrait panel beside the text with a vertical caption; drawn, that left the lower third of the screen empty and put a portrait frame around a landscape screen.
- Ghost word: the selected item's short name outlined at 580u (24%), top at y 548, right edge at x 1480, behind everything: it fills the gap between the list and the preview and its last letters tuck behind the preview. It never passes behind the peek text (mockup round 1; it was 620u, right-aligned to the frame, and ran through the description). Mockup round 3: 16%, and its stroke ends where the stage mark begins (236u before its right edge), so the word, the mark and the floor lines no longer tangle under the preview. It is drawn as line segments from the glyph's outline, not as a 580 px glyph in the atlas.
- Footer: prompts left, current rules summary in `mono` right.

Hierarchy: selected row, then peek title and description, then other rows, then the preview, then everything else.

States:

- Idle row: `display-m` 72u, `mist` at 78%.
- Selected row: `display-l` 92u, `signal-ink`, on the plate; trailing "ENTER (A)". On a screen's entrance the selected row is at full opacity on frame 0 in every motion mode; only the plate wipes (mockup round 3).
- Disabled row (`menu_row_disabled_mask`): 28% opacity; selectable; peek explains why.
- Coming soon (`menu_row_coming_soon_mask`): disabled plus an outlined "COMING SOON" blade.
- Locked or hidden (`menu_item_mask` clear): not drawn; indices do not skip.
- Row with a value (`menu_row_has_slider`): a left arrow, the value in an inverted `signal-ink` blade, a right arrow, inside the plate at its right. Arrows flash `micro` on press.
- Notice (`menu_notice`): a `warn`-edged plate under the description, with the text in `body-s`.
- Unsupported menu kinds (`menu_supported == 0`): vanilla, whole screen.

Signature: the plate. It is one object for the life of the screen; it wipes in once, then only ever travels.

4:3: the peek panel moves to x 820 with a 556u width; the preview and the stage mark are not drawn; the ghost word shrinks to 420u and sits under the peek text, right edge at the margin.

### 6.4 Online menus, sign-in, search status, chat

Frames: `mockups/online.html` (opponent found), and (mockup round 3) `#searching`, `#error`, `#signedout`, `#chat`, `#r43`.

- Same skeleton as 6.3, without the ghost word, the preview and the floor: the player card and the console take the right half, and line art behind them only made noise (mockup round 1). Above the list, a two-segment blade tab for the service page (`menu_online_page`), with "L R Switch service". The tab sits at y 186 (52u high), so the list starts at y 272 with 100u rows and an 82u selected name. The active segment is `paper` with `void` text; switching slides the list out and in along x by 28u, `fast`.
- Rows come from `menu_row_labels`; descriptions from `menu_row_descs` under the list in `body`.
- Player card: a plate at (1010, 150), 846 x 550u, `ink-800` 92% with the 1u inner top line and a (10, 10) shadow, 32u padding (mockup round 1: it was loose type on the backdrop from y 196). Inside: avatar stand-in (110u, slanted mask), tag in BC 800 84u (mockup round 3: it was 120u and louder than the opponent's tag in the console, which is the screen's signature), connect code in `mono-l` with the online diamond. Below a rule: the rank mark and the rank's name, and the rating, in `display` 84u; last delta in an `ok` or `danger` blade; the ladder of the rank reveal (6.8) at 14u with its `signal` marker and, above it, what is left to the next rank; then four facts (ping, input delay, sets today, region) in `mono` over `heading`.
- Signed out (frame `#signedout`): the card is replaced by one plate of the same rect with a 6u `signal` left edge: `mono` "NOT SIGNED IN" behind a `signal` diamond, "SIGN IN TO PLAY ONLINE" in BC 800 96u on two lines, the notice in `body`, a `paper` blade "A SIGN IN" (64u, BC 800 34u, (8, 8) shadow), and three facts at its foot. Rows needing sign-in are at 28% and stay selectable; the status line reads "SIGNED OUT" behind a hollow diamond; the console is not drawn.
- Matchmaking console at (1010, 790), 846 x 150u, `ink-800` 94% with a 6u `signal` left edge. Line 1: state word in `display` 54u ("SEARCHING", "OPPONENT FOUND", "CONNECTING", "CONNECTION LOST") and elapsed time in `signal`; "B Cancel" right. Line 2: an 8u scan bar. Line 3: four steps in `mono`, the current one in `signal`.
  - Found (the frame shows this state): edge and bar turn `ok` and the bar fills. The console grows upward to 846 x 216u (top at y 724; `spring-heavy`; the bottom edge does not move) so the opponent gets a line of their own. Line 1, `mono`: `ok` diamond and "OPPONENT FOUND", then "IN 0:14" in `haze`; "B Cancel" right. Line 2: "VS" in BC 900 40u `haze`, the opponent's tag in BC 800 100u sliding in from the right (`base`), then their rank in an inverted `paper` blade with the rating in `title` 30u and their connect code in `mono-l` under it; at the right end "PING TO OPPONENT" in `mono` over the value in `heading` 38u, coloured by threshold with the unit printed. Line 3: the full `ok` bar. Line 4: the four steps, finished ones in `paper`, the current one in `signal`. This is the online signature. (Mockup round 1: at 150u the tag had to share a 54u line with the timer and the cancel prompt.)
  - Error: edge turns `danger`; the bar empties; the status text from `css_online_status` is shown in full, never truncated. The console grows to 216u as in the found state, so the text has its own line (`body-s`, up to three lines); line 1 carries "A Search again" and "B Close"; the first step reads where the queue stopped, in `danger`.
  - Between states nothing tweens (mockup round 3): on "found" the scan segment is replaced by the full `ok` bar on frame 0, a cut; only the console's height moves (`spring-heavy`). "Connecting" is the found state with its third step current.
- Chat (`css_online_chat`): each line is the 36u toast line (6.14) with the sender's port chip. Mockup round 3: the last three stand **under the description in the list's column** (x 64, 700u wide, from y 876, 8u apart, newest at the bottom), so a row's description is two lines at most. They used to stack upward from the console, where the grown console leaves 24u and three lines covered the card's facts.
- The same console is used on the online character select (6.6).

4:3 (mockup round 3; there was no note; frame `#r43`): the list's plate ends at x 620, unselected rows are 56u and the selected name 74u; the description and the chat are 620u wide; the card, the sign-in plate and the console are 680u wide at x 700; the rank and the rating are 68u, the facts 30u, the opponent's tag 76u without the connect code.

### 6.5 Character select

Frames: `mockups/character-select.html`, `mockups/character-select-ready.html`, `mockups/character-select-43.html`.

**Geometry decision.** The roster keeps vanilla topology (9 / 9 / 7 plus Random) and vanilla cursor-space positions; doors sit below in vanilla order with vanilla hit zones. The draft's 2x13 strip is retired. Reasons: players reach their main by a timed flick, so cursor-space positions are muscle memory; the 9-wide grid gives targets about 2.6 times the area of the 13-wide strip; and hit-testing goes back to the game's own tables, which removes a class of online-CSS risk. The overlay maps cursor space to the screen with one affine transform, so it may stretch the vanilla layout to fill 16:9, but it may not rearrange it. See section 7 for the rects the game should publish, and section 10 for the sign-off this needs.

Layout (16:9 targets; the published rects are the truth, expect a few percent of drift):

- Header y 40 to 116, three zones matching vanilla's mode, rules and back hit areas:
  - Mode: a two-segment blade tab, SINGLES / TEAMS (other modes: the mode's name in `display` 60u).
  - Rules: a blade holding `label` "RULES" and the values in `title` 34u separated by 1u rules, with "L R Adjust" at the right. Values swap on frame 0.
  - Back: a 170u blade, "B BACK".
- Roster y 140 to 544: tiles 180 x 128u, 10u gaps, third row inset 95u. A tile is a blade in `ink-800` with a 1u `ink-500` border, the disc icon unslanted inside, and a 30u name bar (`void` 82%, `title` 19u, `mist`).
- Seam y 544 to 600: `mono` status line ("02 / 03 LOCKED IN", "WAITING FOR P2") on a hairline.
- Doors y 600 to 1004: four doors of 410u with 20u gaps (two wider doors or one, per `css_door_count`). A door is:
  - Top bar 46u, `ink-900`: port chip, kind (HMN / CPU / N/A, with a caret because it is a control), costume pips right (`costume_count` blades, current one `paper`).
  - Field 304u: port gradient (bright to deep, 168 degrees), halftone, ghost port numeral at 300u, the fighter at right (live-3d round 1, below; its fallback is the portrait, 232 x 304u with a slanted left edge), the series emblem (24u, 3.8) and the series in `label`, both `paper` with a (2, 2) `void` 55% shadow (mockup round 3: `void` 82% on the gradient measured about 4:1), and the character name in `display-m` 78u at bottom left with a (5, 5) shadow.
  - Bottom bar 54u, `ink-900`, 3u port-colour top edge: name tag in `title` 28u with a caret; state at right in `mono`.
- Coins: 52u discs in port colour, `void` label, 4u `void` ring, 3u inner `paper` ring at 55%. Drawn at the snapshot's puck position. A CPU's coin prints its port ("CP3"), as its over-fighter chip does. Motion (mockup round 3): held, the coin is drawn 1:1 from the snapshot; on the frame it is placed it sits at its resting position and scales from 1.18 to 1 with `punch` over `fast`; picked up, it has no animation.
- Cursors: an original arrow in `paper` with a `void` outline and a slanted port chip at its tail. Drawn at the snapshot's hand position, tip on the hotspot. No glove. The chip sits beside the tail, its top left corner (40, 32)u from the tip, not under it: under the tail it covered the name bar of the tile being pointed at (mockup round 1).
- Footer prompts: A pick up / place, B take back, X Y costume, Z name; right side shows what the screen is waiting for, or "START Fight". Mockup round 3: the seam already says what the screen waits for and the READY band already says PRESS START, so the footer's right slot carries the mode (`mono`) instead of repeating either.
- Entrance order: header on frame 0; roster rows (stagger by row); doors 60 ms later (stagger by door); coins and cursors on frame 0 at the snapshot's positions.

**The fighter in the door** (live-3d round 1; frames updated; build spec in `live-3d.md` section 3).

- What: the door's fighter in its current costume, drawn by the game's own engine at the window's resolution, cut out on a transparent ground. It replaces the portrait and nothing else.
- Where: a window 300u wide and the field's full 304u high, 10u in from the field's right edge, bottom on the bottom bar. Layer order in the field, bottom to top: gradient, halftone, ghost numeral, the fighter's hard shadow, the fighter, series and name, the `micro` flash. The name is always in front of the fighter. The fighter never leaves the field and never covers the top bar's controls.
- Framing: three-quarter view, turned 25 degrees toward the name. A tall fighter is cut at the knee by the bottom bar with its head about 20u under the top bar; a fighter under 12 world units tall stands whole on the bottom bar. Framing comes from one table of 26 rows, tuned from captures.
- Light: key light `paper` from the name's side and above, ambient 35%, and a **rim light in the door's colour** from behind on the far side (the port's bright colour; the team's in teams; CPU grey on a CPU door). The fighter's own colours stay true; the rim is what ties it to the door. Live-3d L-A review: "true" is tested. With ambient at 35% the fighter came out at half the brightness of the portrait it replaces and the rim tinted a tenth of it. The ambient level rises to 55 to 60%, the key moves toward the camera and the rim further behind, until Fox in his default costume on the P1 door measures: mean luminance 100 of 255 or more inside his silhouette, under 10% of it below 32, under 6% of it tinted by the rim.
- Separation: a hard shadow, the fighter's silhouette in `void` 45% offset (8, 8)u and clipped to the field. No outline, no glow. Acceptance includes each port colour's own-coloured costume on its door (a red fighter on the red door).
- States: **choosing**, the fighter holds the first frame of its idle pose at 55% opacity; **locked**, full opacity and the idle animation plays (ambient, 4.5: Reduced and Off hold the first frame). Lock-in is therefore visible in motion, in opacity and in the word.
- Input first: on the frame a selection changes, the name changes and the door shows the portrait; the fighter replaces it when ready (target: within three frames at 60 Hz). No frame may show a fighter that is not the door's fighter. Nothing fades or slides: the portrait is there, then the fighter is. Live-3d L-A review: L-A reached the door two frames after the press, on the frame the game reported it ready.
- The active look (cel shading and the others) applies to the fighter as it does in a match.
- Fallback: the enlarged portrait of 3.8, at once and silently, for every case listed in `live-3d.md` section 7 (the setting, Friends rooms and console sessions, renderers that cannot, memory, a fighter not yet on the allow-list, Random). The door's layout is identical in both.

States:

- Tile idle; hovered by a port (4u port-colour inner border, lifts 6u with a hard shadow, name bar inverts to port colour with `void` text); chosen (3u port border, name in `paper`); locked character (`css_unlocked_mask` clear: hatch, no art, no name); Random (hatch stripes and a `display` "?").
- Two ports on one tile: the border splits into halves in port order.
- Door HMN choosing: fighter (or portrait) at 55% opacity, state "CHOOSING". HMN locked: state "LOCKED" in `ok` with a diamond; the field flashes `paper` for `micro`; the fighter's idle animation starts (live-3d round 1).
- Door CPU: gray palette regardless of port; bottom bar shows "LEVEL", nine 12 x 18u blades, and the number in `title`. While `cpu_slider_open`, the bar grows to 72u and the blades to 20 x 28u; the value follows the hand on frame 0.
- Handicap (`handicap_active`): same control, labelled "HANDICAP", shown in place of the name tag while held.
- Name tag picker (`tag_dropdown_open`): a plate grows upward from the bottom bar, up to eight rows of `title` 26u, selected row inverted to port colour, a 3u scroll rail at right when the list overflows.
- Teams (`css_is_teams`): the door palette is the team's colour; the port chip still prints P1 to P4; a 46u team blade in the top bar cycles colour.
- Door open (N/A): no field colour; `ink-500` outline, hatch at 22%, ghost numeral at 14%, "OPEN SLOT" and how to join.
- Online, 1-P and training variants: `css_door_count` doors at the left; remaining width belongs to the online console (6.6) or, for 1-P modes, a plate with stock and difficulty controls drawn like the rules blade.
- MEX builds (`css_is_mex`): vanilla, whole screen.
- Frames for these states (mockup round 3): `character-select-states.html` (four ports in four colours: the name-tag picker open, handicap held, two ports on one tile, a CPU's slider open, locked characters), `#teams` (team palettes and the team blade), `#onep` (a 1-P mode: one door, and the mode's plate with stock and difficulty, the focused control on the signal plate).

READY TO FIGHT (`css_ready_to_fight`): a `signal` blade 50u high (y 544 to 594) across the full width in the seam, with a (0, 6) `signal-deep` shadow, so blade and shadow fill the 56u seam exactly (mockup round 1: at 58u the blade and its shadow ran 8u into the doors' top bars); a ribbon of 26u stripes in each locked port's colour at its left, "READY TO FIGHT" in BC 900 54u `signal-ink`, "PRESS START" at the right. It wipes in from the left (`base`, `snap`); the roster drops to 55% opacity on the same frame. It covers no tile and no door control. START works from frame 0.

Signature: the doors. Port colour is used at full strength here and nowhere else in the menus. Live-3d round 1: the fighter standing in its door, rim-lit in that colour, is part of the signature.

4:3 (frame: `mockups/character-select-43.html`): 60u margins; tiles 140u wide with 7u gaps (an even width keeps the sheared edges on pixels), third row inset 74u; doors 318u with 16u gaps; the header's rules blade drops the word "Adjust" and keeps the L and R glyphs; long tile names and door names fit by shrinking ("MR. GAME & WATCH" at 16u, "JIGGLYPUFF" at 62u); the CPU bar keeps its `ok` diamond and drops the word "LOCKED"; the fighter's window (and the fallback portrait) keeps its size and moves to the door's right edge.

### 6.6 Online character select

Frames: `mockups/online-character-select.html` (opponent found), `#searching`, and (mockup round 3) `#starting`, `#error`, `#chat`, `#unranked`, `#doubles`. Rewritten in mockup round 2; the round-1 text was five lines and no frame.

This is the Slippi-style ranked and unranked flow. A Friends room or a console session shows the vanilla select (decision 14). Roster, coin, cursor, tile states and footer are 6.5 unchanged; one local cursor.

Layout:

- Header y 40 to 116, the three zones of 6.5. Mode zone: the mode's name from `css_online_mode` in `display` 60u ("RANKED SINGLES"), no tab. Rules zone: the values as in 6.5; at its right end a lock mark and "RANKED RULESET" in `label`, `haze`, in place of "L R Adjust" (the rules cannot be changed here). Back zone unchanged.
- Seam y 544 to 600, `mono`: left, the lock count ("01 / 02 LOCKED IN"); right, the connection ("CONNECTED TO NOVA#404 · 31 MS · 2 F DELAY") or the search ("SEARCHING · RANKED SINGLES · NA EAST").
- Door row y 600 to 1004: **three objects of one height, with one top-bar line (46u) and one bottom-bar line (54u)**, 20u apart: your door (410u, x 110), the console (840u, x 540), the opponent's door (410u, x 1400). Doubles: two local doors of 300u and the console narrows.
- **Your door**: the 6.5 door with the live fighter (decisions 12, 15, 16). The kind control is replaced by "YOU" in `title` 20u, because the kind cannot change online; costume pips, name tag and state as 6.5.
- **Console** (the 6.4 console, re-cut for this row):
  - Top bar, `ink-900`, `mono`: a 10u diamond and the state word ("IN QUEUE" in `signal`, "MATCHED" in `ok`, "ERROR" in `danger`), then the service and region. At the right, only while searching: the B glyph and "HOLD · CANCEL" in `label`.
  - Body 304u, `ink-800` 94%, 1u inner top line, **6u left edge in the state's colour** (`signal` searching, `ok` matched, `danger` error); padding 22u top, 30u right, 36u left.
  - Line 1: the state word in BC 800 64u ("SEARCHING" with the elapsed time beside it in `signal`, in tabular cells; "OPPONENT FOUND" with `mono` "IN 0:14" in `haze`). Line 2, 10u below: one sentence in `body-s`, `mist`, saying what happens next. Then, 16u below, the 8u scan bar on an `ink-600` track (a 26% `signal` segment, 1.4 s, `swift`; full and `ok` once matched; empty on error). Then, 12u below, five steps in `mono`: QUEUE, OPPONENT FOUND, CHARACTERS, STAGE STRIKE, GAME 1; finished ones in `paper`, the current one in `signal`, the rest in `haze` (unranked drops STAGE STRIKE).
  - Foot of the body, 22u above the bottom bar: while searching, the four facts of the 6.4 card (ping, input delay, sets today, region; `mono` over `heading` 34u). Once matched, the chat takes their place: the last two lines as 36u toast lines (6.14: `ink-900` 96%, 6u left edge in the sender's port colour, a 22u port chip, `body-s`, the age in `mono` at the right), 8u apart, stacked upward from 14u above the bottom bar.
  - Bottom bar, `ink-900`, 3u top edge in the state's colour: "L R HOLD · WARM UP" when `css_online_can_warmup`; the d-pad glyph and "CHAT" once matched; at the right "YOU" in `label`, your rank blade and your rating in `title` 26u.
- **The opponent's door** (new in mockup round 2; the round-1 text had a card inside the console):
  - Searching: the open door of 6.5 (`ink-500` outline, hatch at 22%, ghost "2" at 14%, a ghost port chip), reading "SEARCHING" in `title` 28u over `mono` "YOUR OPPONENT TAKES THIS DOOR".
  - Matched: the door in their port colour (`css_online_opp_port`), built as yours and mirrored: gradient at 192 degrees, ghost numeral at the right. Top bar: port chip, connect code in `mono-l`, and at the right an `ok` diamond with the ping to them in `mono` (coloured by threshold, unit printed). Field: **their tag is the hero**, `display-m` 78u at the bottom right with "OPPONENT" in `label` above it. **No fighter and no portrait stands in this door before the match.** The fighter's window (226u wide, full height, at the left, its right edge on the slant) is hatched instead (`void` 55% stripes over `void` 30%, with an 8u `void` 45% hard shadow), holding a "?" in BC 900 150u `paper` and a `mono` chip "PICK HIDDEN" on `ink-900`: their pick is not ours to show, and no frame may show a fighter that is not the door's fighter (6.5). Bottom bar: their rank blade and rating in `title` 26u; state in `mono` at the right, "CHOOSING" or "LOCKED" (`ok`, with the diamond).

States: searching; matched (the frame); you choosing or locked (6.5); opponent locked; both locked (the READY band of 6.5 in the seam reads "MATCH STARTING" and has no "PRESS START", because the game goes on by itself); error (edge and state word `danger`, bar empty, the text of `css_online_status` in full on line 2, never cut); a locked roster at 55%.

Motion: on a match the open door is replaced by the opponent's door on frame 0 and its field wipes in from the right (`base`, `snap`); the console's edge, bar and words swap on frame 0. The elapsed time is a value and never tweens. A chat line enters as a toast (6.14).

Mockup round 3:

- **Quick chat.** The d-pad prompt sits at the right of the console's top bar ("CHAT"). Pressing the d-pad opens four lines in the chat's place, two by two, 44u high (`ink-900` 96%, 1u `ink-500` border, a d-pad glyph with one arm in `signal`, the line in `body-s`); a direction sends its line on that frame and closes; B closes. The lines are the game's own four.
- **Warm-up.** While L and R are held, a 4u blade under the prompt fills in `signal` (linear, 600 ms); releasing early empties it on that frame.
- **Doubles.** Two local doors of 300u (yours and your partner's), the console 630u, one door for the two opponents with both port chips, their tags stacked at 56u, "PICKS HIDDEN" and "1 OF 2 LOCKED".
- **One story.** While searching, the open door's bottom bar reads "SEARCHING", not "EMPTY", and the console no longer says you can change character beside a door that says LOCKED. The console's bottom bar is `label` 16u (it was 14u).

The rating shown under "YOU" is the current one on frame 0. What a set changed is shown by the rank reveal (6.8), not on this screen.

4:3: your door and the opponent's door 318u, the console 652u; the state word 54u; the steps drop the last two; one chat line; the opponent's tag fits by shrinking.

### 6.7 Stage select

Frame: `mockups/stage-select.html`.

Unlike the roster, the stage layout is rearranged, because here grouping makes the common choice faster: the legal stages become seven large adjacent targets.

Layout:

- Full-bleed **stage picture** of the hovered stage (live-3d round 1): the stage as the game's own engine draws it, stage only, at the window's resolution (3.8; `live-3d.md` section 4). It is composed for this screen: the stage's ledge line is centred on (1330, 322), at 4.4u per world unit for every stage that fits (so the legal stages can be compared by eye, like the schematic) and scaled down to fit the clear area (x 880 to 1880, y 110 to 470) for those that do not.
- The grade: a horizontal `void` gradient from 94% at the left edge through 80% at x 576 to 0% at x 1075, and a vertical one from 97% at the bottom through 90% at y 605 to 0% at y 454. The upper right is left clear. The blueprint grid (35%) is drawn only where the grade is, never over the clear picture.
- The picture is a still. It swaps on frame 0 with the hover and breathes by 4% (4.5), about the stage's centre. Fallback, when there is no picture for a stage: the enlarged disc preview under the same grade (3.8).
- Breadcrumb top left. Tools top right as blades: "X Strike", "Y Frozen Stadium" (shown only when `sss_strike_enabled` / `sss_frozen_toggle_enabled`).
- Hero block at (110, 150), 900u wide: legality chip (`signal` "STARTER", `paper` "COUNTERPICK", outlined "CASUAL") and a `mono` count; stage name in `display-xl` 168u with a (8, 8) shadow; a `signal` rule and the origin in `label-l`. Under them, side by side from y 392: four facts in a 2 x 2 block at x 110 (`mono` over `heading` 34u: ledge to ledge, platforms, ceiling, side blast zone), and the schematic.
- Schematic at (478, 392), 532 x 156u (live-3d round 1: it was a 720 x 410u panel at the top right, exactly where the stage now stands; it moves under the name and becomes a section drawing): `ink-900` 72%, 1u `blueprint` border. Inside: quarter grid; the stage body in 3u `paper` with a `blueprint` 18% fill; platforms in 4u `signal`; ledges as `paper` dots; one dimension line and its value in `mono` `haze`. The blast-zone rectangle is gone from the drawing: the ceiling and side blast values are in the facts beside it. One world unit is 1.6u for every stage, so stages can be compared by eye.
- Group headers at y 572 in `mono`: RANDOM, STARTERS, COUNTERPICK. Each count sits beside its own header, before the rule (mockup round 3: at the rule's far end "05" read as the next group's).
- Legal strip y 598 to 784: seven cards of 223 x 186u, 12u gaps, 28u between groups, from x 127 to x 1793 (mockup round 3: the row is inset by half the cards' shear on each side, so the sheared group sits inside the 110u margins; they were 228u from x 110 and ran 15u past). A card is a blade with a 146u preview and a 40u name bar (`title` 24u). Live-3d round 1: card previews are the quarter-size copies of the stage pictures, cropped on the stage; the small blades below use the same copies.
- "ALL STAGES" header at y 806; below, two rows of 132 x 66u blades (12 and 11, second row inset 70u), 10u gaps. Their previews are drawn at 60% brightness and 55% saturation and return to full on hover, so the legal strip is the only bright row on the screen (mockup round 1: at 86% opacity the second-class stages were as loud as the legal ones). Mockup round 3: **every blade carries its stage's name** on a 20u `void` 82% bar (`title` 14u, `mist`; 12u for the longest), so a stage is found by reading, not by sweeping the cursor; hovered, a blade lifts 6u, takes a 3u `signal` inner border and its bar inverts to `signal`.
- Cursor: a 56u reticle, `paper` cross with a `signal` ring, outlined, drawn at the snapshot position.
- Footer prompts; right `mono` summary of rules and characters.

The normalised rects in `mu_redesigned_ui.h` change to match (they already drive both hit-testing and drawing): primary `nx 0.0573 to 0.9427`, `ny 0.5537 to 0.7259`, inner gap `0.00625`, group gap `0.0146`; secondary `ny 0.7741 to 0.9056`.

States:

- Card idle; hovered (lifts 10u, 4u `signal` inner border, (10, 10) shadow, name bar inverts to `signal`, shows the A glyph); the hero block and schematic follow the hover on frame 0.
- Struck (`sss_struck_mask`): preview desaturated at 45% brightness, an 8u `danger` slash at -32 degrees with a 3u `void` edge, "STRUCK" chip, name struck through. Strike animation: slash draws across in `fast`, card drops 4u and returns.
- Locked (`sss_unlocked_mask` clear): hatch, no art.
- Frozen Stadium (`sss_frozen_stadium`): a `frost` "FROZEN" chip on the card; the tool blade takes a 2u `frost` border.
- No hover (`sss_hover_valid == 0`): hero block shows "SELECT A STAGE" and the schematic shows only the grid.
- Random hovered: hero name "RANDOM"; the schematic cycles the legal stages' outlines every 400 ms with no tween.
- Confirmed (`sss_confirmed`): the card flashes `paper` (`micro`), then everything but the full-bleed preview leaves in 80 ms and the load band of 6.1 wipes in.
- Online: a chip under the tools (ending at x 1810, y 96 to 130) says whose pick it is, with the remaining time in tabular cells when the game provides it.
- Frames (mockup round 3): `stage-select.html`, `#nohover`, `#random`, `#casual` (a stage outside the hand table: an outlined "CASUAL" chip, dashes for the facts that are not known, the blast-zone frame and "NO SCHEMATIC"), `#counterpick` (an inverted `paper` "COUNTERPICK" chip, the online pick chip). `#confirmed`: the card is `paper` (its picture at 15%, its name bar `paper` with `void` type) for `micro`.
- MEX builds: vanilla.

Signature: the schematic. Mockup round 3: on a hover the drawing is shown complete on frame 0, with its numbers; once the cursor has rested on the stage for `fast` the body and platforms draw on once over 700 ms (`swift`, stroke-dash reveal). A moving cursor never starts the draw, so nothing a player triggers more than once a second runs longer than `fast` (4.2). With reduced motion it stays complete. Live-3d round 1: it is now read against the stage itself, the drawing at the left and the real thing at the right, both changing on the same frame.

Schematic data: phase 2 ships a hand table of line segments for the seven legal stages, taken from the decomp's stage data and verified there (the numbers in the style frame are illustrative). Other stages show the blast-zone frame and "NO SCHEMATIC". Phase 5 may publish live collision instead.

4:3: stage name at 120u; the picture's ledge line is centred on (1040, 300) at 3.3u per unit (the same file, scaled by 0.75) and the left gradient ends at x 800; the facts stay 2 x 2 and the schematic is 420 x 140u at (400, 356), at 1.2u per unit; seven cards of 172u with 9u gaps and 21u between groups, from x 77; the 23 other stages stand in three rows of eight, 156 x 52u with 8u gaps, so their names keep their size (mockup round 3; frame `stage-select.html#r43`).

### 6.8 Ranked set screen, rank reveal, VS splash

Frames: `mockups/ranked-set.html`, `mockups/vs-splash.html`, `mockups/rank-reveal.html`. Rewritten in mockup round 2; the round-1 text was three bullets and no frame, and three things in it changed: the set screen's instruction moved from the bottom into a band between the players and the stages, the rank reveal became a screen of its own instead of the 6.4 card at 1.2x, and the splash's fighters grew from 620u to 750u.

These are drawn natively today by `mu_ranked_setup.c`, `mu_ranked_reveal.c`, `mu_ranked_rank.c` and `mu_slippi_splash.c`. They need their own snapshot blocks (section 7) and stay vanilla until those exist.

#### Set screen (strikes and picks)

Three rows, read top to bottom: who, what and how long, on what. Select-screen margins (110u), the menu-class backdrop with the grid at 50%, registration marks. Breadcrumb at (110, 44): "RANKED", "SINGLES", "STAGE STRIKE". Top right, `mono`: connection diamond, ping, input delay.

- **Row 1, y 96 to 496: two facing doors and the set between them.**
  - Doors 520 x 400u at x 110 and x 1290: the 6.5 door (top bar 46u, field 300u, bottom bar 54u), the second one mirrored. Top bar: port chip and connect code (`mono-l`) at the outer end, rank blade and rating (`title` 24u) at the inner end. Field: the live fighter of 6.5 in a 300 x 330u window whose top is 10u under the top bar, on the **inner** side, facing the other door, cut by the bottom bar; ghost numeral and the character's name (`display-m` 78u with its series label) on the outer side. Bottom bar: tag in `title` 28u at the outer end; at the inner end, `mono`, "TO ACT" in `paper` or "WAITING" in `haze`.
  - The door that must act carries a **6u `signal` frame outside its edge**. It is the system's mark on a player's object; nothing inside the door changes colour. The contents of the waiting door are at 70%.
  - Between the doors (x 650 to 1270), centred: `mono` mode and "BEST OF 3" at y 102; "GAME 1" in `display-xl` 150u, top at y 130; at y 276 the set pips, `ceil(best_of / 2)` 14u diamonds per side, hollow (2u `paper` 40%) until won and then in that side's port colour, with "FIRST TO 2" in `mono` between them; from y 312 the **order of play**, 440u wide, three rows of 42u between 1u rules: index in `mono`, a 24u port chip, the step in `title` 26u ("NOVA STRUCK 1", "VESPER STRIKES 2", "NOVA PICKS THE STAGE"), and at the right a state word in `mono`: "DONE" (row in `mist`), "NOW" (row in `paper`, the word in `signal` behind an 8u `signal` pointer), "NEXT" (row in `haze`, chip at 50%).
- **Row 2, y 524 to 624: the turn band.** The READY band of 6.9 at half height: full width plus bleed, `ink-900` 90%, 2u `paper` edges, and **one** 220u striped end-cap in the acting player's port colour, on that player's side (left for the left door, right for the right door).
  - From x 196: the instruction in BC 800 72u, `paper`. It always names who acts and how many ("VESPER STRIKES 2 STAGES", "NOVA PICKS THE STAGE"). 26u after it, the progress: one 34 x 12u blade per action asked for, `paper` once done and `ink-600` until then, over a `mono` count ("1 OF 2 STRUCK").
  - Ending at x 1724: the countdown in BC 800 84u in tabular cells; to its left `mono` "TIME TO ACT" over a 220 x 8u bar that drains linearly. Above 10 s the digits and the bar are `paper`. Under 10 s they are `warn` and the label adds "HURRY". Under 5 s they are `danger`, the label reads "LAST SECONDS", and each second the digits tick from scale 1.12 to 1 over `fast`.
  - On each change of turn the band wipes in from the acting player's side (`base`, `snap`); its words and the countdown are in place on frame 0.
- **Row 3: the stages.** Group header at y 654, `mono`: the group's name, a rule, the count ("2 OF 5 STRUCK"). Cards from y 682, 268u high, 15u apart, in a row inset by half their shear (x 134 to x 1786; mockup round 3), so five cards are 318u and six are 262u. A card is the 6.7 card: a blade with a 218u stage picture (the quarter-size copy, cropped on the stage) and a 50u name bar in `title` 28u.
  - Hovered by the acting player: lifts 10u with a (10, 10) shadow, a 4u inner border **in that player's port colour**, and the name bar inverts to the port colour with `void` text and the A glyph. The cursor is a player's, so its focus is the player's colour, as on a roster tile (6.5), not `signal`.
  - The cursor: the 56u reticle of 6.7 with its ring in the port colour and the port chip docked to its lower right. Only the acting player's cursor is drawn.
  - Struck: the 6.7 struck state (picture desaturated at 45% brightness, name struck through in `haze`) with the 8u slash at -32 degrees **in the striker's port colour**, 3u `void` edge, and a chip at the card's top left (12, 12): port segment and "STRUCK" on `ink-900`, BC 800 18u, 26u high, 3u `void` outline. The word and the port label are always printed (principle 3). On this screen `danger` never marks a strike: a strike is the striker's (mockup round 3).
  - Picked: the card flashes `paper` (`micro`), everything but that stage's picture leaves in 80 ms and the load band of 6.1 wipes in.
- Footer: "A Strike" (or "A Pick"), the stick glyph and "Move"; right, the rules in `mono`. When the local player is not the one to act, the prompts are replaced by "WAITING FOR NOVA" in `haze`.

4:3: doors 400u wide; the centre column 480u with "GAME 1" at 120u and the order list 400u wide; band text 58u and countdown 68u, starting at x 140 and ending at x 1300; five cards of 245u in a row inset by its shear (six: 202u), names at 23u (mockup round 3; frame `ranked-set.html#r43`).

Frames (mockup round 3): `ranked-set.html`; `#waiting` (the other player acts: their door carries the signal frame, yours is at 70%, the band's cap is on their side, the countdown is `paper`, no cursor is drawn and the footer reads "WAITING FOR NOVA"); `#counterpick` (game 2: a pip filled, six cards, the loser picks, the countdown in `danger`). `#picked`: on the frame of the pick the card is `paper` for `micro` and the band names the stage ("VESPER PICKED POKEMON STADIUM"), with no countdown; 80 ms later everything but that stage's picture leaves. `#timeout`: at 0:00 the game acts for the player at random on that frame; the band reads "TIME · STRUCK AT RANDOM" (or "TIME · PICKED AT RANDOM") for one second and the chip on the card adds "· TIME".

#### VS splash

**The two doors of 6.5, opened to the full height of the frame**: the same layers in the same order (field, halftone, ghost numeral, the fighter and its hard shadow, the name in front) and a bar under both that cuts the fighters at the knee, as a door's bottom bar does.

- Two port-colour fields meet on the slant through the frame's centre (the seam crosses (960, 540); x 1055 at the top edge, x 865 at the bottom). The seam is 18u of `paper` with a 3u `void` edge on each side. Left field: P1's gradient at 168 degrees; right field: the other side's, mirrored (192 degrees). Halftone toward each outer edge. Ghost numerals at 1100u, `void` 16%.
- Fighters: the live model of 6.5, **750u high** (round 1: 620u), standing on the bar's top edge (y 950) and cut at the knee by it, centred on x 555 and x 1365, facing each other; each rim light in its own field's colour; hard shadow (8, 8) `void` 45%. They hold the first frame of the idle pose while the fields slide and play once the fields stop. Fallback: the portrait at 2x in a slanted mask.
- Names: the character's name in `display-xl` 200u, `paper`, (12, 12) shadow, its box ending at y 930, left-aligned at x 110 and, on the right, drawn in 36u from the margin so the sheared name and its shadow end at x 1810 (mockup round 3), fitted to 780u by shrinking; the series emblem (30u) and the series in `label-l`, `paper` with a (2, 2) shadow, 12u above. The name is always in front of the fighter.
- "VS": BC 900 300u (round 1: 220u), `paper`, centred on (960, 500), in front of the seam, with a 14u `void` outline and a (14, 14) shadow (outline equals shadow offset, the rule of GO! and the damage digits).
- Meta, `label-l` (mockup round 3: `mono` 13u was the thinnest thing on the loudest screen), `void` 82% with the first word in `void`, at y 44: left from x 110, the mode, the service and "GAME 1 OF 3"; right, ending at x 1810, the stage, the stocks and the time.
- **Lower third**: a bar from y 950 to the frame's bottom edge (mockup round 3: it stopped at y 1040 and the fields went on under it), full width, `ink-900`, its 4u top edge in each side's port colour up to the centre. On each side, at the 110u margin, two rows: the port chip (44u) and the tag in BC 800 56u; under them the rank blade, the rating in `title` 26u and the connect code in `mono-l`, `haze`. Offline the second row carries what the door's bottom bar carries (CPU level) or is left out. In the centre, a `paper` blade of 380 x 130u at (770, 938), so it breaks out of the bar by 12u above, with a (10, 10) shadow: "GAME 1" in BC 900 64u `void` over `mono` "BEST OF 3 · FIRST TO 2". The set pips (20u here; mockup round 3) sit on the bar either side of the blade. Outside a set the blade carries the mode's name and no pips are drawn.
- Motion: the fields slide in from their own sides (`slow`, `snap`) and stop with a 6u overshoot; names at 120 ms (`base`); "VS" and the centre blade at 220 ms from scale 1.5 (`fast`, `snap`). It lasts exactly as long as the game holds the scene. Nothing here accepts input, so nothing here can delay it.
- Teams: each field is the team's colour and holds its two fighters at 560u, the nearer one in front; the two names stack at 120u.

4:3: fighters 600u centred on x 400 and x 1040; names 160u at the 60u margins; "VS" 240u; the centre blade 320u wide; the connect codes are dropped.

Frames (mockup round 3): `vs-splash.html`; `#offline` (VS. Mode against a CPU: its field in its port's colour, "LEVEL 9" in the second row, the blade reads the mode's name, no pips); `#teams` (two fighters a side at 560u, names stacked at 120u, two tags a side). At 4:3 (`#teams r43`): 450u and 96u.

#### Rank reveal

A menu-class screen of its own (64u margins, grid at 55%, registration marks), not the 6.4 card enlarged: this is the one moment ranked play is for, and it gets the system's one object, the signal plate.

- Breadcrumb at (64, 44): "MELEE UNLOCKED", "RANKED", "SET COMPLETE". Eyebrow at (64, 150): the 56u `signal` rule and the state in `label-l`: "RANK UP" (`signal`), "RANK DOWN" (`haze`), "RATING" (`haze`, no change of rank), "PLACEMENT 3 OF 5".
- Identity at (64, 190): avatar (84u, slanted mask), tag in BC 800 84u, connect code in `mono-l` with the online diamond.
- **The rank**, y 316 to 532: the rank mark, then its name in `display-xl` 216u. The rank mark (mockup round 3) is a column of 34u diamonds in the name's colour, one per step inside the rank (I, II, III), so a rank has a shape beside its word; the same mark is used on the online menu's card (6.4).
  - Rank up: the name is `signal-ink` on **the signal plate of 6.3** (one blade from x -80, 1230u wide and 216u high, the two `signal-ink` bars near its right end, (10, 10) `signal-deep` shadow). In the plate, ending at x 1074: `mono` "PROMOTED FROM" over the old rank in `heading` 40u, struck through.
  - Rank down: the same blade in `ink-700` with a (10, 10) `void` 55% shadow, the name in `mist`, "DEMOTED FROM" over the old rank.
  - No change: no plate; the name in `paper`.
- **The rating**, from (64, 592): `mono` "RATING" in `haze`; the value in BC 800 180u in tabular cells; beside it, on the baseline, the delta blade (60u high, BC 800 48u, `void` text): `ok` with a plus sign for a gain, `danger` with a minus sign for a loss, the sign always printed; then `mono` "THIS SET" over "WAS 1642.8".
- **The ladder**, y 852, x 64 to 1856: a 14u `ink-600` blade track spanning from the floor of the lower rank involved to the ceiling of the higher (two ranks wide on a change of rank, one otherwise). `paper` up to the old rating. From old to new: `ok` for a gain; for a loss the span lost is hatched (`void` stripes over `paper` 40%). A 4u `signal` marker on the new rating, 8u taller than the track on each side. A 2u `void` tick at each rank boundary. Under the track, `mono`: each boundary's rank in `paper` and its threshold in `haze`. Over the track, `mono`: the delta above its span (`ok` or `danger`), and right of the marker what is left to the next rank ("66.8 TO PLATINUM I") in `mist`.
- **The set**, a plate at (1250, 150), 606u wide (`ink-800` 92%, 1u inner top line, (10, 10) shadow, padding 30u and 32u): `mono` mode, best-of and total time; "SET WON" or "SET LOST" in BC 800 84u with the score at the right in BC 900 84u, the loser's figure in `haze`; the opponent on one line ("VS" in `haze`, tag in BC 800 40u, rank blade, rating in `title` 26u, connect code in `mono-l` at the right); the 120u `paper` rule; then one 58u row per game: "G1" in `mono`, the winner's port chip (26u), the stage in `title` 28u, and at the right `mono` "WON · 2 STOCKS" or "LOST · 1 STOCK" (a lost game's row in `haze`).
- Facts at (1250, 640), three across (`mono` over `heading` 38u): season record, win streak, sets today. Each is drawn only when the service provides it.
- Footer: "A Continue", "START Skip"; right, `mono`, what was saved.

Sequence (mockup round 3: **the rating no longer counts**; principle 2 outranks this surface, and its test, no captured frame shows an intermediate digit, holds here too). Frame 0: everything is on screen with the **new** rating and its delta blade; the rank's name is the old rank's (in `paper`, no plate) and the ladder is filled to the old rating (frame `#frame0`). 0 to 300 ms: only the ladder's span grows to the new rating (`swift`). 300 ms: on a change of rank the plate wipes in from the left (`base`, `snap`) and the name is redrawn as the new rank in the plate's style inside the plate's current rect (the split-colour rule of 4.7), so no frame shows the new rank without its plate. Then it holds. A or START on the first press jumps to the end state; the second continues. Reduced and Off: the end state on frame 0.

4:3 (frame `rank-reveal.html#r43`): the plate is 930u wide, so it ends 50u before the set plate (mockup round 3: it was 990u and ran under it), and the rank's name fits by shrinking (to no less than 150u); the rating is 150u; the set plate is 480u wide at x 900 and loses the connect code; the facts are not drawn.

Frames (mockup round 3): `rank-reveal.html` (promotion, at rest), `#frame0`, `#down`, `#same` (a lost set, no change of rank), `#placement` ("UNRANKED" in `haze`, no rating, and five slots in the ladder's place: `paper` for a set won, hatched for a set lost, `ink-600` for sets to come).

### 6.9 Match banners

Frames: `mockups/hud.html#ready`, `#go`, `#intro`, `#game`, and (mockup round 3) `#four ready` (`paper` caps), `#four game` (a team's underline and chip), `#time timeup`, `#sudden`, `#complete`, `#failure`. The READY and GO frames show a match that has not started: 0%, every stock, the timer at its start, no game won. Driven by `match_banner` and `match_banner_frame`; timings below are in game frames at 60 Hz. Hidden entirely when `MU_RUI_HUD_PREF_NO_GO_TEXT` is set.

- **READY**: a band 200u high at y 440, full width plus bleed, `ink-900` 90% with 2u `paper` edges and a 220u striped end-cap in each side's port colour (1v1: P1 left, P2 right; otherwise `paper`). "READY" in BC 800 148u, tracking 0.14em. In: band wipes from the left and the tracking closes from 0.4em, 12 frames. Out: band wipes off to the right in 6 frames as GO lands. The moving edge of every wipe leans 10 degrees like the blades; no wipe cuts on a vertical (round 2).
- **GO!**: BC 900 **320u on every aspect** (mockup round 3: at 400u it covered both fighters at their spawn points for the half second in which the first input of a match is made; frame `hud.html#go`), `signal`, 11u `void` outline, (11, 11) shadow. GAME! and TIME! end a match and stay at 400u with 14u (320u and 11u at 4:3). The outline is the visible width outside the glyph and always equals the shadow offset (the same rule as the damage digits: 6u and (6, 6)). Both scale with the type (4:3: 320u type, 11u outline, (11, 11) shadow). Frame 0 at scale 1.7; scale 1.0 by frame 7 (`snap`); holds to frame 22; leaves by frame 30 sliding 60u along the slant (`exit`). Never on screen past frame 30.
- **GAME!**: same construction in `paper`, with a 16u underline (13u at the 4:3 size; round 2, was 12u) in the winner's port colour (team colour in teams; a CPU winner uses its port colour, never gray) when the winner can be read from the snapshot. The underline is a blade with a 3u `void` outline, 16u below the baseline, as wide as the word. Round 2: a tag-style chip, 44u high and outlined, is docked at the underline's left end with the winner's port label ("P1", "CP3", or the team name), because colour alone fails the grayscale test of principle 3. Holds as long as the game holds.
- **TIME!**: as GAME!, without an underline and with nothing beneath it. (Round 1 removed the 96u timer digits: at TIME! they can only read 00:00.00, and the timer at the top already says so.)
- **SUDDEN DEATH**: the READY band with its two edges in `danger` and hatched `danger` end-caps (170u, 8u stripes on a 14u pitch); the band's field stays `ink-900`, because `danger` is never a field (3.1); text `paper`, tracking 0.12em.
- **COMPLETE / FAILURE** (1-P): the READY band with `ok` or `danger` end-caps.
- Final five seconds: the timer does its per-second tick (6.10); no giant numerals over the playfield.

### 6.10 Match HUD

Frames: `mockups/hud.html`, `#bright`, `#four bright`, `#game`, and (mockup round 3) `#ffa` and `#ffa bright` (four port colours, "× 7" stocks, two CPUs as CP3 and CP4, an eliminated plate), `#time` (the timer under 60 s, a score per player, an empty port's empty column), `#coin`, `#stamina` (the timer under 10 s), `#classic` (1v1 in Classic columns, Nana's value, a timer counting up), `#emblems`, `#strip` (the stock loss, six frames at 60 Hz). Second pass: `#minimal` (percents hidden and the timer hidden: the stock row and the tag close up), `#hours`, `#fade` (a plate at 35% while its own fighter stands in it), `#gutter`, and the 4:3 frames `#r43`, `#four bright r43`, `#ffa r43`, `#go r43`, `#game r43`. Mockup round 2 redrew the frame to this text as it stands after review round 4 (the tag's outline and anchor edge, the delta chip's notch, the two-column set score, the last-stock comb, a CPU in its port's colour, the lens ring, GAME! with its underline and chip). Nothing in this section changed.

**Position.** Bottom of the frame, as in every Smash game. What changes is the horizontal layout for two players.

- **1v1: the centre console.** The two plates sit back to back at the bottom centre, mirrored: P1 right-aligned with its inner edge at `x = 960 - 56`, P2 left-aligned from `x = 960 + 56`. Both percents fall inside one glance, and the bottom corners, where ledges and recoveries happen, are left clear. Vanilla puts both players in the left half.
- **3 or 4 players (free-for-all)**: one plate per port in port order at four equal columns (left edges at `150 + 440k` u), scaled 0.8, all left-aligned.
- **Teams**: same columns; plates take team colours. Port order is kept so nobody's plate moves.
- **Lower player counts in 4-slot modes**: empty ports leave empty columns.

**Plate anatomy** (1v1 sizes; the whole plate is sheared by `S`; bottom edge 40u above the picture bottom):

1. Stock row, 40u high: disc stock icons at 34u, 8u gaps, 3u `void` ring. Aligned to the plate's inner edge. More than five stocks: one icon, "x" and the count in `title` 28u, outlined. Time and coin modes (mockup round 3): the row holds the fighter's icon and the score in BC 800 34u, outlined 3.5u, in tabular cells: signed ("+3", "−1") in time mode; behind a 28u coin mark in coin mode. Round 5: every icon sits on whole screen pixels, and the step from one icon to the next is rounded once and used for the whole row, so the icons of a row are the same picture and the gaps between them are equal; a lost icon splits from exactly where it stood.
2. Damage, `damage` role: BC 800 140u, 0.47em cells, percent sign at 66u, fill from the ramp, 6u `void` outline, (6, 6) shadow. Stamina (mockup round 3): the same digits show the HP left, with "HP" at 44u in the percent sign's place and the ramp inverted on what is left.
3. Tag, 34u high, 10u below: a port-colour segment with the port label in BC 800 24u `void`, joined to an `ink-900` 94% segment with the name in BC 700 24u `paper` and a 3u port-colour bottom edge. The whole tag (both segments and the last-stock cap) carries a 3u hard `void` outline, like every other mark over the game. **The port segment sits at the plate's anchor edge**: the inner edge in the console (P1 reads `NAME | P1`, P2 reads `P2 | NAME`, so the two port chips face each other across the centre and never move when a name changes length), the left edge in columns. CPU: the segment keeps the port colour (team colour in teams) and reads "CPU"; the name reads "LV 9".

No panel, card or scrim sits behind a plate.

**Layer order over the game** (round 2), bottom to top: lens rings and their docked chips, over-fighter chips, timer, plates, delta chips, banners, pause. A chip never covers the timer or a plate.

**The strip under the timer** (mockup round 3). Three things asked for it and none had an order. Slot 1, y 104 to 120: the net line of 6.15 (`mono` 13u, outlined; `warn` or `danger` with the word). Slot 2, top at y 128: the one-line toast of 6.14. In Training the counters' tags end at y 156 and the toast's top is y 170. Never two toasts. Frames: `toasts.html#match`, `#training`.

**Timer.** Top centre, baseline area at y 30 to 98: BC 700 68u in cells, centiseconds at 40u in `mist`, 3.5u outline, sheared. Hidden when `timer_hidden` or not `timer_enabled`. Hours shown when `timer_shows_hours`. Under 60 s: fill `warn`. Under 10 s: fill `danger`, and each second the digits tick from scale 1.12 to 1 over `fast`. Counting-up timers never change colour.

**Hit feedback.** On the frame the published damage rises:

- The new value is shown immediately.
- The digits flash to `paper` for 80 ms.
- The digit group scales from 1.16 to 1 over 140 ms (`snap`), anchored at its baseline on the plate's inner edge.
- It shakes horizontally with a fixed pattern (-8, +6, -4, +2 u at 60 Hz steps), amplitude multiplied by `clamp(delta / 12, 0.5, 2)`, finished within 180 ms. The pattern is fixed, not random, so replays and captures match.
- A delta chip sits in the notch above the percent sign (the percent sign is 66u against 140u digits, which leaves the notch): `paper` blade with a 3u `void` outline and a (3, 3) `void` shadow, `void` text, BC 800 30u, "+14". Its left edge lines up with the left edge of the percent sign, its bottom edge is 8u above the top of the percent sign, and it grows away from the digits. All of this is in plate space, so it shears and scales with the plate. It never covers a digit or a stock icon. It enters with `punch` (100 ms), accumulates while hits keep arriving within one second of each other, and leaves 700 ms after the last hit (160 ms, `exit`). It can be turned off.
- While `hitstun` is set the digits hold a 1u vertical offset. Nothing else.

When damage falls (healing, respawn) the value just changes.

**Stock loss.** The lost icon is the one furthest from the plate's anchor edge, so no other icon moves (round 2: the closing of the gap is removed; it drew a live icon over the dying one). It splits along the slant; its halves drift 14u apart and fade over 320 ms. A port-colour slash with a 3u `void` outline crosses the digit group once (200 ms), from the anchor edge to the group's far edge and no further; over its last four frames it shortens to nothing instead of fading. The digits switch to "0%" at 28% opacity while `is_ko_respawning`, and return to full opacity on the frame the fighter is live.

**Last stock.** A 44u hatched end-cap in the port colour joins the tag at the end away from the port segment: 5u `void` stripes on an 11u pitch, closed by a solid 8u port-colour band at its far end (round 2, was 5u), inside the tag's 3u `void` outline. The tag's 3u port-colour bottom edge runs on under the cap to the band, so the stripes hang from a rail and the cap reads as one comb even where the outline is black on black. Static. The first time it applies, "LAST STOCK" appears 8u above the stock row in `label-l` at 22u (mockup round 3: at 18u the outline closed the counters), `paper`, outlined 3u, for 600 ms (`paper`, not `danger`: red would read as P1's).

**Eliminated.** The whole plate (digits, tag and outline together) drops to 28% and its stock row empties. In teams it stays in place.

**Nana.** With `MU_RUI_HUD_PREF_NANA_PERCENT` and `nana_damage >= 0`, a second value in BC 800 56u sits beside the tag on the outer side, labelled "NANA" in `label`, same ramp and outline.

**Over-fighter tags.** A slanted port-colour chip, BC 800 22u `void`, 3u `void` ring, 7u pointer beneath, positioned from `tag_x`, `tag_y`. Shows the nickname when the preference is on, otherwise the port label. A CPU's chip is in its port colour and reads "CPU"; when two or more CPUs are in the match it reads "CP1" to "CP4". Hidden when `tag_visible` is 0.

**Off-screen fighters** (round 2, replaces the chevron). The game's own lens picture is kept; its ring and arrows are hidden. We draw one mark: a 3u `void` plus 6u port-colour ring on the lens (centre and radius from the snapshot) and the port chip docked to it, overlapping the ring by 4u, on the side away from the screen edge. Keep-out (round 3, replaces the per-plate rects of round 2, which needed overlay geometry inside the game): two constants, the same in every layout and aspect. **Bottom:** the ring's outer edge never goes below y 800, anywhere along the bottom edge, so a lens never enters the HUD band. **Top:** while the lens centre is within 190u of the frame's centre line, the ring's outer edge never goes above y 110, so it clears the timer. The shim clamps the lens centre to these lines (display only; the fighter's real position is untouched). The round-2 draw order (plates, stock rows and timer above the lens) stays as the safety net but is not the mechanism: round 3 showed a stock icon on the lens fighter's face and the fighter hidden behind its own digits. The chip docks on the side away from the HUD. The lens radius may be a measured constant only while a capture with the game's widescreen option shows ring and lens within 2u; otherwise the game publishes it. Round 4: for the top line's 190u window the shim takes Melee's 73:60 picture and stretched pictures as 4:3 (the window is then 173u wide in the 73:60 picture and wider when stretched); that is accepted, because the timer ends at y 95u and the lens at the game's own top position already clears it. **The lens picture is part of the mark on every backend.** Where a backend cannot draw the game's lens picture, the overlay fills the ring with an `ink-900` disc and the fighter's stock icon at 68u (sharp-bilinear, 3.8); a ring around the bare stage is never shown. Round 5: no backend holds a frame for the lens inside a match (decision 18; section 5). While the lens's pipeline is not built, the lens is drawn with one that is, or it is skipped and the overlay shows the stand-in; a release ships the lens's pipeline recipe, so its first session needs neither. The ring's two bands and the stock discs are drawn as masks; a mask is built in screen pixels (its radius times the framebuffer scale) and drawn texel for pixel, so a rim has the same one or two blended pixels at 4K as at 1080p. With the camera at its lowest the y 800 floor puts the lens at the height of a fighter standing on the main platform; that trade is decision 8 in section 10.

**Set score** (ranked, when published): diamonds of 14u in two columns either side of the centre line between the plates. Each column has `ceil(best_of / 2)` slots, filled bottom-up in that side's port colour as games are won, hollow until then (round 2: one mixed column did not read as a score). Mockup round 3: hollow is a 2u `paper` diamond inside the 3u `void` outline with no fill; the `void` fill with a 40% line vanished on a dark stage and read as filled on a white one.

**Preferences honoured**: hide percents, hide emblems, no GO text, HUD fade, Nana percent, PAL stock icons, nicknames, stock scale, damage scale. HUD fade lowers a plate to 35% while its own fighter is within its bounds, with `fast` in and out.

**Series emblems** are not drawn by default. If the preference asks for them and the disc provides them, they sit behind the digits at 16% in `paper`. Mockup round 3: 132u, centred on the digit group, under the outline, never over a digit (frame `#emblems`). They stay off by default: nothing sits behind the digits unless the player asks (question 25).

**Legibility over every stage.** The 6u outline and the hard shadow are the mechanism. Acceptance is by capture on Fountain of Dreams (bright floor), Yoshi's Story (saturated), Pokemon Stadium (busy), Final Destination (dark), Brinstar (red) and Dream Land, at 0%, 60%, 120% and 180%. No per-stage tuning and no backing panels.

**Gutter layout** (optional, phase 5): when the game is 4:3 inside a 16:9 window, the 240u gutters can hold the plates as vertical cards (portrait, tag, digits at 112u, stocks), leaving the game frame untouched, as on a tournament stream. Off by default. Mockup round 3 (frame `#gutter`): a card is 240u wide from y 250: a 56u port block (the label in BC 800 40u), a 200u port-colour field with the fighter's stock icon at 120u (nearest-neighbour, it is pixel art), the name on a 44u `ink-900` bar with the 3u port edge, the digits, then the stock row. 1v1 puts P1 in the left gutter and P2 in the right; with three or four players each gutter holds two cards at 0.5 height without the field. The timer stays at the top centre of the game's picture.

4:3: nothing changes for 1v1; four-player columns start at `60 + 345k` u at scale 0.72.

### 6.11 Pause

Frames: `mockups/pause.html` (the command sheet), `#training` (the Training pause), and (mockup round 3) `#none`, `#p3 four` (an amber pauser, four plates on the blade, Retry, the Camera row left out, the bottom brackets raised), `#camera` (the blade away while the stick moves the camera). Mockup round 2 redrew the frame to this text as it stands after review round 4; nothing in this section changed. Shown when `match_paused`; hidden while `match_pause_hud_hidden`.

**Melee's pause is not a menu.** There is no cursor: START continues, L R A START ends the match, the stick moves the camera, Z hides the HUD or retries. Round 1 showed that a highlighted row over three rows that cannot be reached is a lie, so the pause is a **command sheet**: every row is an action with its own buttons printed beside it. Nothing on it looks selectable.

- Scrim: `void` 58%, in over `fast`. The HUD and the timer are drawn above the scrim and above the blade at full strength, frozen.
- Viewfinder: four 64u corner brackets, 4u `paper`, inset 44u, scaling from 1.05 to 1 with `snap` over `base`. Top right: two pause bars and `mono-l` "PAUSED · FRAME n". This is the signature; it says what Melee's pause is, a camera.
- Blade: from the left edge, 760u wide at mid-height (about 665u at the bottom edge, 855u at the top), `ink-900` 95%, with a 14u edge in the pauser's port colour and the blueprint grid at 50%. Slides in from the left (`base`, `snap`). Round 2: the slide starts 40% in, and everything on the blade is clipped to the blade's current shape on every frame of the open and the close, so no word is ever drawn on the bare picture; the title and the Continue plate are at full opacity from frame 0.
- On the blade from (110, 150): the pauser's chip and "NAME PAUSED" in `label-l`; "PAUSED" in `display-xl` 150u.
- Rows of 84u from y 362. Each row is an action name at x 110 and its buttons right-aligned at x 630. There are no index numbers. Only rows the game allows are drawn; the rest are left out and the rows below move up.
  1. **Continue**: the primary action. A plate in the pauser's port colour with a (8, 8) deep-colour shadow, name in BC 800 68u `void`, the START capsule at the right in `void`. The plate never moves.
  2. **Camera** (pause flag 4): BC 700 56u `mist`; the C glyph and "ROTATE" in `label`.
  3. **Hide HUD** (pause flag 2), or **Retry** when `match_pause_z_is_retry`: BC 700 56u `mist`; the Z glyph, with "HOLD" in `label` for Hide HUD.
  4. **Quit match** (pause flag 1): BC 700 56u `paper`, behind a 6 x 44u `danger` bar 24u left of the name; the L R A START glyphs. Mockup round 3: it was `danger` type, and with P1 pausing the safe action (a P1-red plate) and the destructive one shared a hue. The bar and the four-button chord mark it; the word is not coloured.
- There is no separate legend: the rows are the legend.
- If a build ever publishes a real pause cursor (`match_pause_has_cursor`), the plate follows it with `spring-ui` and the selected row takes the plate's style on frame 0. Without that flag the plate stays on Continue.
- While the camera is being moved (stick or C-stick held), the blade slides out (`base` x 0.6, `exit`) and returns 400 ms after the stick is released; brackets and the readout stay. This needs the stick state in the snapshot; until it is published the blade stays.
- Training pause (`match_is_training_pause`): the same blade, wider (900u), with the training options as rows that carry values in the 6.3 slider style. This one is a real menu and has a cursor. Round 2: row names and values are the game's own words in the game's order, transcribed from its textures and proven by a vanilla capture of every value (abbreviations spelled out: "CP" becomes "CPU"; no value may repeat its row's name). Values are BC 800 32u with 14u arrows, and stay 32u on 4:3 while the names scale by 0.8 (round 3: the value is what is being changed). Round 3: the CPU DAMAGE value carries a percent sign at 0.6 of the value size ("0%", "999%"), the one departure from the game's print, because damage is written with its sign everywhere else in this UI and the plate beside the menu changes with it. The transcription lives in `training-wording.md` (camera values are NORMAL, ZOOM, FREE). The cursor plate follows the 4.7 split-colour rule. Mockup round 3: the blade's title reads "TRAINING" ("PAUSED" is in the readout at the top right); each value sits in a fixed cell of 250u with its arrows at the cell's ends, so all left arrows lie on one line parallel to the edge and all right arrows on another; the legend's two stick glyphs carry their axis (up and down for SELECT, left and right for CHANGE). The frozen HUD under it is the Training HUD of 6.18: no stocks, no timer, and the three counters drawn **above the blade like plates**; the mode tag and the host's hint are hidden while this menu is open. Because it is a menu, one legend line sits at the blade's foot above y 800: select, change, confirm, close, in `label` with glyphs at 1.0. The host's practice hint is hidden while the game is paused.
- No pauser known (`match_pauser < 0`): the edge and plate are `paper`.
- Unpause: everything leaves in 100 ms; the game is live on frame 0.
- **HUD and blade.** With three-digit damage, with columns and with four players, a plate can sit on the blade. That is allowed: plates always draw above the blade, and nothing on the blade may be placed in the HUD band (below y 820u). Round 2: inside the HUD band the blade's 14u edge is drawn in `void`, cut on a horizontal at y 820, so no digit ever sits on a saturated stripe. Mockup round 3: the same cut above y 110, where the edge passed behind the timer's first digit (above y 170 in Training, where the counters stand). When any plate comes within 12u of a bottom viewfinder bracket, both bottom brackets rise so their corner sits at y 800.

4:3: the frame is 1440u wide, the console sits at its centre and the timer starts at x 622, so the blade narrows to **400u at the bottom edge** (590u at the top). Its edge then passes left of the timer and left of a two-digit console plate, and the fighters at the centre of the frozen frame stay visible. Content starts at x 60 and everything on the blade scales by 0.8 (PAUSED 120u, rows 68u, names 46u and 56u; glyphs stay at 1.0, round 2, because at 0.85 the capsule captions fell to 8 px). A capsule caption is never under 12u cap height, and the START capsule on the Continue plate is solid `void` with port-colour text. The buttons of a row are right-aligned 40u inside the blade's edge at that row, so their right ends lie on one line parallel to the edge (within 2u at every captured resolution, 1080p, 1440p and 4K; round 3); a name shrinks to fit before it comes within 24u of its buttons.

### 6.12 Results

Frame: `mockups/results.html`. Needs the results block of section 7; vanilla until then.

- Winner blade: a full-height blade in the winner's port gradient covering roughly the left 46% at the base, with a `paper` 18u edge and a `void` shadow beyond it, halftone, and a ghost "1" at 900u, left of the figure and above the name, so it reads as a 1 (mockup round 3: at 1180u under the portrait card it could not). Wipes in from the left over `slow`.
- On it: `mono` meta line at the top ("GAME SET", stage, duration, mode); the winner (live-3d round 1: the game's own results scene already draws the winner in its victory pose; that draw is passed through as a texture and placed on the blade, 700u high, behind the name, with the hard shadow of 6.5; no rim light is added, the pose and the lighting are the game's; fallback, the portrait at 2x in a slanted mask); the series emblem (40u) and "WINNER" in BC 800 44u tracked 0.22em `void`; the character name in `display-xl` 300u `paper` with a (12, 12) shadow, fitted to 780u; a tag row (port in `void` blade, name in `paper` blade) and the stocks left.
- Right column from x 1150: set pips and rating delta when ranked; "RESULTS" in `display` 96u; one row per player in placing order (120u: a 96u place block in that player's port colour, in every row, with the numeral in BC 900 84u `void`; the stock icon at 64u; name in BC 800 44u over a `mono` line; stocks kept and lost at the right); then head-to-head bars for 1v1 (value, `mono` caption, a 10u split bar in the two port colours, value) for KOs, falls, damage dealt, damage taken and self-destructs, so the column runs to y 960 (mockup round 3). With three or four players the rows are 100u and the bars become four columns in the rows (KOs, falls, SD, dealt) under a `mono` header, the best figure of each in `paper`. The rating delta is not shown here; a set's last game goes on to the rank reveal (6.8).
- Teams: the blade is the winning team's colour and names both players; rows group by team.
- No contest: the blade is `ink-700`, the word is "NO CONTEST", there is no numeral. No figure either; the right column is titled "AS IT STOOD" and its place blocks carry a dash.
- Frames (mockup round 3): `results.html`, `#four` (offline, a CPU wins in its port's colour), `#teams` (two figures, both names at 150u, rows under a chip per team), `#nocontest`.
- Sequence: blade 0 ms; winner (or portrait) 120 ms; label 140; name 180; tag 240; right column 200 to 380; bars grow from the centre over 420 ms starting at 380. A or START skips to the end state on the first press and continues on the second; nothing delays the first press being accepted.
- 1-P results (Classic, Adventure, All-Star, Stadium records) keep vanilla in this round.
- 4:3 (mockup round 3; there was no note; frame `results.html#r43`): the blade's edge stands at x 590 at the bottom edge; the figure is 620u; the name fits to 520u (250u for a three-letter name); the column runs from x 850 to the 60u margin with names at 36u and values at 38u.

Signature: the winner blade.

### 6.13 F1 PC Settings

Frame: `mockups/settings.html` (the Customize page, the theme dropdown focused and open). Rewritten in mockup round 2. Three things changed from round 1: the toggle's thumb (a `paper` thumb on a `signal` track measures 1.4:1 and could not be read), a segmented control was added for choices of two or three, and the destructive button is an outline, because `danger` is never a field (3.1).

Tokens only. No signature: nothing is slanted but the title, the rail's plate and the controls' own blades. Settings are read at desk distance, so body text is Barlow at 16u or more and never condensed.

Layout (positions inside the window):

- Window 1480 x 880u at (220, 100): `ink-900` 97%, 0 radius, 1u `ink-500` border, (10, 10) hard shadow. Behind it the screen F1 was pressed on stays, under the pause scrim (`void` 58%).
- Header, 40u in from each side: `mono` breadcrumb at y 28 ("MELEE UNLOCKED", "PC SETTINGS", the page); "PC SETTINGS" in `heading` 40u, slanted, at y 56; at the right the version in `mono`, the F1 key and "CLOSE" in `label`; a 1u `paper` 14% rule at y 112.
- Rail, x 0 to 300 from y 132: one 56u row per page in `title` 26u, `mist`, at x 40 (Video, Audio, Game, Controls, Overlays, Customize, Gecko Codes, Mods). The active page sits on a `signal` blade (x -20 to 286, 48u high, (6, 6) `signal-deep` shadow, so it breaks out of the window's left edge by 20u) with `signal-ink` text.
- Page column, x 340 to 1000 from y 132: a section head of 48u (its name in `title` 28u, an optional `mono` note, a 1u `paper` 22% rule), then rows of 48u separated by 1u `paper` 8% rules. A row is its label in Barlow 500 18u, an optional note after it in Barlow 500 16u `haze`, and its control right-aligned. A row that depends on the row above is indented 24u behind a 1u `ink-500` elbow.
- Side column, x 1040 to 1440: further sections from y 132; under them **the focused control's help**: its name in `mono`, `signal`; a title in `title` 28u; Barlow 500 16 / 24u in `mist`; and, when it applies, one `frost` line with a diamond ("Display only. Safe online, hidden in Clean Replays.").
- Buttons, right-aligned at x 1440, y 764 to 804, 14u apart: destructive, secondary, primary, in that order, the primary outermost.
- Footer, 56u, over a 1u `paper` 14% rule: the prompts in `label` 14u with their glyphs and keys (Tab, Esc, START: back to the game; L R: page; A: change; B: back); at the right an `ok` diamond and "SAVED" in `mono`.

Controls:

- **Toggle**: a 44 x 22u blade track with an 18 x 16u blade thumb. Off: `ink-700` track with a 1u `ink-500` border, `mist` thumb at the left. On: `signal` track, **`signal-ink` thumb** at the right. The state is also a word, "ON" or "OFF" in `label` 14u left of the track, so it passes the grayscale test.
- **Segmented** (for a choice of two or three): the blade tab of 6.5 at 34u, `title` 20u. The chosen segment is `paper` with `void` text; the others `ink-800` with a 1u `ink-500` border and `haze` text; a choice that cannot be made now is at 35%.
- **Slider**: a 240 x 8u `ink-700` blade track with a `paper` fill and a 4u `signal` marker 6u taller on each side; the value at the right in BC 700 24u, tabular cells.
- **Dropdown** (for four choices or more): a 220 x 36u plate, `ink-800`, 1u `ink-500` border, Barlow 500 16u, a caret. Open: the caret turns and a list hangs 4u under it (a plate, `ink-800` 98%, 1u border, (6, 6) shadow, rows of 36u); the row under the cursor is `ink-700` with a 4u `signal` left bar; the current choice carries `mono` "NOW".
- **Buttons**: blades of 40u in `title` 22u. Primary `paper` with `void` text and a (6, 6) shadow; secondary a 2u `mist` outline; destructive a 2u `danger` outline with `danger` text, and its label always names what is lost ("RESET ALL SETTINGS").
- **Focus**: the focused row turns `ink-700` inside a 2u `signal` ring drawn 2u outside the row. One ring on screen at a time; an open dropdown belongs to its row's ring. Disabled: 35%.

Motion: the scrim fades in over `fast`; the window is there on frame 0 and does not travel. A page change, a value and a focus change are on frame 0; a toggle's thumb and a slider's fill follow with `swift` over `fast`.

Content: the Redesigned UI section (Customize) holds Enable Redesigned UI and under it Match HUD, timer and banners; Pause menu; Title and main menus; Character and stage select (note: "Vanilla in Friends rooms", decision 14); then HUD layout (Centre console / Classic columns / Gutter when available), Motion (Full / Reduced / Off), Damage delta chip, Live 3D fighters, Colour-blind port palette, Damage size, Stock icon size. The 320x240 preview thumbnail in `menu_previews/assets/redesigned.png` is regenerated from the new theme.

4:3 (frame `settings.html#r43`): the window is 1320u wide at x 60; the rail is 240u; the page column runs from x 280 to 840 and the side column from x 880 to 1280, still side by side (mockup round 3: drawn, they fit; the round-2 note stacked them).

### 6.14 Toasts and notifications

Frames: `mockups/toasts.html` (the stack over the real main menu), `#select` (docked over the real character select), `#settings`, `#match`, `#training`, `#sheet` (every owner, both forms, the anatomy, the fourth toast), and the 4:3 frames `#r43` and `#match r43`. Tightened in mockup round 2. A tool: tokens only, no signature.

- Stack at the top right of menu-class screens, 520u wide, 64u from the right edge, in the band y 72 to 284 (mockup round 3: under the status line and above the peek's text, which starts at y 236 at its left and is clear of x 1336 until y 330). Newest on top and full; **the two before it collapse to the line** (36u: the edge, the diamond or chip, the title at 20u, an optional `mono` tail, the life bar), 8u apart. When a fourth arrives, the oldest that is not an error leaves on that frame.
- **Select screens and tool windows** (mockup round 3): no stack. One line, docked at the top edge (x 700 to 1220, y 2 to 38), above the header's hit zones; a prompt on it is a chord with START so it cannot collide with the screen's own buttons.
- A toast is a plate, `ink-800` 96%, with the 1u inner top line, a 6u left edge in the owner's colour and an (8, 8) hard shadow. Padding 15u top, 18u right, 19u bottom, 26u left. It is 88u high with one line of text and 110u with two.
  - Owner: a player's port colour (a friend takes the colour they hold in the room), or `signal` for the system, or `ok`, `warn`, `danger`.
  - Head: a 24u chip (a port chip, or a `signal` chip naming the tool) or a 10u diamond in the owner's colour, then 10u, then the title in `title` 26u. A semantic colour always comes with its diamond and its words.
  - Text: one or two lines of `body-s` in `mist`, 6u under the head. A file name or a code inside it is `mono`, as typed.
  - Prompt (optional): at the right, centred on the toast's height, a glyph and `label` 14u.
  - Life bar: 3u along the bottom from the edge to the right side, the owner's colour on `ink-600`, draining linearly.
- In: slides 60u from the right, `base`, `snap`. Out: 40u right and fade, 110 ms. Default life 5 s. **An error stays** until dismissed or resolved: it has no life bar, prints `mono` "ERROR" in `danger` beside its title, and carries the B glyph and "DISMISS".
- Toasts never take focus: the selection plate of the screen beneath keeps its row. They never cover the HUD plates or the timer.
- **In a match**: one toast at a time, the line, 360u wide, centred under the timer in slot 2 (top at y 128; 6.10, the strip under the timer). Over the game it takes a **3u `void` outline in place of the hard shadow** (principle 4).
- A chat line (6.6) is the toast cut to 36u: `ink-900` 96%, the 6u edge in the sender's port colour, a 22u port chip, `body-s`, the age in `mono` at the right.
- Existing host toasts (friends, invites, practice, replay) adopt this component.
- 4:3 (mockup round 3; there was no note): the peek panel starts at x 820, so menu-class screens have no room for the stack; every screen uses the docked line, at x 460 to 980. In a match and in Training the line is where it is at 16:9, centred.

### 6.15 Other host overlays

`net_overlay`, `replay_bar`, `replay_hud`, `training_overlay`, `practice_menu`, `signin_overlay`, `arena_panel`, `phob_menu`, `lab_view`, `coming_soon_overlay`. When Redesigned UI is on they take the 6.13 control set and these tokens: `mono` for readouts, tabular cells for every number, port chips for players, blades for buttons. Net stats in a match are one `mono` line under the timer ("28 MS · 2F · RB 1"), outlined, turning `warn` or `danger` by threshold with the word changing too ("UNSTABLE"). No layout redesign in this round. Mockup round 3: each now has a layout and a frame: sign-in 6.25, the arena room 6.27, the controller test 6.30, the replay bar and HUD 6.31, the Practice menu and warm-up 6.32, the Network panel and the controller overlay 6.33, coming soon and the other prompts 6.34. `lab_view` is a way of drawing the game, not chrome, and has no frame.

### 6.16 Surfaces the current code does not cover

All of these fall back to vanilla, whole screen, until listed in a phase: rules and item switch, tournament mode, event match select, trophy gallery, lottery and collection, sound test, VS records, snapshots, archives, language, erase data, memory-card prompts, "challenger approaching" and unlock notices, Classic / Adventure / All-Star interstitials, Target Test, Home-Run Contest and Multi-Man HUD extras, coin and bonus mode scoring, and the debug menu. A mode's HUD extras listed here may stay vanilla over the redesigned plates without triggering the mixed-chrome cap, as long as they show nothing the redesigned HUD also shows. Of these, the rules screens come first. Mockup round 2 took two surfaces off this list and designed them: name entry and connect-code entry (6.17, on the path to every online session) and the Training mode live panel (6.18, built with the host's `training_overlay` hint in P3); each stays vanilla, whole, until it is built. Mockup round 3 designed the menu screens of this list (6.19 to 6.24); 6.26 says what stays vanilla for good, what is designed and waiting to be built, and what is still undesigned.

### 6.17 Name entry and connect code (mockup round 2)

Frames: `mockups/name-entry.html` (name entry), `#code` (connect-code entry for Direct play). One screen does both jobs. It is a menu-class system screen (64u margins, grid at 55%, registration marks), so its focus is `signal`. It needs the block of section 7 and stays vanilla until that exists.

Layout:

- Breadcrumb at (64, 44). Eyebrow at (64, 172): the 56u `signal` rule, then in `label-l` what is being written in `paper` and for what in `haze` ("NEW NAME for the P1 door"; "CONNECT CODE of the player to meet").
- **The field** at (64, 220): one blade per character, sheared as a group. Name entry: as many cells as the game's tag holds (four), 150 x 190u, 12u apart, `ink-800` 92% with a 1u `ink-500` border, the glyph in BC 800 170u `paper`, the cell's index in `mono` at its top left. The next cell to fill is `ink-700` with a 2u `signal` inner border and an (8, 8) shadow, and holds a 10u `signal` bar 26u above its bottom edge that blinks at 1 Hz in two steps (steady in Reduced and Off).
- Count: a dimension line under the field at y 430, as wide as the field, in `blueprint` with its figure in `paper` ("3 / 4 CHARACTERS"). It is the field's one blueprint annotation and it carries every message about the field (mockup round 3).
- **Preview** at (64, 492), under a 1u `paper` 22% rule: `mono` "IN A MATCH IT READS", then the HUD tag of 6.10 and the over-fighter chip, drawn by the same code that draws them in a match and updated on frame 0, each with a `label` caption. The player sees the tag, not a description of it.
- **Saved names** at (64, 650): a `mono` header with the count; the names as 44u blades in `title` 28u, 10u apart; a hatched "+ NEW" blade; "L R Pick a saved name". Picking one fills the field on frame 0.
- **The keys** at (766, 220): ten to a row, blades of 100 x 104u, 10u apart, the glyph in BC 700 48u `mist`. The set of keys and their order are the game's own table (the grid in the frame is illustrative), and where the game hit-tests a key we draw that key (principle 5). The key under the cursor is the signal plate at key size: a `signal` blade lifted 6u with an (8, 8) `signal-deep` shadow, its glyph in BC 800 60u `signal-ink`. The cursor moves a key at a time and the key takes this style on frame 0.
- **Actions** at (766, 750), 80u high, 10u apart, `title` 28u: SPACE (430u), DELETE with the B glyph (210u), RANDOM with the X glyph (210u), DONE with the START capsule (210u). DONE is the primary: `paper` with `void` text and a (6, 6) shadow once the field holds something valid, and at 35% until then.
- Footer: A Enter, B Delete, X Random, START Done; its right slot says what a keyboard does (A to Z and 0 to 9 type, Backspace deletes, Enter is Done). Mockup round 3: this was a sentence floating under the keys.

**The PC keyboard types straight into the field**: letters and digits enter, Backspace deletes, Enter is DONE, Esc goes back. The cursor on the keys keeps its place.

Connect code (`#code`): eight cells of 72 x 132u, 8u apart, glyph 100u, no index. A code is letters, then "#", then up to three digits; the "#" is a 44u cell without a blade, written by the screen when a digit is typed after the letters. **Only the keys the next cell accepts stay lit**; the others are at 28% and the cursor skips them. SPACE and RANDOM are at 35%. The count line says what may come next ("NOVA#40 · ONE MORE DIGIT, OR START NOW"). The preview is not drawn; "RECENT OPPONENTS" takes the place of the saved names, each code in `mono-l` on a 44u blade. Mockup round 3: in a code the symbol row is not drawn; the four rows left are 124u high and the recent opponents are rows of 88u (tag in BC 800 44u, code, rank blade, when), so neither side leaves the lower third empty.

States: empty (the first cell is next, DONE at 35%); typing; full (no next cell, the cursor moves to DONE); a saved name or a recent opponent picked; a name that is already saved (the count line says so, DONE stays lit and selects it); a code that finds nobody (the field's border turns `danger` and the count line reads "NO PLAYER WITH THIS CODE", the word printed); searching for the player after DONE (the console of 6.6 takes over on the next screen).

Motion: the keys enter by row (stagger of 4.3). Frames (mockup round 3): `name-entry.html`, `#empty`, `#full` (the cursor on DONE, which becomes the signal plate), `#dup` (the saved name's blade turns `paper`), `#code`, `#code error`. A typed glyph is in its cell on frame 0 and the cell flashes `paper` for `micro`. A deleted glyph is gone on frame 0. Nothing else moves.

4:3 (frames `name-entry.html#r43`, `#code r43`): the left column is 430u wide; four cells of 100 x 150u with a 126u glyph (code cells 50 x 100u, glyph 76u); keys 76 x 84u with 8u gaps from x 540 (mockup round 3: the round-2 sizes did not fit 1320u); the preview keeps the HUD tag only; five saved names.

### 6.18 Training live panel (mockup round 2)

Frames: `mockups/training.html`, `#bright`, and (mockup round 3) `#custom` (two settings changed, two CPUs in columns, a combo that has just ended, a lens held at the y 170 keep-out). The game's "TRAINING MODE" mark and its Speed, Enemy, Damage, Consecutive Hits and Total Damage boxes, redrawn. It needs the block of section 7 and stays vanilla, whole, until that exists. The words are the game's own in our caps (`training-wording.md`).

**No boxes in the playfield.** The five boxes become HUD marks built like the plates of 6.10: outlined digits over a tag. Training has no timer, so the three counters take the timer's place at the top centre and the right side of the playfield, where the game puts its boxes, is given back to the fight.

- **Mode tag** at (110, 40): a 34u blade inside one 3u `void` outline. First a `signal` segment, "TRAINING" in BC 800 24u `signal-ink`. Mockup round 3: **with every setting at the game's default the tag is that one word**. A setting is printed only while it differs from the default, as a `paper` segment with `void` text (the name in `label` 14u, the value in BC 700 24u: "SPEED 1/2", "CPU WALK"), so a slowed game or a moving CPU is seen without reading and the top of the frame is not chrome from margin to margin.
- **Counters**, three marks centred on x 700, 960 and 1220, sheared with `S`:
  - Centre, CONSECUTIVE HITS: BC 800 96u, top at y 26, 6u `void` outline and (6, 6) shadow (the `damage` construction).
  - Sides, DAMAGE (the last hit) at the left and TOTAL DAMAGE at the right: BC 700 68u, top at y 54, 3.5u outline (the timer's construction), each with a percent sign at 0.58 of its size, because damage is written with its sign everywhere in this UI (the ruling of 6.11, round 3).
  - Under each, 6u below: a tag 26u high, `ink-900` 94%, 3u `void` outline, a 3u `paper` bottom edge, the counter's name in BC 700 18u, tracking 0.08em.
  - Digits are in tabular cells, show the true value on the frame it changes and never tween. `paper` fill: these are counts, not a fighter's damage, so the damage ramp is not used.
- Hit feedback: on the frame a hit lands, all three show their new values, and the CONSECUTIVE HITS digits scale from 1.16 to 1 over 140 ms (`snap`), the punch of 6.10 without the shake. When the combo ends the count is 0 on that frame.
- **The host's practice hint** at the top right, ending at x 1810, y 40: one 34u tag (`ink-900` 94%, 3u `void` outline) with the chord's glyphs and one word, "PRACTICE", in `label` 14u, `mist` (mockup round 3). Hidden while the game is paused (6.11) and in Clean Replays.
- The plates are 6.10 with an empty stock row. The CPU's plate keeps its port's colour and reads "CPU".
- Layer order: the counters and the two tags sit with the timer (6.10). The lens keep-out at the top uses y 170 and a 420u half-window in Training, so a lens never covers a counter.
- Legibility is the outline's job, as in 6.10: the frame `#bright` is the test.

4:3: the counters are centred on x 520, 720 and 920; the hint tag keeps its glyphs and drops its words.

### 6.19 Submenus and long lists (mockup round 3)

Frames: `mockups/menu-tree.html` (1-P Mode), `#vs` (VS. Mode), `#special` (Special Melee). The skeleton of 6.3 one level down; nothing in 6.3 changes. The shared classes are in `_menus.css`.

- Breadcrumb: the whole path from the root. Eyebrow: this menu's name. Ghost: **the selected row's index numeral** ("02"), same size and place as the root's ghost word. A name long enough to run behind the list is never used as a ghost.
- **Leaf row** (a row that opens a screen, not a menu): the peek's two columns of rows are replaced by a summary of that screen: three facts (`mono` over `heading` 34u) and, where the screen has a count, a tick strip of that count across 760u. Event Match shows cleared, next open and last played over 51 ticks. Custom Rules shows the six rule values as name and value pairs in the two-column grid.
- **Notice** (`menu_notice`): the `warn`-edged plate of 6.3, 620u wide, 18u under the description: diamond, a `mono` word in `warn`, then the sentence in `body-s`. With a notice the two-column grid keeps one row.
- **Row densities.** Up to six rows 112u (72u and 92u type); seven 100u (64 and 82); eight 84u (54 and 68); **nine to eleven 68u (44 and 54)**, list still from y 240, so eleven rows end at y 988. **Twelve rows or more: the list becomes a window** of eight 84u rows with a 4u scroll rail at x 40 (`ink-600` track, `paper` thumb); the plate stays in the window and the rows move under it on frame 0 (6.22 draws it).
- Preview: each destination has its own miniature (a list and a hero block for Event Match, value rows and the slip for Custom Rules, two fighters on a platform for a Special Melee mode).
- Motion: 6.3. The selected row and its plate text are at full opacity on frame 0; only the plate wipes.
- 4:3: as 6.3. At 68u the names fit 556u by shrinking.
- Round 3, part 2: frames `#r43` and `#special r43`; strip `motion-b.html` (`#menu`). **While the plate wipes in, the selected index and name are `paper` outside the plate and `signal-ink` inside it** (the two clipped draws of 4.7), so the selection is readable on frame 0 before the plate has arrived. 4:3 as drawn: list and plate 840u wide (the plate ends at x 760), the selected name at 80u on the 112u density, the tail ending 150u inside the list, ghost numeral 420u at the right margin.

### 6.20 Rules, item switch, random stage switch (mockup round 3)

Frames: `mockups/rules.html` (Custom Rules), `#additional`, `#items`, `#stages`. Menu-class system screens: 64u margins, grid, registration marks, focus is `signal`. They stay vanilla, whole, until built; 6.16 puts them first.

**Rules and Additional Rules.** The list of 6.3 with a value on every row.

- Rows from y 240, 100u (112u for six or fewer). An idle row shows its value right-aligned to x 770 in `title` 34u, `paper` 82%; a row that opens a screen shows a summary in `haze` ("OFF", "6 RULES", "6 OF 29"). The selected row carries the arrows and the inverted blade of 6.3.
- Peek at (980, 236): position, title, one line of description, the rule, then **the value rail**, 760u wide: every value the row can take with the current one marked. A number is a ruler (8u `ink-700` blade track, `paper` fill, 4u `signal` marker, a tick per step, `mono` labels at the ends and at the value). A choice of up to six is a row of 44u blade segments, the chosen one `paper` with `void` text. Under it one `body-s` line: the ranked value in `mono`, then what the stick does.
- **The ruleset slip** at (980, 556), 876 x 384u: a plate (`ink-800` 92%, inner top line, (10, 10) shadow). `mono` "RULESET" and "THE NEXT VS. MATCH, AS IT WILL BE PLAYED"; at the right an `ok` diamond and "MATCHES THE RANKED RULESET", or "CUSTOM" in `haze`. Then the match in `display-xl` 132u ("4 STOCK"), a 6u `ink-500` bar, the mode in `heading` 44u. Then two rows of four facts. The fact the selected row changes has a 3u `signal` top line and a `signal` caption. The slip says in the footer's own words what the rows add up to; every value in it changes on frame 0.
- X sets the ranked ruleset.

**Item Switch and Random Stage Switch.** One grid, two contents.

- A strip at (64, 240): the label in `label-l`, then 48u blade segments (how often items appear; or which pool Random draws from), L R changes it.
- Grid at (70, 330): four columns of 284 x 64u blades, 10u apart; 31 items, or 29 stages. On: `ink-800` 92%, a 4u `paper` left edge, the name in `title` 24u `paper`, `mono` "ON". Off: `ink-900` 70% under the hatch, a 1u `ink-600` border, the name in `haze` 70%, `mono` "OFF". The word and the hatch carry the state in grayscale. Under the cursor: the signal plate at tile size, lifted 6u, (8, 8) `signal-deep` shadow, name in BC 800 28u `signal-ink`. A name over fifteen glyphs is set at 20u (23u under the cursor).
- Panel at (1290, 240), 566 x 672u: the item or the stage picture (230u high; stand-ins in the frame), position in `signal`, name in `heading` 48u, the toggle of 6.13 with its word, one sentence, two facts at the bottom (how many are on; the strip's value). A legal stage carries an `ok` diamond and "LEGAL · STARTER".
- A toggles, X is all on / all off (items) or legal stages only (stages).

Motion: values and tiles change on frame 0; the ruler's fill follows with `swift` over `fast`; tiles enter by row (4.3). 4:3: the slip is 556u wide under a 556u peek and its facts are two rows of two; the grid has three columns of 284u and the panel is 420u.
- Round 3, part 2: frame `#r43`; strip `motion-b.html#grid` (the tiles enter by row, the cursor tile and the strip are there on frame 0). 4:3 as drawn, replacing the note above: the slip is 556u wide at x 820; it keeps four facts to a row at 24u with 11u captions, and drops the mode block and the middle of its top line.

### 6.21 Tournament Melee (mockup round 3)

Frames: `mockups/tournament.html` (setup), `#bracket`. One idea: **the bracket is the blueprint.** Structure is `blueprint` line, a result is `paper`, the match to play stands on the signal plate.

- **Setup.** The value list of 6.20 (Type, Entrants, Humans, CPU Level, Stage; 100u rows) with a `body` sentence at (64, 772) saying what the values make. At (980, 240) a `mono` caption ("FIG. 01", "THE BRACKET", a rule, entrants, rounds and matches) and under it the bracket itself, 876 x 664u, redrawn on frame 0 with every value: one 26u blade per entrant in 1.5u `blueprint`, elbow lines to the next round, round names in `mono`, the champion's slot outlined in `paper`. A human's slot is filled in the port colour with the port printed; humans are seeded apart. START draws it.
- **Bracket.** Title at (64, 138): the round in `display-l` 92u, then `mono` match n of m and the format. One column per round, 420u wide, 90u apart, from x 64; a `mono` column head with a rule and the count played. A match is a plate of two 56u rows: port chip (CPU chip for a CPU), name in `title` 30u, character or level in `mono`, the stocks left in BC 800 34u. The winner's row has a 6u `paper` left edge; the loser's is at 40%. A side not yet known is a hatched row naming where it comes from. Lines between matches are 2u: `paper` once played, `blueprint` before.
- **The next match** stands on a `signal` blade 30u larger than the card, (10, 10) `signal-deep` shadow, with a "NEXT MATCH" chip and the A prompt above it. It is the one signal object on the screen.
- Champion: a hatched slot 262u wide at the right with an outlined "1" (2u `blueprint` 34%) until the final is played; then the winner's port field, name at 120u.
- Winner Out and Loser Out have no bracket: they use the line of 6.27 (on stage, the line), full width.
- Motion: cards enter by column (4.3); a result is in its row on frame 0 and its line turns `paper` with `swift` over `fast`; the plate travels to the next match with `spring-ui`.
- 4:3: columns 320u, 60u apart; names shrink; the champion's slot is 180u. Sixteen or more entrants: the bracket scrolls by round, two rounds on screen.
- Round 3, part 2: frame `#winnerout`. Winner Out and Loser Out as drawn: the title and the rule of the format; the next match as one 820 x 236u card on the signal plate at (64, 300), names at 72u; one sentence under it; at (980, 240) **the line**, 84u rows (place in `mono`, chip, name at 54u, matches played), and under it those already out, at 40%.

### 6.22 Event match select (mockup round 3)

Frames: `mockups/event-select.html`, `#locked`.

- **List**: the window of 6.19, eight rows of 84u from y 240, rail at x 40. A row is its number in `mono`, its name, and at the right its state in `mono-l`: an `ok` diamond and the best time or score; a hollow diamond and "NOT CLEARED"; or the row at 28% with an outlined "LOCKED" blade. Under the plate the state is `signal-ink`.
- **Hero** at (980, 236): `mono` "EVENT 12 / 51" in `signal`; the name in `display-xl` 112u with a (10, 10) shadow, fitted to 876u; one or two lines of `body`; the rule; four facts (you, against, stage, rules; a fixed fighter carries its series emblem); then `mono` "TO WIN" in `signal` and the condition in `body`, `paper`.
- **Record** plate at (980, 690), 876 x 132u: "YOUR BEST" and the tries in `mono`, the time in BC 800 84u in tabular cells, an `ok` blade "CLEARED" with its diamond, and what would beat it. A locked event: the plate is hatched and says what opens it.
- **The ruler** at (980, 868): all 51 events as 51 ticks across 876u. Cleared `paper`, open `haze` 55%, locked `ink-600`, this one `signal`, 30u high with its number above. Under it the count and a four-word key. It is the one place the whole set is seen at once.
- L R moves ten at a time. A plays; on a locked event the prompt is at 35%.
- Motion: 6.3 for the list; the hero's text swaps on frame 0 and its name slides 28u over `base`; the ruler's `signal` tick moves on frame 0.
- 4:3: hero at x 820, 556u; the facts are two rows of two; ticks 6u apart.
- Snapshots and Archives use this screen: the list at the left, the picture where the hero's name stands.
- Round 3, part 2: frames `#archives` and `#r43`. Archives (and Snapshots) as drawn: no ruler and no rail; the hero is the picture, 640 x 360u at (980, 268) with the (10, 10) shadow and the A prompt on an `ink-900` chip at its top left, then the name at 84u and three facts. 4:3: the name at 76u, facts two by two, the record plate 556 x 112u at (820, 720) without its right block, the ruler without its key.

### 6.23 Trophies (mockup round 3)

Frames: `mockups/trophies.html` (Gallery), `#lottery`, `#collection`. Three pages under one blade tab at (64, 138), L R switches.

- **Gallery.** One idea: **the trophy stands on the stage mark.** The ring the menus' preview stands on (3.6) is the turntable, on the perspective floor. The game draws the trophy itself, live, with the pipeline of the door fighters (`live-3d.md`); it is 560u high, centred on x 1442 with its foot at y 934, on a plinth of `ink-700` with a 2u `blueprint` rim, with the hard shadow of 6.5. A 1u `blueprint` dimension line stands 55u to its right with the figure number, the name and the turn in `mono`; under them C turns it, X and Y zoom. Left column at (64, 240), 860u: position in `signal`; the name in `display-xl` 150u with a (12, 12) shadow; the series emblem and the kind in `mono`; the trophy's own text in `body`, 560u wide (it scrolls with the stick past nine lines); a rule; three facts. **The shelf** at (70, 812): nine 102 x 96u blades, the neighbours by number, each with the trophy's small picture and its number; one not owned is hatched with a "?"; the current one is the signal plate.
- **Lottery.** Left: `mono` "YOUR COINS" over the count in BC 800 220u; under it one row with a value, "COINS IN", on the signal plate at y 520; a `body` line saying what is left after the draw. Right at (980, 236): `mono` "CHANCE OF A NEW TROPHY", the chance in BC 800 300u with its sign at half size, a 10u track with the `signal` marker and its two ends in `mono`, three facts. At the bottom the last nine draws as shelf tiles, a `paper` "NEW" chip on the new ones. The chance changes on frame 0 with the coins; it never counts up.
- **Collection.** Every trophy as a 60 x 46u blade, 22 to a row, in the order collected: owned in `ink-800` with a mark, the rest hatched. The cursor is the signal plate at tile size. A plate at (1560, 240), 296 x 718u: which one, its name, the totals by kind, A opens it in the Gallery. No floor on this page.
- Motion: the shelf's plate travels with `spring-ui`; the trophy changes on frame 0 (the last one is held until the next is loaded, 5); the ring turns as in 3.6.
- 4:3: the trophy is centred on x 1080 at 480u; the text column is 520u; the shelf shows seven; the collection has 16 to a row.

### 6.24 Data and Options (mockup round 3)

Frames: `mockups/data.html` (VS. Records), `#sound` (Sound Test), `#options` (the Options menu), `#erase` (the confirm).

- **VS. Records.** A blade tab at (64, 138): Fighters, Names, Head to head. Left at (64, 240), 540u: position and sort in `signal`, the selected fighter in `display-xl` 132u, emblem and totals in `mono`, the win rate in BC 800 150u, four facts. Right: a plate at (660, 240), 1196 x 700u, holding the table: a 52u head in `mono` (the sorted column in `paper` with its arrow), rows of 46u (rank in `mono`, stock icon at 0.8, name in `title` 26u, numbers in BC 700 26u in tabular cells, right-aligned), a 4u scroll rail inside its right edge. **The selected row is the signal plate crossing the table**: a `signal` blade 16u wider than the plate on each side, (8, 8) `signal-deep` shadow, `signal-ink` text. X sorts by the next column. No ghost type on this screen (3.6).
- **Sound Test.** The tab is Music, Effects, Voices. The windowed list of 6.19 with each track's length in `mono-l`; the playing row has a five-bar mark and "PLAYING" on the plate. Right: `mono` "NOW PLAYING" and the position; the name in `display-xl` 112u; time and length in BC 700 54u, tabular; a 10u track with the `signal` marker; a plate (980, 560), 876 x 196u, with two level rows of 44 blade cells (`paper` lit, one `signal` cell at the peak) and their values; three facts. The level cells are a value: they show the true level each frame and are not smoothed.
- **Options.** The menu of 6.3 with the floor. A row with one value carries it as in 6.20; Rumble shows four port chips, outlined when off. A row with more than one control puts them in the peek under the rule, as name and control pairs: the segments of 6.20, and a two-ended balance (8u track, a 1u `haze` centre mark, `paper` from the centre to the 4u `signal` marker, the two ends named in `label`). A destructive row carries an outlined `danger` blade saying it asks first.
- **The confirm** (also every memory-card prompt): the screen stays under the pause scrim; a plate 920 x 404u, centred, `ink-800` 97% with a 6u `danger` left edge and a (10, 10) shadow. A `danger` diamond and `mono` line naming the act; the question in BC 800 84u; two lines of `body` naming exactly what is lost and what is kept; two 56u blade buttons. **The safe one is focused when it opens and is the signal plate**; the destructive one is a 2u `danger` outline and must be held: a 300u track under the buttons fills linearly over 2 s and nothing happens before it is full. B is always the safe answer.
- Motion: the table's plate travels with `spring-ui`; a sort is on frame 0; the confirm's scrim fades over `fast` and the plate is there on frame 0.
- 4:3: the table drops the two damage columns; the left block is 420u; the confirm is 820u wide.
- Round 3, part 2: frame `#r43` (VS. Records: the left block 420u, the table 860u at x 520 with four number columns).

### 6.25 Online menu: signed out, sign-in, a failed search, connection lost (mockup round 3)

Frames: `mockups/online-states.html` (signed out), `#signin`, `#error`, `#lost`. The list, the card and the console keep the rectangles of 6.4.

- **Signed out.** The status line reads "SIGNED OUT" behind a hollow diamond. Rows that need the account are at 28%; the selected one keeps the plate and its tail is the prompt "SIGN IN (A)", so the action sits on the row the player wanted. The card's place is taken by one plate of the same size: a `mono` line; a hatched 150u avatar slot (3.6: empty); "SIGN IN TO PLAY ONLINE" in BC 800 96u on two lines; a rule; two lines of `body`; an 84u `ink-900` strip at the bottom with A Sign in, R Slippi page and how long it takes. The console is 150u with an `ink-500` edge: "NOT SEARCHING", "SIGNED OUT" in `haze`, and the steps with "SIGN IN" first, in `signal`.
- **Sign-in panel** (`signin_overlay`): a window of 6.13, 1100 x 640u at (410, 220), over the pause scrim. Header: breadcrumb and title; at the right `mono` how long the code lasts over a 240u bar that drains linearly. Left column, three numbered steps in `mono` with a `signal` numeral: the address in JetBrains Mono 30u; the code as 72 x 104u cells (the cells of 6.17) with a dash between its halves; a scan bar and "Waiting for the code". Right: the QR on a `paper` field, 280u, with one line under it. Buttons: Back, and "Sign in on this PC" as the primary, focused. The game gets no input while it is open; the footer says so.
- **A failed search.** The console grows to 216u as it does for a found opponent, with a `danger` edge: diamond and "SEARCH FAILED" in `danger`, the time it ran, A Search again and B Close; a state word in BC 800 54u; **the status text in full** in `body-s` (two lines fit; a third grows the console by 22u); the bar empty; the steps with the failed one in `danger` and the words "FAILED HERE".
- **Connection lost.** The status line reads "OFFLINE" in `danger` with its diamond. Rows that need the service are at 28% and the plate's tail says "CLOSED"; Direct stays. The card keeps its place; the code line says the service is not answering and the ping reads a dash. The console: "NO SERVICE" and since when; "CONNECTION LOST" with the seconds to the next try in `warn`; the sentence; a `warn` scan bar; "RECONNECTING · TRY n" as the current step. A tries now. No toast is raised on a screen whose console already says it.
- Motion: as 6.4. The console's edge and words change on frame 0; it grows with `spring-heavy`.
- 4:3: as 6.4 (round 3, designer A). The sign-in panel is 1000u wide and the QR 240u.
- Round 3, part 2: frame `#r43`, signed out. 4:3 for these states: the list and its plate are 720u wide; the plate (or the card) and the console are at x 800 in 580u; the big line is 64u and the avatar slot 110u; the strip keeps its two prompts.

### 6.26 Scope: what stays vanilla, and the launcher (mockup round 3)

- **Vanilla for good:** the debug menu and the 1-P results and records screens of Classic, Adventure, All-Star and Stadium (6.12).
- **Designed in round 3, vanilla until built:** rules, item switch and random stage switch (6.20), Tournament Melee (6.21), event match select with Snapshots and Archives on its skeleton (6.22), trophies (6.23), VS. records, sound test, the Options leaves, erase data and the memory-card prompts (6.24).
- **Waiting, not designed:** "challenger approaching" and unlock notices, the Classic, Adventure and All-Star interstitials, Target Test, Home-Run Contest and Multi-Man extras. They take the READY band's geometry (6.9) when their turn comes.
- **The launcher window** (`port/app/launcher*`: play, lobby, mods, replays, theme picker, crash report) is a separate program with its own themes. It is outside this direction. Its prompts that appear over the game are 6.34. Question 31.
- **Quick chat** is drawn by designer A in 6.6 (`online-character-select.html#chat`).
- Round 3, part 2: the notices and interstitials listed above as waiting are designed in 6.35; Snapshots and Archives are drawn (`event-select.html#archives`).

### 6.27 Arena room (mockup round 3)

Frames: `mockups/arena.html` (in the bars), `#wide` (one sheet). `arena_panel`. Inside a room both players see the game's own select (decision 14), so the room is drawn **outside the picture**: principle 8 is about chrome inside one picture, and the bars are not the picture. Question 30.

- **In the bars** (a 4:3 picture in a 16:9 window: two bars of 240u). `ink-900`, a 1u `ink-500` line against the picture, 20u padding. Left bar, top to bottom: `mono` "ARENA ROOM", the room's code in JetBrains Mono 22u, an `ok` diamond and how many are in. **On stage**: a `label` head with the game number, then one 48u row per player: port chip, name in `title` 26u, games won in BC 800 34u. **The line**: 42u rows, place in `mono`, name in `title` 24u `mist`, a `mono` note at the right ("WARMING UP"); **your row is a `paper` plate with `void` text and "YOU"**. **In the stands**: names in `haze`. At the bottom the room's rules in `mono`. Right bar: "YOUR PLACE" and the place in BC 800 56u ("NEXT UP") with one `mono` line; the primary button "WARM UP" with the R glyph; a `label` head "ROOM" and one 44u row per command, glyph first (X Give up my spot or Get in line, Y Rules, Z Add a friend, A Ask to play, R Doubles, B Close), a command that cannot be used now at 35%; at the bottom "LEAVE THE ROOM" as the outlined `danger` button and `mono` "A TWICE TO LEAVE".
- **One sheet** (the picture fills the window): a 340u sheet on the right edge, `ink-900` behind a 3u `void` line, with the same parts in one column; the stands show only their count. It folds to a 44u tab showing your place when the hand is away, as the setting asks.
- No signal plate: the hand is the game's own. Port colours belong to the two on stage.
- Motion: the bars' content slides in 28u from its edge over `base`; a change in the line is on frame 0 and the rows below move with `swift` over `fast`.
- Narrower bars (16:10): under 200u the bars are not used and the sheet is.
- Round 3, part 2: frame `#turn`. The leader on stage has a 4u `paper` left edge and the scores are 44u; a `mono` line under them says what the set needs. **Your turn**: the place is replaced by a `signal` blade, "YOUR TURN" in BC 800 40u with who and which port in `mono`, (6, 6) `signal-deep` shadow, and under it an 8u bar draining to the seconds in BC 700 34u. It is the only signal object the room ever shows.

### 6.28 Online match, interrupted (mockup round 3)

Frames: `mockups/disconnect.html` (the opponent left), `#waiting`, `#desync`. The READY band's geometry (6.9: 200u at y 440, `ink-900` 92%, 2u `paper` edges, port-colour caps), with one idea: **the cap of the side that is gone turns to hatch** in its own colour (3.6: hatch means limited, empty). It cannot be read as SUDDEN DEATH, whose band is `danger`.

- **Disconnected.** Left at x 196: "DISCONNECTED" in `display-xl` 150u with the (12, 12) shadow. Right block, 520u wide, ending at x 1724: the port chip and who left in `mono`; "NO RESULT" and what happens to the rating; a 8u bar draining linearly, "CHARACTER SELECT IN" with the seconds in BC 700 24u, and A Now. The net line (6.15, slot 1) reads "DISCONNECTED" in `danger`.
- **Waiting.** The game is holding for the opponent. The band is 112u at y 484 so the fight stays in view: "WAITING FOR NOVA" in BC 800 84u; who and for how long in `mono`; a `warn` scan bar and when the match ends. The net line reads "NO SIGNAL" and the seconds.
- **Out of sync.** Both caps hatched. "OUT OF SYNC"; a `danger` diamond and "THE TWO GAMES NO LONGER AGREE"; "MATCH ENDED · NO RESULT · REPLAY KEPT"; the same count to the select.
- The HUD stays as it was on the last frame. No scrim. Nothing here takes input but A.
- Motion: the band wipes in from the left over `base`, `snap`; its words are on frame 0 in every motion mode; the waiting band leaves over 110 ms the frame the opponent is heard again.
- 4:3: the word scales by 0.8 and the right block is 440u.
- Round 3, part 2: frame `#r43`; strip `motion-b.html#band`. The wipe is the band's ground and its far cap only: the word, who left and the count are drawn on frame 0.

### 6.29 F1 settings: the other seven pages and four new controls (mockup round 3)

Frames: `mockups/settings-pages.html` (Video), `#audio`, `#game`, `#controls`, `#overlays`, `#gecko`, `#mods`. Customize is `settings.html` (6.13). The window, rail, rows, help and footer are 6.13; shared rules are in `_host.css`. A tool: tokens only.

- **The window is `ink-900` at 100%** (it was 97%: bright type under the scrim showed through as a ghost at 4x).
- Header: the breadcrumb ends with the page and its index ("VIDEO · 01 / 08"). At the right, before the version, a 300u **text field** "Search every page" with the "/" key: typing lists matching rows from all pages in the page column, each with its page in `mono`; A goes to it.
- **Rows per column: twelve** under one section head (to y 756 of the window), so the page's buttons never sit on a row. A second section head inside a column takes 68u.
- **A page longer than the column scrolls.** A 4u rail at x 1016, y 132 to 756 (`ink-600`, `paper` thumb). The side column then opens with **"On this page"**: one 34u line per section with its index and row count; the one in view is `ink-700` with a 4u `signal` left bar. L R still changes page; the stick at a column's end scrolls on frame 0, a row at a time.
- **Stepper** (a choice of four or more, driven by a controller): a left arrow, the value in a 36u plate (`ink-800`, 1u border), a right arrow. Left and right change it on frame 0; no list opens. With a mouse the same row is the dropdown.
- **Text field**: a 36u plate, Barlow 16u, placeholder in `haze`, a 2u `signal` caret; focused it is `ink-700` in the focus ring.
- **Binding cell**: 120 x 32u, `mono` 14u, what the game button is bound to. Not set: hatched, "NOT SET" in `haze`. **Listening**: the cell is `signal` with "PRESS A KEY" in `signal-ink`, its row in the focus ring, and nothing else takes input; Esc leaves it as it was, Delete clears it, a key in use moves here.
- **Checklist row** (64u): the toggle with its word, a name in Barlow 600 18u over one line of description in 16u `haze`, and at the right a **status tag**: an 8u diamond and a `mono` word in one semantic colour ("DISPLAY" `frost`, "OFFLINE ONLY" `warn`, "CANNOT RUN HERE" `danger`, "ONLINE · LOCKED ON" `ok`). A row that cannot run is at 35% and its description says why.
- Pages. **Video**: Display, Renderer, HDR, Ray tracing, CRT and shaders, Picture, Texture packs, Tests and tools. **Audio**: Sound, Music. **Game**: ten sections; a row that does not apply now is at 35% with the reason after its name. **Controls**: a row of 34u device segments at y 132 with the port it plays as; "Buttons" as two columns of 40u rows (glyph, action, binding cell); the stick push and the layout under them; at the right "Sticks": two 190u plots (the gate in 2u `blueprint`, the dead zone a dashed `ink-600` disc, the stick a `paper` dot) over their values in `mono`, then the dead-zone and trigger sliders; the help says what the listening cell wants. **Overlays**: the rows of `pc_settings.cpp`; at the right "Where it sits": a 400 x 225u blueprint miniature of the game picture with every overlay as a rectangle and the focused row's in `signal`, with one `mono` line naming the place. **Gecko Codes**: a text field over the list with the count; sections Community codes, Always on online, Your codes; at the right the focused code: why it has its tag, the code as written in `mono` on an `ink-800` plate, Open and Reload. **Mods**: game mods as checklist rows with a diamond radio (one at a time), a `warn`-edged plate "1 change waits for a restart" with the primary button; cosmetic mods as rows; at the right the selected mod's facts in `mono`.
- 4:3: as 6.13; the Controls page stacks Sticks under Buttons and scrolls.
- Round 3, part 2: frames `#search` and `#r43`. Search as drawn: the field is focused and shows Esc; no page is lit on the rail and the breadcrumb ends "SEARCH"; the page column's head is the count and the query; each result is a 64u row: the row's name with the match in `signal`, its description, its page and section in `mono`, **and the row's own control**, so it can be changed without leaving. A goes to it.

### 6.30 Controller test (mockup round 3)

Frames: `mockups/controller-config.html` (stick scope), `#trigger`. `phob_menu`: full screen and driven by the controller under test, so it is a menu-class screen (6.3 skeleton, 84u rows), not a window. The status line names the adapter port and the controller.

- List: Input viewer, Stickmaps, Coordinates, Stick scope, Trigger scope, Button timing, Thresholds, PhobGCC settings; a `mono` value at the right where a row has one.
- A plate at (980, 236), 876 x 560u: a `mono` head (what is measured, for how long) with an `ok` diamond and "CAPTURED", or a `signal` scan bar and "MOVE THE STICK" while armed.
- **Stick scope**: a 440u square plot. Axes `ink-500`; the gate in 1.5u `blueprint`; dashed `blueprint` lines at 23 and 80 with their numbers; the unfiltered stick a 1.2u `haze` line, the filtered one 2u `paper`; **what the game gets is a `signal` dot once a frame** (the system's own reading, so the system's colour). Right of it four facts (x, y, frames past 80, what the game reads) and the key.
- **Trigger scope**: an 812 x 330u plot over time, a column per frame. The trigger a 2u `haze` line; what the game gets a 3u `signal` step line; dashed lines at 43 (lightshield) and at the full press. Four facts under it.
- Under the plate one `body` line saying what the screen does, and the recording's length.
- Numbers are in fixed cells and show the true value each frame. The game gets no input from this controller while the test is open; the footer says so.
- 4:3: the plate is 556u; the stick plot is 320u with its facts under it.

### 6.31 Replay (mockup round 3)

Frames: `mockups/replay.html` (playing, a tip up), `#live` (Take over), `#clean` (Clean Replays). `replay_bar` and `replay_hud`, over the match HUD of 6.10. A tool: tokens only; every mark is a plate inside a 3u `void` outline.

- **Mode tag** at (110, 40), the Training tag of 6.18: a `signal` segment "REPLAY", then speed and tip count as name and value. In a try the first segment is `paper` with `void` text, "LIVE", then the try and its hits.
- **Legend** at the top right, ending at x 1810: one 34u tag with the glyphs and one word each (A Take over, X Y Tips, d-pad Frame, Z Play, B Hide). In a try: START Retry; START held, back to the replay.
- **Transport bar**: a 36u strip on the bottom edge, full width, `ink-900` 94% under a 3u `void` line; it sits under the plates' tags, which end at y 1040. From x 110: the state in BC 700 24u ("PLAYING", "PAUSED", "SLOW 1/4", "FAST 4X", "SEEKING") and the speed in `mono`; an 8u track to x 1590 (`ink-600`, `paper` played, a 4u `signal` head); on it **every stock lost as a 12u diamond in its player's colour** and every tip as a 2u `frost` tick; at the right the time and the length in BC 700 24u, tabular. In a try the window being replayed is a `mist` 35% span.
- **A tip** is the toast of 6.14 at (110, 96), 520u, `signal` owner, a "TIP" chip, with A Take over at its right; over the game it has the outline, not the shadow.
- **After a try**: the one-line toast in slot 2 under the timer (y 128): "NO HITS THIS TRY" or the count, and "NEXT TRY IN n S" in `mono`, with its life bar.
- **Clean Replays**: nothing of ours is drawn, the HUD of 6.10 included; the game's own HUD shows. For 3 s after the controls are hidden one line says how to bring them back (H or B).
- Motion: the head moves 1:1 with the replay and never eases; the state word changes on frame 0; the tip enters as a toast.
- 4:3: the legend keeps its glyphs and drops its words; the track runs x 250 to 1210.
- Round 3, part 2: frame `#r43` (60u margins; the tip 500u; the legend's glyphs only).

### 6.32 Practice menu and warm-up (mockup round 3)

Frames: `mockups/practice-menu.html` (the CPU page), `#queue`, `#warmup`. `practice_menu`, over the Training panel of 6.18. One look replaces Bars, Rails, Slots and Strip while Redesigned UI is on; the full Practice window stays for the mouse.

- **One sheet on the left edge**, 600u wide, full height, `ink-900` 100% behind a 3u `void` line: it ends left of the counters (x 640), so the fight and the three counts stay in view and keep running. It covers the mode tag while it is open.
- Header (40u in): `mono` "TRAINING, PRACTICE MENU", "PRACTICE" in `heading` 40u, L R Page at the right, a rule at y 120.
- Pages at x 0 to 176 from y 140, 48u each in `title` 22u (Queue, CPU, Defense, Hit reactions, Ledge, Tools, Presets); the open one on the settings rail's `signal` blade.
- Rows at x 200 to 568, 46u, with the controls of 6.13 and 6.29 at a smaller size: toggle, **stepper** (every choice here is a stepper), slider with its value, a segment row for three. The focused row is in the focus ring. Help for it at the bottom of the sheet: its name in `mono` `signal`, one or two lines, and a `frost` line when it applies ("The Practice CPU never plays online.").
- **Queue page**: Search as a stepper; under it the console of 6.4 at sheet width (6u `signal` edge, "SEARCHING" with the time in BC 800 40u, the scan bar, one sentence); Stop searching; the rest as rows.
- Footer: d-pad Change, A Pick, B Back, START Close.
- **Warm-up** (the menu shut, waiting for a match or a turn): two tags under the practice hint, right-aligned at x 1810: at y 90 a `signal` segment "WARM-UP", the mode, and each peer as port chip, name and state; at y 140 "L R HOLD · BACK TO THE SELECT" with a 120u bar that fills while held. **When the other side is ready or it is your turn**: a 112u band at y 200 (under the counters, above the fight), the READY band's construction with the two port caps, the sentence in BC 800 84u, "BACK ON THE SELECT IN" with the seconds in `signal` and a linear bar.
- Motion: the sheet is there on frame 0 (it does not slide: the game is running under it); values change on frame 0; the band wipes in over `base`.
- 4:3: the sheet is 520u; the pages drop to `title` 20u.
- Round 3, part 2: frame `#r43`. 4:3 as drawn, replacing the note above: the counters come in to x 520, so **the sheet is 460u**, the page list is not drawn and the open page is named in the header after the title, in `signal` ("PRACTICE · CPU"); L R still changes it. Rows run x 40 to 428.

### 6.33 Readouts in a match (mockup round 3)

Frames: `mockups/net-overlay.html`, `#unstable`, `#bright`. The host's readouts over the match HUD. Tokens only; plates inside a 3u `void` outline, so they pass on the white stage with the same assets.

- **Performance tag** at (24, 22): one 34u plate, segments parted by a 1u `ink-500` line, each a value in JetBrains Mono 700 15u `paper` and its unit in `haze` (FPS, ping, render latency, clock when on). A value over its threshold is `warn` and its unit with it.
- **Network and timing** (`net_overlay`) at (24, 72), 432u wide: title in `label` 14u with the window in `mono`; who and the rollback totals; then three graphs, each a `mono` caption with its value at the right over a 34u strip of 60 bars (`ink-800`, 1u border): frame time with a dashed `blueprint` line at 16.7 ms; rollback depth, top 7; ping, top 200 ms with its dashed threshold. Bars are `paper`, `warn` over the first threshold and `danger` over the second, and the value takes the same colour and keeps its unit. One `mono` line of counts closes it. In a replay the title adds "AS IT WAS PLAYED".
- **Controller overlay**: one 236 x 126u plate per port shown, at the bottom corners (x 60, and ending at x 1860; bottom at y 1020), a 3u bottom line in the port's colour and the port chip on its top left corner. Original shapes in 2u `mist`: stick ring and C ring with a `paper` dot where the stick is, the buttons, two trigger bars. A pressed control is filled (`ok` for A, `blueprint` for Z, `paper` otherwise). With four ports the plates are 0.8 and sit in pairs.
- The net line and the toast under the timer are 6.15 and 6.14 (slots 1 and 2, designer A).
- Never in Clean Replays. Nothing here animates: every bar and dot is the value of its frame.
- 4:3: the same; the Network panel is 360u.
- Round 3, part 2: frame `#r43`.

### 6.34 Host prompts (mockup round 3)

Frames: `mockups/prompts.html` (Update to play online), `#gecko`, `#reach`, `#soon`. One window for everything the host has to ask: the window of 6.13, 860u wide, centred, over the pause scrim on the screen it opens on.

- Header: breadcrumb (whose prompt, what about) and the title in `heading` 40u; a status tag at the right when it helps ("COMING SOON"). Body from y 136, 40u in: Barlow 500 18 / 27u in `mist`, the operative words in `paper` 600. Buttons bottom right, secondary then primary; the one that changes least is focused. Footer: Move, Press, Back.
- **Update**: this version and the one needed in `title` 28u with a rule between; two lines; a progress row (`mono` what and how much, the percent in BC 700 24u in tabular cells, an 8u `paper` bar) and four steps in `mono` with the current one in `signal`. Cancel is focused; "RESTART NOW" is at 35% until the install is done, then it is the primary and focused.
- **Codes for an online session** (`##online_offer`): one sentence saying whose codes and what ticking means; the checklist rows of 6.29 with their tags; a code that cannot run here is at 35% with the reason. "NO CODES" and "USE THE TICKED CODES" (primary, focused; START presses it).
- **YouGame is not running**: why the row cannot start; a `frost` line that the Slippi page needs none; Back, Get YouGame, Open YouGame.
- **Coming soon** (`coming_soon_overlay`): 420u high, what the mode is and that nothing is searched or recorded; Back.
- The notes that ask nothing (back to YouGame, skins off online, a Discord invite, an update that will hand off) are toasts (6.14).
- Motion: scrim over `fast`, the window on frame 0; the progress bar is the true value each frame.
- 4:3: 820u wide.
- Round 3, part 2: frame `#reach r43`; strip `motion-b.html#prompt` (the window on frame 0, the scrim from 0 to 58% over `fast`, linear).

### 6.35 Notices and interstitials (mockup round 3)

Frames: `mockups/notices.html` (Challenger approaching), `#unlock` (a new fighter), `#stage` (a 1-P interstitial). The game's own full-screen notices. They take the READY band's geometry (6.9: 200u at y 440, `ink-900` 92%, 2u `paper` edges, two caps) over the menu backdrop, and the door of 6.5 at full height (620u wide) behind it. Vanilla, whole, until built.

- **Challenger approaching.** The band: a `signal` cap at the left, a hatched `signal` cap at the right (3.6: not yet here), the words in BC 800 124u. Behind it at x 1190 a door with no colour: `ink-800` under a 23u line hatch and a "?" at 300u in `haze` 50%, where the game shows its silhouette. Top left at (110, 60) the mode and why, in `mono`; at the bottom the rule of the fight and A Fight.
- **New fighter.** The door at x 1190 in the colour of the port that won it, ghost numeral the fighter's roster number, the live model (6.5), the name at 120u and "JOINS THE ROSTER" with the series emblem. The band: "NEW FIGHTER" at 150u; at the right who and where in `mono` and A Continue; the left cap hatched, the right solid. Unlocked stages and modes use the same band with the stage picture in the door's place.
- **1-P interstitial** (Classic, Adventure, All-Star): your door at x 110 and the opponent's at x 1190 (a team's ghost says how many: "×3"; CPU grey), names at 120u with what each brings; between them on the band "STAGE n" at 124u; above the band at (776, 392) the mode, difficulty and stage in `mono`; under it a ladder of the run, one 14u blade per stage (`paper` done, `signal` now, `ink-600` to come) with the count and the score. The match loads under the band, as in 6.1.
- Nothing here takes input but A or START, on frame 0. Motion: the band wipes as READY does; the doors are there on frame 0; the model is still until the band has arrived.
- 4:3: one door only (the right one) on the two notices; on the interstitial the doors are 440u and the band's words 100u.

---

## 7. Data the snapshot must add

Presentation only; all read from state the game already has. Bump `MU_RUI_SNAPSHOT_VERSION` to 3 and append fields.

Screens: add `MU_RUI_SCREEN_RESULTS`, `MU_RUI_SCREEN_RANKED_SETUP`, `MU_RUI_SCREEN_VS_SPLASH`, `MU_RUI_SCREEN_LOADING`, and matching `MU_RUI_FLAG_*` bits.

Character select:

- `css_icon_rect[26][4]`: each icon's hit rectangle in cursor world space, exactly as hit-tested this frame. The host draws tiles from these.
- `css_door_rect[4][4]` and, per door, the kind toggle, name tag, slider and team zones in the same space.
- `css_ports[i].hover_icon` (0xFF when none), `is_local`, `connected`.
- Rules as fields: item switch on or off, and a short free-text slot for build tags such as the UCF version.
- Live-3d round 1 (snapshot version 5), per port: `live_state` (0 none, 1 loading, 2 ready, 3 failed), `live_kind`, `live_costume`, `live_seq` (rises on every change), `live_anim` (0 holding the first frame, 1 playing). The overlay draws the fighter only when the texture the host holds carries the same kind, costume and sequence as the door. (Live-3d L-A review: L-A compares kind and costume only; the sequence is added in L-B's step 0, where it becomes the only proof that a still picture is current.) A new flag bit, `MU_RUI_FLAG_LIVE3D`, is the only thing the game reads; it is zero in Friends rooms and console sessions. (Live-3d L-B0 review: snapshot version 6 appends `live3d_draw_us` for the budget line. The game now also reads a still flag and one redraw bit per door, set by the host while it holds no current picture of a still fighter; `live-3d.md` 5.5. The read is a single atomic load and never waits.)

Stage select: `sss_picker_port`; `sss_pick_seconds_left` (or -1). Stage pictures need nothing from the snapshot: the overlay finds them by `sss_hovered_stkind` and `sss_frozen_stadium`, which exist.

Match:

- `match_frame` (frames since GO; for the pause readout and banner timing).
- `hud_players[i].is_local`, `score` (time and coin modes), `hp` (stamina), `last_hit_by` (-1 when none).
- `set_games_won[4]`, `set_best_of` (0 when not a set).
- `match_winner_port`, `match_winner_team` while the GAME banner is up (-1 otherwise).

Results (new block): `count`; per entry `port`, `placing`, `char_kind`, `costume`, `team`, `is_cpu`, `name[28]`, `stocks_left`, `kos`, `falls`, `self_destructs`, `damage_dealt`, `damage_taken`; plus `stage_kind`, `duration_centiseconds`, `is_teams`, `no_contest`, `is_online`, `rating_before`, `rating_after` (NaN when not ranked).

Ranked set (new block): game number, best-of, both players' identity as in the results entry, the stage list with a struck-by mask per player, whose turn, the action expected ("strike n", "pick"), seconds left.

Net (host side, not from the game): ping, input delay, rollback frames, and a stability enum, exposed to the overlay next to `set_online_names`.

Mockup round 2, for the surfaces designed in it (all presentation only, all appended):

- Online character select: `css_online_opp_port`, `css_online_opp_state` (0 none, 1 choosing, 2 locked), `css_online_opp_ping_ms`, `css_online_elapsed_s`, and the last two chat lines with their sender's port and age. The opponent's character is deliberately not published before the match.
- Ranked set: besides the block above, the order of play as up to four steps (actor, action, count, done), the count already done in the current step, and per stage who struck it.
- Rank reveal (new block): `rank_before[16]`, `rank_after[16]`, `rating_before`, `rating_after`, the floor and ceiling of each rank involved, the set's score, and per game the stage, the winner's port and the stocks left. Season record, streak and sets today when the service has them (-1 otherwise).
- VS splash (new block): both sides' identity as in the results entry, rank and rating, game number and best-of, stage, stocks and time.
- Name entry (new block): `mode` (name or connect code), `buffer[9]`, `max_len`, the cursor's key index, the game's key table (glyph and hit rect per key) with a mask of the keys accepted now, the saved names or recent codes shown, and an error enum.
- Training (new block): `speed`, `cpu_action`, `last_hit_damage`, `combo_hits`, `total_damage`, and a mask of the settings that differ from the game's defaults.

Nothing here is read during rollback resimulation, and nothing is written back to the game.

---

## 8. Phases

| Phase | Scope | Kind | Cost |
|---|---|---|---|
| **P0 Foundation** | Bundle the three font families and licences. `theme.h` v2: these tokens replace the old ones outright. Primitives: blade, sheared text, outlined text, hard shadow, tabular cells, halftone tile, hatch, blueprint grid, registration marks, button glyphs, chips. Motion header: curves, springs, timeline, stagger, the Motion setting. Grid v2 with the new margins. Dynamic font sizes on D3D12 and Vulkan, or the baked ladder. Capture harness: 1920x1080 and 1440x1080, one PNG per state, frame strips for motion, a synthetic bright and dark game frame. | Overlay, one engine item | Medium |
| **P1 Match** | HUD (console, columns, teams, every state in 6.10), banners, pause. | Overlay; small snapshot additions | Medium |
| **P2 Select** | Character select on vanilla geometry (publish rects, retire the 2x13 contract), stage select with updated rects and the hand-table schematic, loading band, screen transitions. | Overlay plus game shim | Medium to large |
| **P3 Menus** | Title, menu tree, online menus, player card, matchmaking console, toasts, F1 theme, other overlays reskinned. | Overlay | Medium |
| **P4 After the match** | Results (new hook and block), ranked set screen, rank reveal, VS splash, online character select console. | Game shim plus overlay | Large |
| **P5 Extras, each optional** | Gutter HUD; colour-blind palette; live collision schematics; name entry and rules screens; pause blur. | Mixed | Small to large each |

Live-3d round 1 takes the live fighter out of P5 and gives it, and the stage pictures, their own track beside P2 to P4. Scope, pass criteria and the capture route for each are in `live-3d.md` sections 8 and 9.

| Phase | Scope | Kind | Cost |
|---|---|---|---|
| **L-A Proof** | One fighter in door 1, locked, D3D12, offline VS select. Measures the heap, the budgets and the digest before anything else is built. **Done, reviewed 2026-11-28: 76 (`reviews/live3d-LA.md`).** | Game shim, engine, overlay | About 1 week |
| **L-B Doors** | Live-3d L-A review: starts with a step 0 of about three days (review items L1 to L6 and X1). Live-3d L-B0 review: step 0 is built and scores 89; items M1 to M5 of `reviews/live3d-LB0.md` close it. Then four doors, choosing and locked, costumes, teams, CPU, 4:3, all 26 fighters by allow-list, D3D11 and Vulkan, the setting. The engine work can run on today's door; the look needs P2's doors. | Game shim, engine, overlay | 2 to 3 weeks |
| **L-C Online and after** | The Slippi-protocol online select proven by test; VS splash; results winner. Needs P4's blocks for the last two. | Game shim, overlay | 1 to 2 weeks |
| **L-D Stage pictures** | The hidden producer, its cache and scheduler; stage select recomposed (6.7), cards, loading band. Independent of L-A to L-C. | Host, overlay | 2 to 3 weeks |
| **L-E Optional** | Two-plane stage pictures; a live stage feed from the producer. | Host | Small; large |

Order rationale: P1 is where players spend their time and it needs nothing from the engine. P2 carries the one risky change (cursor geometry) and should land early enough to be play-tested online. P4 is last because it needs the most new game-side plumbing. L-A can start as soon as P2's doors draw, because it is the cheapest way to find out whether the live fighter holds its budget; L-D depends on nothing in the game and can run beside any phase.

Live-3d L-A review: L-A was built before P2's doors, on the retired draft of the select (the two-row strip and floating heroes of decision 1). It proved the mechanism and the netplay rules, which do not depend on the door. Its place, layer order, port field and halftone could not be scored, and the draft's soft glow behind the fighter (against principle 7) stays until the door of 6.5 replaces it. One fault found on the way is P2's, not L-A's, and comes first: the Redesigned select must be off in console sessions (decision 14).

Each phase ends with a capture set and a score against section 9.

---

## 9. Scoring rubric

Scores are given per surface and then combined. A reviewer needs, for each surface: a 1920x1080 capture and a 1440x1080 capture of every state named in section 6; for anything that moves, a frame strip at 60 Hz from the trigger frame to rest; (the reference strips are `mockups/motion.html`: `#banners`, `#lockin`, `#hover`, `#pause`, `#results`, `#splash`, `#rank`, `#title`, `#loading`, `#toasts`; each is eight frames of the real frame file, frozen at the printed time; mockup round 3) for the HUD, the six-stage, four-percent matrix of 6.10. Captures come from `redesigned_ui_test --render-previews` and from the running game. A surface with missing evidence scores 0 on the affected category.

**Budget evidence** (round 4). Every frame of every run in a capture set counts, not only the frames of a shot; `tools/rui_measure.py budget <set>` reads them all. A frame over budget is scored when the same event and frame offset (the n-th frame after a banner starts, a pause opens, a screen is entered) is over in two or more runs of a set. A single frame over budget whose state and vertex count equal the frame before it, in one run only, is read as preemption by the capture machine: it is listed and not scored. Captures are taken on every backend the capture tool offers; a state that differs between backends is scored on the worst one. Round 5: the budget is read from sets captured one run at a time (`tools/rui_capture.py --jobs 1`): at least the 16:10 set, the Vulkan set, and any set a parallel capture flagged. Games running side by side take the thread from each other (round 5: 187 match frames over 0.5 ms in the parallel sets, none in the same runs taken one at a time), so a parallel set's `budget.md` is a first look; what it flags is settled by the serial set, never by capturing the parallel set again. Decision 18's on-against-off figure comes from pairs of serial runs of one script (`--rui both`).

### Categories (100 points)

| # | Category | Points | What full marks requires |
|---|---|---|---|
| 1 | Legibility and hierarchy | 20 | The primary element is found first at arm's length and at 25% zoom. All text meets its size floor. Over-game elements pass on the brightest and darkest captures with identical assets. Tabular numbers do not jitter between frames. |
| 2 | System fidelity | 15 | Every colour is a token (sampled values within 2 per channel). Every face, weight, size and tracking matches its role. One slant, measured at 10 degrees within 0.5. No radius, glow, soft shadow or stray gradient. Ownership of colour respected. |
| 3 | Layout and composition | 15 | Positions match the spec within 4u, or within 2u of published hit rects. Margins, gaps and alignments hold. 4:3 follows its notes with nothing clipped or overlapping. Ultrawide stays in the safe frame. Long names fit by shrinking. |
| 4 | Motion and responsiveness | 15 | Frame 0 of every strip shows the new state. Durations within 20 ms of spec, curves visibly correct (no linear where `snap` is specified). Stagger counts and caps are right. Interrupting a transition never shows a broken frame. Reduced and Off behave as specified. |
| 5 | Melee identity | 10 | The screen could belong to no other game: blueprint structure, signal plate, coins, port colours, forward lean are present where specified, and nothing reads as a generic dark dashboard. |
| 6 | State coverage | 10 | Every state listed for the surface exists and is distinguishable in grayscale: idle, focus, selected, locked, disabled, error, loading, plus the surface's own. |
| 7 | Craft | 10 | Pixel-level finish: crisp edges at 1080p and 4K, no blurry scaled type, no z-fighting, no 1 px gaps or seams, outlines even on all sides, disc art treated as specified, stand-ins when there is no disc. |
| 8 | Safety and budget | 5 | No simulation or input-path change. Hidden in Clean Replays. Stable through rollback. Within the vertex and time budget of section 5. No full-screen flashes. |

### Deduction guide

Within a category: a blocking fault (the category's purpose is defeated) loses at least half the category; a clear fault a player would notice loses 2 to 4 points; a fault only a reviewer at 400% would find loses 1.

### Hard caps (apply to the combined score)

- Any animation delays an input or a value: cap 50.
- Damage or stocks unreadable on any capture of the matrix: cap 60.
- Vanilla and redesigned chrome visible in one frame: cap 70.
- A surface in the phase's scope is missing: cap 80.
- Copyrighted art, or a font without its licence, committed to the repo: score 0 until removed.

### Combining surfaces

Weighted mean of the surfaces in scope for the round, renormalised to the weights present:

| Surface | Weight |
|---|---|
| Match HUD | 25 |
| Character select (including online) | 20 |
| Stage select | 10 |
| Menu tree and online menus | 12 |
| Results | 8 |
| Banners and intro | 5 |
| Pause | 5 |
| Ranked set, reveal, VS splash | 5 |
| Title, loading, transitions | 4 |
| Settings, toasts, other overlays | 6 |

Mockup round 2: name entry and connect code (6.17) are scored with the menu tree and online menus; the Training live panel (6.18) is scored with the Match HUD, on the same six-stage matrix. No weight changes.

A round reaches 100 only when every surface in scope scores 100 and no cap applies. Scores are reported as a table of category points per surface with one line of evidence for each deduction, so a second reviewer can reproduce them.

---

## 10. Decisions for Carl

1. **Character select geometry.** This direction keeps the vanilla roster layout and retires the Abarra-style 2x13 strip, for muscle memory, larger targets and safer online hit-testing. It is the largest departure from the reference video. Confirm, or ask for the strip to stay as a selectable layout.
2. **1v1 HUD position.** The centre console moves both percents to the bottom centre. Confirm it as the default, with "Classic columns" as the alternative in settings.
3. **Fonts.** Approve bundling Barlow Condensed, Barlow and JetBrains Mono (OFL 1.1), adding about 1 MB.
4. **Accent.** Signal yellow replaces the draft's crimson. Confirm.
5. **Engine item in P0.** Dynamic font sizes on D3D12 and Vulkan (medium) versus the baked ladder (cheap, slightly softer giant type). Recommendation: do the engine work.
6. **Blur.** Recommendation: do not build it. Say if you want it priced into P5 anyway.
7. **The video.** The reviewer could not watch the reference videos. If there is a specific moment in them you want preserved, name it.

### Carl's answers (2026-11-26)

1. Character select: **vanilla geometry, restyled.** The 2x13 strip is retired; no strip option.
2. 1v1 HUD: **centre console by default**, with "Classic columns" as a setting.
3. Fonts: **approved** (Barlow Condensed, Barlow, JetBrains Mono, OFL 1.1).
4. Accent: **signal yellow approved.**
5. Engine item: **dynamic font sizes on D3D12 and Vulkan** (do the engine work).
6. Blur: **no blur.**
7. Video: no specific moment named yet.

### Open since review round 4

8. **Where the lens sits when its fighter is below the frame.** Today the lens of a fighter below the bottom edge is lifted to just above the HUD (its ring never below y 800). That keeps the fighter in the lens and the percents both readable, but with the camera at its lowest it puts a 140u disc where a fighter stands at the ledge. Look at `captures/rui/p1_r4/rui/frames/burst_hud_last_stock/burst_hud_last_stock_01.png` (CP1's lens on the right ledge, touching Jigglypuff) and `hud_lens_plate.png`. The alternative is the game's own position at the bottom edge, drawn over the plate, with that plate lowered to 35% while the lens is on it: the ledge stays clear and the percent under the lens is hidden for as long as the fighter is below the frame. Recommendation: keep today's behaviour for four players, where plates span the whole bottom edge, and decide by play-testing for 1v1. Until answered, today's behaviour stands and P1 is scored against it.

### Open since live-3d round 1

The reasoning for each is in `live-3d.md`; its section 10 has the same list.

9. **ACCEPTED 2026-11-28 by Carl (all five, as recommended). The stage is a picture, not live.** A stage running inside the stage select is not feasible at reasonable cost or provably safe online. The recommendation is engine-rendered stage pictures at the window's resolution, made once by a hidden second copy of the game; a truly live feed from that copy is priced as an optional later step. Confirm, or ask for the feed to be planned now.
10. **ACCEPTED 2026-11-28 by Carl (all five, as recommended). A background helper process** makes the pictures: on menus only, never during a match or an online session, once per disc and mod set. Confirm that this is acceptable.
11. **ACCEPTED 2026-11-28 by Carl (all five, as recommended). Friends rooms and console sessions never show live fighters**; they keep the enlarged portraits. Menus are lockstep there and one seat's memory must equal the other's. Confirm, or ask for a setting synced between seats to be priced.
12. **ACCEPTED 2026-11-28 by Carl (all five, as recommended). Choosing shows a still fighter at 55%; locking brings it to life.** The cheaper variant shows the fighter only once locked. Recommendation: locked first (L-A), choosing in L-B, judged by the budget.
13. **ACCEPTED 2026-11-28 by Carl (all five, as recommended). The stage select is recomposed** so the stage can be seen: the schematic moves under the name as a section drawing and loses its blast-zone frame. Look at `mockups/stage-select.html` and confirm.

### Open since the live-3d L-A review

The evidence for each is in `reviews/live3d-LA.md`.

14. **ACCEPTED 2026-11-28 by Carl (as recommended). Console sessions show the vanilla select.** The Redesigned character select and stage select change the game's own cursor logic and hit boxes, from each player's own setting. In a Friends console session the menus are lockstep, so two players with different settings cannot hold a session. Recommendation: both screens are switched off for everyone inside a console session (players see the vanilla select there), until a setting synced between the seats exists. Confirm, or ask for the synced setting to be priced.
15. **ACCEPTED 2026-11-28 by Carl (as recommended). The live fighter's look waits for the Main Stage doors.** The select on screen is still the retired draft. Recommendation: the engine work of L-B goes ahead now; lighting, the rim colour per door and placement are done on P2's doors. Confirm, or ask for the look to be tuned on the draft first.
16. **ACCEPTED 2026-11-28 by Carl (as recommended). Brighter than L-A.** The live fighter is lit at about half the brightness of the portrait, with the rim light washing over light clothing. The direction is to light it so its own colours stay true (6.5). Say so if the darker look was what you wanted.

### Open since the live-3d L-B0 review

The evidence is in `reviews/live3d-LB0.md`.

17. **DECIDED 2026-11-28 by Carl: build it now. A real two-copy Friends test of the select fix.** Decision 14's fix is in: inside a Friends console session both players get the vanilla select. Nothing on the development machine can run such a session between two copies of the game without hands, so it is checked for now by comparing two hidden runs, one with the Redesigned select on and one with it off, which must end with identical memory. A true two-copy test needs a small test rig, two to three days. Recommendation: build it before the Redesigned select reaches players, not now; until then a wrong fix would show as a Friends join being refused, not as a broken match. Confirm, or ask for the rig now.
18. **DECIDED 2026-11-28 by Carl: zero performance impact, perfectly optimized.** Carl's words: "these upgrades should have zero impact on the performance we need to make sure we have perfectly optimized implementation as well". This replaces the L-B0 ruling that allowed 0.6 ms CPU per playing fighter and 2.0 ms for four. Working reading until the director restates the budget: no Redesigned UI or live-3D work on the simulation thread beyond a few microseconds; no frame of the game ever later than with every upgrade off (frame pacing, input latency and the 60 Hz deadline identical by measurement); the remaining cost is driven to the measurable floor, every reduction the review named is done, not held in reserve, and any cost left is justified line by line. This applies to every Redesigned UI surface, not only live 3D. Review round 5 restates it for the overlay in section 5 (the measured floor as the baseline, nothing waits inside a match, on against off).

### Open since mockup round 2

Each is drawn in `mockups/`; look at the frame named.

19. **The VS splash is the two doors opened to full height** (`vs-splash.html`): full port colour on both halves, the fighters at 750u cut at the knee by a lower third that carries tags, ranks and the game number. It is the loudest screen in the set, on purpose: it is on screen for as long as the game holds it and takes no input. Confirm, or ask for a quieter one (dark field, port colour only on the blades' edges).
20. **The opponent gets a door on the online select, and their pick stays hidden in it** (`online-character-select.html`). The door shows their tag, rank, rating and ping; the fighter's window is hatched and says "PICK HIDDEN". Confirm that the pick stays hidden until the match, as Slippi does today, or say if a locked pick should be shown.
21. **The rank reveal is a screen of its own with the signal plate under a new rank** (`rank-reveal.html`). It is the largest use of signal yellow in the UI, and only on a promotion. Confirm.
22. **On the ranked set screen the instruction and the countdown sit in one band between the players and the stages** (`ranked-set.html`), not on a line at the bottom as round 1 had it, and a struck stage is marked in the striker's colour. Confirm.
23. **Name entry: the PC keyboard types straight into the field, and one screen also takes connect codes** (`name-entry.html`, `#code`), with only the keys a code accepts lit. This is new behaviour on the host side, not only a new look. Confirm, or keep the keyboard out of it.
24. **The Training counters move from the right of the playfield to the top centre** (`training.html`), in the place the timer has in a match, as outlined digits over tags. The game's words are kept; the game's position is not. Confirm, or ask for the counters to stay where the game puts them.

### Open since mockup round 3 (designer A)

25. **Series emblems.** They are now drawn where a series is named: a 24u mark before the series label in every door, 30u on the VS splash, 40u before "WINNER" on the results blade, always in one flat colour. Behind the damage digits they stay a preference that is off by default (`hud.html#emblems`). Look at `character-select.html` and `results.html`. Confirm, or ask for the emblem to be larger in the door (as the field's ghost mark in place of the numeral) or on by default in the HUD.
26. **Quit match is no longer red type** (`pause.html`). With P1 pausing, the Continue plate and Quit were the same red. Quit is now `paper` behind a small `danger` bar. Confirm.
27. **The rating does not count up on the rank reveal** (`rank-reveal.html#frame0`). The new rating is there on the first frame; only the ladder and the plate move. This keeps "numbers never tween" without an exception. Confirm, or ask for the count back as a written exception to principle 2.
28. **Loading shows the match's HUD already in place** under the band (`loading.html`), in place of two name tags. Confirm.

### Open since mockup round 3 (designer B)

Each is drawn in `mockups/`; look at the frame named.

29. **The ruleset slip** (`rules.html`). Beside the rules list a plate always shows the match those rows add up to and whether it is the ranked ruleset; X sets the ranked ruleset. This is new behaviour, not only a new look. Confirm.
30. **The arena room is drawn outside the picture** (`arena.html`), in the black bars, beside the game's own select (decision 14). Read strictly, principle 8 forbids our chrome and the game's in one frame; this reads it as "inside one picture". Confirm, or the room waits for a select synced between the seats.
31. **The launcher window is outside this direction** (6.26). It is a separate program with its own themes; only its prompts over the game are restyled (6.34). Confirm, or ask for a Main Stage launcher as a round of its own.
32. **The Practice menu has one look** (`practice-menu.html`): a sheet on the left edge. Bars, Rails, Slots and Strip are not offered while Redesigned UI is on. Confirm, or name the look to keep beside it.
33. **Erase data is held, not pressed** (`data.html#erase`): the safe answer is focused and A must be held for 2 s to erase. New behaviour on the game's own confirm. Confirm.
29. **GO! is 320u, not 400u** (`hud.html#go`, and the strip `motion.html#banners`). At 400u it covered both fighters at their spawn points while the first input of the match is made. Confirm, or ask for 400u back.
