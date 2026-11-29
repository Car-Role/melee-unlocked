# Mockup round 3: design review

2026-11-29. Reviewer: design critic (did not draw the frames). Subject: `docs/redesigned-ui/mockups/` at commit `5cf3f1f1`: 39 HTML files, 203 renders, read against `DIRECTION.md` (principles 2, tokens 3, motion 4, effects 5 and decision 18, surfaces 6.1 to 6.35, rubric 9, decisions 10) and against `reviews/mockups-r2.md`.

How it was read: the README, the index, the shared CSS and JS, and the state list at the head of every frame file; all 203 JPEGs in `renders/` on contact sheets of four, then full size or 1.5x crops wherever something was small, crowded or over the game (HUD plates, timer and net line on both stages, doors, the picker, the small stage blades, the bands' right blocks, every 4:3 frame, the readouts, the notices). A fresh headless render of all 203 names (`render.ps1 -Out <scratch>`) was compared with the committed JPEGs: 202 differ by JPEG noise only, `motion-lockin` by 2.9 per channel (a strip of live iframes), so **the renders are current**. A scan of the CSS found no radius outside glyphs and stand-ins, no blur, no soft shadow and no second slant.

## 1. Verdict

**Close, not yet the visual truth. Surface mean 96.2; weighted by section 9, 96.3. 28 of 35 surfaces are at 95 or over; seven are under. The round stays capped at 80 until two surfaces that still have no frame are drawn or Carl accepts them as vanilla in writing.**

What is right. Round 2's list is answered almost line for line: about 170 new renders, a 4:3 frame for nearly every surface, fourteen motion strips built from the real frame files, pixel stock icons, series emblems, the three motion conflicts settled in favour of the principles. Sixteen whole surfaces that had no frame now have one, and designer B's screens (rules and the ruleset slip, the bracket as blueprint, the event ruler, VS. Records with the signal row crossing the table) sit in the system as if they had always been there. The HUD in four port colours passes on both stages. Rank reveal, pause, banners, stage select and the menus are ready to build from.

What keeps the round under 95 everywhere:

1. **Two surfaces have no frame.** The Stadium modes' HUD extras (Target Test, Home-Run Contest, Multi-Man) are "waiting, not designed" in 6.26. The 1-P results and records screens are "vanilla for good" in 6.26; Carl's brief is "all surfaces", and no question in section 10 asks him. Cap 80 (section 9) until both are drawn or signed off.
2. **Two designers drew the same states twice, differently.** The online menu signed out and with a failed search exists in `online.html` (A, 6.4) and in `online-states.html` (B, 6.25): different plate, different words, a different player card (B's is still the round-2 card), a different breadcrumb, and two different accounts named in the copy. The Customize page of F1 settings (A) and the seven other pages (B) are two builds of one window: 97% against 100%, no search field against a search field, a four-word stub underneath against the real screen.
3. **Collisions nobody has drawn**, again: the controller overlay's plates at the bottom corners against four-player and Classic columns; the performance tag and Network panel at the top left against the Training and Replay mode tags, the replay tip and the pause viewfinder.
4. **Notices and interstitials are the weakest screens in the set (87).** The READY band, 92% opaque, lies across the new fighter from waist to knee. The one celebration in single player hides its hero.
5. **Motion evidence has holes where it matters most.** No strip for the hit reaction (the HUD's one "maximal beat"), the screen-to-screen blade sweep (every transition in the game), the opponent's door arriving (the online signature), a plate travelling between rows, or anything in Reduced or Off.
6. **Results is still the lowest of the big surfaces (93)**: the four-player frame repeats the empty lower right that round 2 named for 1v1.

## 2. Scores

Rubric of section 9 adapted to style frames, as in round 2. L legibility and hierarchy 20; S system fidelity 15; C layout and composition 15; M motion as written and as drawn in a strip 15; I Melee identity 10; St state coverage 10 (per surface); Cr craft 10; F feasibility inside section 5 and decision 18, 5. Frames of one surface share its score except where the last column names a frame that falls below it. Owner A or B is the designer who owns the fix.

| # | Surface (section) | Own | Frames | L | S | C | M | I | St | Cr | F | Total | Lowest frame |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | Title (6.2) | A | 5 + strip | 20 | 15 | 15 | 14 | 9 | 10 | 10 | 5 | **98** | |
| 2 | Main menu (6.3) | A | 2 | 20 | 15 | 14 | 14 | 10 | 10 | 10 | 5 | **98** | main-menu-43 96 |
| 3 | Online menu (6.4) | A | 7 | 20 | 13 | 15 | 14 | 9 | 9 | 9 | 5 | **94** | online-signedout, online-error 91 |
| 4 | Character select (6.5) | A | 6 + strip | 20 | 15 | 15 | 14 | 9 | 9 | 9 | 4 | **95** | css-states 94 |
| 5 | Online character select (6.6) | A | 8 | 20 | 15 | 15 | 13 | 10 | 10 | 10 | 4 | **97** | |
| 6 | Name entry, connect code (6.17) | A | 8 | 19 | 15 | 13 | 15 | 9 | 9 | 10 | 5 | **95** | name-entry-43, -code-43, -code-error 93 |
| 7 | Stage select (6.7) | A | 7 + strip | 19 | 15 | 15 | 15 | 10 | 10 | 10 | 4 | **98** | |
| 8 | Loading (6.1) | A | 5 + strip | 20 | 15 | 14 | 15 | 10 | 10 | 10 | 4 | **98** | |
| 9 | Ranked set (6.8) | A | 6 | 20 | 15 | 15 | 14 | 10 | 10 | 9 | 4 | **97** | ranked-set-timeout 96 |
| 10 | VS splash (6.8) | A | 5 + strip | 20 | 15 | 13 | 15 | 10 | 10 | 10 | 4 | **97** | vs-splash-teams, -teams-43 95 |
| 11 | Rank reveal (6.8) | A | 6 + strip | 20 | 15 | 15 | 15 | 10 | 10 | 9 | 5 | **99** | |
| 12 | Banners (6.9) | A | 11 + strip | 20 | 14 | 15 | 14 | 10 | 10 | 10 | 5 | **98** | hud-failure 97 |
| 13 | Match HUD (6.10) | A | 18 | 19 | 15 | 15 | 13 | 10 | 9 | 10 | 5 | **96** | hud-1v1-bright, hud-fade 95 |
| 14 | Training panel (6.18) | A | 4 | 20 | 15 | 15 | 14 | 9 | 10 | 9 | 5 | **97** | training-custom 96 |
| 15 | Pause (6.11) | A | 6 + strip | 20 | 14 | 15 | 15 | 10 | 10 | 10 | 5 | **99** | |
| 16 | Training pause (6.11) | A | 2 | 19 | 15 | 15 | 14 | 9 | 9 | 10 | 5 | **96** | |
| 17 | Results (6.12) | A | 5 + strip | 19 | 15 | 12 | 14 | 10 | 9 | 9 | 5 | **93** | results-four 91, results-teams, -no-contest 92 |
| 18 | Toasts (6.14) | A | 8 + strip | 20 | 15 | 15 | 15 | 8 | 10 | 9 | 5 | **97** | toasts-match 96 |
| 19 | F1 settings, Customize (6.13) | A | 2 | 20 | 12 | 15 | 15 | 8 | 10 | 10 | 5 | **95** | |
| 20 | Submenus (6.19) | B | 5 + strip | 20 | 15 | 14 | 14 | 10 | 10 | 10 | 5 | **98** | menu-tree-special-43 97 |
| 21 | Rules, item and stage switch (6.20) | B | 5 + strip | 20 | 14 | 15 | 15 | 10 | 9 | 10 | 5 | **98** | rules-43 96 |
| 22 | Tournament (6.21) | B | 3 | 20 | 15 | 15 | 14 | 10 | 8 | 10 | 5 | **97** | |
| 23 | Event select, archives (6.22) | B | 4 | 20 | 15 | 13 | 14 | 10 | 10 | 10 | 5 | **97** | event-select-43 94 |
| 24 | Trophies (6.23) | B | 3 | 19 | 15 | 15 | 14 | 10 | 8 | 10 | 4 | **95** | trophies-lottery 94 |
| 25 | Data and Options (6.24) | B | 5 | 20 | 15 | 15 | 14 | 10 | 8 | 10 | 5 | **97** | |
| 26 | Online menu, signed out and failing (6.25) | B | 5 | 20 | 12 | 15 | 14 | 9 | 9 | 10 | 5 | **94** | |
| 27 | Online match interrupted (6.28) | B | 4 + strip | 19 | 15 | 15 | 15 | 10 | 10 | 9 | 5 | **98** | |
| 28 | Arena room (6.27) | B | 3 | 20 | 15 | 14 | 14 | 8 | 8 | 10 | 5 | **94** | arena-wide 93 |
| 29 | F1 settings, seven pages (6.29) | B | 9 | 20 | 15 | 15 | 15 | 8 | 9 | 10 | 5 | **97** | |
| 30 | Controller test (6.30) | B | 2 | 20 | 15 | 15 | 15 | 9 | 5 | 10 | 5 | **94** | |
| 31 | Replay (6.31) | B | 4 | 20 | 15 | 15 | 15 | 8 | 9 | 10 | 5 | **97** | |
| 32 | Practice menu, warm-up (6.32) | B | 4 | 20 | 15 | 15 | 15 | 8 | 9 | 10 | 5 | **97** | |
| 33 | Readouts in a match (6.33) | B | 4 | 20 | 15 | 12 | 15 | 8 | 8 | 10 | 5 | **93** | |
| 34 | Host prompts (6.34) | B | 5 + strip | 20 | 15 | 15 | 15 | 8 | 9 | 10 | 5 | **97** | |
| 35 | Notices and interstitials (6.35) | B | 3 | 18 | 15 | 11 | 14 | 9 | 7 | 9 | 4 | **87** | notices 85 |

Designer A: 19 surfaces, mean 96.7. Designer B: 16 surfaces, mean 95.6. All 35: **96.2**.

By the weights of section 9:

| Surface | Weight | Rows | Mean |
|---|---|---|---|
| Match HUD (with the Training panel) | 25 | 13, 14 | 96.5 |
| Character select (with online) | 20 | 4, 5 | 96.0 |
| Stage select | 10 | 7 | 98.0 |
| Menu tree, online menus, name entry | 12 | 2, 3, 6, 20 to 26 | 96.3 |
| Results | 8 | 17 | 93.0 |
| Banners and intro (with the interrupted match) | 5 | 12, 27 | 98.0 |
| Pause | 5 | 15, 16 | 97.5 |
| Ranked set, VS splash, rank reveal | 5 | 9, 10, 11 | 97.7 |
| Title, loading, transitions (with the notices) | 4 | 1, 8, 35 | 94.3 |
| Settings, toasts, other overlays | 6 | 18, 19, 28 to 34 | 95.7 |
| **Weighted** | 100 | 35 | **96.3** |

Hard cap: "a surface in scope is missing: cap 80" still applies (section 4, the two rows marked Missing under Match and After the match). **Round score: 80.** With those two drawn at 95 or over and nothing else changed, the round is 96.

Under 95, lowest first: notices 87; results 93; readouts 93; online menu (A) 94; online menu states (B) 94; arena 94; controller test 94. Exactly at 95, with no margin: character select, name entry, Customize, trophies.

## 3. Per-surface evidence and fixes

One line per deduction: the points, the evidence, what earns them back. MUST keeps the surface from being handed to engineering. POLISH does not. F -1 on rows 4, 5, 7, 8, 9, 10, 24 and 35 is the same line each time and is not repeated: the frame shows playing live fighters or stage pictures, and round 5 restated decision 18 for the overlay only; four playing fighters still measure about 1.5 ms of CPU. It comes back when the director states that budget.

### Designer A

**1. Title (98)**
- POLISH M -1: the press ends in "the exit sweep" and no frame shows the sweep. Earn back: the blade-sweep strip (work list A2).
- POLISH I -1: one plate on a scene we do not own is the safe reading; round 2 offered a bolder one and the frame is unchanged. Acceptable as it is.

**2. Main menu (98)**
- POLISH C -1 (4:3): with the preview gone the lower right half holds one 16% ghost word. Earn back: let the peek's row list run at `title` 30u in one column so the text block reaches y 760.
- POLISH M -1: the plate travelling between rows (`spring-ui`, split-colour text of 4.7) is written and has no strip; `motion-b.html#menu` shows only the entrance. Owner of the strip: B (row 20).

**3. Online menu (94)**
- MUST S -2: `online.html#signedout` and `#error` draw states that `online-states.html` also draws, differently (see row 26 for the list). One frame per state. Earn back: delete `#signedout` and `#error` here and their two renders; 6.4 points to 6.25 for both.
- MUST St -1: the SLIPPI segment of the service tab is never the active one. It is a different page with different rows and no ranks. Earn back: `online.html#slippi`.
- POLISH Cr -1: in the card the rank mark sits 40u below the centre of "GOLD II" and the rating's baseline is 30u under the rank's. Put mark, name and rating on one baseline, as the rank reveal does.
- POLISH M -1: the console growing to 216u (`spring-heavy`) while its words cut on frame 0 is the menu's signature and has no strip.
- POLISH I -1: the card is better (rank mark, ladder) and is still the one plate here that could sit in any dashboard.

**4. Character select (95)**
- MUST Cr -1 (`css-states`): the name-tag picker's plate is translucent; "STAR FOX" and "FOX" show through between ORRN and JUN. Earn back: the plate at 100%, as 6.29 did for the settings window for the same reason.
- MUST St -1: a door whose pick is Random is not drawn (name, the fallback art, no live fighter by `live-3d.md` section 7).
- POLISH M -1 (`motion-lockin`): for the 80 ms of the lock-in flash the door's field is solid `paper` and hides the name and the fighter, on the frame principle 1 tests. The stage card's flash (6.7) keeps its name readable. Draw the flash under the name, with the name in `void`.
- POLISH I -1: half the screen is 26 copies of one dim bust. The frame cannot show that a tile reads with bright, varied art, and nothing in the roster is Melee's. Earn back: six or eight distinct original silhouettes at mixed brightness, repeated.

**5. Online character select (97)**
- MUST M -2: round 2 asked for a strip of the opponent's door arriving (the open door replaced on frame 0, the field wiping from the right, the console's edge and words cutting). It is the online signature and still has none.

**6. Name entry and connect code (95)**
- MUST C -2 (`name-entry-43`, `-code-43`): keys of 84u end at y 810; the lower 230u of both 4:3 frames is empty. Earn back: keys 76 x 104u, or the saved names and recent opponents as rows of 88u as the 16:9 code screen has.
- MUST L -1 (`name-entry-code-error`): the error is the frame's subject and its message is the smallest type on it (`mono` 13u, `danger` on indigo). Earn back: the count line in `label-l` 18u `paper` behind the `danger` diamond while it carries an error.
- MUST St -1 (same frame): nothing is focused. Every key is at 28%, DONE at 35%; the cursor is nowhere. Put it on DELETE and say so in 6.17.
- POLISH I -1: unchanged from round 2 beyond the dimension line.

**7. Stage select (98)**
- POLISH L -1: the 23 small blades name their stage at 14u, 12u for the longest. At 1080p it reads; at 720p it is 8 px, and 3.2's floors name only mono, label and body. Give `title` a floor (13 px) and let the bar grow to 24u under it.

**8. Loading (98)**
- POLISH C -1: the stand-in's horizon strip (y 644 to 664) sits against the band's lower edge and reads as a second edge; the mode line stands on it. Move the picture's ledge line or drop the scrim to 70% under the band.

**9. Ranked set (97)**
- POLISH Cr -1 (`ranked-set-timeout`): the order of play still marks "VESPER STRIKES 2" as NOW after the band says both were struck.
- POLISH M -1: no strip for the turn band wiping from the acting side or the strike slash (`fast`).

**10. VS splash (97)**
- MUST C -2 (`vs-splash-teams`, `-teams-43`): fighters at 560u (450u) and no ghost numeral leave the upper 45% of both fields empty; "VS" floats over the heads. The loudest screen has its emptiest frame. Earn back: the team's name as the ghost word (`void` 16%, 700u) behind each pair, or the pair at 660u with the nearer fighter cut at the knee.

**11. Rank reveal (99)**
- POLISH Cr -1 (`rank-reveal-no-change`): the eyebrow reads "RATING" and so does the label 170u under it.

**12. Banners (98)**
- MUST S -1 (`hud-failure`): FAILURE has two solid `danger` end-caps. 3.1: `danger` is never a field, which is why SUDDEN DEATH is hatched; and solid `danger` is P1's cap to the eye. Earn back: hatch them, or `paper` caps with a `danger` edge.
- POLISH M -1: the strip covers READY and GO!. GAME!, TIME! and SUDDEN DEATH have none, and 4.7 has rules for banners in Reduced and Off that no frame shows.

**13. Match HUD (96)**
- MUST M -2: the hit reaction (flash, 1.16 punch, the fixed shake, the delta chip in and out) is the HUD's "one beat" in section 1 and has no strip. The stock loss has one; this needs one more, six frames at 60 Hz, on both stages.
- MUST L -1 (`hud-1v1-bright`, `hud-fade`, `net-overlay-bright`): the net line is `mono` 13u under a 3u outline; on the white stage "MS", "2F" and "RB" close into blots. Earn back: the line on a 26u tag like the Training counters' tags, or JetBrains Mono 700 at 15u with a 2u outline.
- MUST St -1: two stand-in stages, near black and near white. The ramp's oranges and reds have never stood on a saturated or red stage (Yoshi's Story, Brinstar), the hardest rows of the 6.10 matrix. Earn back: `#mid` and `#red` stand-ins at 0, 60, 120 and 180%.
- Coverage, not scored here: the Stadium extras (section 4).

**14. Training panel (97)**
- POLISH Cr -1 (`training-custom`): "LENS KEEP-OUT · Y 170 IN TRAINING" and its dashed line are a note to the engineer printed in the picture. Round 2 said the same of "ERROR · STAYS". Move it to the caption strip.
- POLISH M -1: the count's punch and the reset to 0 have no strip. I -1: nothing here is Melee's but its words and the stock icons; acceptable.

**15. Pause (99)**
- POLISH S -1: the C glyph on the Camera row is `signal` (`_r2.css`). 3.7 defines no C glyph, and signal does not appear inside a player-scoped component (3.1); beside a P3 pauser's amber plate it will read as a second amber. Define C in 3.7 (a `mist` disc with the letter) and use it.

**16. Training pause (96)**
- POLISH L -1: the Speed value "×1" is a 20u multiplication sign that prints as an asterisk. It is the value being changed. Set it "1X", "1/2", "2/3" whole in BC 800 32u.
- POLISH St -1: every value is at its default; no frame shows a changed value or the cursor on a row without a value (Reset, Finish).
- POLISH M -1: the cursor plate's travel with the split-colour rule has no strip. I -1: as row 14.

**17. Results (93)**
- MUST C -2 (`results-four`): four rows of 100u end at y 790; the lower right 250u is empty. Round 2 named this for 1v1 and it was fixed there. Earn back: rows of 130u with the stocks kept drawn, or a fifth column (damage taken) and a line of "most" facts under the table.
- MUST St -1: three players are not drawn; 4:3 exists for 1v1 only. (1-P results are section 4.)
- POLISH C -1 (`results-teams`): "WINNERS · BLUE TEAM" runs across the front figure's arm and chest. End it at the figure or set it over the names.
- POLISH L -1: the meta line is `mono` 13u in `void` 80% on the saturated blade, the fault round 2 found on the VS splash and A fixed there. `label-l`, as there.
- POLISH Cr -1 (`results-no-contest`): 800u of flat `ink-700` with nothing on it. 3.6 has hatch for "limited, empty"; use it at 22%, as the open door does.
- POLISH M -1: 6.12's sequence puts the column in at 380 ms and ends at 800 ms; 4.2 gives a screen entrance 260 ms and a signature 700 ms. Bring the column inside 260 and the bars inside 700, or name the exception.

**18. Toasts (97)**
- POLISH Cr -1 (`toasts-match`): the demo raises "CONNECTION UNSTABLE" under a net line that already says UNSTABLE. 6.25 forbids a toast where the screen says it. Write the rule into 6.14 and show a different toast.
- I -2: a tool, scored as written.

**19. F1 settings, Customize (95)**
- MUST S -3: this page and B's seven are two builds of one window. Here the window is 97% (6.29: 100%), the header has no search field (6.29: every page), and the screen underneath is four words typed by hand with no selected row, where B loads the real menu. Earn back: rebuild `settings.html` on `_host.css` with the real underlay; nothing on the page itself needs to move.
- I -2: a tool, scored as written.

### Designer B

**20. Submenus (98)**
- POLISH C -1 (`menu-tree-special-43`): the two fact pairs stand 38u apart and read "GIANT RULES". Two rows of one pair at 4:3.
- POLISH M -1: add the strip of the plate travelling one row (frames 0, 2, 4, 7, rest) with the split-colour text; it also serves rows 2, 16 and 25.

**21. Rules, item switch, stage switch (98)**
- MUST S -1 (`rules-43`): the slip's captions are 11u. 3.2: 12 px for mono. 6.20 itself says "11u captions", so the text breaks the token. Earn back: 13u captions and three facts to a row, or the slip 40u taller.
- POLISH St -1: the two grids have a 4:3 note (three columns, panel 420u) and no 4:3 frame.

**22. Tournament (97)**
- MUST St -2: 4:3 is written and not drawn; the champion decided (the winner's port field, name at 120u) is written and not drawn; sixteen entrants in the bracket view (scrolling by round) is not drawn.
- POLISH M -1: the plate travelling to the next match and a line turning `paper` have no strip.

**23. Event select, archives (97)**
- MUST C -2 (`event-select-43`): on the selected row the best time is cut by the plate's end: "0:04" and half a bar. Earn back: the name fits by shrinking before it reaches the state, as 6.11 already says for the pause rows.
- POLISH M -1: the hero's name sliding 28u on a row change is written; no strip.

**24. Trophies (95)**
- MUST St -2: 4:3 is written for all three pages and none is drawn; the lottery never shows the draw landing (the new trophy, the count changing on frame 0).
- POLISH L -1 (`trophies-lottery`): 214 at 220u and 62% at 300u compete, and the action sits between them on the plate. Drop the coin count to 150u.
- POLISH M -1: the shelf's plate travelling has no strip.

**25. Data and Options (97)**
- MUST St -2: the confirm stands for "every memory-card prompt" and only the destructive one is drawn. Draw one that asks nothing destructive (no card, save failed) and the hold half-way (the track at 50%, nothing else changed). Names and Head to head are tabs with no frame.
- POLISH M -1: the 2 s hold is the screen's one timed thing; show it in three frames.

**26. Online menu, signed out and failing (94)**
- MUST S -3: against 6.4 and `online.html` these frames use the round-2 player card (tag 120u where 6.4 says 84u, no rank mark, no "to the next rank" line), a different breadcrumb ("1-P MODE, ONLINE PLAY"; round 2 flagged that path), a different signed-out plate, and copy that names a different account (here YouGame; A's frame says Slippi). A failed search here is "SEARCH FAILED · NO OPPONENT YET"; in A's frame it is "CONNECTION LOST", which here is a third state. Earn back: these frames become the only ones for these states (they are the better ones: the action sits on the row the player wanted, the console keeps its place), built on A's card markup and A's breadcrumb; 6.4 and 6.25 say one thing.
- POLISH St -1: the sign-in panel has one state. Draw the code expired and "signed in" (the frame before it closes); the 4:3 panel is written, not drawn.
- POLISH M -1, I -1: as row 3.

**27. Online match interrupted (98)**
- POLISH L -1: "NO RESULT · YOUR RATING IS UNCHANGED" is `mono` 13u beside a 150u word. It is the second fact on the screen. `title` 28u.
- POLISH Cr -1 (`disconnect-waiting`): "THE MATCH ENDS AT 0:10" reads as a clock time; it is a count. "ENDS IN".

**28. Arena room (94)**
- MUST St -2: the folded 44u tab is written and not drawn; "your turn" is drawn in the bars only; a room with nobody waiting is not drawn.
- POLISH C -1 (`arena-wide`): "IN THE STANDS 2" and "YOUR PLACE" are two heads on consecutive lines with no rule between; they read as one.
- POLISH M -1: the line re-ordering has no strip. I -2: a tool in the bars; accepted, and question 30 is still Carl's.

**29. F1 settings, seven pages (97)**
- POLISH St -1: Controls at 4:3 ("stacks Sticks under Buttons and scrolls") is written and not drawn; no frame shows a page scrolled part-way.
- I -2: a tool.

**30. Controller test (94)**
- MUST St -5: two of the eight rows have a plate (Stick scope, Trigger scope). Input viewer, Stickmaps, Coordinates, Button timing, Thresholds and PhobGCC settings have none; the armed state ("MOVE THE STICK" with the scan bar) and 4:3 are written and not drawn. Earn back: at least Input viewer, Stickmaps and Button timing, the armed state, one 4:3.
- I -1.

**31. Replay (97)** and **32. Practice menu, warm-up (97)** and **34. Host prompts (97)**
- POLISH St -1 each: the transport word has five values and "PLAYING" is drawn; the Practice window "for the mouse" is said to stay and is not shown beside the sheet; the Update prompt's last state (install done, RESTART NOW focused) is written and not drawn.
- I -2 each: tools.

**33. Readouts in a match (93)**
- MUST C -3: three collisions, no rule, no frame. The controller overlay's plates stand at x 60 to 296, bottom y 1020: in columns (four players, or Classic 1v1) the first HUD plate starts at x 150. The performance tag at (24, 22) and the Network panel at (24, 72) to about (456, 370) cover the Training and Replay mode tags at (110, 40) and the replay tip at (110, 96), and the panel is said to show in a replay. The pause viewfinder's top-left bracket is inset 44u and crosses the tag. Earn back: `net-overlay.html#four` over `hud.html#ffa`, `#replay` over `replay.html`, and the rule in 6.33 (who moves, who hides).
- POLISH St -2: four ports ("0.8, in pairs") and the replay title are written and not drawn. I -2: a tool.

**35. Notices and interstitials (87)**
- MUST C -4: on `notices-unlock` and `notices-stage` the band (200u, 92%) crosses the fighters from waist to knee; the new fighter, the reason for the screen, is cut in two by its own caption. On `notices` the left 60% of the frame is the band and bare grid. Earn back: the door in front of the band, as the plate breaks out of the title's band (the band passes behind the door and ends at it), or the door raised so the fighter stands on the band's top edge as the splash fighters stand on the lower third.
- MUST L -2: the one input the screen takes ("A FIGHT", "A CONTINUE") is `label` 14u in a corner, and on the unlock its sentence lies on the dimmed fighter. Earn back: the prompt as a `paper` blade (64u, as the sign-in button) at the band's right end.
- MUST St -3: no 4:3 frame (one door only, written); an unlocked stage or mode (written: the stage picture in the door's place) is not drawn; one interstitial stands for three modes.
- POLISH Cr -1 (`notices-unlock`): "SELECT" touches the A glyph. I -1: this is where single player celebrates and the frame is quieter than a menu; Carl's "bold where it serves" applies here before anywhere.
- POLISH M -1: no strip; "the model is still until the band has arrived" is worth eight frames.

### What became of round 2's list

Answered: every MUST of title, main menu, character select, online select, ranked set, VS splash, stage select, loading, banners, Training, pause, Training pause, rank reveal and toasts; the HUD's states, stock icons and pips; results' figure, place blocks and 1v1 column; settings' other pages; the scope statement (6.26); the three motion conflicts. Still open from it: strips for the opponent's door and for plate travel (item 13); the breadcrumb path on B's online frames; name entry's empty lower third, now at 4:3; "where to be bolder" on the title (item 15).

## 4. Coverage audit

Mocked = a frame draws it. Partly = one state of several, or written and not drawn. Missing = no frame.

### Front end and menu tree

| Surface or state | Status | Where, or what is missing |
|---|---|---|
| Title: idle, bright scene, pressed, offline, 4:3 | Mocked | `title.html` |
| Screen-to-screen blade sweep (4.4, 6.1) | Missing | No strip. Every transition uses it |
| Main menu, 4:3 | Mocked | `main-menu.html` |
| 1-P Mode, VS. Mode, Special Melee (ten rows) | Mocked | `menu-tree.html` |
| Regular Match, Stadium, Multi-Man submenus | Partly | Same skeleton; not drawn |
| Row states: leaf, notice, value, coming soon, disabled with its reason, windowed list | Mocked | `menu-tree`, `online`, `online-states`, `event-select` |
| Rules, Additional Rules | Mocked | `rules.html`, 4:3 |
| Item Switch, Random Stage Switch | Mocked | 4:3 written, not drawn |
| Tournament: setup, bracket, Winner Out | Mocked | Champion decided, 16 entrants, 4:3 missing |
| Event match select: open, locked, 4:3 | Mocked | |
| Archives and Snapshots | Mocked | `event-select.html#archives` |
| Trophies: Gallery, Lottery, Collection | Mocked | 4:3 and the draw's result missing |
| VS. Records (Fighters) | Mocked | Names, Head to head missing |
| Sound Test, Options, Erase confirm | Mocked | |
| Memory-card prompts, saving notice | Partly | Only the destructive confirm |
| Language, rumble, screen display | Mocked | As rows of Options |
| Name entry: typing, empty, full, saved, 4:3 | Mocked | |
| Special Melee camera mode controls, snapshot taking | Missing | Not stated anywhere |
| Debug menu | Vanilla | 6.26; accepted |
| Launcher window | Out | 6.26; question 31 is still open |

### Online

| Surface or state | Status | Where, or what is missing |
|---|---|---|
| Online menu: found, searching, chat, 4:3 | Mocked | `online.html` |
| Online menu: signed out, failed search | Mocked twice | `online.html` and `online-states.html` disagree |
| Connection lost, sign-in panel | Mocked | Panel: expired, done, 4:3 missing |
| Slippi service page | Missing | The second tab is never active |
| Friends room: make, join by code, invites | Partly | The invite toast and the arena; no make or join |
| Connect code: typing, error, 4:3 | Mocked | |
| Online character select: all states of 6.6, quick chat, doubles, 4:3 | Mocked | |
| Online stage select chip | Mocked | `stage-select.html#counterpick` |
| Ranked set: strike, waiting, counterpick, picked, timeout, 4:3 | Mocked | |
| VS splash: ranked, offline, teams, 4:3 | Mocked | |
| Rank reveal: up, down, no change, placement, frame 0, 4:3 | Mocked | |
| Net line, unstable | Mocked | Clogs on the white stage |
| Disconnected, waiting, out of sync, 4:3 | Mocked | |
| Arena room: bars, sheet, your turn | Mocked | Folded tab, empty room missing |
| Warm-up room | Mocked | `practice-menu.html#warmup` |

### Select screens and loading

| Surface or state | Status | Where, or what is missing |
|---|---|---|
| Character select: choosing, locked, CPU, open, READY, 4:3 | Mocked | |
| Picker, handicap, CPU slider, shared and locked tiles, teams, 1-P plate | Mocked | `character-select-states.html` |
| Random as a pick in a door | Missing | |
| Stage select: every state of 6.7, 4:3 | Mocked | |
| Loading: loading, READY, four players, online, 4:3 | Mocked | |
| Challenger approaching, new fighter, 1-P interstitial | Mocked | 4:3, unlocked stage or mode missing; 87 |

### Match

| Surface or state | Status | Where, or what is missing |
|---|---|---|
| READY, GO!, GAME!, TIME!, SUDDEN DEATH, COMPLETE, FAILURE; four players; team; 4:3 | Mocked | |
| HUD: 1v1, teams, free-for-all, three players, Classic columns, gutter, 4:3 | Mocked | |
| HUD: stamina, time, coin, more than five stocks, eliminated, Nana, emblems, minimal, fade, hours, counting up | Mocked | |
| Stock loss | Mocked | `hud.html#strip` |
| Hit reaction, timer tick, LAST STOCK entrance | Partly | Resting frames only; no strip |
| HUD on a saturated or red stage | Missing | Two stand-in stages only |
| Stock and damage scale preferences, PAL icons | Missing | |
| **Target Test, Home-Run Contest, Multi-Man extras; bonus and race timers** | **Missing** | 6.26: "waiting, not designed" |
| Training panel, custom values, two CPUs, 4:3 | Mocked | |
| Pause: all states of 6.11, 4:3 | Mocked | |
| Training pause, 4:3 | Mocked | Default values only |
| In-match toast, with the net line, in Training | Mocked | |
| Replay bar, take over, Clean Replays, 4:3 | Mocked | Paused, seeking, slow, fast missing |
| Practice menu (two pages of seven), queue, 4:3 | Mocked | |
| Readouts: performance, network, controller, unstable, bright, 4:3 | Mocked | Four ports; over Training, Replay, columns missing |

### After the match

| Surface or state | Status | Where, or what is missing |
|---|---|---|
| Results: 1v1, four players, teams, no contest, 4:3 | Mocked | Three players missing |
| **1-P results: Classic, Adventure, All-Star clear and bonus tally; Stadium records** | **Missing** | 6.26: "vanilla for good"; not asked of Carl |

### Host tools

| Surface or state | Status | Where, or what is missing |
|---|---|---|
| F1 settings: eight pages, search, 4:3 | Mocked | Customize is a different build of the window |
| Controller test | Partly | Two of eight rows |
| Toasts: stack, docked line, match, Training, sheet, 4:3 | Mocked | |
| Prompts: update, codes, YouGame, coming soon, 4:3 | Mocked | Install done missing |
| `lab_view` | None needed | 6.15: a way of drawing the game |

### 4:3 written and not drawn

Item and stage switch grids (6.20); tournament (6.21); trophies, three pages (6.23); sign-in panel (6.25); Controls page (6.29); controller test (6.30); notices and interstitials (6.35); results for more than two players (6.12, not written either). Round 2 listed thirteen surfaces here; eight remain, all but the last in B's files.

### Motion strips

Drawn (14): banners, lock-in, stage hover, loading, pause, rank reveal, results, VS splash, title, toasts; submenu entrance, grid entrance, the interrupted-match band, a host window; and the stock loss in `hud.html#strip`.

Not drawn: the blade sweep between screens; the hit reaction; the opponent's door arriving; a plate travelling between rows; the console growing; GAME!, TIME! and SUDDEN DEATH; the strike slash; anything in Motion: Reduced or Off (4.7 has five rules and no frame; `_stage.js` could take `?motion=reduced` the way it takes `?at=`).

## 5. Work list, in order, for two designers

### Designer A (HUD, banners, pause, select, after-match, online, name entry, Training, title, loading, toasts, the Customize frame, `_system.css`, `_hud.css`, `_select.css`, `_stage.js`)

1. **Lift the cap.** `hud.html#targets`, `#homerun`, `#multiman` (the counts as HUD marks built like the Training counters: digits over a tag, top centre or beside the timer, nothing boxed in the playfield). One 1-P results frame on the winner blade's skeleton (the clear, the bonus tally as rows, the record). If either is to stay vanilla, that is a question for Carl in section 10, not a line in 6.26.
2. **Strips** in `motion.html`: `#sweep` (leaving one screen for the next, 4.4), `#hit` (the damage reaction and the delta chip, both stages), `#found` (the opponent's door and the console), `#gameset` (GAME!, SUDDEN DEATH), and one strip in Reduced (`_stage.js` takes `?motion=reduced`; banners or lock-in).
3. **One truth with B.** Delete `online.html#signedout` and `#error`; hand B the card markup; agree the breadcrumb. Rebuild `settings.html` on `_host.css` (100%, search field, real underlay).
4. **Results**: the four-player lower right; three players; the teams label off the figure; the meta line in `label-l`; hatch on no contest; the sequence inside 4.2.
5. **HUD**: the net line as a tag or at 15u; `#mid` and `#red` stages at four percents.
6. **Character select**: the picker opaque; the flash under the name; Random in a door; varied stand-in tiles.
7. **Name entry**: the 4:3 lower third; the error message at 18u; the cursor on DELETE after an error.
8. **Online menu**: `#slippi`; rank, mark and rating on one baseline.
9. **VS splash teams**: fill the upper half. **Banners**: FAILURE's caps. **Pause**: the C glyph, in 3.7 and `_r2.css`. **Training pause**: the Speed value; one changed value.
10. Small: ranked-set timeout's order row; the duplicate "RATING"; the note out of `training-custom`; a different toast in `toasts-match`; loading's horizon strip; a floor for `title` in 3.2 and the small blades' names.

### Designer B (menu tree, rules, tournament, events, trophies, data, online states, disconnect, arena, settings pages, controller test, replay, practice, net overlay, prompts, notices)

1. **Notices and interstitials** (87, the lowest surface): the door in front of the band or the fighter standing on it; the prompt as a blade; 4:3; an unlocked stage; then a strip.
2. **Readouts**: the three collisions drawn and ruled (`#four`, `#replay`, and a line in 6.33 for the pause).
3. **Online states**: rebuild on A's card and breadcrumb; these frames become the only ones for signed out and a failed search; make 6.25 and 6.4 agree; the sign-in panel's expired and done states.
4. **Controller test**: Input viewer, Stickmaps, Button timing, the armed state, 4:3.
5. **Arena**: the folded tab, "your turn" on the sheet, an empty room, the stacked heads.
6. **Clipping and floors at 4:3**: `event-select-43` (the time cut by the plate), `rules-43` (11u captions), `menu-tree-special-43` ("GIANT RULES").
7. **The 4:3 frames still in the text**: item and stage grids, tournament, trophies (three), the sign-in panel, Controls, the notices.
8. **States**: tournament's champion and sixteen entrants; the lottery's draw landing; a memory-card prompt that is not destructive and the hold half-way; Names and Head to head; the Update prompt's last state; the transport's other words.
9. **Strip** in `motion-b.html`: `#travel`, the plate moving one row with the split-colour text (serves the menus, the rules, the records table and the Training pause).
10. Small: the disconnect band's second line at 28u and "ENDS IN"; the lottery's two giant numbers.

When A1, A3, B1, B2 and B3 are done and nothing else slips, every surface is at 95 or over and the cap is gone. The rest of both lists is what takes the set from 96 to the high nineties.
