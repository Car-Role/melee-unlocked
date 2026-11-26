# Redesigned UI: research notes

Round 1, 2026-11-26. Feeds `DIRECTION.md`. Read that for decisions; read this for why.

## How to read the sourcing

Each finding is tagged:

- **[web]** fetched or searched this session; the link is given.
- **[repo]** read from this repository.
- **[known]** the director's working knowledge of the shipped product, not re-verified this session. Treat as informed opinion, and check before quoting it elsewhere.

Two limits worth knowing up front:

1. **I could not watch the Abarra videos.** No tool here plays video, and the YouTube pages return no description or comments to a fetch. What I have is the oEmbed metadata (titles "Melee Redesigned" and "Melee Redesigned: Demo", channel "Dave", `youtube.com/@daveabarra`), and the description of the concept already written into this repo (`ORIGIN.md`, comments in `theme.h` and `mu_redesigned_ui.h`). Web search found no article, Reddit thread or Smashboards thread about the videos. Section 1 is therefore a reconstruction from the repo, and Carl should correct it if it misreads what he likes about the video.
2. Web search returned little design analysis for several games (2XKO, Tekken 8, Granblue). Those sections lean on [known].

---

## 1. The Abarra concept: what made it feel good

Sources: [repo] `port/runtime/gx/ui_sources/redesigned/ORIGIN.md`, `theme.h`, `mu_redesigned_ui.h`; [web] oEmbed for both videos; [web] issue Hero88go/melee-unlocked#110 (one line asking for "a UI refresh similar to" the video; maintainer agreed to take it as an option).

What the first-pass code says the concept contains:

- Dark slate, minimalist aesthetic with a strict type hierarchy.
- A compact 2x13 character strip in the lower third, with big player panels above it.
- A horizontal stage strip with a full-bleed stage preview and a giant stage title.
- A streamlined match HUD with a "fiery" damage colour ramp (white to amber to red).
- A minimalist pause overlay.

Why that read as a leap in 2016 [known]: it applied flat, grid-led product design (the iOS 7 to Material era) to a game whose UI was bevels, gradients and lens flares. The appeal was restraint, large type, and one idea per screen.

What has dated: dark-glass minimalism became the default look of every launcher, dashboard and overlay between 2016 and 2022. On its own it no longer signals craft, and it carries none of Melee's identity. The lesson to keep is the discipline (hierarchy, one idea per screen, generous type). The surface style is what gets modernised.

## 2. Fighting games

### Street Fighter 6
- [web] The default battle HUD is described by one critic as doing "a fine enough job" without being good looking, and odd for a hip-hop-leaning game. https://dashfight.com/news/street-fighter-6-new-battle-ui-update-leaves-a-lot-to-be-desired-8231
- [web] December 2025: Capcom added selectable battle HUD designs based on earlier entries. Players wanted HUD choice enough for it to ship as a feature. https://www.pushsquare.com/news/2025/12/street-fighter-6s-new-battle-hud-setting-on-ps5-ps4-is-so-simple-yet-so-fun
- [web] Reviews call the menus flashy but hard to navigate. https://www.pushsquare.com/reviews/ps5/street-fighter-6
- [known] Menus use heavy condensed italics, angled panels and paint-splash accents; the battle HUD itself is deliberately plain.

Takeaway: even the genre's style leader keeps the in-match HUD plain and spends its style in menus and transitions. Style that slows navigation gets criticised.

### Guilty Gear Strive
- [web] Kotaku's "too stylish for its own good" and Steam threads asking for a simpler HUD and a smaller combo counter. https://kotaku.com/guilty-gear-strive-is-too-stylish-for-its-own-good-1847050371 , https://steamcommunity.com/app/1384160/discussions/0/3115898713376760294
- [web] UX case study on how its interface affects play. https://uxdesign.cc/can-an-interface-condemn-a-title-guilty-gear-a-practical-approach-to-how-ui-impacts-gameplay-845895b7c70d

Takeaway: big kinetic type in the playfield is loved in trailers and resented in ranked. Put the big type in moments when nobody is acting (intro, KO, results).

### 2XKO
- [web] Riot presented "Lessons from Building UI/UX in 2XKO" at GDC (engineering-focused listing). https://schedule.gdconf.com/session/lessons-from-building-uiux-in-2xko/914534
- [known] Flat black and white with one acid accent, chunky italic grotesque, hard cuts and pops, almost no gradients or glows.

Takeaway: the 2025 look is flat, hard-edged and typographic. One accent colour, used with discipline.

### Smash Ultimate and Sakurai
- [web] Sakurai sizes icons by importance and argues fonts and colour alone change how a menu is perceived. https://www.gonintendo.com/contents/25943-masahiro-sakurai-s-latest-video-talks-about-his-ui-designs-in-games , https://gonintendo.com/contents/20898-masahiro-sakurai-stresses-the-importance-of-fonts-and-menu-design-in-latest-dev
- [web] A UX critique notes Ultimate's menu depth: changing controls means going back three screens. https://medium.com/super-jump/armchair-vgux-super-smash-bros-ultimate-e16bfeeea0c9
- [web] Damage meter history across the series. https://www.ssbwiki.com/Damage_Meter
- [known] Ultimate's select screen keeps the series silhouette: roster grid on top, player cards below. Damage digits are outlined and shake on hit; that behaviour dates back to Melee.

Takeaway: grid-on-top, cards-below is the Smash silhouette, and outlined shaking digits are Melee DNA. Keep both.

### Tekken 8, Granblue Fantasy Versus: Rising
- [web] No substantial UI analysis found.
- [known] Tekken 8: dark metal, electric glows, heavy bloom; reads as 2018. Granblue: ornate fantasy frames. Neither suits Melee.

## 3. Broadcast packages

- [web] VCT 2023 brand refresh: one core design language with motion and social toolkits. https://behance.net/gallery/181640297/Valorant-VCT23-Branding-Refresh
- [web] Buck on Valorant Champions: a "high-energy, high-impact, highly flexible" system. https://buck.co/work/valorant-champions
- [web] What an overlay must show, and the rule against covering the action. https://lhm.gg/blog/what-information-should-a-valorant-overlay-display
- [web] Melee stream tooling: boofstream, Melee Stream Tool, slp-realtime. Port mapping errors are the commonest failure; contrast guidance for stream backgrounds and colour-blind viewers. https://www.mintlify.com/viboof/boofstream/introduction , https://www.github.com/Readek/Melee-Stream-Tool , https://www.npmjs.com/package/@vinceau/slp-realtime
- [known] Broadcast lower-thirds put dark text on a saturated team colour, because that pairing survives any background and any bitrate. Scoreboards use tabular numerals and never animate the value itself. Melee tournament layouts park player info in the gutters beside the 4:3 game frame.

Takeaways: solid colour tags with dark text; tabular numbers; nothing thin (a 1 px line at 6 Mbps is noise); consider using the pillarbox gutters.

## 4. Top-tier game UI generally

- [web] Metaphor: ReFantazio. Koji Ise's GDC 2025 talk: UI treated as the link between player and world, with "hyper stylish" as the guiding phrase. Hashino: these menus take a long time and were unreadable at first. Ise is open to accessibility options for players who find them overstimulating. https://www.gamesradar.com/games/jrpg/the-lead-ui-designer-on-metaphor-refantazio-had-never-designed-for-a-game-before-he-just-rolled-up-and-made-some-of-the-best-ui-ive-ever-seen-in-a-jrpg , https://kotaku.com/metaphor-refantazio-persona-5-menu-ui-hashino-1851667088 , https://pcgamer.com/games/rpg/persona-and-metaphor-refantazios-ui-designer-is-open-to-accessibility-options-for-players-who-find-the-stylish-menus-overstimulating-that-is-something-we-understand-well-need-to-work-on-and-provide-in-the-future
- [web] Marvel Rivals cut an earlier, cooler, less usable hero gallery. https://www.pcgamer.com/games/fps/marvel-rivals-hero-gallery-ui-used-to-look-a-lot-cooler-but-also-a-lot-harder-to-use
- [known] Persona 5 and Hi-Fi Rush depend on hand-made illustration and texture; without bespoke art the style collapses into imitation. Destiny 2 proves a free cursor can feel premium on a pad (Melee's select screens already use one). Splatoon 3 shows that one strong shape language (stickers, tape) can carry a whole UI. PS5 and Apple's 2025 "Liquid Glass" rely on real-time blur and refraction.
- [web] Liquid Glass drew readability complaints in bright conditions; neo-brutalism (flat colour, dark outlines, hard offset shadows) and Y2K / Frutiger Aero revival are both live 2025-2026 trends. https://trends.daisyui.com/ui-design-trends-2026/ , https://www.screamingfrog.co.uk/blog/design-trends-shaping-2026/

Takeaways: maximal styles need bespoke art we cannot ship. Glass needs engine work and hurts legibility. Hard shadows and outlines are both fashionable and cheap for us. Melee (2001) is native Y2K, so the revival is ours to claim honestly.

## 5. Motion craft

- [web] Emil Kowalski, "Great animations": keep UI animation under about 300 ms; prefer ease-out for responsiveness; do not animate actions repeated hundreds of times a day; animations must be interruptible; respect reduced motion. https://emilkowal.ski/ui/great-animations , https://emilkowal.ski/ui/good-vs-great-animations
- [web] Rules of thumb collected from several motion guides: exits faster than entrances; stagger 30 to 80 ms; near-critically damped springs (damping ratio 0.7 to 0.9) for functional UI; reserve bounce for playful moments. https://mantlr.com/blog/easing-springs-timing-ui-motion , https://www.toptal.com/designers/ui/motion-design-principles (unofficial guides; treat numbers as starting points)
- [known] Broadcast and game craft: masks and wipes read as more expensive than fades at the same cost; one object travelling (a highlight plate) reads better than two objects cross-fading; anticipation is skipped for input responses and kept for system-initiated moments.

Takeaway: the motion system in `DIRECTION.md` section 4 takes these directly, with a tighter stagger (24 ms) because competitive players move faster than web users.

## 6. Competitive Melee player expectations

- [web] Slippi's public release notes and tooling ecosystem show what the community builds around: replays, stats, stream integration, rollback. https://medium.com/project-slippi/project-public-release-4080c81d7205
- [web] Community "make Melee look as basic as possible" setups exist for netplay clarity. https://smashboards.com/threads/not-melee-making-melee-look-as-basic-as-possible-update-1-20-21.510683/latest
- [repo] This port already exposes HUD scale, hide percents, hide emblems, hide GO text, HUD fade, Nana percent, PAL stock icons and nicknames as preferences. The players who use this build ask for control over the HUD.
- [known] Players flick the stick to their main on the character select by muscle memory; they read percent in peripheral vision; stock count and port colour must be unambiguous on stream; anything that adds perceived latency is rejected outright.

Takeaways: keep the vanilla roster geometry so muscle memory survives; honour every existing HUD preference; never let animation sit between an input and its result.

## 7. Technical findings that shape the design

- [repo] Dear ImGui is vendored at 1.92.8. [web] 1.92 added dynamic fonts: any size from one loaded font, rasterised on demand, when the renderer backend sets `ImGuiBackendFlags_RendererHasTextures`. https://github.com/ocornut/imgui/releases/tag/v1.92.0 . [repo] That flag appears only in `pc_settings_dx11.cpp`; D3D12 and Vulkan need checking. Without it, large display type is a scaled 64 px bake and will look soft.
- [web] ImGui still has no text shaping. [known] That means no OpenType features (no `tnum`), no kerning, and no variable-font axes with the stb rasteriser. Tabular numerals must be drawn in fixed-advance cells (the repo's `draw_text_tabular` already does this), and fonts must ship as static instances.
- [repo] Fonts today: Bahnschrift from `C:\Windows\Fonts` at 64/28/18 px, SourceSans3 elsewhere. Bahnschrift is not redistributable, so Windows and Linux builds differ.
- [web] Dual Kawase is the cheap way to get a large blur: a few half-resolution down and up passes at about 8 taps each; cost is dominated by texture taps. https://blog.frost.kiwi/dual-kawase/ , https://www.intel.com/content/www/us/en/developer/articles/technical/an-investigation-of-fast-real-time-gpu-based-image-blur-algorithms.html . It still needs a scene-colour copy and extra passes in each of three backends.
- [repo] `port/tests/redesigned_ui_test.cpp` renders every screen headlessly to PNG (`--render-previews <out_dir> [--iso <path>]`). That is the capture path for scoring rounds; it needs no mouse or keyboard.
- [repo] Disc art is small: character portraits, stock icons and stage previews were authored for 480p. Any design that shows them large has to treat them deliberately.
- [repo] The snapshot has no results screen, no ranked set screen, no VS splash and no loading state. `sourceport/game/shim/mu_ranked_*.c` and `mu_slippi_splash.c` draw those natively today.

## 8. Fonts considered

All [known]; confirm each licence file when bundling.

| Family | Licence | Verdict |
|---|---|---|
| Barlow Condensed | OFL 1.1 | **Chosen** for display and numerals. DIN lineage, open apertures, nine weights, numerals that stay distinct when small and compressed. Close cousin of Bahnschrift, so the change is an upgrade and not a swerve. |
| Barlow | OFL 1.1 | **Chosen** for body and labels. Same designer, same skeleton. |
| JetBrains Mono | OFL 1.1 | **Chosen** for technical annotation and connect codes. Slashed zero, clear at 13 px. |
| Saira (Condensed / Extra Condensed) | OFL 1.1 | Rejected. Squared techno forms are on-theme for Y2K but the heavy numerals close up; reads as 2018 esports. |
| Sofia Sans Extra Condensed | OFL 1.1 | Strong runner-up. Cleaner and more editorial; numerals slightly less sturdy under outline. |
| Archivo (width axis) | OFL 1.1 | Rejected. The wide cuts are fashionable, but needs variable-font support we do not have. |
| Big Shoulders Display, Anton, Bebas Neue, Oswald | OFL 1.1 | Rejected. Single-purpose, over-used, or missing weights. |
| Michroma | OFL 1.1 | Rejected. The most literal Y2K choice; one weight and it tips into pastiche. |
| Bahnschrift | Windows system font | Rejected. Cannot be bundled. |
