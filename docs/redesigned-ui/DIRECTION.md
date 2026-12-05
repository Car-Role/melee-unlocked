# Redesigned UI: direction "Main Stage"

Round 1, 2026-11-26. Owner: Carl. Audience: the implementing engineer and the reviewer who scores captures.

**Order of authority.** Principles (section 2) beat tokens (3) beat per-surface specs (6). The style frames in `mockups/` are the visual truth for anything this text leaves open; where text and frame disagree on a number, the text wins and the frame gets fixed. If a spec cannot be met without breaking a principle, stop and ask.

**Units.** All sizes are in `u`, where `1u = picture_height / 1080`. Positions are given on a 1920x1080 canvas; section 3.3 says how they move at other aspect ratios.

Contents: 1 Point of view · 2 Principles · 3 Tokens · 4 Motion · 5 Effects and their price · 6 Surfaces · 7 Data the snapshot must add · 8 Phases · 9 Scoring rubric · 10 Decisions for Carl

**Live-3d round 1** (2026-11-27). Carl chose live 3D fighters in the doors and engine-rendered stages on the stage select. The feasibility study and the build spec are in `live-3d.md`; this document carries the design side. Changed here, each marked "live-3d round 1": 1 (the table), 3.8, 4.5, 5, 6.1, 6.5, 6.7, 6.8, 6.12, 7, 8 and 10.

**Live-3d L-A review** (2026-11-28). Phase L-A (one live fighter in door 1) is built and reviewed: `reviews/live3d-LA.md`, 76 of 100, the proof holds. Changed here, each marked "live-3d L-A review": 3.8, 5, 6.5, 7, 8 and 10 (decisions 14 to 16).

**Live-3d L-B0 review** (2026-11-28). The fix-ups before four doors (L-B step 0) are built and reviewed: `reviews/live3d-LB0.md`, 89 of 100; five small items remain. Changed here, each marked "live-3d L-B0 review": 5, 7, 8 and 10 (question 17).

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
| Match intro | No panel over the playfield: the call stands under the timer, clear of the spawns (banner B, Open Call). Gone within 500 ms of GO. | GO! at 200u in signal yellow (160u at 4:3 and with more than two players). |
| Pause | One blade, one command sheet, the frozen frame stays visible. | Viewfinder brackets snapping around the frame. |
| Character select | Vanilla roster geometry, vanilla hit zones, no decoration on tiles. | Port-colour doors with a 300u ghost numeral and the fighter alive in them (live-3d round 1); READY TO FIGHT band. |
| Stage select | Legal stages first, one block of facts. | Blueprint schematic of the hovered stage, drawn on, beside the stage itself (live-3d round 1). |
| Menus | One list, one highlight object, one description. | The signal plate; the row's ghost word on the floor. |
| Results | One winner, one table. | The winner blade: a full-height port-colour slash. |
| Online | Status always says what is happening and for how long. | Opponent-found reveal. |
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
| `display-xxl` | BC 900 | 400 / 0.84 | 0 | upper | yes | Reserved; no surface uses it since the match banners moved under the timer (6.9, Open Call) |
| `display-call` | BC 900 | 200 / 0.84 | 0 | upper | yes | GO!, GAME!, TIME! (6.9). 160 at 4:3 and with more than two players |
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
- **4:3** (1440 x 1080): side margins become 60u. Right-hand captions and panels narrow to their text column and drop their ghost word. Select-screen tiles and doors narrow with the frame (their rects come from the game, section 6.5). Display type above 150u scales by 0.8.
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
- **Stage mark** (retired 2026-12-05): the rotating wireframe ring under the main menu's preview. It went with the preview (6.3).
- **Halftone**: `void` dots at 55%, 10u pitch, dot radius 28% of pitch, masked by a gradient. Only on port-colour fields. It adds print texture and hides the softness of upscaled disc portraits.
- **Hatch**: 6u `void` stripes on a 13u pitch, leaning with the slant. Means "limited": last stock, locked, empty slot.
- **Ghost type**: a word or numeral at 240 to 1200u, outlined 2u in `blueprint` at 16 to 24%, or filled `void` at 16 to 20% on a port field. Ghost type never sits behind body text or a table (mockup round 1).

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
| `signature` | up to 700 ms | Schematic draw-on, GO! lifetime. Never gates input. |

Exits run at 60% of the matching entrance. Nothing a player triggers more than once a second may exceed `fast`.

### 4.3 Stagger

24 ms per item, in reading order, capped at six steps (144 ms). The seventh item onward enters with the sixth. Rows of a grid stagger by row, not by cell.

### 4.4 Choreography

- **Entering a screen**: backdrop is already there (it never animates in). Chrome (breadcrumb, footer) appears on frame 0. Primary content slides 28u along its reading axis and fades, `base` + stagger. Secondary panels follow 60 ms later, `slow`. The highlight plate wipes in from its leading edge with `scaleX 0 to 1`.
- **Leaving a screen**: content drops to 0 opacity over 80 ms while a single `void` blade sweeps the frame along the slant (`slow` total). The next screen's entrance plays under the tail of the sweep. If the game has already switched scenes, skip the exit and play only the entrance. Starting a new transition snaps the current one to its end.
- **Selection change**: text of the newly selected row takes its selected style on frame 0. The plate travels with `spring-ui`. Nothing cross-fades.
- **Confirm**: the pressed element flashes `paper` for `micro`, then the screen exit begins.
- **Value change in a slider or toggle**: value text swaps on frame 0; the track fill follows with `swift` over `fast`.

### 4.5 Ambient

Allowed: perspective floor drift, a 4% scale breathing of full-bleed stage art over 9 s, the matchmaking scan bar, toast life bars, and (live-3d round 1) the idle animation of a locked fighter in its door. Nothing ambient ever runs on the match HUD, on a selected control, or on text.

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
- Stage load after confirm (`sss_loading`). Frame: `mockups/loading.html`. Mockup round 1 moved the band: it used to sit at the chosen card's height and then jump to the READY banner's position. It is 200u high at y 440, full width plus bleed, `ink-900` 90%, 2u `paper` edges, with port-colour end-caps. It sits over a still picture, not over play, so it keeps its weight. Banner B (Open Call, 6.9) took the band out of the match: when the match starts, the band leaves with the loading screen and READY is called under the timer, without a backing.
  - On confirm the stage-select content (hero block, schematic, cards, tools, footer) leaves in 80 ms; the full-bleed preview of the chosen stage stays, under a `void` 58% scrim and the grid. The band wipes in from the left (`base`, `snap`), its moving edge on the slant.
  - Live-3d round 1: the preview is the chosen stage's **stage picture** (6.7), exactly where stage select was showing it, so the stage itself stands above the band (its ledge line at y 322) and only the scrim arrives. The picture does not breathe here. Without a picture the enlarged disc preview stays, as before.
  - In the band, left at x 196: the stage name in `display-xl` 150u, `paper`, (12, 12) shadow. Right, ending at x 1724: `mono` "LOADING STAGE" with the legality word at the far end of the line, and under it a 320u, 8u-high indeterminate scan bar (`signal`, 26% wide, 1.4 s, `swift`) on an `ink-600` track.
  - Above the band, at the 110u margins: each side's name tag (port chip, tag in `title` 24u, character in `label`), on `ink-900` with a (6, 6) shadow. 1v1 shows P1 left and P2 right; other modes show the tags in port order from the left. Under the band, one `mono` line: mode left, rules right.
  - When the game reports the stage ready the name and the loader are replaced by "READY" on the same frame; the band does not move, resize or re-wipe. In the match itself READY is the outlined word of 6.9.
- Anything longer than 400 ms must show the scan bar and a noun ("LOADING STAGE", "CONNECTING"). A bare spinner is never enough.

### 6.2 Title

Frame: `mockups/title.html`. Title audit (2026-12): the game's logo is hidden under the Redesigned UI, so the overlay supplies the name. The owner chose a typeset MELEE wordmark over the game's chrome serif logo; this replaces the earlier "one lower third and nothing else" rule.

- Background: the game's own tunnel keeps running, graded into the indigo system. The game clears to black instead of its fog colour while the Redesigned UI title is on (the fog-coloured erase filled only the 4:3 frame: a grey veil with hard edges in a widescreen picture). Over it, in order: `ink-900` 44% scrim; a radial wash centred at (50% W, 44% H), rx 0.70 W, ry 0.80 H, centre `#1C2268` 16%, 54% ring `#0F1334` 50%, edge `ink-900` 92%; then the main menu's own grid (55%), vignette and registration marks, so the frame is the same on both sides of the cut. All alpha layers, no shader, full opacity on frame 0.
- Gutters: when the window is wider or taller than the picture (Auto aspect, 4:3 on a wide window), the window around the picture is `ink-900` with the same grid and a 1u `ink-500` line on each picture edge, never pure black. The main menu does the same.
- Lockup, centred: eyebrow "SUPER SMASH BROS." BC 700 44u (40u narrow), tracking 0.24em, `mist`, cap top at y 222, with a 56 x 3u `signal` rule 22u off each end. Wordmark "MELEE" in `display-xxl` (BC 900) 320u (280u narrow), tracking 0.01em, on the slant, `paper`, baseline y 548, two hard shadows: (10, 10) `blueprint`, (20, 20) `void` 55%. Tag "UNLOCKED" BC 800 40u, tracking 0.16em, `ink-900` on a 60u `paper` blade with a (8, 8) `void` 55% shadow, left edge at centre + 120u (96u narrow), top at y 530, over the baseline of the last two letters. The tag is paper, not yellow: the plate stays the only `signal` object.
- Band: full width, y 830 to 874 (44u), `ink-900` 92%, 1u `paper` 10% top line, (0, 6) `void` 55% shadow. Text 18u mono. Left at x 64: "MELEE UNLOCKED" in `paper`, an 18u rule, the version in `haze`. Right, ending at x 1856: online diamond and "ONLINE" in `paper` with the tag in `haze`; signed in but offline, a hollow diamond and "OFFLINE"; not signed in, "NOT SIGNED IN" in `haze` with no diamond.
- Plate: the signal plate of 6.3, 600 x 104u (520u narrow), centred at y 800 to 904. "PRESS START" in BC 800 68u, tracking 0.06em, `signal-ink`. With a keyboard on port 1 the prompt names the key bound to START ("PRESS ENTER"), fitted to the plate.
- Hint: the `F1` capsule and "PC SETTINGS" in `label-l` 18u `mist` at (64, 944 centre), the same glyph as the menu footer.
- No legal line on screen. The game's copyright block is hidden with its logo; the project's legal text lives in the README, not on the start screen (owner decision, title audit).
- Entrance: grade at full opacity on frame 0; the band wipes in (180 ms, `snap`); the plate scales X from 20% (`base`, `snap`, 40 ms late); each wordmark letter rises 30u out of a baseline clip (`slow`, `snap`, 24 ms stagger); the eyebrow fades in while its tracking closes from 0.34em (from 120 ms, `base`); the tag wipes in from its left edge (from 240 ms, `base`); the hint fades in (from 300 ms, `micro`). The same entrance plays when B returns from the main menu.
- Idle: every 2.4 s a 56u `paper` 55% bar crosses the plate along the slant (`swift` 600 ms), clipped to the plate and drawn under its words and bars. Nothing else in the foreground moves; the tunnel carries the idle.
- START (no added latency: the game changes scene on the press frame, and the main menu takes input at once). The title's last state rides over the main menu's first 260 ms: 0 to 80 ms the plate turns `paper` with a `signal` shadow and punches to 1.04 (`punch`, `fast`) and the wordmark's `blueprint` shadow turns `signal`, while the void blade holds; 80 to 188 ms the lockup, band and hint leave (40u up and back, opacity to 0, `exit`); 80 to 260 ms the plate returns to `signal`, drops its words in its first 80 ms and flies to the main menu's selected row (`swift`), the row's words turning `signal-ink` as it covers them, while the void blade clears left to right (`snap`). The menu draws no selection plate of its own until the title's lands.
- Input: the title takes START two frames after it appears (vanilla: 20). The game reads pads edge-triggered, so a START held from the movie skip cannot leak through. A console session, a pending or locked join and a rollback resimulation keep the vanilla 20 on every seat (the lock is simulation; the setting is each seat's own).
- Intro movie playing (`title_intro_active`): overlay hidden. The vanilla attract timeout (600 frames) and the announcer's title call stay as they are.
- Motion Reduced: every step is an 80 ms opacity change, no sheen; on START the title fades over the menu, whose plate is already in place. Off: instant, no sheen.
- 4:3: the plate is 520u wide, the wordmark 280u, the eyebrow 40u, and the band's right text drops the tag.

#### 6.2.1 Start screens (title rounds 2 to 4)

The screen above is start screen B ("Classic"). Five more were approved and ship beside it; the title shows one of them on each visit. Code: `ui_sources/redesigned/title_kit.inl` (the shared parts), one file per screen (`title_a.inl`, `title_b.inl`, `title_c4a.inl`, `title_c5a.inl`, `title_d.inl`, `title_e.inl`) and `title_pick.inl` (the pick).

- Shared by every screen: the band, the plate, the F1 hint, one idle clock (first beat at 1.0 s, then every 2.4 s; the plate's sheen 260 ms after each beat), one START exit (the plate flies into main menu row 01 over 260 ms, the void blade's edge wipes the rest away; no added input latency), and Motion Reduced and Off as in 6.2.
- Port chips (round 3): P1 to P4 sit at the band's right, before the online state. A chip is `paper` when that port has a controller, hollow when it has none, and flashes `paper` for 80 ms when one is plugged in. On START the chip of the port that pressed it turns `paper` for the hold. 4:3 drops the state words and keeps the chips. The game publishes the ports (`title_pad_mask`, `title_start_port`, snapshot version 9).
- Ticks and wipe (round 3): runway ticks on the band's top line; the START wipe's edge is a 22u `signal` stripe with a 5u `paper` hair, the same edge on every screen.
- A, "Round 2": a left lockup with a two-tone wordmark, speed streaks behind it, and shards on START. The owner accepted the two round 2 extras: the light pass that crosses the wordmark on each beat, and the extra `signal` accents (the wordmark's lower tone and the START flood). The round 2 echo outlines are not built (no cheap hollow outline path).
- B, "Classic": 6.2 as written.
- C4a, "Blade cut": three slanted blades at the right, cut from one HD fighter still, fitted to its shape. Every 4.8 s (first at 2.2 s) the next fighter in the select's order arrives with C4b's cut: a slash, a short hit-stop and the halves sliding apart. The name stands under the lockup, on its slant, and stops 48u short of the left blade (it steps down in size for a wide fighter), so it never covers the fighter or the blades.
- C5a, "Challenger": a giant void silhouette off the wordmark's axis. On each beat a band of light crosses it and shows the fighter's colours; the caption is "?? / 26 · A NEW FOE HAS APPEARED!" over CHALLENGER. START names the fighter. Mr. Game & Watch is not in its pool.
- D, "Roster wall": all 26 busts in one slanted wall in the select's order; a `signal` cursor hops twice a beat, and the fighter's name wipes in.
- E, "Now on stage": a tournament stage fills the picture down to the band, tinted and darkened, pushed in slowly; a new stage wipes in every 4.8 s. The stage fills only the part right of the lockup's panel, cropped about the render's centre, so the whole stage shows. The "NOW ON STAGE" line sits on an `ink-900` 92% blade (mist on it: 10.1:1 even over pure white). The stage is the engine's own render of the disc's stage file at 1920 x 1080, made once and kept in the disk cache.
- The pick (random-pick-spec): F1 > Redesigned UI > Title screen is Random (default) or one screen by name. Random picks on launch and on each return to the title, never the same screen twice in a row; the last one is saved (`redesigned_ui_title_last`), so a restart does not repeat it either. The next visit is picked ahead, while the menus are up, so its glyphs and art are warm on its first frame. A screen whose art is not in (no disc, HD art off, a cold cache) is not in the pool; if a visit's art is late, that visit shows A or B instead. Never a blank field, never art popping in.
- Budget: every screen under 0.5 ms and under 15k vertices a frame.
- Test switch: `MELEE_TEST_RUI_TITLE=A|B|C4a|C5a|D|E` forces a screen (fixed seed). Captures with `MELEE_TEST_RUI_FIXED_DT=1` and no switch show A.

### 6.3 Main menu tree

Frame: `mockups/main-menu.html`. Applies to Main, 1-P, VS, Regular Match, Stadium, Special Melee, Trophies, Options, Data, and the online pages (6.4).

Layout:

- Breadcrumb `mono` at (64, 44): root in `paper`, then the menus above this one in `haze`, 18u rules between. Never this menu's own name: the eyebrow says it. Status `mono` top right: online diamond, tag, version. The online menu shows no tag in the status: its card does.
- Eyebrow at (64, 196): 56u `signal` rule and the menu's name in `label-l`.
- List from y 240, rows 112u (100u when the menu has more than six rows, 84u for eight). Each row: `mono` index at x 64, name at x 132.
- Selection plate: one `signal` blade, 900u wide from x -80, row height, with a (10, 10) `signal-deep` shadow and two `signal-ink` bars (10u and 4u) near its right end.
- Caption (option C1, menu-preview round 2, 2026-12-05): the selected row's description beside the row, and nothing else. x 980, 330u wide, `body` 20/28 in `paper`, up to three lines, centred on the selected row. A 56u x 2u `signal` lead rule at x 908 to 964 sits on the centre of its first line (the same mark as the eyebrow rule). No title (the row is the title), no "02 / 05" counter (the list index already numbers the row), no list of the destination's rows (the description names them).
- No preview. The next-screen wireframe and its "FIG. 02 ... PREVIEW" caption were removed: with the peek panel's child list it showed the next menu twice beside the menu itself (Carl: "menu-ception, 3 levels of UI showing"). The stage mark went with it.
- Ghost word: the selected row's own word (`ghost_word_for`), five glyphs at most, never the name of the menu it stands in, outlined in 2u `blueprint` at 24%, standing on the floor: right edge x 1790, bottom on y 952, fitted to a 480u box (about 460u type for "1-P", about 250u for a five-glyph word). It is the only thing on the right that changes with the row besides the caption, and it never meets the caption (caption ends at x 1310).
- Footer: prompts left, current rules summary in `mono` right.

Hierarchy: selected row, then the caption, then other rows, then the ghost word, then everything else.

States:

- Idle row: `display-m` 72u, `mist` at 78%.
- Selected row: `display-l` 92u, `signal-ink`, on the plate; trailing "ENTER (A)".
- Disabled row (`menu_row_disabled_mask`): 28% opacity; selectable; the caption adds "UNAVAILABLE IN CURRENT STATE" in `mono` `haze` under the description.
- Coming soon (`menu_row_coming_soon_mask`): disabled plus an outlined "COMING SOON" blade.
- Locked or hidden (`menu_item_mask` clear): not drawn; indices do not skip.
- Row with a value (`menu_row_has_slider`): a left arrow, the value in an inverted `signal-ink` blade, a right arrow, inside the plate at its right. Arrows flash `micro` on press.
- Notice (`menu_notice`): a `warn`-edged plate under the description, with the text in `body-s`.
- Unsupported menu kinds (`menu_supported == 0`): vanilla, whole screen.

Signature: the plate. It is one object for the life of the screen; it wipes in once, then only ever travels.

4:3: the plate ends at x 760; the lead rule runs x 784 to 824 and the caption sits at x 840, 330u wide. The ghost word is not drawn.

Motion: on a row change the caption is at the new row with its new text on frame 0 (no travel, no fade); the lead rule wipes out of the plate side, `snap`, 120 ms (none in Reduced and Off). On screen entry the caption slides 36u and fades, `slow`, 60 ms delay.

### 6.4 Online menus, sign-in, search status, chat

Frame: `mockups/online.html`.

- Same skeleton as 6.3, without the ghost word, the preview and the floor: the player card and the console take the right half, and line art behind them only made noise (mockup round 1). Above the list, a two-segment blade tab for the service page (`menu_online_page`), with "Z Switch service". The service name is cut from row labels: the tab says it. A row's slider chip keeps its value. The tab sits at y 186 (52u high), so the list starts at y 272 with 100u rows and an 82u selected name. The active segment is `paper` with `void` text; switching slides the list out and in along x by 28u, `fast`.
- Rows come from `menu_row_labels`; descriptions from `menu_row_descs` under the list in `body`.
- Player card: a plate at (1010, 150), 846 x 550u, `ink-800` 92% with the 1u inner top line and a (10, 10) shadow, 32u padding (mockup round 1: it was loose type on the backdrop from y 196). Inside: avatar stand-in (150u, slanted mask, no caption), tag in `display-xl` 120u, connect code in `mono-l` with the online diamond (no code line when there is no code, or when the code is the name). The rank block is drawn only when a tier or a rating exists. The plate is as tall as what it holds: 218u with identity alone, 550u with rank and facts. Below a rule: rank name and rating in `display` 84u, last delta in an `ok` or `danger` blade, a 10u progress track to the next rank with a `signal` marker (only with live progress), then four facts in `mono` over `heading`. Signed in with live telemetry: ping, input delay ("--" in `haze` when unknown), sets today, region. Otherwise the queue overview, which is also true: service, netcode "ROLLBACK", mode (the highlighted row's label), status (READY, QUEUE or FOUND). The code line reads "<code> · SIGNED IN" when a code exists that is not the name. Rank, rating, delta and the progress track are drawn only from real data; no stand-in rank. The notice is not repeated here: the console carries it.
- Signed out: the card is replaced by one plate, "SIGN IN TO PLAY ONLINE", the notice text and the prompt that opens sign-in. Rows needing sign-in are disabled. The console is not drawn while signed out and idle. No "SIGNED OUT" label: the top bar says OFFLINE.
- Matchmaking console at (1010, 790), 846 x 150u, `ink-800` 94% with a 6u `signal` left edge. Line 1: state word in `display` 54u ("SEARCHING", "OPPONENT FOUND", "CONNECTING", "CONNECTION LOST") and elapsed time in `signal`; "B Cancel" right. Line 2: an 8u scan bar. Line 3: four steps in `mono`, the current one in `signal`. Idle and signed in: the title "MATCHMAKING CONSOLE" with the service label ("SLIPPI NETPLAY" or "YOUGAME NETPLAY"), then "READY TO QUEUE" and "Select a queue on the left to enter matchmaking." (owner, 2026-12-05: the overview was good). Signed out and idle: no console; the sign-in plate says it. The footer reads "ROLLBACK NETPLAY · F1 PC SETTINGS".
  - Found (the frame shows this state): edge and bar turn `ok` and the bar fills. The console grows upward to 846 x 216u (top at y 724; `spring-heavy`; the bottom edge does not move) so the opponent gets a line of their own. Line 1, `mono`: `ok` diamond and "OPPONENT FOUND", then "IN 0:14" in `haze`; "B Cancel" right. Line 2: "VS" in BC 900 40u `haze`, the opponent's tag in BC 800 100u sliding in from the right (`base`), then their rank in an inverted `paper` blade with the rating in `title` 30u and their connect code in `mono-l` under it; at the right end "PING TO OPPONENT" in `mono` over the value in `heading` 38u, coloured by threshold with the unit printed. Line 3: the full `ok` bar. Line 4: the four steps, finished ones in `paper`, the current one in `signal`. This is the online signature. (Mockup round 1: at 150u the tag had to share a 54u line with the timer and the cancel prompt.)
  - Error: edge turns `danger`; the bar empties; the status text from `css_online_status` is shown in full, never truncated.
- Chat (`css_online_chat`): each line is a toast (6.14) with the sender's port chip. The last three stack upward from the console.
- The same console is used on the online character select (6.6).

### 6.5 Character select

Frames: `mockups/character-select.html`, `mockups/character-select-ready.html`, `mockups/character-select-43.html`.

**Geometry decision.** The roster keeps vanilla topology (9 / 9 / 7 plus Random) and vanilla cursor-space positions; doors sit below in vanilla order with vanilla hit zones. The draft's 2x13 strip is retired. Reasons: players reach their main by a timed flick, so cursor-space positions are muscle memory; the 9-wide grid gives targets about 2.6 times the area of the 13-wide strip; and hit-testing goes back to the game's own tables, which removes a class of online-CSS risk. The overlay maps cursor space to the screen with one affine transform, so it may stretch the vanilla layout to fill 16:9, but it may not rearrange it. See section 7 for the rects the game should publish, and section 10 for the sign-off this needs.

Layout (16:9 targets; the published rects are the truth, expect a few percent of drift):

- Header y 40 to 116, three zones matching vanilla's mode, rules and back hit areas:
  - Mode: a two-segment blade tab, SINGLES / TEAMS (other modes: the mode's name in `display` 60u).
  - Rules: a blade holding `label` "RULES" and the values in `title` 34u separated by 1u rules. Values swap on frame 0. No L/R prompt: L and R do not change the rules here (owner, 2026-12-05).
  - Back: a 170u blade, "B BACK".
- Roster y 140 to 544: tiles 180 x 128u, 10u gaps, third row inset 95u. A tile is a blade in `ink-800` with a 1u `ink-500` border, the disc icon unslanted inside, and a 30u name bar (`void` 82%, `title` 19u, `mist`).
- Seam y 544 to 600: one `mono` status on a hairline, right-aligned: "WAITING FOR P2", or how to add a player when the match cannot start. No counter.
- Doors y 600 to 1004: four doors of 410u with 20u gaps (two wider doors or one, per `css_door_count`). A door is:
  - Top bar 46u, `ink-900`: port chip, kind (HMN / CPU / N/A, with a caret because it is a control), costume pips right (`costume_count` blades, current one `paper`).
  - Field 304u: port gradient (bright to deep, 168 degrees), halftone, ghost port numeral at 300u, the fighter at right (live-3d round 1, below; its fallback is the portrait, 232 x 304u with a slanted left edge), series in `label` and character name in `display-m` 78u at bottom left with a (5, 5) shadow.
  - Bottom bar 54u, `ink-900`, 3u port-colour top edge: name tag in `title` 28u with a caret; state at right in `mono`.
- Coins: 52u discs in port colour, `void` label, 4u `void` ring, 3u inner `paper` ring at 55%. Drawn at the snapshot's puck position.
- Cursors: an original low-polygon pointing glove (G Polygon, owner pick 2026-12-05): straight edges, flat planes in four tones (`paper`, `mist`, a paper/mist half tone, a mist/haze low tone) lit from the top left, a 3.5u `void` outline, a (5, 6)u `void` 45% hard shadow, and a port-colour cuff split diagonally into bright and deep. No inner lines. The fingertip is the hotspot. It leans 32 degrees left when free. While it holds the coin it is a closed fist that grips it: no finger, the index curls into the knuckle row (no thumb across the front), in the same planes and tones. The hand body and cuff stay in place, so the coin under the hotspot sits against the knuckles; the hand turns 2 degrees more (owner, 2026-12-05: the pinch was too much, and a shorter finger still read as pointing). The slanted port chip parks right of the cuff, off the tile name bars. Preview switch `MELEE_RUI_CSS_HAND` (0 arrow, 1-9 the other studies) for comparison only.
  - Under the roster the arrow goes through a per-door map (`ms::css_door_warp_px`). The game tests the door zones it publishes in `css_door_zones` (toggle, team, name tag, CPU slider) with the hand point, at vanilla positions. The map puts the tip of each zone on the part of the door that shows it: the toggle on the port chip and kind, the team zone on the rest of the top bar, the name tag or CPU slider on the bottom bar. A 0.8-unit band under the roster blends the two maps, so the arrow never jumps. Before this, one roster-wide stretch left the toggle 80u above and 140u left of its chip, and A on the chip did nothing.
  - A pad that is plugged in shows its hand while its door is N/A (the vanilla select draws it). An N/A door has no coin. A CPU coin with no fighter yet is not drawn: it rests at the game's no-icon placeholder under the roster. No glove. The chip sits beside the tail, its top left corner (40, 32)u from the tip, not under it: under the tail it covered the name bar of the tile being pointed at (mockup round 1).
- Footer prompts: A pick up / place, B take back, X Y costume. No Z prompt: Z names nothing here, and it does not start a squad while this select shows (a squad would need the vanilla select). Nothing on the right: the seam and the READY TO FIGHT band carry the status.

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
- Player-type list (`css_type_menu_door`, from `sourceport/game/include/mu_vs_cpu_picker.inc`): A on a door's HMN / CPU toggle opens it. A plate drops from that door's top bar over the field: a `mono` header "P2 PLAYER TYPE", then up to eight rows of `title` 24u in capitals (HUMAN, CPU, 20XX CPU, the pro CPUs, CLOSED), with a 3u top edge and the highlighted row in the owner's port colour. The owner's stick or D-pad moves the row, A picks, B closes; the owner's arrow is hidden while the list is open. A CPU door that plays as a pro shows the pro's name in place of "CPU" (`css_type_name`). Before this, the list opened unseen: the hand seemed stuck, and the next A picked a row nobody saw.
- Teams (`css_is_teams`): the door palette is the team's colour; the port chip still prints P1 to P4; a 46u team blade in the top bar cycles colour.
- Door open (N/A): no field colour; `ink-500` outline, hatch at 22%, ghost numeral at 14%, and a centre mark: a 68u `ink-500` outlined diamond on `ink-800` 85% with a 26u `haze` plus, drawn as shapes (owner, 2026-12-05). No words in the door: the header's N/A control is its label. How to add a player is said once, in the seam, when the match cannot start.
- Online, 1-P and training variants: `css_door_count` doors at the left; remaining width belongs to the online console (6.6) or, for 1-P modes, a plate with stock and difficulty controls drawn like the rules blade.
- MEX builds (`css_is_mex`): vanilla, whole screen.

READY TO FIGHT (`css_ready_to_fight`): a `signal` blade 50u high (y 544 to 594) across the full width in the seam, with a (0, 6) `signal-deep` shadow, so blade and shadow fill the 56u seam exactly (mockup round 1: at 58u the blade and its shadow ran 8u into the doors' top bars); a ribbon of 26u stripes in each locked port's colour at its left, "READY TO FIGHT" in BC 900 54u `signal-ink`, "PRESS START" at the right. It wipes in from the left (`base`, `snap`); the roster drops to 55% opacity on the same frame. It covers no tile and no door control. START works from frame 0.

Signature: the doors. Port colour is used at full strength here and nowhere else in the menus. Live-3d round 1: the fighter standing in its door, rim-lit in that colour, is part of the signature.

4:3 (frame: `mockups/character-select-43.html`): 60u margins; tiles 140u wide with 7u gaps (an even width keeps the sheared edges on pixels), third row inset 74u; doors 318u with 16u gaps; the header's rules blade drops the word "Adjust" and keeps the L and R glyphs; long tile names and door names fit by shrinking ("MR. GAME & WATCH" at 16u, "JIGGLYPUFF" at 62u); the CPU bar keeps its `ok` diamond and drops the word "LOCKED"; the fighter's window (and the fallback portrait) keeps its size and moves to the door's right edge.

### 6.6 Online character select

- One local door at the left (two for doubles), as 6.5.
- The remaining width holds, top to bottom: mode title from `css_online_mode` in `display` 60u; the matchmaking console of 6.4 fed by `css_online_status` and `css_online_searching`; an opponent card once `css_online_opp_tag` is set (their port colour, tag in `display` 84u, rank from `css_online_rank`, connect code in `mono-l`); chat toasts; and, when `css_online_can_warmup`, a prompt "Hold L + R: Warm up".
- Rank change on returning from a set: the rating counts in fixed tabular cells from old to new over 700 ms (`signature`; this is a display of a change that already happened, so it is allowed to count), then the delta blade pops (`punch`).
- The roster stays interactive unless the game locks it; a locked roster drops to 55%.

### 6.7 Stage select

Frame: `mockups/stage-select.html`.

Unlike the roster, the stage layout is rearranged, because here grouping makes the common choice faster: the legal stages become seven large adjacent targets.

Layout:

- Full-bleed **stage picture** of the hovered stage (live-3d round 1): the stage as the game's own engine draws it, stage only, at the window's resolution (3.8; `live-3d.md` section 4). It is composed for this screen: the stage's ledge line is centred on (1330, 322), at 4.4u per world unit for every stage that fits (so the legal stages can be compared by eye, like the schematic) and scaled down to fit the clear area (x 880 to 1880, y 110 to 470) for those that do not.
- The grade: a horizontal `void` gradient from 94% at the left edge through 80% at x 576 to 0% at x 1075, and a vertical one from 97% at the bottom through 90% at y 605 to 0% at y 454. The upper right is left clear. The blueprint grid (35%) is drawn only where the grade is, never over the clear picture.
- The picture is a still. It swaps on frame 0 with the hover and breathes by 4% (4.5), about the stage's centre. Fallback, when there is no picture for a stage: the enlarged disc preview under the same grade (3.8).
- Breadcrumb top left. Tools top right as blades: "X Strike", "Y Frozen Stadium" (shown only when `sss_strike_enabled` / `sss_frozen_toggle_enabled`).
- Hero block at (110, 150), 900u wide: legality chip (`signal` "STARTER", `paper` "COUNTERPICK", outlined "CASUAL") and a `mono` count; stage name in `display-xl` 168u with a (8, 8) shadow; a `signal` rule and the origin in `label-l`. Under them, side by side from y 392: four facts in a 2 x 2 block at x 110 (`mono` over `heading` 34u: ledge to ledge, platforms, ceiling, side blast zone), and the schematic.
- Schematic at (478, 392), 532 x 156u (live-3d round 1: it was a 720 x 410u panel at the top right, exactly where the stage now stands; it moves under the name and becomes a section drawing): `ink-900` 72%, 1u `blueprint` border. Inside: quarter grid; the stage body in 3u `paper` with a `blueprint` 18% fill; platforms in 4u `signal`; ledges as `paper` dots; one dimension line and its value in `mono` `haze`. The blast-zone rectangle is gone from the drawing: the ceiling and side blast values are in the facts beside it. One world unit is 1.6u for every stage, so stages can be compared by eye. The drawing has no caption and no scale note.
- Group headers at y 572 in `mono`: RANDOM, STARTERS, COUNTERPICK.
- Legal strip y 598 to 784: seven cards of 228 x 186u, 12u gaps, 28u between groups. A card is a blade with a 146u preview and a 40u name bar (`title` 24u). Live-3d round 1: card previews are the quarter-size copies of the stage pictures, cropped on the stage; the small blades below use the same copies.
- "ALL STAGES" header at y 806; below, two rows of 132 x 66u blades (12 and 11, second row inset 70u), 10u gaps. Their previews are drawn at 60% brightness and 55% saturation and return to full on hover, so the legal strip is the only bright row on the screen (mockup round 1: at 86% opacity the second-class stages were as loud as the legal ones).
- Cursor: a 56u reticle, `paper` cross with a `signal` ring, outlined, drawn at the snapshot position.
- Footer prompts; right `mono` summary of rules and characters.

The normalised rects in `mu_redesigned_ui.h` change to match (they already drive both hit-testing and drawing): primary `nx 0.0573 to 0.9427`, `ny 0.5537 to 0.7259`, inner gap `0.00625`, group gap `0.0146`; secondary `ny 0.7741 to 0.9056`.

States:

- Card idle; hovered (lifts 10u, 4u `signal` inner border, (10, 10) shadow, name bar inverts to `signal`, shows the A glyph); the hero block and schematic follow the hover on frame 0.
- Struck (`sss_struck_mask`): preview desaturated at 45% brightness, an 8u `danger` slash at -32 degrees with a 3u `void` edge, "STRUCK" chip, name struck through. Strike animation: slash draws across in `fast`, card drops 4u and returns.
- Locked (`sss_unlocked_mask` clear): hatch, no art.
- Frozen Stadium (`sss_frozen_stadium`): a `frost` "FROZEN" chip on the card; the tool blade takes a 2u `frost` border.
- No hover (`sss_hover_valid == 0`): the hero block shows "SELECT A STAGE" and nothing else: no origin line, no facts, no schematic.
- Random hovered: hero name "RANDOM"; the schematic cycles the legal stages' outlines every 400 ms with no tween.
- Confirmed (`sss_confirmed`): the card flashes `paper` (`micro`), then everything but the full-bleed preview leaves in 80 ms and the load band of 6.1 wipes in.
- Online: a chip under the tools says whose pick it is, with the remaining time in tabular cells when the game provides it.
- MEX builds: vanilla.

Signature: the schematic. On each hover the body and platforms draw on over 700 ms (`swift`, stroke-dash reveal) while the numbers are already in place. A fast-moving cursor restarts the draw without flicker; with reduced motion it appears complete. Live-3d round 1: it is now read against the stage itself, the drawing at the left and the real thing at the right, both changing on the same frame.

Schematic data: phase 2 ships a hand table of line segments for the seven legal stages, taken from the decomp's stage data and verified there (the numbers in the style frame are illustrative). Other stages show the blast-zone frame and "NO SCHEMATIC". Phase 5 may publish live collision instead.

4:3: stage name at 120u; the picture's ledge line is centred on (1040, 300) at 3.3u per unit (the same file, scaled by 0.75) and the left gradient ends at x 800; the facts stay 2 x 2 and the schematic is 420 x 140u at (400, 356), at 1.2u per unit; cards about 168u wide.

### 6.8 Ranked set screen, rank reveal, VS splash

These are drawn natively today by `mu_ranked_setup.c`, `mu_ranked_reveal.c`, `mu_ranked_rank.c` and `mu_slippi_splash.c`. They need their own snapshot block (section 7) and stay vanilla until it exists.

- **Set screen (strikes and picks).** Top: both players as facing doors (6.5 anatomy, 520u wide) with set pips between them and "GAME 2 · BEST OF 3" in `mono`. Middle: the legal strip of 6.7, larger (cards 300u). Bottom: one instruction line in `display` 54u that always names who acts ("ROOK STRIKES 1 STAGE") and a countdown in tabular cells; under 10 s it turns `warn`, under 5 s `danger` with a per-second 1.12 scale tick. The active player's door has a 6u `signal` edge; the waiting player's door is at 70%. Strikes use the 6.7 struck state in the striker's port colour. The picked stage ends with the 6.1 load band.
- **Rank reveal.** The player card of 6.4, centred, 1.2x. Rating counts as in 6.6. A rank change swaps the rank name with a slanted wipe in `signal` (up) or `haze` (down), then holds. Skippable from frame 0.
- **VS splash.** Two full-height port blades meeting on a `paper` 18u diagonal, each with its ghost numeral, the fighter (live-3d round 1: the live model of 6.5, 620u high, rim-lit in the blade's colour, holding the first frame of its idle pose while the blades slide and playing once they stop; fallback, the portrait), character name in `display-xl` 200u and tag. "VS" at the centre in BC 900 220u `paper` with a `void` outline. Blades slide in from their sides (`slow`, `snap`) and stop with a 6u overshoot. It lasts exactly as long as the game holds the scene.

### 6.9 Match banners

Frames: `mockups/hud.html#ready`, `#go`, `#intro`. Driven by `match_banner` and `match_banner_frame`; timings below are in game frames at 60 Hz. Hidden entirely when `MU_RUI_HUD_PREF_NO_GO_TEXT` is set.

Banner B, "Open Call" (2026-12-05; Carl: the old 200u band was "too heavy and obstructs people's view"). No backing at all: every banner is outlined type with a hard shadow, built like the damage digits, in the strip between the timer (y 30 to 98) and the fighters, y 112 to 280. Nothing is drawn below y 280 except GAME!'s winner chip once play has stopped. Input is never blocked; every call is at full strength on its frame 0 in every motion mode.

- **READY**: "READY" in BC 800 112u, `paper`, tracking 0.14em, 6u `void` outline, (6, 6) hard shadow, centred, baseline y 212 (cap top y 134). A port tick each side, 44u from the word: cap height, 40u solid, 8u gap, 8u stripe (the stripe nearest the word), 3u `void` outline, (6, 6) shadow, in each side's port colour (1v1: P1 left, P2 right; otherwise `paper`). The ticks are the old band's end-caps, moved to the word. In (Full): the word is at full alpha on frame 0 at tracking 0.40em, closing to 0.14em by frame 11 (`snap`); the ticks ride its ends. Reduced and Off: at rest on frame 0. 4:3: unchanged.
- **GO!**: BC 900 200u (`display-call`), `signal`, 8u `void` outline, (8, 8) shadow, centred, cap box y 126 to 266. The outline is the visible width outside the glyph and always equals the shadow offset (the same rule as the damage digits: 6u and (6, 6)). 4:3, and any match with more than two players (a fighter can stand on a high platform under the timer): 160u type, 6u outline, (6, 6) shadow, cap box y 126 to 238. On GO's frame 0 the READY word is gone; the ticks travel 60u outward and fade over frames 0 to 6 (`exit`). Full: GO! at scale 1.5, 1.0 by frame 7 (`snap`); holds to frame 22; leaves by frame 30 sliding 60u along the slant, scaling to 1.06 and fading (`exit`). Reduced: GO! at rest on frame 0, the ticks fade in place over 5 frames, GO! fades over frames 25 to 30. Off: GO! at rest on frame 0, no ticks, gone at frame 30. Never on screen past frame 30.
- **GAME!**: the GO! construction in `paper`, same size and cap box, with a 10u underline (8u at 160u) 10u below the baseline in the winner's port colour (team colour in teams; a CPU winner uses its port colour, never gray) when the winner can be read from the snapshot. The underline is a blade with a 3u `void` outline, as wide as the word. A tag-style chip, 32u high and outlined (26u at 160u), is docked at the underline's left end with the winner's port label ("P1", "CP3", or the team name), because colour alone fails the grayscale test of principle 3. Frame 0 at scale 1.5 in Full, at rest otherwise. Holds as long as the game holds.
- **TIME!**: as GAME!, without an underline and with nothing beneath it. (Round 1 removed the 96u timer digits: at TIME! they can only read 00:00.00, and the timer at the top already says so.)
- **SUDDEN DEATH**: the READY construction, "SUDDEN DEATH" (about 980u wide), with `danger` ticks hatched in `void`. A long word never opens its tracking wider than the picture holds (4:3).
- **COMPLETE / FAILURE** (1-P): the READY construction with `ok` or `danger` ticks.
- Final five seconds: the timer does its per-second tick (6.10); no giant numerals over the playfield.

### 6.10 Match HUD

Frames: `mockups/hud.html`, `#bright`, `#four bright`.

**Position.** Bottom of the frame, as in every Smash game. What changes is the horizontal layout for two players.

- **1v1: the centre console.** The two plates sit back to back at the bottom centre, mirrored: P1 right-aligned with its inner edge at `x = 960 - 56`, P2 left-aligned from `x = 960 + 56`. Both percents fall inside one glance, and the bottom corners, where ledges and recoveries happen, are left clear. Vanilla puts both players in the left half.
- **3 or 4 players (free-for-all)**: one plate per port in port order at four equal columns (left edges at `150 + 440k` u), scaled 0.8, all left-aligned.
- **Teams**: same columns; plates take team colours. Port order is kept so nobody's plate moves.
- **Lower player counts in 4-slot modes**: empty ports leave empty columns.

**Plate anatomy** (1v1 sizes; the whole plate is sheared by `S`; bottom edge 40u above the picture bottom):

1. Stock row, 40u high: disc stock icons at 34u, 8u gaps, 3u `void` ring. Aligned to the plate's inner edge. More than five stocks: one icon, "x" and the count in `title` 28u, outlined.
2. Damage, `damage` role: BC 800 140u, 0.47em cells, percent sign at 66u, fill from the ramp, 6u `void` outline, (6, 6) shadow.
3. Tag, 34u high, 10u below: a port-colour segment with the port label in BC 800 24u `void`, joined to an `ink-900` 94% segment with the name in BC 700 24u `paper` and a 3u port-colour bottom edge. The whole tag (both segments and the last-stock cap) carries a 3u hard `void` outline, like every other mark over the game. **The port segment sits at the plate's anchor edge**: the inner edge in the console (P1 reads `NAME | P1`, P2 reads `P2 | NAME`, so the two port chips face each other across the centre and never move when a name changes length), the left edge in columns. CPU: the segment keeps the port colour (team colour in teams) and reads "CPU"; the name reads "LV 9".

No panel, card or scrim sits behind a plate.

**Layer order over the game** (round 2), bottom to top: lens rings and their docked chips, over-fighter chips, timer, plates, delta chips, banners, pause. A chip never covers the timer or a plate.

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

**Last stock.** A 44u hatched end-cap in the port colour joins the tag at the end away from the port segment: 5u `void` stripes on an 11u pitch, closed by a solid 8u port-colour band at its far end (round 2, was 5u), inside the tag's 3u `void` outline. The tag's 3u port-colour bottom edge runs on under the cap to the band, so the stripes hang from a rail and the cap reads as one comb even where the outline is black on black. Static. The first time it applies, "LAST STOCK" appears 8u above the stock row in `label-l`, `paper`, outlined, for 600 ms (`paper`, not `danger`: red would read as P1's).

**Eliminated.** The whole plate (digits, tag and outline together) drops to 28% and its stock row empties. In teams it stays in place.

**Nana.** With `MU_RUI_HUD_PREF_NANA_PERCENT` and `nana_damage >= 0`, a second value in BC 800 56u sits beside the tag on the outer side, labelled "NANA" in `label`, same ramp and outline.

**Over-fighter tags.** A slanted port-colour chip, BC 800 22u `void`, 3u `void` ring, 7u pointer beneath, positioned from `tag_x`, `tag_y`. Shows the nickname when the preference is on, otherwise the port label. A CPU's chip is in its port colour and reads "CPU"; when two or more CPUs are in the match it reads "CP1" to "CP4". Hidden when `tag_visible` is 0.

**Off-screen fighters** (round 2, replaces the chevron). The game's own lens picture is kept; its ring and arrows are hidden. We draw one mark: a 3u `void` plus 6u port-colour ring on the lens (centre and radius from the snapshot) and the port chip docked to it, overlapping the ring by 4u, on the side away from the screen edge. Keep-out (round 3, replaces the per-plate rects of round 2, which needed overlay geometry inside the game): two constants, the same in every layout and aspect. **Bottom:** the ring's outer edge never goes below y 800, anywhere along the bottom edge, so a lens never enters the HUD band. **Top:** while the lens centre is within 190u of the frame's centre line, the ring's outer edge never goes above y 110, so it clears the timer. The shim clamps the lens centre to these lines (display only; the fighter's real position is untouched). The round-2 draw order (plates, stock rows and timer above the lens) stays as the safety net but is not the mechanism: round 3 showed a stock icon on the lens fighter's face and the fighter hidden behind its own digits. The chip docks on the side away from the HUD. The lens radius may be a measured constant only while a capture with the game's widescreen option shows ring and lens within 2u; otherwise the game publishes it. Round 4: for the top line's 190u window the shim takes Melee's 73:60 picture and stretched pictures as 4:3 (the window is then 173u wide in the 73:60 picture and wider when stretched); that is accepted, because the timer ends at y 95u and the lens at the game's own top position already clears it. **The lens picture is part of the mark on every backend.** Where a backend cannot draw the game's lens picture, the overlay fills the ring with an `ink-900` disc and the fighter's stock icon at 68u (sharp-bilinear, 3.8); a ring around the bare stage is never shown. With the camera at its lowest the y 800 floor puts the lens at the height of a fighter standing on the main platform; that trade is decision 8 in section 10.

**Set score** (ranked, when published): diamonds of 14u in two columns either side of the centre line between the plates. Each column has `ceil(best_of / 2)` slots, filled bottom-up in that side's port colour as games are won, hollow (2u `paper` 40% outline) until then (round 2: one mixed column did not read as a score).

**Preferences honoured**: hide percents, hide emblems, no GO text, HUD fade, Nana percent, PAL stock icons, nicknames, stock scale, damage scale. HUD fade lowers a plate to 35% while its own fighter is within its bounds, with `fast` in and out.

**Series emblems** are not drawn by default. If the preference asks for them and the disc provides them, they sit behind the digits at 16% in `paper`.

**Legibility over every stage.** The 6u outline and the hard shadow are the mechanism. Acceptance is by capture on Fountain of Dreams (bright floor), Yoshi's Story (saturated), Pokemon Stadium (busy), Final Destination (dark), Brinstar (red) and Dream Land, at 0%, 60%, 120% and 180%. No per-stage tuning and no backing panels.

**Gutter layout** (optional, phase 5): when the game is 4:3 inside a 16:9 window, the 240u gutters can hold the plates as vertical cards (portrait, tag, digits at 112u, stocks), leaving the game frame untouched, as on a tournament stream. Off by default.

4:3: nothing changes for 1v1; four-player columns start at `60 + 345k` u at scale 0.72.

### 6.11 Pause

Frame: `mockups/pause.html`. Shown when `match_paused`; hidden while `match_pause_hud_hidden`.

**Melee's pause is not a menu.** There is no cursor: START continues, L R A START ends the match, the stick moves the camera, Z hides the HUD or retries. Round 1 showed that a highlighted row over three rows that cannot be reached is a lie, so the pause is a **command sheet**: every row is an action with its own buttons printed beside it. Nothing on it looks selectable.

- Scrim: `void` 58%, in over `fast`. The HUD and the timer are drawn above the scrim and above the blade at full strength, frozen.
- Viewfinder: four 64u corner brackets, 4u `paper`, inset 44u, scaling from 1.05 to 1 with `snap` over `base`. Top right: two pause bars and `mono-l` "FRAME n". This is the signature; it says what Melee's pause is, a camera.
- Blade: from the left edge, 760u wide at mid-height (about 665u at the bottom edge, 855u at the top), `ink-900` 95%, with a 14u edge in the pauser's port colour and the blueprint grid at 50%. Slides in from the left (`base`, `snap`). Round 2: the slide starts 40% in, and everything on the blade is clipped to the blade's current shape on every frame of the open and the close, so no word is ever drawn on the bare picture; the title and the Continue plate are at full opacity from frame 0.
- On the blade from (110, 150): the pauser's chip (none when the pauser is unknown); "PAUSED" in `display-xl` 150u.
- Rows of 84u from y 362. Each row is an action name at x 110 and its buttons right-aligned at x 630. There are no index numbers. Only rows the game allows are drawn; the rest are left out and the rows below move up.
  1. **Continue**: the primary action. A plate in the pauser's port colour with a (8, 8) deep-colour shadow, name in BC 800 68u `void`, the START capsule at the right in `void`. The plate never moves.
  2. **Camera** (pause flag 4): BC 700 56u `mist`; the C glyph and "ROTATE" in `label`.
  3. **Hide HUD** (pause flag 2), or **Retry** when `match_pause_z_is_retry`: BC 700 56u `mist`; the Z glyph, with "HOLD" in `label` for Hide HUD.
  4. **Quit match** (pause flag 1): BC 700 56u `danger`; the L R A START glyphs.
- There is no separate legend: the rows are the legend.
- If a build ever publishes a real pause cursor (`match_pause_has_cursor`), the plate follows it with `spring-ui` and the selected row takes the plate's style on frame 0. Without that flag the plate stays on Continue.
- While the camera is being moved (stick or C-stick held), the blade slides out (`base` x 0.6, `exit`) and returns 400 ms after the stick is released; brackets and the readout stay. This needs the stick state in the snapshot; until it is published the blade stays.
- Training pause (`match_is_training_pause`): the same blade, wider (900u), with the training options as rows that carry values in the 6.3 slider style. This one is a real menu and has a cursor. Round 2: row names and values are the game's own words in the game's order, transcribed from its textures and proven by a vanilla capture of every value (abbreviations spelled out: "CP" becomes "CPU"; no value may repeat its row's name). Values are BC 800 32u with 14u arrows, and stay 32u on 4:3 while the names scale by 0.8 (round 3: the value is what is being changed). Round 3: the CPU DAMAGE value carries a percent sign at 0.6 of the value size ("0%", "999%"), the one departure from the game's print, because damage is written with its sign everywhere else in this UI and the plate beside the menu changes with it. The transcription lives in `training-wording.md` (camera values are NORMAL, ZOOM, FREE). The cursor plate follows the 4.7 split-colour rule. Because it is a menu, one legend line sits at the blade's foot above y 800: select, change, confirm, close, in `label` with glyphs at 1.0. The host's practice hint is hidden while the game is paused.
- No pauser known (`match_pauser < 0`): the edge and plate are `paper`.
- Unpause: everything leaves in 100 ms; the game is live on frame 0.
- **HUD and blade.** With three-digit damage, with columns and with four players, a plate can sit on the blade. That is allowed: plates always draw above the blade, and nothing on the blade may be placed in the HUD band (below y 820u). Round 2: inside the HUD band the blade's 14u edge is drawn in `void`, cut on a horizontal at y 820, so no digit ever sits on a saturated stripe. When any plate comes within 12u of a bottom viewfinder bracket, both bottom brackets rise so their corner sits at y 800.

4:3: the frame is 1440u wide, the console sits at its centre and the timer starts at x 622, so the blade narrows to **400u at the bottom edge** (590u at the top). Its edge then passes left of the timer and left of a two-digit console plate, and the fighters at the centre of the frozen frame stay visible. Content starts at x 60 and everything on the blade scales by 0.8 (PAUSED 120u, rows 68u, names 46u and 56u; glyphs stay at 1.0, round 2, because at 0.85 the capsule captions fell to 8 px). A capsule caption is never under 12u cap height, and the START capsule on the Continue plate is solid `void` with port-colour text. The buttons of a row are right-aligned 40u inside the blade's edge at that row, so their right ends lie on one line parallel to the edge (within 2u at every captured resolution, 1080p, 1440p and 4K; round 3); a name shrinks to fit before it comes within 24u of its buttons.

### 6.12 Results

Frame: `mockups/results.html`. Needs the results block of section 7; vanilla until then.

- Winner blade: a full-height blade in the winner's port gradient covering roughly the left 46% at the base, with a `paper` 18u edge and a `void` shadow beyond it, halftone, and a ghost "1" at 1180u. Wipes in from the left over `slow`.
- On it: `mono` meta line at the top ("GAME SET", stage, duration, mode); the winner (live-3d round 1: the game's own results scene already draws the winner in its victory pose; that draw is passed through as a texture and placed on the blade, 700u high, behind the name, with the hard shadow of 6.5; no rim light is added, the pose and the lighting are the game's; fallback, the portrait at 2x in a slanted mask); "WINNER" in BC 800 44u tracked 0.22em `void`; the character name in `display-xl` 300u `paper` with a (12, 12) shadow, fitted to 780u; a tag row (port in `void` blade; the name in a `paper` blade only when it differs from the big name) and the stocks left.
- Right column from x 1150: set pips and rating delta when ranked; "RESULTS" in `display` 96u; one row per player in placing order (108u: a 96u place block in the port colour with the numeral in BC 900 84u, stock icon, name in BC 800 44u over a `mono` line that prints the port, and the fighter only when the name is a tag, stocks kept and lost at the right); each row carries KO, FALL, SD and DMG columns, for two to four players. One table: no head-to-head bars.
- Teams: the blade is the winning team's colour and names both players; rows group by team.
- No contest: the blade is `ink-700`, the word is "NO CONTEST", there is no numeral.
- Sequence: blade 0 ms; winner (or portrait) 120 ms; label 140; name 180; tag 240; right column 200 to 380. A or START skips to the end state on the first press and continues on the second; nothing delays the first press being accepted.
- 1-P results (Classic, Adventure, All-Star, Stadium records) keep vanilla in this round.

Signature: the winner blade.

### 6.13 F1 PC Settings

- Tokens only. Window `ink-900` 97%, 0 radius, 1u `ink-500` border, (10, 10) hard shadow.
- Header: "PC SETTINGS" in `heading` 40u slanted. No breadcrumb and no page heading: the lit rail tab names the page. Left rail of sections in `title` 26u; the active one on a `signal` plate with `signal-ink` text.
- Controls: toggle is a 44 x 22u blade track (`ink-700` off, `signal` on) with a `paper` blade thumb; slider is an 8u `ink-700` track with a `paper` fill and a 4u `signal` marker, value in tabular cells at the right; dropdown is a plate with a caret; buttons are blades (`paper` primary, outlined secondary, `danger` destructive).
- Focus ring: 2u `signal`, 2u outside. Disabled: 35% opacity.
- Body text Barlow 500 at 16 px minimum; settings are read at desk distance and must not be condensed.
- The Redesigned UI section gains: Motion (Full / Reduced / Off), Damage delta chip, HUD layout (Console / Classic columns / Gutter when available), Colour-blind port palette.
- The 320x240 preview thumbnail in `menu_previews/assets/redesigned.png` is regenerated from the new theme.

### 6.14 Toasts and notifications

Shown in `mockups/online.html`.

- Stack at the top right, 64u from the edges, 520u wide, newest on top, at most three; older ones leave early.
- A toast is an `ink-800` 96% plate with a 6u left edge in the owner's colour (a player's port colour, or `signal`, `ok`, `warn`, `danger`), a (8, 8) shadow, an optional chip, a title in `title` 26u, one or two lines of `body-s`, an optional prompt at the right, and a 3u life bar along the bottom that drains linearly.
- In: slides from the right edge, `base`, `snap`. Out: 40u right and fade, 110 ms. Default life 5 s; errors stay until dismissed or resolved.
- Toasts never take focus and never cover the HUD plates or the timer. During a match they are limited to one line and sit under the timer, 360u wide.
- Existing host toasts (friends, invites, practice, replay) adopt this component.

### 6.15 Other host overlays

`net_overlay`, `replay_bar`, `replay_hud`, `training_overlay`, `practice_menu`, `signin_overlay`, `arena_panel`, `phob_menu`, `lab_view`, `coming_soon_overlay`. When Redesigned UI is on they take the 6.13 control set and these tokens: `mono` for readouts, tabular cells for every number, port chips for players, blades for buttons. Net stats in a match are one `mono` line under the timer ("28 MS · 2F · RB 1"), outlined, turning `warn` or `danger` by threshold with the word changing too ("UNSTABLE"). No layout redesign in this round.

### 6.16 Surfaces the current code does not cover

All of these fall back to vanilla, whole screen, until listed in a phase: rules and item switch, name entry and connect-code entry, tournament mode, event match select, trophy gallery, lottery and collection, sound test, VS records, snapshots, archives, language, erase data, memory-card prompts, "challenger approaching" and unlock notices, Classic / Adventure / All-Star interstitials, Target Test, Home-Run Contest and Multi-Man HUD extras, coin and bonus mode scoring, the debug menu, and (round 3) the Training mode live panel (the "TRAINING MODE" mark and the Speed, Enemy, Damage, Consecutive Hits and Total Damage boxes). A mode's HUD extras listed here may stay vanilla over the redesigned plates without triggering the mixed-chrome cap, as long as they show nothing the redesigned HUD also shows; the Training live panel is restyled with the host's `training_overlay` hint in P3. Of these, name entry (it is on the path to every online session) and the rules screens come first.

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

Scores are given per surface and then combined. A reviewer needs, for each surface: a 1920x1080 capture and a 1440x1080 capture of every state named in section 6; for anything that moves, a frame strip at 60 Hz from the trigger frame to rest; for the HUD, the six-stage, four-percent matrix of 6.10. Captures come from `redesigned_ui_test --render-previews` and from the running game. A surface with missing evidence scores 0 on the affected category.

**Budget evidence** (round 4). Every frame of every run in a capture set counts, not only the frames of a shot; `tools/rui_measure.py budget <set>` reads them all. A frame over budget is scored when the same event and frame offset (the n-th frame after a banner starts, a pause opens, a screen is entered) is over in two or more runs of a set. A single frame over budget whose state and vertex count equal the frame before it, in one run only, is read as preemption by the capture machine: it is listed and not scored. Captures are taken on every backend the capture tool offers; a state that differs between backends is scored on the worst one.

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
18. **DECIDED 2026-11-28 by Carl: zero performance impact, perfectly optimized.** Carl's words: "these upgrades should have zero impact on the performance we need to make sure we have perfectly optimized implementation as well". This replaces the L-B0 ruling that allowed 0.6 ms CPU per playing fighter and 2.0 ms for four. Working reading until the director restates the budget: no Redesigned UI or live-3D work on the simulation thread beyond a few microseconds; no frame of the game ever later than with every upgrade off (frame pacing, input latency and the 60 Hz deadline identical by measurement); the remaining cost is driven to the measurable floor, every reduction the review named is done, not held in reserve, and any cost left is justified line by line. This applies to every Redesigned UI surface, not only live 3D.
