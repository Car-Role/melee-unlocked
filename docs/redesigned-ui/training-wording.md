# Training pause wording

Review round 2, ruling 1: the Redesigned Training pause uses the game's own words, in the game's
order, transcribed from a capture of the vanilla menu at every value. The game draws its labels and
values as textures, so the shim (`sourceport/game/shim/mu_redesigned_ui.c`,
`rui_publish_training_menu`) carries the transcription.

Rules: the game's words in our caps; abbreviations spelled out ("CP" is "CPU"); speeds as the game
prints them (the multiplication sign, not "X"); raw row 5 of `gm_1884.c` is never reached by the
cursor and is left out.

## Rows

| Raw row | Game | Ours |
|---|---|---|
| 0 | Speed | SPEED |
| 1 | Item | ITEM |
| 2 | No. of CPs | NO. OF CPUS |
| 3 | CP: | CPU |
| 4 | CP Damage | CPU DAMAGE |
| 6 | Camera | CAMERA |
| 7 | Reset | RESET |
| 8 | Finish | FINISH |

## Values (in the order right steps through them from where the menu opens)

| Row | Game | Ours |
|---|---|---|
| Speed | × 1, 2/3, 1/2, 1/4, × 2, ×1.5 | ×1, 2/3, 1/2, 1/4, ×2, ×1.5 (the menu opens on the game's value 2, × 1; the shim's table is indexed by value, 0 = ×2) |
| Item | Food, Maxim Tomato, Heart Container, Ray Gun, Fire Flower, Super Scope, Star Rod, Lip's Stick, Beam Sword, Home-Run Bat, Fan, Hammer, Green Shell, Red Shell, Flipper, Freezie, Mr. Saturn, Poké Ball, Bob-omb, Motion-Sensor Bomb, Super Mushroom, Poison Mushroom, Starman, Parasol, Warp Star, Metal Box, Bunny Hood, Screw Attack, Barrel Cannon, Cloaking Device | the same in caps (POKÉ BALL keeps its accent) |
| No. of CPs | 1, 2, 3 | 1, 2, 3 |
| CP: | Stand, Walk, Evade, Jump, Attack, Human | STAND, WALK, EVADE, JUMP, ATTACK, HUMAN |
| CP Damage | 0 to 999, the number alone | the number alone |
| Camera | Normal, Zoom, Free | NORMAL, ZOOM, FREE |

## Reference captures

Taken with `python tools/rui_capture.py --rui off --surfaces train_ref --out captures/rui/p1_r3_training_ref`
(Redesigned UI off, 1920x1080, 4:3). The route (`route_training`, variants `vals_<raw row>`) walks the
cursor to each row and presses right once per value (left from 0 on CP Damage: 0, 999, 998, 997).
The images are not committed (`captures/` is ignored); these are the files the run writes, under
`captures/rui/p1_r3_training_ref/vanilla/`:

- `train_ref_speed_00.png` to `train_ref_speed_05.png`
- `train_ref_item_00.png` to `train_ref_item_29.png`
- `train_ref_cpus_00.png` to `train_ref_cpus_02.png`
- `train_ref_cpu_action_00.png` to `train_ref_cpu_action_05.png`
- `train_ref_damage_00.png` to `train_ref_damage_03.png`
- `train_ref_camera_00.png` to `train_ref_camera_02.png`

52 stills in all, one per value.

The same run with `--rui on` (`captures/rui/p1_r3_training_ref_rui/rui/`, same file names) shows the
Redesigned Training pause stepping through the same values; every one of the 52 reads as the vanilla
still with the same name.
