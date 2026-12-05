# Mockup round 2: design review

2026-11-29. Reviewer: design critic (did not draw the frames). Subject: `docs/redesigned-ui/mockups/` at commit `136ac0db`, 30 frames, read against `DIRECTION.md` (principles 2, tokens 3, motion 4, surfaces 6.1 to 6.18, rubric 9, decisions 10).

How it was read: every HTML frame and the shared CSS and JS; every JPEG in `renders/`; a fresh headless render of all 30 frames to PNG (`render.ps1 -Out <scratch>`), compared with the committed JPEGs (mean difference 0.6 to 2.1 per channel, JPEG noise only, so **the renders are current**); crops at 2x to 4x of the HUD plates, the timer, the doors, the stage cards, the loading band, the results blade and the pause edge.

## 1. Verdict

**Not yet the visual truth. Frame mean 89.5; weighted by section 9, 88.8; capped at 80 because surfaces are missing.** No frame reaches 95.

What is right: the system holds. Thirty frames, one slant, one plate, one set of tokens, no glow, no radius, no stray gradient. The round-2 screens (online select, ranked set, VS splash, rank reveal) are the boldest and best composed in the set, and the opponent's hidden-pick door is a real idea. The HUD survives the white stage with the same assets.

What keeps it under 95:

1. **Coverage.** Each surface is drawn in one or two states. Section 6 lists about 150 states; about 45 are drawn. Thirteen 4:3 layouts are written and one is drawn. Whole surfaces have no frame (section 4 of this review). The brief is "every surface of the game's UI"; the set covers the main path of a ranked 1v1 and little beside it.
2. **Frames that contradict the text or each other.** Results still shows the round-1 portrait card where the text asks for the winner's figure; the Training pause shows stocks, a match damage value and no Training panel; READY and GO are drawn over a match already in progress; the toast stack is drawn over a main menu with its peek panel removed.
3. **Collisions nobody has drawn.** The pause blade's port edge runs through the timer. The in-match toast, the net stats line (6.15) and the Training counters (6.18) all claim the strip under the timer. The Training pause blade covers the Training counters. The toast stack covers the select screens' header and first roster row.
4. **Melee DNA is thinner than the brief asks.** Carl named stock icons, series emblems, portraits and port colours. Port colours are superb. Series emblems appear in none of the 30 frames (the series is a text label). Stock icons are bare rings, so the treatment of real 24 px pixel art on the void disc is untested. Roster tiles are 26 identical busts.
5. **Three motion rules contradict each other** (section 5, item 13).

## 2. Scores

Rubric of section 9 adapted to a style frame. L legibility and hierarchy 20; S system fidelity 15; C layout and composition 15; M motion as written for the frame 15; I Melee identity 10; St state coverage 10 (scored per surface: the share of the states section 6 lists for that surface that any frame draws, so sibling frames share it); Cr craft 10; F feasibility inside section 5 and decision 18, 5.

| Frame (render) | L | S | C | M | I | St | Cr | F | Total |
|---|---|---|---|---|---|---|---|---|---|
| title | 18 | 15 | 13 | 13 | 7 | 6 | 9 | 5 | **86** |
| main-menu | 19 | 15 | 12 | 14 | 10 | 6 | 9 | 4 | **89** |
| online | 18 | 15 | 12 | 14 | 8 | 6 | 9 | 5 | **87** |
| css-choosing | 18 | 15 | 15 | 13 | 8 | 6 | 9 | 4 | **88** |
| css-ready | 19 | 15 | 15 | 15 | 8 | 6 | 9 | 4 | **91** |
| css-43 | 18 | 15 | 14 | 13 | 8 | 6 | 9 | 4 | **87** |
| online-css-found | 19 | 15 | 15 | 15 | 9 | 6 | 9 | 4 | **92** |
| online-css-searching | 19 | 15 | 15 | 15 | 9 | 6 | 8 | 4 | **91** |
| name-entry | 19 | 15 | 14 | 15 | 8 | 6 | 10 | 5 | **92** |
| name-entry-code | 19 | 15 | 13 | 15 | 8 | 6 | 10 | 5 | **91** |
| ranked-set | 20 | 15 | 14 | 15 | 9 | 5 | 9 | 4 | **91** |
| vs-splash | 19 | 15 | 14 | 15 | 10 | 6 | 9 | 4 | **92** |
| sss | 17 | 15 | 14 | 13 | 9 | 6 | 9 | 4 | **87** |
| loading | 19 | 13 | 12 | 15 | 8 | 6 | 8 | 5 | **86** |
| hud-1v1-dark | 19 | 14 | 14 | 15 | 8 | 5 | 9 | 5 | **89** |
| hud-1v1-bright | 19 | 14 | 14 | 15 | 8 | 5 | 9 | 5 | **89** |
| hud-4p-teams | 18 | 14 | 15 | 15 | 8 | 5 | 9 | 5 | **89** |
| hud-ready | 20 | 15 | 15 | 15 | 9 | 6 | 8 | 5 | **93** |
| hud-go | 20 | 15 | 13 | 15 | 9 | 6 | 8 | 5 | **91** |
| hud-game | 20 | 15 | 14 | 15 | 9 | 6 | 9 | 5 | **93** |
| training | 19 | 15 | 13 | 15 | 8 | 6 | 9 | 5 | **90** |
| training-bright | 19 | 15 | 13 | 15 | 8 | 6 | 9 | 5 | **90** |
| pause | 18 | 13 | 14 | 15 | 10 | 6 | 9 | 5 | **90** |
| pause-training | 17 | 14 | 11 | 15 | 9 | 6 | 8 | 5 | **85** |
| results | 17 | 12 | 12 | 15 | 9 | 5 | 8 | 5 | **83** |
| rank-reveal | 20 | 15 | 15 | 12 | 9 | 5 | 10 | 5 | **91** |
| settings | 20 | 15 | 14 | 15 | 7 | 5 | 10 | 5 | **91** |
| toasts | 19 | 15 | 12 | 15 | 7 | 7 | 9 | 5 | **89** |
| toasts-match | 19 | 15 | 12 | 15 | 7 | 7 | 10 | 5 | **90** |
| toasts-sheet | 19 | 15 | 13 | 15 | 7 | 8 | 10 | 5 | **92** |

By surface, with the weights of section 9:

| Surface | Weight | Frames | Mean |
|---|---|---|---|
| Match HUD (with the Training panel) | 25 | 5 | 89.4 |
| Character select (with online) | 20 | 5 | 89.8 |
| Stage select | 10 | 1 | 87.0 |
| Menu tree, online menus, name entry | 12 | 4 | 89.8 |
| Results | 8 | 1 | 83.0 |
| Banners | 5 | 3 | 92.3 |
| Pause | 5 | 2 | 87.5 |
| Ranked set, VS splash, rank reveal | 5 | 3 | 91.3 |
| Title, loading, transitions | 4 | 2 | 86.0 |
| Settings, toasts, other overlays | 6 | 4 | 90.5 |
| **Weighted** | 100 | 30 | **88.8** |

Hard cap: "a surface in scope is missing: cap 80" applies (section 4). **Round score: 80.**

Lowest five: results 83, pause-training 85, title 86, loading 86, then online, css-43 and sss tied at 87.

## 3. Per-frame evidence and fixes

Each line is one deduction, its evidence, and what earns the points back. MUST blocks the frame from being handed to engineering. POLISH does not.

### title (86)

- MUST L -2: the stand-in scene is dark indigo. Section 6.2 exists because the old prompt failed "over the game's brightest scene", and that case is not drawn. Earn back: a second render over a bright, busy stand-in.
- MUST I -3: nine tenths of the frame is a placeholder box, and the text does not say whether the game's own PRESS START prompt is hidden. If it is not, two prompts are on screen and principle 8 fails. Earn back: one sentence in 6.2 and a stand-in that marks where the game's logo and prompt sit.
- MUST St -4: only idle. Draw pressed (the `micro` flash), offline or signed out in the band's right text, and 4:3 (plate 520u, tag dropped).
- POLISH M -2: no entrance is written for the band and plate when the intro movie ends and the overlay appears. Write it.
- POLISH C -2: 4:3 not drawn. Cr -1: the diagonal hatch of the stand-in reads as design; flatten it.

### main-menu (89)

- MUST St -4: one state. Disabled row with its reason in the peek, the notice plate, a leaf item's peek (value or summary) are drawn nowhere. Earn back: one extra frame, `#states`, on a submenu that has all three.
- MUST C -3: 4:3 is written (peek at x 820, no preview, ghost at 420u) and not drawn (-2); the 100u and 84u row densities for 7 and 8 rows are not drawn, and Special Melee has more rows than the text has a height for (-1). Earn back: a 4:3 frame and an 8-row frame; a rule for more than 8 rows.
- POLISH L -1, Cr -1: under the preview the stage mark, the ghost "S" and the floor lines tangle between x 1250 and 1600, y 880 to 1000. End the ghost word's stroke where the stage mark begins, or drop the ghost to 16%.
- POLISH M -1: in the frame the selected row's text fades in from 0 with the others. Principle 1 wants the selection readable on frame 0. The selected row and the plate's text should be at full opacity on frame 0 in every motion mode; only the plate wipes.
- POLISH F -1: a 580u outlined ghost word is a glyph of about 580 px (1160 px at 4K) drawn as offset copies. Say how it is built inside the atlas rule of section 5 ("a glyph over 200 px is rasterised on a frame of its own", "the atlas does not grow after frame 150"), or draw it as line segments.

### online (87)

- MUST St -4: only OPPONENT FOUND. Signed out ("SIGN IN TO PLAY ONLINE"), searching, connecting, CONNECTION LOST and the error state with full status text, and the chat stack are not drawn on this screen.
- MUST C -3: the chat's "last three stack upward from the console" has 24u between the grown console (top y 724) and the card (bottom y 700): three toasts would cover the card's four facts (-2). 6.4 has no 4:3 note at all, and a 900u list plus an 846u card do not fit in 1440u (-1). Earn back: draw the chat; write and draw 4:3.
- POLISH L -2: at the moment an opponent is found, your own tag (VESPER, 120u) is louder than theirs (NOVA, 100u) and than the selected row (82u). The signature should win: drop the card's tag to 84u (the size the rank reveal uses) or dim the card to 70% while the console is in the found state.
- POLISH I -2: the player card (avatar, rank, four facts) is the one object in the menus that could sit in any dashboard. Give it one piece of the system's structure: the rank on a blade, or the progress track as the ladder of the rank reveal.
- POLISH M -1: nothing says what the scan bar does between "searching" and "found" (cut or fill). Cr -1: the breadcrumb reads "1-P MODE, ONLINE PLAY"; check the path.

### css-choosing, css-ready, css-43 (88, 91, 87)

- MUST St -4 (all three): drawn are tile idle, hovered, chosen, Random; door HMN choosing and locked, CPU with level, open slot; READY; 4:3. Not drawn: a locked character tile, two ports on one tile (split border), the CPU slider open (72u bar), handicap, the name-tag picker open, teams (team palette and the team blade), the 1-P and Training variant (fewer doors and the stock and difficulty plate), four humans in four port colours. Earn back: one `#states` frame with teams on, the picker open on one door and the slider open on another, a locked tile and a shared tile; one 1-P frame.
- MUST I -2 (all three): no series emblem. Carl's brief names emblems. The door has room for one without touching the layout: the emblem as the field's ghost mark beside or in place of the ghost numeral, or as a 24u mark before the series label. Earn back: draw it once and put the question in section 10.
- POLISH L -1: the CPU's coin reads "CPU" and is grey; two CPUs give two identical coins. Print the port on the coin ("CP3") as the over-fighter chip does.
- POLISH L -1: the series label is `void` 82% on the port gradient under the halftone, about 4:1. Put it on the name's shadow colour or raise it to `paper`.
- POLISH M -2 (choosing, 4:3): `punch` is defined for "coin drop" in 4.1 and 6.5 never writes the coin's place and pick-up motion, nor the screen's entrance order. Write both.
- POLISH Cr -1: "WAITING FOR P2" is printed twice (seam right and footer right); in READY, "PRESS START" and "START FIGHT" both. Keep one. C -1 (4:3): the footer's right text touches the 60u margin's registration mark.
- F -1: four playing fighters measured about 1.5 ms of CPU; decision 18 asks for zero impact. Until the director restates that budget the door's idle animation is at risk, and the frames show two playing fighters as normal.

### online-css-found, online-css-searching (92, 91)

- MUST St -4: drawn are searching and matched. Not drawn: error (the `danger` edge and the full status text), opponent locked, both locked (the seam band reading "MATCH STARTING"), unranked (four steps), doubles (two 300u local doors), warm-up active, and the quick-chat picker the d-pad "CHAT" prompt opens, which has no design at all.
- POLISH L -1: the console's bottom bar puts two prompts and your rank in `label` 14u on one 54u line; at arm's length it is the weakest line on the screen.
- POLISH Cr -1 (searching): the open door says "SEARCHING" and its bottom bar says "EMPTY"; the console says "you can change your character" beside a door that says LOCKED. One story.
- POLISH I -1: emblem, as above. F -1: as above.

### name-entry, name-entry-code (92, 91)

- MUST St -4: drawn are typing a name and typing a code. Not drawn: empty (DONE at 35%), full (cursor on DONE), a name already saved, "NO PLAYER WITH THIS CODE" (`danger` border and the word), a saved name picked, 4:3.
- POLISH C -1 (both), -1 more (code): the left column ends at y 760 and the keyboard sentence floats at y 862, leaving the lower 200u empty on both sides. On the code screen 40 of 50 keys are dark; show only the digit row and the letters as two rows, or let the recent opponents take the freed space at 2x.
- POLISH I -2: the real HUD tag as the preview is the best idea on the screen. The rest is a keyboard. One blueprint annotation on the field (cell index rules, a dimension line under the four cells) would tie it to the menus.
- POLISH L -1: the keyboard sentence is body text explaining the UI. It belongs in the footer's right slot, which already says "A-Z 0-9 TYPE".

### ranked-set (91)

- MUST St -5: one state (your strike, under 10 s). Not drawn: the other player acting (waiting door, "WAITING FOR NOVA" footer), the pick step, picked and leaving to the load band, the countdown above 10 s and under 5 s, game 2 with a pip filled and a counterpick list of six cards, a timeout, 4:3.
- POLISH C -1: the 268u cards shear 23u past the 110u margins on both sides (first card's foot at x 88, last card's head at x 1833). Inset the row by the shear so the group sits inside 110 to 1810; the same applies to the stage select's legal strip (last card's head at x 1825).
- POLISH Cr -1: a P1 strike is a red slash on a grey card with a "P1 STRUCK" chip; next to it the 6.7 struck state is a `danger` slash. Two reds, one meaning each. State in 6.8 that on this screen `danger` never marks a strike.
- F -1: two live fighters and five stage pictures on one screen under decision 18.

### vs-splash (92)

- MUST St -4: ranked 1v1 only. Not drawn: offline (CPU level in the second row, the centre blade with the mode's name, no pips), teams (written: two fighters at 560u, names stacked at 120u), 4:3.
- POLISH L -1: the meta line is `mono` 13u in `void` 82% on saturated red and blue. It is the thinnest thing on the loudest screen; the direction's own argument (thin does not survive a stream) applies. Move it into the lower third or set it in `label-l`.
- POLISH C -1: "MARTH" with its shadow runs to x 1835 and the series label to about x 1840, past the 1810 margin (shear). The fields continue for 40u under the lower third; end the bar on the frame's bottom edge or say why not.
- POLISH Cr -1: 14u set pips beside a 134u blade and a 300u "VS" are lost. 20u here.

### sss (87)

- MUST L -2: the 23 "all stages" blades carry no name. On hover the hero block names the stage, so finding one means sweeping the cursor across unlabelled thumbnails at 60% brightness. Earn back: a `mono` or `title` 15u name under or inside each blade, or a hover frame proving the sweep is fast.
- MUST St -4: drawn are a legal stage hovered, struck, frozen, locked, the Random card. Not drawn: no hover ("SELECT A STAGE"), Random hovered, a non-legal stage hovered ("NO SCHEMATIC", "CASUAL" chip), the "COUNTERPICK" chip, confirmed, the online chip with whose pick and the time, 4:3 (written in detail).
- MUST M -2: the schematic redraws over 700 ms on every hover. Section 4.2: "Nothing a player triggers more than once a second may exceed `fast`." Earn back: name the exception in 4.2, or start the draw-on only once the cursor has rested for `fast`.
- POLISH L -1: the starters' count "05" sits against the next group's header and reads "05 COUNTERPICK". Put each count beside its own header.
- POLISH C -1: card shear past the margin (see ranked-set); the blockout's lower blocks show through behind the group headers at x 1650 to 1830. Cr -1: each small blade shows a clipped fragment of the stand-in at its top right corner.
- F -1: stage pictures depend on phase L-D's hidden producer.

### loading (86)

- MUST C -3, Cr -2: under the band the stage picture ends on a hard horizontal at y 660 with a strip of blocks at y 640 to 660, and the lower 420u is flat ink with a grid. The text says the full-bleed picture "stays, under a `void` 58% scrim and the grid". Earn back: carry the picture and its grade to the bottom edge, or compose the lower third (the rules line could be a second, quieter band).
- MUST St -4: only loading. Not drawn: the swap to "READY" in the same band, four players' tags in port order, teams, "CONNECTING" for an online load, 4:3 (not written either).
- POLISH S -2: the two name tags are upright rectangles with a square port chip. Section 3.4: tags and chips are blades. Use the HUD tag of 6.10, which the name-entry preview already borrows.

### hud-1v1-dark, hud-1v1-bright, hud-4p-teams (89, 89, 89)

- MUST St -5: the HUD is a quarter of the round's weight and is drawn for one 1v1 and one teams match. Not drawn: **free-for-all in four port colours** (P3 amber and P4 green beside the damage ramp's ambers is the hardest colour case in the direction and has never been shown), three players, more than five stocks ("x 12"), stamina, time and coin scores, the timer under 60 s and under 10 s, a hidden or counting-up timer, an eliminated plate, Nana's value, the stock-loss split and slash, "CP1 to CP4" chips, the net stats line of 6.15, Classic columns for 1v1 (decision 2), 4:3 columns at 0.72. Earn back: `#ffa`, `#stamina`, `#timer-low`, `#classic`, one 4:3 render, and a strip for the stock loss.
- MUST I -2: the stock icons are plain rings. The treatment in 3.8 (pixel art on a void disc, sharp-bilinear) is exactly what Carl means by Melee DNA rebuilt, and no frame tests it. Earn back: an original 24 px pixel glyph as the stand-in, at 34u and at the 0.8 scale, on both stages.
- POLISH C -1 (1v1): P2's stock row sits about 3u above P1's (y 852 against 855), a side effect of the hit demo's box. The pause frame has them level. Level them.
- POLISH L -1: the hollow set pips are `void` with a 40% inner line: on the dark stage they disappear, on the white stage they read as filled black. Hollow should read hollow on both: a `paper` 2u diamond inside the `void` outline, no fill.
- POLISH S -1: the stock icon's shadow is (4, 4) at 50% in `_system.css`; 3.8 says (3, 3) at 55%.
- POLISH L -1 (4P): "LAST STOCK" is 18u under a 5u stroke; the counters are closed. 22u, or 3u of outline as on the tags.
- POLISH Cr -1: in the 1v1 frames one fighter's chip reads "P1" and the other's "NOVA"; the nickname preference is global. The centiseconds carry a faint warm fringe on the white stage at 4x.

### hud-ready, hud-go, hud-game (93, 91, 93)

- MUST St -4: TIME!, SUDDEN DEATH (the `danger` band with hatch caps), COMPLETE and FAILURE are not drawn; nor READY with `paper` caps for more than two players; nor GAME! for a team or a CPU winner; nor the 4:3 sizes (320u, 11u).
- MUST Cr -2 (ready, go): READY and GO are drawn over 12% and 78%, four stocks against three, a timer at 06:42 and a set already 1-0. Before GO the plates read 0%, the stocks are full and the timer is at its start. Engineers will copy what they see.
- POLISH C -2 (go): a 400u opaque word sits on both fighters for 30 frames, the half second in which the first input of the match is made. The text accepts this; a frame with the fighters at their real spawn points would show whether it should. Consider 320u at 16:9 as well.
- POLISH C -1 (game): the underline and chip lie across the main platform's lip in the stand-in; raise the group 40u.

### training, training-bright (90, 90)

- MUST St -4: the default state only. The segment that turns `paper` for a non-default value (a slowed game, a moving CPU) is the panel's one signal and is not drawn. Also missing: a combo that has just ended (0), two or more CPUs, the lens keep-out at y 170, 4:3.
- MUST C -2: with the mode tag (x 110 to 480), three counters (x 640 to 1290) and the hint tag (x 1352 to 1812) the top of the frame is chrome from margin to margin, where 6.18 promised to give the playfield back. Earn back: shorten the hint to its glyphs with one word, and let the mode tag collapse to "TRAINING" when every value is the default.
- POLISH L -1: the "x" of "SPEED x1" is a 12u glyph; set the factor as "1x" or "x 1/2" in BC 700 24u whole.
- POLISH I -2: stock-icon remark above applies to the plates; nothing else here is Melee's except its words.

### pause (90)

- MUST L -2: the blade's 14u port edge passes behind the first digit of the timer (x 860 to 880, y 30 to 98). The text cuts the edge to `void` inside the HUD band "so no digit ever sits on a saturated stripe" and forgets the timer. Earn back: the same cut above y 110, or a blade whose top edge ends left of x 840.
- MUST S -2: when P1 pauses, the Continue plate is P1 red and "QUIT MATCH" is `danger` red. The safe action and the destructive one share a hue. Section 3.1 already says danger and P1 collide. Earn back: Quit in `paper` behind a `danger` slash or chip (the word "QUIT" stays), or the plate in `paper` with a port edge.
- MUST St -4: not drawn: no pauser known (`paper`), Retry in place of Hide HUD, rows left out, the blade away while the camera moves, four players with plates on the blade, a P3 pauser (amber plate beside the system's yellow), and 4:3, which has the longest 4:3 text in the document and no frame.
- POLISH C -1: the set pips are in the HUD frames and missing from the frozen HUD here.

### pause-training (85)

- MUST C -4, Cr -2: the frozen HUD contradicts `training.html`: stocks are drawn (Training has none), the CPU reads 78% (86% there), and the mode tag, the three counters and the hint are absent, though the HUD is "drawn above the scrim and above the blade at full strength". Drawn honestly, the 900u blade covers the mode tag and the DAMAGE counter and its edge cuts the centre counter. Earn back: draw it, then decide (counters above the blade like plates, or the blade's top stopping under y 170).
- MUST L -2: the legend shows two identical stick glyphs for "SELECT" and "CHANGE". Give the stick glyph an axis (up-down, left-right).
- POLISH L -1: values are right-aligned on the slant with arrows hugging each word, so the left arrows fall at six different x. Fixed value cells with both arrows at fixed positions read as one control.
- POLISH S -1: the title reads "TRAINING"; 6.11 says the same blade with "PAUSED". Text or frame.

### results (83)

- MUST S -2, L -2, Cr -2: the winner is still the round-1 portrait card. Live-3d round 1 says the winner's own figure, 700u high, behind the name, with the hard shadow. In the frame a dark rectangle, a bust and the ghost "1" overlap as three translucent slabs; the numeral cannot be read as a 1. The signature of the screen is its muddiest area. Earn back: the standing mannequin of `_man.js` at 700u, as on the VS splash, and the ghost numeral clear of it.
- MUST St -5: 1v1, ranked only. Not drawn: three or four players (bars become columns), teams, no contest (`ink-700` blade), a CPU winner, offline (no pips, no delta), 4:3 (not written).
- MUST C -3: the right column ends at y 720; the lower right third is empty (-2). No 4:3 note (-1). Give the table air (rows of 120u) or bring damage taken and falls, which the results block publishes.
- POLISH S -1: the second-place block is an `ink` block with a blue numeral; the text says "a 96u place block in the port colour" for every row.
- POLISH L -1: "+18.4" floats at the top right with no label, after game 1 of a best of three, when no rating has changed. Show the delta only on the set's last game, with "RATING" beside it.

### rank-reveal (91)

- MUST M -3: the rating counts from old to new for 700 ms. Principle 2 says numbers never tween and its test is "no captured frame shows an intermediate digit"; principles outrank surfaces. The text argues the exception. Earn back: write it into principle 2 with its own test (only on this screen, only a value whose change is already final, skippable on the first press), or show the new rating on frame 0 and let only the ladder's span grow.
- MUST St -5: promotion only. Not drawn: rank down (`ink-700` blade, hatched span, `danger` delta), no change of rank (no plate), placement n of 5, a lost set, frame 0 (old rank, no plate), 4:3.
- POLISH I -1: emblem remark does not apply; the screen is the plate's best use. A rank mark (an original diamond stack per tier) would give ranks a shape beside the word.

### settings (91)

- MUST St -5: one page of eight. Controls (binding capture, a controller picker, stick maps), Gecko Codes (a long checklist with descriptions) and Mods are different kinds of page and need a frame each; no control exists yet for a key binding or a text field, and the text has no rule for a page longer than the window (scroll rail, as the name-tag picker has). Disabled rows and 4:3 are not drawn.
- POLISH I -3: a tool by design, and scored as written; the rail's plate breaking the window edge is the only mark of the system. Acceptable. A `mono` section index ("06 / 08") would cost nothing.
- POLISH C -1: the side column is empty from y 350 to 580 once the dropdown closes.

### toasts, toasts-match, toasts-sheet (89, 90, 92)

- MUST C -3 (stack): the stack is drawn over a main menu whose peek panel has been taken out. Over the real one it covers the description from x 1336; at 4:3 (peek at x 820) it covers the whole peek text; over a select screen it covers BACK, "L R ADJUST" and the right half of the first roster row, which are hit targets. Earn back: draw it over `main-menu.html` and `character-select.html` as they are, and give select screens their own anchor (the one-line form in the seam or above the footer).
- MUST C -3 (match): top at y 112 is also where 6.15 puts the net stats line and where 6.18 puts the counters' tags (y 110 to 156). Three things, one slot, no order. Earn back: a stacking rule and one frame with the net line and a toast together, one over Training.
- MUST St -3: not drawn: a fourth toast arriving (who leaves), a two-line toast with a prompt beside an error, a toast over the settings window.
- POLISH S, copy: "ERROR · STAYS" is the designer's note to the engineer printed to the player. "ERROR" and the DISMISS prompt say it.
- POLISH C -1 (stack): the first toast's top edge is 10u under the status line.

## 4. Coverage audit

Mocked = a frame draws it. Partly = drawn in one state, or only as part of another frame. Missing = no frame. "Vanilla by 6.16" means the direction itself leaves the surface undesigned; under Carl's brief ("every surface") these still count as missing.

### Front end and menu tree

| Surface or state | Status | Where, or what is missing |
|---|---|---|
| Launcher window (play, lobby, mods, replays, theme picker, crash report) | Missing | `port/app/launcher*`; outside DIRECTION's scope and never said so. Decide. |
| Memory card and save prompts, language, erase data | Missing | Vanilla by 6.16 |
| Title, idle | Mocked | `title.html` |
| Title pressed, offline status, 4:3 | Missing | |
| Screen-to-screen blade sweep (6.1) | Missing | No frame or strip |
| Main menu | Mocked | `main-menu.html` |
| 1-P Mode, Regular Match, Stadium, VS Mode, Trophies, Options, Data menus | Partly | Same skeleton; only the main menu drawn; VS Mode's rows visible in the peek |
| Special Melee (more than eight rows) | Missing | No row height in the text for it |
| Row states: slider, coming soon | Partly | Drawn in `online.html` only |
| Row states: disabled with reason, notice plate, leaf peek | Missing | |
| Rules, additional rules, item switch, random stage switch | Missing | 6.16 says "the rules screens come first" |
| Tournament mode, event match select | Missing | Vanilla by 6.16 |
| Trophy gallery, lottery, collection | Missing | Vanilla by 6.16 |
| Sound test, VS records, snapshots, archives, rumble, screen display | Missing | Vanilla by 6.16 |
| Name entry | Mocked | `name-entry.html`; empty, full, duplicate, 4:3 missing |
| Debug menu | Missing | Vanilla by 6.16; acceptable |

### Online

| Surface or state | Status | Where, or what is missing |
|---|---|---|
| Online menu with service tabs, player card | Mocked | `online.html` |
| Matchmaking console: found | Mocked | `online.html`, `online-character-select.html` |
| Console: searching | Partly | Only inside the select screen |
| Console: connecting, connection lost, error | Missing | |
| Signed out card; sign-in overlay (`signin_overlay`, QR) | Missing | |
| Chat lines | Partly | Two lines in the online select; not on the menu |
| Quick-chat picker (the d-pad prompt) | Missing | No design |
| Connect code entry | Mocked | `name-entry.html#code`; error state missing |
| Friends rooms, arena panel, invites list | Missing | `arena_panel`; only an invite toast exists |
| Online character select: searching, matched | Mocked | |
| Online select: error, opponent locked, MATCH STARTING, unranked, doubles | Missing | |
| Online stage select chip (whose pick, time) | Missing | |
| Ranked set: strike, your turn | Mocked | `ranked-set.html` |
| Ranked set: waiting, pick, picked, counterpick, time states | Missing | |
| VS splash, ranked 1v1 | Mocked | Offline, teams missing |
| Rank reveal: promotion | Mocked | Demotion, no change, placement, loss missing |
| In-match net line, unstable and lost states | Partly | A warn toast only; the 6.15 line is not drawn |
| Opponent disconnected, desync, waiting for opponent | Missing | |

### Select screens and loading

| Surface or state | Status | Where, or what is missing |
|---|---|---|
| Character select: choosing, locked, CPU, open slot, Random tile | Mocked | `character-select.html` |
| READY TO FIGHT | Mocked | `character-select-ready.html` |
| HMN / CPU / N/A toggle | Partly | The three kinds are shown; the control's own states are not |
| CPU level slider open, handicap | Missing | |
| Name-tag picker | Missing | |
| Teams (palette, team blade) | Missing | |
| Locked character tile, two ports on one tile | Missing | |
| 1-P and Training variants (fewer doors, stock and difficulty plate) | Missing | |
| Character select 4:3 | Mocked | `character-select-43.html`, the only 4:3 frame in the set |
| Stage select: hover, struck, frozen, locked, Random card | Mocked | `stage-select.html` |
| Stage select: no hover, Random hovered, non-legal hover, confirmed | Missing | |
| Stage load band | Mocked | `loading.html`; READY swap, 4 players missing |
| Classic, Adventure, All-Star interstitials; challenger approaching; unlock notices | Missing | Vanilla by 6.16 |

### Match

| Surface or state | Status | Where, or what is missing |
|---|---|---|
| READY, GO!, GAME! | Mocked | `hud.html#ready`, `#go`, `#game` |
| TIME!, SUDDEN DEATH, COMPLETE, FAILURE | Missing | |
| HUD 1v1 console, dark and bright | Mocked | |
| HUD four players, teams | Mocked | Bright only |
| HUD free-for-all in four port colours; three players | Missing | |
| HUD 1v1 Classic columns; gutter layout | Missing | |
| Stamina, time score, coin score, bonus | Missing | |
| Timer under 60 s and 10 s; hidden; counting up; hours | Missing | |
| More than five stocks; eliminated; Nana; hide-percent; HUD fade | Missing | |
| Last stock, KO respawn, CPU plate, delta chip, set score, lens ring | Mocked | |
| Stock-loss split and slash | Missing | Motion only in text |
| Over-fighter tags | Partly | "P1", a name, "CPU"; "CP1 to CP4" missing |
| Training live panel | Mocked | Non-default values missing |
| Target Test, Home-Run Contest, Multi-Man extras | Missing | Vanilla by 6.16 |
| Pause command sheet | Mocked | Retry, no pauser, camera moving, 4 players missing |
| Training pause | Partly | Contradicts the Training panel |
| In-match toast | Mocked | |
| Replay bar and replay HUD | Missing | 6.15, no frame |
| Practice menu, lab view | Missing | 6.15, no frame; only the hint tag is drawn |
| Results 1v1 | Mocked | 3 to 4 players, teams, no contest missing |
| 1-P results and records | Missing | Vanilla by 6.12 |

### Host tools

| Surface or state | Status | Where, or what is missing |
|---|---|---|
| F1 settings, Customize | Mocked | |
| F1 settings: Video, Audio, Game, Controls, Overlays, Gecko Codes, Mods | Missing | |
| Controller config (`phob_menu`) | Missing | |
| Toasts: stack, match, sheet | Mocked | |
| Coming-soon overlay | Partly | Only the row's blade |
| Net overlay, arena panel, sign-in overlay | Missing | 6.15 gives tokens and no layout |

### 4:3 frames written and not drawn

Title (6.2); main menu (6.3); online character select (6.6); stage select (6.7); ranked set, VS splash and rank reveal (6.8); GO! and GAME! at the 4:3 sizes (6.9); four-player HUD columns (6.10); pause and Training pause (6.11); settings (6.13); name entry and connect code (6.17); Training panel (6.18). Thirteen surfaces.

Not even written: online menu (6.4), loading (6.1), results (6.12), toasts (6.14).

## 5. Work list for the designer, in order

1. **Make the existing frames true.** Results: the winner's figure at 700u, the numeral clear of it, the place blocks, the delta's moment. Training pause: the real Training HUD under the blade, then resolve the collision. Pause: the edge off the timer; Quit and Continue no longer the same red. READY and GO: a match that has not started. Loading: the picture to the bottom edge; blade tags. Toast stack over the real main menu and the real character select. Two stick glyphs. Level the stock rows.
2. **HUD states** (weight 25): free-for-all in four colours on both stages, stamina, time and coin, timer low, more than five stocks, eliminated, Nana, Classic columns, the stock-loss strip, and a stock icon stand-in that is pixel art.
3. **The strip under the timer**: one rule and two frames for the toast, the net line and the Training counters.
4. **Banners**: TIME!, SUDDEN DEATH, COMPLETE, FAILURE; GAME! for a team.
5. **Character select states**: teams, slider, handicap, name-tag picker, locked and shared tiles, a 1-P variant. Draw the series emblem in the door and ask Carl (new question for section 10).
6. **The 4:3 set**: pause first (it has the most text), then stage select, main menu, HUD columns, online select, ranked set, VS splash, rank reveal, settings, name entry, Training, title. Write and draw 4:3 for the online menu, results, loading and toasts.
7. **Menu tree depth**: one submenu with eight rows, a rule for more than eight, the disabled, notice and leaf states; then the rules and item switch screens, which 6.16 puts first.
8. **Online gaps**: signed out and the sign-in overlay; console error and connection lost; the quick-chat picker; MATCH STARTING; doubles; the ranked set's waiting, pick and counterpick states; rank down, no change and placement; opponent disconnected.
9. **Results variants**: four players, teams, no contest, offline.
10. **Stage select**: names on the small blades; no hover, Random hovered, non-legal hover, the online chip.
11. **Settings**: Controls (with the controller config), Gecko Codes, one long page with its scroll rule; the binding and text-field controls.
12. **6.15 overlays**: replay bar and replay HUD, practice menu, arena panel, net overlay. One frame each; they are on screen during play.
13. **Motion text**: settle the three conflicts (the rating count against principle 2; the 700 ms schematic against the once-a-second rule of 4.2; rows fading in against principle 1), write the title's entrance and the coin's place and pick-up, and add frame strips for the signatures (plate travel with the split-colour text, GO!, stock loss, the opponent's door arriving, the rank plate).
14. **Scope statement**: list in 6.16 what stays vanilla for good (debug menu, 1-P results) and what is only waiting (tournament, event select, trophies, records, sound test, unlock notices), and say whether the launcher is part of this direction.
15. **Where to be bolder**, since Carl offered it: the player card on the online menu, the name-entry field, and the title (one plate over a scene we do not own is safe, and it is the first thing a player sees).
