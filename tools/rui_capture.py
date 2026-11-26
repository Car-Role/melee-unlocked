#!/usr/bin/env python3
"""Hands-off screenshot harness for the optional Redesigned UI.

Launches the built Source Port hidden (no window, no real mouse or keyboard), drives every reachable
UI surface with scripted pad input and the game's own test hooks, and writes one PNG per surface
plus a labelled contact sheet, filmstrips for motion bursts and an index (JSON and Markdown).

    python tools/rui_capture.py                       # Redesigned UI on and vanilla, every surface
    python tools/rui_capture.py --rui on --surfaces css_p1_hover,pause
    python tools/rui_capture.py --list                # what can be captured
    python tools/rui_capture.py --compare captures/rui/A captures/rui/B   # before/after sheet

Everything runs from a private copy of the executable folder, a temporary settings file and a
scratch user/card/replay folder, so the player's port-settings.ini, saves and replays are never
touched and a rebuild can run while the harness works. See docs/rui-capture.md.
"""
import argparse
import concurrent.futures
import datetime
import json
import math
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

try:
    from PIL import Image, ImageChops, ImageDraw, ImageFont
except ImportError:   # pragma: no cover
    raise SystemExit("rui_capture needs Pillow: python -m pip install pillow")

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from melee_iso import find_iso  # noqa: E402

EXE_CANDIDATES = [
    ROOT / "build-host-full/port/Release/melee_source.exe",
    ROOT / "build-review/port/Release/melee_source.exe",
    ROOT / "build-sourceport/port/Release/melee_source.exe",
]
MODES = {"on": "rui", "off": "vanilla"}

# ------------------------------------------------------------------------------------------------
# Redesigned CSS geometry (port/runtime/abi/mu_redesigned_ui.h). The game hit-tests the puck/tip,
# which sits at hand + (2.7, -2.0); the hand is what a script moves or MELEE_TEST_CSS_HAND pins.
# ------------------------------------------------------------------------------------------------
TIP = (2.7, -2.0)
WX0, WX1, WY0, WY1 = -32.3, 28.7, -24.0, 23.0
GRID_L, GRID_R, GRID_T, GRID_B = -22.235, 18.635, -9.242, -17.091
RAIL_L, RAIL_W = 0.1235, 0.7530
NAMEPLATE_NY = 0.5 * (0.608 + 0.652)
RUI_SLOTS = [0, 1, 2, 3, 4, 5, 6, 7, 19, 18, 20, 21, 22, 9, 10, 11, 12, 13, 14, 16, 15, 17, 8, 23, 24, 25]
ICON = {"fox": 10, "falco": 9}           # Melee CSSIcon indices
EXT = {"fox": 2, "falco": 20}            # external character ids (MELEE_TEST_CSS_CHAR)


def nx_to_wx(nx): return WX0 + nx * (WX1 - WX0)
def ny_to_wy(ny): return WY1 - ny * (WY1 - WY0)
def tip_to_hand(x, y): return (x - TIP[0], y - TIP[1])


def rui_icon_center(icon):
    slot = RUI_SLOTS.index(icon)
    row, col = divmod(slot, 13)
    cw, rh = (GRID_R - GRID_L) / 13, (GRID_T - GRID_B) / 2
    return (GRID_L + (col + 0.5) * cw, GRID_T - (row + 0.5) * rh)


def rui_door_zone(door, zone, doors=4):
    """Hand position over a door nameplate zone: 'toggle' (HMN/CPU/off), 'tag' (name tag or CPU level)."""
    gap = 0.016
    w = (RAIL_W - 3 * gap) / 4 if doors >= 4 else 0.3415
    x0 = RAIL_L + door * (w + gap)
    nx = x0 + w * {"toggle": 0.14, "tag": 0.54, "team": 0.90}[zone]
    return tip_to_hand(nx_to_wx(nx), ny_to_wy(NAMEPLATE_NY))


def rui_header(which):
    nx = {"teams": 0.5 * (0.215 + 0.440), "rules": 0.5 * (0.540 + 0.815), "back": 0.865}[which]
    return tip_to_hand(nx_to_wx(nx), ny_to_wy(0.5 * (0.040 + 0.115)))


# Vanilla select (mncharsel.c): icons hit-test the hand directly; Melee Unlocked's General Codes
# start each hand on its door's HMN button at (15 * port - 31, -2.5).
VANILLA_ICON_CENTER = {"falco": (-27.2, 9.5), "fox": (-20.9, 9.5)}
VANILLA_TOGGLE = lambda port: (15.0 * port - 31.0, -2.2)  # noqa: E731
VANILLA_HEADER = {"teams": (-30.0, 23.5), "rules": (0.0, 23.5)}


def stick_steps(delta):
    """Per-frame stick values that move a CSS hand by `delta` world units along one axis.
    mncharsel.c moves the hand 0.0002 * (s^2 - 200) per frame; HSD clamps the stick to 80."""
    step = lambda s: 0.0002 * (s * s - 200)  # noqa: E731
    out, left = [], abs(delta)
    while left >= step(80):
        out.append(80)
        left -= step(80)
    if left > 0.006:
        out.append(max(15, min(80, round(math.sqrt(left / 0.0002 + 200)))))
    sign = 1 if delta >= 0 else -1
    return [sign * s for s in out]


class Script:
    """Builds a host input script (port/runtime/host/window.cpp input_load_script).

    Sections: 'abs' (retraces from boot, until the CSS appears), 'css' (retraces since the VS character
    select first appeared, carried through stage select and match), 'match' (retraces since the match
    started, still counting while paused)."""

    def __init__(self):
        self.entries = {"abs": [], "css": [], "match": []}

    def at(self, section, frame, tokens="", port=1):
        self.entries[section].append((frame, port, tokens))
        return self

    def press(self, section, frame, tokens, port=1, hold=6):
        self.at(section, frame, tokens, port)
        return self.at(section, frame + hold, "", port)

    def move(self, section, frame, dx, dy, port=1):
        """Moves a CSS hand by (dx, dy) world units starting at `frame`; returns the first free frame."""
        for axis, delta in (("sx", dx), ("sy", dy)):
            for s in stick_steps(delta):
                self.at(section, frame, "%s=%d" % (axis, s), port)
                frame += 1
        self.at(section, frame, "", port)
        return frame + 2

    def text(self):
        lines = ["# generated by tools/rui_capture.py", "1"]   # never empty: an empty script fails to load
        heads = {"abs": None, "css": "@scene 2:0", "match": "@matchrt"}
        for section in ("abs", "css", "match"):
            rows = self.entries[section]
            if not rows:
                continue
            if heads[section]:
                if section == "match" and not self.entries["css"]:
                    lines.append("@scene 2:0")
                lines.append(heads[section])
            for frame, port, tokens in sorted(rows, key=lambda r: (r[0], r[1])):
                lines.append(("%d %s %s" % (frame, tokens, "p=%d" % port if port != 1 else "")).rstrip())
        return "\n".join(lines) + "\n"


# ------------------------------------------------------------------------------------------------
# Routes: one input script + test environment each. Shots that share a route share one probe run.
# Frame numbers for the menus come from the Slippi-default boot (online menu at boot, B twice to
# the main menu); later screens are timed from the scene they belong to, so they stay correct when
# the menus before them take a different number of frames.
# ------------------------------------------------------------------------------------------------
DOWN = "sy=-127"


def boot_to_main(s):
    s.press("abs", 300, "B").press("abs", 380, "B")       # online menu -> 1-P menu -> main menu
    return s


def main_menu_pick(s, downs, a_at):
    boot_to_main(s)
    for i in range(downs):
        s.press("abs", 460 + 20 * i, DOWN)
    return s.press("abs", a_at, "A")


def to_vs_css(s):
    return main_menu_pick(s, 1, 500).press("abs", 580, "A")   # VS Mode -> Melee -> character select


def css_pick_both(s, mode, start=100):
    """P1 (pinned on Fox) and P2 (placed on Falco by MELEE_TEST_CSS_CHAR) both lock in."""
    s.press("css", start, "A")
    if mode == "rui":   # the CSS_CHAR hand sits on the icon centre; the puck is the tip
        nxt = s.move("css", start, -TIP[0], -TIP[1], port=2)
        s.press("css", nxt + 2, "A", port=2)
    else:
        s.press("css", start, "A", port=2)
    return s


def p1_pin(mode, what):
    """MELEE_TEST_CSS_HAND / MELEE_TEST_CSS_CHAR settings for P1 by mode."""
    if what in ICON:
        if mode == "rui":
            x, y = tip_to_hand(*rui_icon_center(ICON[what]))
            return {"MELEE_TEST_CSS_HAND": "%.3f,%.3f" % (x, y)}
        return {"MELEE_TEST_CSS_CHAR": str(EXT[what])}
    if what == "p1_tag":
        x, y = rui_door_zone(0, "tag") if mode == "rui" else (-25.0, -19.5)
    else:
        x, y = rui_header(what) if mode == "rui" else VANILLA_HEADER[what]
    return {"MELEE_TEST_CSS_HAND": "%.3f,%.3f,30" % (x, y)}


def route_boot(mode, variant):
    s = Script()
    env, args = {}, []
    if variant == "online_z":
        s.press("abs", 200, "Z")
    elif variant == "menu_1p":
        s.press("abs", 300, "B")
    elif variant == "main":
        boot_to_main(s)
    elif variant == "vs":
        main_menu_pick(s, 1, 500)
    elif variant == "trophies":
        main_menu_pick(s, 2, 520)
    elif variant == "options":
        main_menu_pick(s, 3, 540)
    elif variant == "data":
        main_menu_pick(s, 4, 560)
    elif variant == "title":
        boot_to_main(s).press("abs", 460, "B")
    elif variant in ("f1", "f1_video"):
        args = ["--pc-settings-open"]
        if variant == "f1_video":
            env["MELEE_SETTINGS_TAB"] = "Video"
    return s, env, args, 700


def route_css(mode, variant):
    s = to_vs_css(Script())
    env, args = {}, []
    if variant in ("hover", "lock"):
        env.update(p1_pin(mode, "fox"))
        if variant == "lock":
            s.press("css", 120, "A")
    elif variant == "teams":
        env.update(p1_pin(mode, "teams"))
        s.press("css", 100, "A")
    elif variant == "nametag":
        # P1 picks Fox first (a door only shows a name tag once it is in use), then the hand is
        # pinned over P1's name tag box from frame 90 of the visit and A opens the list.
        env["MELEE_TEST_CSS_CHAR"] = str(EXT["fox"])
        if mode == "rui":
            f = s.move("css", 40, -TIP[0], -TIP[1])
            s.press("css", f + 2, "A")
        else:
            s.press("css", 40, "A")
        x, y = rui_door_zone(0, "tag") if mode == "rui" else (-25.0, -19.5)
        env["MELEE_TEST_CSS_HAND"] = "%.3f,%.3f,90" % (x, y)
        env["MELEE_TEST_NAMETAGS"] = "3"
        s.press("css", 110, "A")
    elif variant == "rules":
        env.update(p1_pin(mode, "rules"))
        s.press("css", 100, "A")
    elif variant == "cpu":
        # P1 locks Fox; P2 starts on Falco, switches its door to CPU, drops the CPU puck on Falco,
        # then grabs its CPU level slider.
        env.update(p1_pin(mode, "fox"))
        env["MELEE_TEST_CSS_CHAR"] = ("-," if mode == "rui" else "%d," % EXT["fox"]) + str(EXT["falco"])
        s.press("css", 90, "A")
        if mode == "rui":
            start = rui_icon_center(ICON["falco"])
            toggle, slider = rui_door_zone(1, "toggle"), rui_door_zone(1, "tag")
            pick = tip_to_hand(*start)
        else:
            start = VANILLA_ICON_CENTER["falco"]
            toggle, pick = VANILLA_TOGGLE(1), VANILLA_ICON_CENTER["falco"]
            slider = (toggle[0] + 4.0, -14.0)
        f = s.move("css", 100, toggle[0] - start[0], toggle[1] - start[1], port=2)
        s.press("css", f, "A", port=2)
        f = s.move("css", f + 10, pick[0] - toggle[0], pick[1] - toggle[1], port=2)
        s.press("css", f, "A", port=2)
        f = s.move("css", f + 10, slider[0] - pick[0], slider[1] - pick[1], port=2)
        env["RUI_CAPTURE_CPU_PLACED_AT"] = str(f - 4)     # bookkeeping only (read back below)
        s.press("css", f + 20, "A", port=2)
        env["RUI_CAPTURE_SLIDER_AT"] = str(f + 20)
    return s, env, args, 1100


def route_sss(mode, variant):
    s = to_vs_css(Script())
    env = p1_pin(mode, "fox")
    env["MELEE_TEST_CSS_CHAR"] = ("-," if mode == "rui" else "%d," % EXT["fox"]) + str(EXT["falco"])
    css_pick_both(s, mode)
    s.press("css", 170, "START")
    # The stage select starts about 1 s after START; inputs below count from the select's own start
    # via the css section (the probe reports exactly where 02:01 begins).
    if variant == "strike":
        s.press("css", 330, "X")
    elif variant == "confirm":
        s.press("css", 330, "A")
    return s, env, [], 1100


# --match forces the players where the VS rules are finalised (gmvsmelee.c); the select screen still
# runs. P1 and P2 stay humans driven by the script; P3 and P4 join as level 9 CPUs.
# The legibility matrix of DIRECTION.md 6.10: the brightest, the busiest and the darkest stages
# (external stage ids, as MELEE_TEST_VS_STAGE takes them).
STAGE_VARIANTS = {"fod": 2, "ys": 8, "ps": 3, "fd": 32, "brinstar": 6, "dl": 28}
MATCH_FOUR = "31:%d:%d:9/c9:15/c9" % (EXT["fox"], EXT["falco"])
MATCH_CPU4 = "31:%d/c9:%d/c9:9/c9:15/c9" % (EXT["fox"], EXT["falco"])


def css_teams_then_pick(s, mode, start=100):
    """Both hands start on their fighters (MELEE_TEST_CSS_CHAR); both lock in, then P1 walks up to the
    SINGLES / TEAMS tab and turns Teams on. Returns the first free frame."""
    tip = (-TIP[0], -TIP[1]) if mode == "rui" else (0.0, 0.0)
    f1 = s.move("css", start, tip[0], tip[1])
    s.press("css", f1 + 2, "A")
    f2 = s.move("css", start, tip[0], tip[1], port=2)
    s.press("css", f2 + 2, "A", port=2)
    fox = rui_icon_center(ICON["fox"]) if mode == "rui" else VANILLA_ICON_CENTER["fox"]
    here = tip_to_hand(*fox) if mode == "rui" else fox
    tab = rui_header("teams") if mode == "rui" else VANILLA_HEADER["teams"]
    f = s.move("css", f1 + 14, tab[0] - here[0], tab[1] - here[1])
    s.press("css", f + 2, "A")
    # Teams puts both on red; P2 cycles its door's team to blue so START is accepted.
    if mode == "rui":
        falco = rui_icon_center(ICON["falco"])
        here2 = tip_to_hand(*falco)
        zone = rui_door_zone(1, "team")
        f2 = s.move("css", f + 12, zone[0] - here2[0], zone[1] - here2[1], port=2)
        s.press("css", f2 + 2, "A", port=2)
        f = max(f, f2)
    return f + 20


def route_match(mode, variant):
    s = to_vs_css(Script())
    env = p1_pin(mode, "fox")
    env["MELEE_TEST_CSS_CHAR"] = ("-," if mode == "rui" else "%d," % EXT["fox"]) + str(EXT["falco"])
    env["MELEE_TEST_VS_STAGE"] = "31"            # Battlefield, no stage select
    args = []
    start_at = 170
    stage = STAGE_VARIANTS.get(variant.replace("cpu4_", ""))
    if stage is not None:
        env["MELEE_TEST_VS_STAGE"] = str(stage)
    if variant == "teams":
        env.pop("MELEE_TEST_CSS_HAND", None)
        env["MELEE_TEST_CSS_CHAR"] = "%d,%d" % (EXT["fox"], EXT["falco"])
        start_at = max(170, css_teams_then_pick(s, mode))
    else:
        css_pick_both(s, mode)
    if variant in ("four", "teams"):
        args = ["--match", MATCH_FOUR]
    elif variant.startswith("cpu4"):
        args = ["--match", MATCH_CPU4.replace("31:", "%s:" % env["MELEE_TEST_VS_STAGE"], 1)]
    if variant == "columns":
        env["RUI_SETTING_redesigned_ui_hud_layout"] = "1"
    elif variant == "reduced":
        env["RUI_SETTING_redesigned_ui_motion"] = "1"
    s.press("css", start_at, "START")
    # Both drop through their side platforms; Falco walks left into Fox, who keeps down-smashing
    # (it hits on both sides). The match section counts from GO.
    s.press("match", 20, "sy=-80", hold=4).press("match", 20, "sy=-80", port=2, hold=4)
    s.at("match", 60, "sx=-50", port=2).at("match", 260, "", port=2)
    for k in range(12):
        s.press("match", 60 + 25 * k, "cy=-127", hold=4)
    if variant in ("pause", "results"):
        s.press("match", 420, "START")
    if variant == "results":
        s.at("match", 470, "L R A START").at("match", 520)
    frames = 30000 if variant in ("low_time", "cpu4") else 9000 if variant.startswith("cpu4_") else 1800
    return s, env, args, frames


ROUTES = {"boot": route_boot, "css": route_css, "sss": route_sss, "match": route_match}

# anchor: 'abs' (boot frame) or a scene 'MM:mm' (first time it is entered), '+MM:mm' (first scene
# change after that scene), 'env:NAME' (a frame recorded by the route relative to 02:00).
SHOTS = [
    # name, state, route, variant, anchor, offset, kind, description
    ("online_menu", "", "boot", "online", "abs", 240, "still", "Online menu at boot (Slippi page, offline)"),
    ("online_menu", "yougame", "boot", "online_z", "abs", 260, "still", "Online menu after Z (other page)"),
    ("menu_1p", "", "boot", "menu_1p", "abs", 370, "still", "1-P Mode submenu (B from the online menu)"),
    ("main_menu", "", "boot", "main", "abs", 450, "still", "Main menu, 1-P Mode highlighted"),
    ("menu_vs", "", "boot", "vs", "abs", 570, "still", "VS Mode submenu"),
    ("menu_trophies", "", "boot", "trophies", "abs", 600, "still", "Trophies submenu"),
    ("menu_options", "", "boot", "options", "abs", 620, "still", "Options submenu"),
    ("menu_data", "", "boot", "data", "abs", 640, "still", "Data submenu"),
    ("title", "", "boot", "title", "abs", 620, "still", "Title screen (B from the main menu)"),
    ("burst_menu", "main_to_vs", "boot", "vs", "abs", 496, "burst", "Main menu -> VS Mode transition"),
    ("settings_f1", "", "boot", "f1", "abs", 240, "still", "F1 PC Settings overlay (home) over the online menu"),
    ("settings_f1", "video", "boot", "f1_video", "abs", 240, "still", "F1 PC Settings overlay, Video page"),
    ("settings_window", "", None, None, None, 0, "window", "Standalone settings window (launcher), MELEE_TEST_SETTINGS_SHOT"),
    ("css", "empty", "css", "empty", "02:00", 120, "still", "VS character select, nobody picked"),
    ("burst_css", "enter", "css", "empty", "02:00", 0, "burst", "VS Mode -> character select entry"),
    ("css", "p1_hover", "css", "hover", "02:00", 110, "still", "P1 hovering Fox"),
    ("css", "p1_locked", "css", "lock", "02:00", 180, "still", "P1 locked on Fox"),
    ("burst_css", "lockin", "css", "lock", "02:00", 116, "burst", "P1 lock-in on Fox"),
    ("css", "cpu_p2", "css", "cpu", "env:RUI_CAPTURE_CPU_PLACED_AT", 0, "still", "P1 Fox locked, P2 switched to CPU on Falco"),
    ("css", "cpu_slider", "css", "cpu", "env:RUI_CAPTURE_SLIDER_AT", 12, "still", "P2 CPU level slider grabbed"),
    ("css", "teams", "css", "teams", "02:00", 160, "still", "Teams toggled from the header"),
    ("css", "rules", "css", "rules", "02:00", 160, "still", "Rules header pressed"),
    ("css", "nametag", "css", "nametag", "02:00", 150, "still", "P1 name tag dropdown (3 seeded tags)"),
    ("sss", "hover", "sss", "hover", "02:01", 90, "still", "Stage select, default cursor"),
    ("burst_sss", "enter", "sss", "hover", "02:01", 0, "burst", "Character select -> stage select"),
    ("sss", "strike", "sss", "strike", "02:01", 150, "still", "Stage select after X (strike) on the hovered stage"),
    ("sss", "confirm", "sss", "confirm", "02:01", 172, "still", "Stage chosen with A: confirm / loading transition"),
    ("burst_sss", "confirm", "sss", "confirm", "02:01", 152, "burst", "Stage confirm -> loading"),
    ("match", "ready", "match", "hud", "02:02", 30, "still", "Match intro (Ready)"),
    ("burst_match", "go", "match", "hud", "02:02", 82, "burst", "Ready -> GO"),
    ("hud", "early", "match", "hud", "02:02", 200, "still", "In-match HUD, early"),
    ("hud", "damage", "match", "hud", "02:02", 320, "still", "In-match HUD after Fox's down-smashes hit Falco"),
    ("hud", "low_time", "match", "low_time", "02:02", 28500, "still", "In-match HUD, about 7 s left on the 8:00 timer"),
    ("pause", "", "match", "pause", "02:02", 620, "still", "Pause menu"),
    ("burst_pause", "open", "match", "pause", "02:02", 538, "burst", "Pause open"),
    ("results", "", "match", "results", "+02:02", 150, "still", "Game end / results after L+R+A+Start"),
    # Main Stage P1 match states (DIRECTION.md 6.9-6.11).
    ("hud", "columns", "match", "columns", "02:02", 320, "still", "1v1 HUD with the Classic columns setting"),
    ("hud", "four", "match", "four", "02:02", 320, "still", "Four-player free-for-all HUD (P3, P4 level 9 CPUs via --match)"),
    ("hud", "teams", "match", "teams", "02:02", 320, "still", "Teams HUD (Teams turned on by P2 at the select screen)"),
    ("hud", "cpu4_mid", "match", "cpu4", "02:02", 7200, "still", "Four level 9 CPUs, two minutes in (stock losses)"),
    ("hud", "cpu4_late", "match", "cpu4", "+02:02", -400, "still", "Four level 9 CPUs, shortly before the last KO"),
    ("banner", "game", "match", "cpu4", "+02:02", -90, "still", "GAME! with the winner's underline"),
    ("burst_banner", "game", "match", "cpu4", "+02:02", -150, "burst", "The last KO -> GAME!"),
    ("banner", "time", "match", "low_time", "02:02", 28990, "still", "TIME! after the 8:00 timer runs out"),
    ("burst_match", "go_reduced", "match", "reduced", "02:02", 82, "burst", "Ready -> GO with Motion: Reduced"),
    ("burst_hud", "hit", "match", "hud", "02:02", 290, "burst", "Hit feedback on Falco's plate (punch, shake, delta chip)"),
    ("stage_fod", "hit", "match", "fod", "02:02", 320, "still", "1v1 HUD on Fountain of Dreams after the first hits"),
    ("stage_fod", "cpu4", "match", "cpu4_fod", "02:02", 3600, "still", "Four level 9 CPUs on Fountain of Dreams, one minute in"),
    ("stage_fod", "cpu4_late", "match", "cpu4_fod", "02:02", 7800, "still", "Four level 9 CPUs on Fountain of Dreams, two minutes in"),
    ("stage_ys", "hit", "match", "ys", "02:02", 320, "still", "1v1 HUD on Yoshi's Story after the first hits"),
    ("stage_ys", "cpu4", "match", "cpu4_ys", "02:02", 3600, "still", "Four level 9 CPUs on Yoshi's Story, one minute in"),
    ("stage_ys", "cpu4_late", "match", "cpu4_ys", "02:02", 7800, "still", "Four level 9 CPUs on Yoshi's Story, two minutes in"),
    ("stage_ps", "hit", "match", "ps", "02:02", 320, "still", "1v1 HUD on Pokemon Stadium after the first hits"),
    ("stage_ps", "cpu4", "match", "cpu4_ps", "02:02", 3600, "still", "Four level 9 CPUs on Pokemon Stadium, one minute in"),
    ("stage_ps", "cpu4_late", "match", "cpu4_ps", "02:02", 7800, "still", "Four level 9 CPUs on Pokemon Stadium, two minutes in"),
    ("stage_fd", "hit", "match", "fd", "02:02", 320, "still", "1v1 HUD on Final Destination after the first hits"),
    ("stage_fd", "cpu4", "match", "cpu4_fd", "02:02", 3600, "still", "Four level 9 CPUs on Final Destination, one minute in"),
    ("stage_fd", "cpu4_late", "match", "cpu4_fd", "02:02", 7800, "still", "Four level 9 CPUs on Final Destination, two minutes in"),
    ("stage_brinstar", "hit", "match", "brinstar", "02:02", 320, "still", "1v1 HUD on Brinstar after the first hits"),
    ("stage_brinstar", "cpu4", "match", "cpu4_brinstar", "02:02", 3600, "still", "Four level 9 CPUs on Brinstar, one minute in"),
    ("stage_brinstar", "cpu4_late", "match", "cpu4_brinstar", "02:02", 7800, "still", "Four level 9 CPUs on Brinstar, two minutes in"),
    ("stage_dl", "hit", "match", "dl", "02:02", 320, "still", "1v1 HUD on Dream Land after the first hits"),
    ("stage_dl", "cpu4", "match", "cpu4_dl", "02:02", 3600, "still", "Four level 9 CPUs on Dream Land, one minute in"),
    ("stage_dl", "cpu4_late", "match", "cpu4_dl", "02:02", 7800, "still", "Four level 9 CPUs on Dream Land, two minutes in"),
]
DEFAULT_SKIP = {"hud_low_time", "banner_time", "hud_cpu4_mid", "hud_cpu4_late", "banner_game",
                "burst_banner_game"} | {"stage_%s_%s" % (k, v) for k in STAGE_VARIANTS for v in ("cpu4", "cpu4_late")}   # long matches; add with --surfaces or --all


def shot_id(shot):
    return shot[0] + ("_" + shot[1] if shot[1] else "")


# ------------------------------------------------------------------------------------------------
# Running the game
# ------------------------------------------------------------------------------------------------
def settings_text(mode, res, aspect, backend="d3d12"):
    on = mode == "rui"
    return "\n".join([
        "backend %s" % backend, "vsync 0", "fps 60", "window %s" % res, "scale 0",
        "fullscreen 0", "showfps 0", "pathtracing 0", "dlss 0", "framegen 0",
        "widescreen 0", "truewidescreen %d" % (1 if aspect == "16:9" else 0), "truewsaspect 0",
        "overlaystyle %d" % (8 if on else 0),
        "redesigned_ui %d" % on, "redesigned_ui_hud 1", "redesigned_ui_pause 1",
        "redesigned_ui_menus 1", "redesigned_ui_select 1", ""])


def snapshot_bin(exe, dest):
    """Copies the executable folder (minus build by-products) so a rebuild can run meanwhile."""
    dest.mkdir(parents=True, exist_ok=True)
    for item in exe.parent.iterdir():
        if item.suffix.lower() in (".lib", ".map", ".exp", ".pdb", ".ilk") or item.name.endswith("_test.exe"):
            continue
        if item.suffix.lower() == ".exe" and item.name != exe.name:
            continue
        if item.is_dir():
            shutil.copytree(item, dest / item.name, dirs_exist_ok=True)
        else:
            shutil.copy2(item, dest / item.name)
    return dest / exe.name


SCENE_RE = re.compile(r"scene: major ([0-9A-Fa-f]{2}) minor ([0-9A-Fa-f]{2}) \(frame (\d+)\)")


def scenes(log_text):
    return [("%s:%s" % (a.upper(), b.upper()), int(f)) for a, b, f in SCENE_RE.findall(log_text)]


class Runner:
    def __init__(self, args, out, exe):
        self.args, self.out, self.exe = args, out, exe
        self.work = out / "_work"
        self.work.mkdir(parents=True, exist_ok=True)

    def run(self, tag, mode, route, variant, frames, capture=None):
        """One hidden game run; returns (log text, scene list, run folder)."""
        script, env_extra, extra, _ = ROUTES[route](mode, variant)
        d = self.work / mode / tag
        if d.exists():
            shutil.rmtree(d)
        (d / "user").mkdir(parents=True)
        extra_settings = ["%s %s" % (k[len("RUI_SETTING_"):], v) for k, v in env_extra.items() if k.startswith("RUI_SETTING_")]
        (d / "settings.ini").write_text(settings_text(mode, self.args.res, self.args.aspect, self.args.backend) + "\n".join(extra_settings) + "\n")
        (d / "script.txt").write_text(script.text())
        env = os.environ.copy()
        for k in list(env):
            if k.startswith("MELEE_TEST_") or k in ("MELEE_SETTINGS_TAB",):
                del env[k]
        env.update({k: v for k, v in env_extra.items() if not k.startswith(("RUI_CAPTURE_", "RUI_SETTING_"))})
        env["MELEE_TEST_RUI_FIXED_DT"] = "1"
        env["MELEE_NO_GC_ADAPTER"] = "1"
        env["MELEE_TEST_BIG_WINDOW"] = "1"   # the exact client size: the back buffer and the overlay agree
        cmd = [str(self.exe), "--iso", str(self.args.iso), "--hidden", "--fast", "--volume", "0", "--no-music",
               "--load-settings", "--settings-path", str(d / "settings.ini"), "--pc-settings",
               "--user-dir", str(d / "user"), "--card-dir", str(d / "card"), "--replay-dir", str(d / "replays"),
               "--log-file", str(d / "game.log"), "--window", self.args.res, "--scale", "auto",
               "--rng-seed", "305419896", "--time-base", "1",
               "--script", str(d / "script.txt"), "--frames", str(frames)]
        cmd += ["--aspect", "4:3"] if self.args.aspect == "4:3" else ["--true-widescreen=16:9"]
        cmd += extra
        if capture:
            cmd += ["--capture", str(d / "cap.ppm"), "--capture-frame", "0", "--capture-sim-frame", str(capture[0])]
            if capture[1] > 1:
                cmd += ["--capture-burst", str(capture[1])]
        (d / "command.txt").write_text(subprocess.list2cmdline(cmd))
        t0 = time.monotonic()
        try:
            with (d / "stdout.txt").open("w") as so:
                code = subprocess.run(cmd, cwd=ROOT, env=env, stdout=so, stderr=subprocess.STDOUT,
                                      timeout=self.args.timeout, creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0)).returncode
        except subprocess.TimeoutExpired:
            code = "timeout"
        log = (d / "game.log").read_text(errors="replace") if (d / "game.log").is_file() else ""
        return {"code": code, "log": log, "scenes": scenes(log), "dir": d, "seconds": round(time.monotonic() - t0, 1),
                "env": env_extra}

    def settings_window(self, mode, png):
        d = self.work / mode / "settings_window"
        d.mkdir(parents=True, exist_ok=True)
        (d / "settings.ini").write_text(settings_text(mode, self.args.res, self.args.aspect))
        env = {k: v for k, v in os.environ.items() if not k.startswith("MELEE_TEST_")}
        env["MELEE_TEST_SETTINGS_SHOT"] = str(d / "shot.bmp")
        cmd = [str(self.exe), "--settings-window", "--settings-path", str(d / "settings.ini"),
               "--log-file", str(d / "settings.log")]
        try:
            code = subprocess.run(cmd, cwd=ROOT, env=env, timeout=60, stdout=subprocess.DEVNULL,
                                  stderr=subprocess.DEVNULL, creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0)).returncode
        except subprocess.TimeoutExpired:
            code = "timeout"
        if (d / "shot.bmp").is_file():
            with Image.open(d / "shot.bmp") as im:
                im.convert("RGB").save(png)
            return True, code
        return False, code


def resolve_anchor(anchor, offset, probe):
    sc = probe["scenes"]
    if anchor == "abs":
        return offset
    if anchor.startswith("env:"):
        base = next((f for s, f in sc if s == "02:00"), None)
        rel = probe["env"].get(anchor[4:])
        return None if base is None or rel is None else base + int(rel) + offset
    after = anchor.startswith("+")
    key = anchor.lstrip("+")
    for i, (s, f) in enumerate(sc):
        if s == key:
            if not after:
                return f + offset
            return sc[i + 1][1] + offset if i + 1 < len(sc) else None
    return None


# ------------------------------------------------------------------------------------------------
# Images
# ------------------------------------------------------------------------------------------------
def font(size):
    for name in ("segoeui.ttf", "arial.ttf", "DejaVuSans.ttf"):
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            continue
    return ImageFont.load_default()


def thumb(path, w):
    with Image.open(path) as im:
        im = im.convert("RGB")
        return im.resize((w, max(1, round(im.height * w / im.width))), Image.LANCZOS)


def label_sheet(cells, cols, cell_w, title, dest):
    """cells: list of (label, path or None). Writes a labelled grid."""
    f, ft = font(15), font(22)
    imgs = [(lab, thumb(p, cell_w) if p and Path(p).is_file() else None) for lab, p in cells]
    cell_h = max([im.height for _, im in imgs if im] or [round(cell_w * 0.75)])
    lab_h, pad = 24, 10
    rows = (len(imgs) + cols - 1) // cols
    sheet = Image.new("RGB", (cols * (cell_w + pad) + pad, 44 + rows * (cell_h + lab_h + pad) + pad), (16, 18, 24))
    d = ImageDraw.Draw(sheet)
    d.text((pad, 10), title, fill=(240, 240, 245), font=ft)
    for i, (lab, im) in enumerate(imgs):
        x = pad + (i % cols) * (cell_w + pad)
        y = 44 + (i // cols) * (cell_h + lab_h + pad)
        d.text((x, y + 3), lab, fill=(200, 210, 230), font=f)
        if im:
            sheet.paste(im, (x, y + lab_h))
        else:
            d.rectangle([x, y + lab_h, x + cell_w - 1, y + lab_h + cell_h - 1], outline=(120, 60, 60))
            d.text((x + 10, y + lab_h + 10), "missing", fill=(220, 120, 120), font=f)
    sheet.save(dest)


def filmstrip(frames, dest, gif=None, width=480):
    ims = [thumb(p, width) for p in frames]
    if not ims:
        return
    f = font(14)
    strip = Image.new("RGB", (len(ims) * (width + 4) + 4, ims[0].height + 30), (16, 18, 24))
    d = ImageDraw.Draw(strip)
    for i, im in enumerate(ims):
        strip.paste(im, (4 + i * (width + 4), 26))
        d.text((8 + i * (width + 4), 5), Path(frames[i]).stem.split("_")[-1], fill=(220, 220, 230), font=f)
    strip.save(dest)
    if gif:
        full = [Image.open(p).convert("RGB").resize((960, round(960 * ims[0].height / width))) for p in frames]
        full[0].save(gif, save_all=True, append_images=full[1:], duration=100, loop=0)


# ------------------------------------------------------------------------------------------------
# Compare
# ------------------------------------------------------------------------------------------------
def compare(a, b, out):
    a, b = Path(a), Path(b)
    out = Path(out) if out else b / ("compare_vs_" + a.name)
    out.mkdir(parents=True, exist_ok=True)
    rows, report = [], []
    names = sorted({p.relative_to(a).as_posix() for p in a.rglob("*.png")
                    if "_work" not in p.parts and "frames" not in p.parts and "compare" not in p.name and "sheet" not in p.name
                    and "filmstrip" not in p.name})
    for rel in names:
        pa, pb = a / rel, b / rel
        if not pb.is_file():
            report.append({"file": rel, "status": "missing in B"})
            continue
        with Image.open(pa) as ia, Image.open(pb) as ib:
            ia, ib = ia.convert("RGB"), ib.convert("RGB")
            if ia.size != ib.size:
                ib = ib.resize(ia.size)
            diff = ImageChops.difference(ia, ib)
            gray = diff.convert("L")
            hist = gray.histogram()
            changed = sum(hist[16:]) / (ia.width * ia.height)
            heat = Image.merge("RGB", (gray.point(lambda v: min(255, v * 4)), gray.point(lambda v: 0), gray.point(lambda v: 0)))
            w = 640
            h = round(ia.height * w / ia.width)
            row = Image.new("RGB", (3 * w + 16, h), (16, 18, 24))
            for k, im in enumerate((ia, ib, Image.blend(ia, heat, 0.6))):
                row.paste(im.resize((w, h)), (k * (w + 8), 0))
            dest = out / rel.replace("/", "__")
            row.save(dest)
            rows.append(("%s  (%.2f%% px changed)" % (rel, 100 * changed), dest))
            report.append({"file": rel, "changed_fraction": round(changed, 5), "sheet": dest.name})
    label_sheet(rows, 1, 3 * 640 + 16, "A: %s | B: %s | diff over A" % (a, b), out / "compare_sheet.png")
    (out / "compare.json").write_text(json.dumps(report, indent=2))
    print("compare: %d images, sheet %s" % (len(rows), out / "compare_sheet.png"))
    for r in report:
        if r.get("changed_fraction", 0) > 0.002 or "status" in r:
            print("  %-40s %s" % (r["file"], r.get("status") or "%.2f%% changed" % (100 * r["changed_fraction"])))


# ------------------------------------------------------------------------------------------------
def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", type=Path, help="output folder (default captures/rui/<timestamp>)")
    ap.add_argument("--surfaces", help="comma-separated shot ids or prefixes (see --list); default all but slow ones")
    ap.add_argument("--all", action="store_true", help="include slow shots (hud_low_time)")
    ap.add_argument("--rui", choices=["on", "off", "both"], default="both")
    ap.add_argument("--res", default="1920x1080")
    ap.add_argument("--aspect", choices=["4:3", "16:9"], default="4:3")
    ap.add_argument("--backend", choices=["d3d12", "vulkan", "d3d11"], default="d3d12",
                    help="graphics backend of the captured runs (the overlay's dynamic fonts need each one)")
    ap.add_argument("--exe", type=Path)
    ap.add_argument("--iso", type=Path)
    ap.add_argument("--jobs", type=int, default=max(2, min(10, (os.cpu_count() or 4) // 2)))
    ap.add_argument("--timeout", type=int, default=300, help="seconds per game run")
    ap.add_argument("--burst", default="30:3", help="burst frames:step (default 30 frames, every 3rd kept)")
    ap.add_argument("--no-gif", action="store_true")
    ap.add_argument("--keep-work", action="store_true", help="keep per-run logs, scripts and raw PPMs")
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--compare", nargs=2, metavar=("A", "B"))
    args = ap.parse_args()

    if args.list:
        for sh in SHOTS:
            print("%-26s %-6s %s%s" % (shot_id(sh), sh[6], sh[7], "  (slow, opt-in)" if shot_id(sh) in DEFAULT_SKIP else ""))
        return 0
    if args.compare:
        compare(args.compare[0], args.compare[1], args.out)
        return 0
    if not re.fullmatch(r"\d{3,5}x\d{3,5}", args.res):
        ap.error("--res must look like 1920x1080")
    exe = args.exe or next((p for p in EXE_CANDIDATES if p.is_file()), None)
    if not exe or not Path(exe).is_file():
        ap.error("melee_source.exe not found; build it (docs/build-source-port.md) or pass --exe")
    exe = Path(exe).resolve()
    args.iso = find_iso(args.iso)
    if not args.iso:
        ap.error("cannot find the Melee ISO; pass --iso or set MELEE_ISO")
    gcc_dll = ROOT / "build-sourceport-gcc/melee_game.dll"
    if gcc_dll.is_file() and (exe.parent / "melee_game.dll").is_file() and \
            gcc_dll.stat().st_mtime > (exe.parent / "melee_game.dll").stat().st_mtime + 1:
        print("warning: build-sourceport-gcc/melee_game.dll is newer than the one beside %s (copy it over)" % exe.name)

    stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
    out = (args.out or ROOT / "captures/rui" / stamp).resolve()
    out.mkdir(parents=True, exist_ok=True)
    burst_n, burst_step = (int(v) for v in args.burst.split(":"))

    wanted = [s for s in SHOTS]
    if args.surfaces:
        keys = [k.strip() for k in args.surfaces.split(",") if k.strip()]
        wanted = [s for s in SHOTS if any(shot_id(s) == k or shot_id(s).startswith(k) for k in keys)]
        if not wanted:
            ap.error("no shot matches --surfaces (see --list)")
    elif not args.all:
        wanted = [s for s in SHOTS if shot_id(s) not in DEFAULT_SKIP]
    modes = ["rui", "vanilla"] if args.rui == "both" else [MODES[args.rui]]

    t_start = time.monotonic()
    print("rui_capture: %d shots x %s -> %s" % (len(wanted), "/".join(modes), out))
    print("  exe %s (built %s)" % (exe, datetime.datetime.fromtimestamp(exe.stat().st_mtime).strftime("%Y-%m-%d %H:%M")))
    bin_exe = snapshot_bin(exe, out / "_bin")
    runner = Runner(args, out, bin_exe)

    # Pass 1: one probe per (mode, route, variant) for the scene timeline.
    probes_needed = sorted({(m, s[2], s[3]) for m in modes for s in wanted if s[2]})
    probes = {}
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        futs = {}
        for m, route, variant in probes_needed:
            frames = ROUTES[route](m, variant)[3]
            if route == "match" and variant == "low_time":
                frames = 1800   # only the match start is needed
            futs[pool.submit(runner.run, "probe_%s_%s" % (route, variant), m, route, variant, frames)] = (m, route, variant)
        for fu in concurrent.futures.as_completed(futs):
            probes[futs[fu]] = fu.result()
    print("  probes: %d runs in %.0f s" % (len(probes), time.monotonic() - t_start))

    # Pass 2: the captures.
    jobs = []
    for m in modes:
        (out / m).mkdir(exist_ok=True)
        for sh in wanted:
            jobs.append((m, sh))
    records = []

    def capture(m, sh):
        sid = shot_id(sh)
        name, state, route, variant, anchor, offset, kind, desc = sh
        rec = {"id": sid, "mode": m, "surface": name, "state": state, "kind": kind, "description": desc}
        if kind == "window":
            ok, code = runner.settings_window(m, out / m / (sid + ".png"))
            rec.update(file="%s/%s.png" % (m, sid) if ok else None, exit=code)
            if not ok:
                rec["why"] = "settings window shot not written"
            return rec
        probe = probes[(m, route, variant)]
        frame = resolve_anchor(anchor, offset, probe)
        rec.update(route="%s/%s" % (route, variant), anchor=anchor, offset=offset, probe_scenes=probe["scenes"])
        if frame is None:
            rec.update(file=None, why="anchor %s never reached in the probe run (scenes %s)" % (anchor, probe["scenes"]))
            return rec
        count = burst_n if kind == "burst" else 1
        r = runner.run(sid, m, route, variant, frame + count + 20, (frame, count))
        rec.update(sim_frame=frame, exit=r["code"], seconds=r["seconds"])
        if r["scenes"][:len(probe["scenes"])] != probe["scenes"][:len(r["scenes"])]:
            rec["warning"] = "scene timing differs from the probe: %s" % r["scenes"]
        scene_now = [s for s, f in r["scenes"] if f <= frame]
        rec["scene_at_capture"] = scene_now[-1] if scene_now else None
        if kind == "still":
            ppm = r["dir"] / "cap.ppm"
            if ppm.is_file():
                with Image.open(ppm) as im:
                    im.convert("RGB").save(out / m / (sid + ".png"))
                rec["file"] = "%s/%s.png" % (m, sid)
            else:
                rec.update(file=None, why="no capture written (exit %s)" % r["code"])
        else:
            raw = sorted(r["dir"].glob("cap_*.ppm"))
            keep = raw[::burst_step]
            fdir = out / m / "frames" / sid
            fdir.mkdir(parents=True, exist_ok=True)
            pngs = []
            for i, p in enumerate(keep):
                dest = fdir / ("%s_%02d.png" % (sid, i))
                with Image.open(p) as im:
                    im.convert("RGB").save(dest)
                pngs.append(dest)
            if pngs:
                filmstrip(pngs, out / m / (sid + ".png"), None if args.no_gif else out / m / (sid + ".gif"))
                rec.update(file="%s/%s.png" % (m, sid), frames=[p.relative_to(out).as_posix() for p in pngs],
                           gif=None if args.no_gif else "%s/%s.gif" % (m, sid), spacing_frames=burst_step)
            else:
                rec.update(file=None, why="burst wrote no frames (exit %s)" % r["code"])
        if not args.keep_work:
            for p in r["dir"].glob("*.ppm"):
                p.unlink()
        return rec

    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        futs = [pool.submit(capture, m, sh) for m, sh in jobs]
        for fu in concurrent.futures.as_completed(futs):
            rec = fu.result()
            records.append(rec)
            print("  %-8s %-26s %s" % (rec["mode"], rec["id"], rec.get("file") or "MISSED: " + rec.get("why", "?")))

    order = {shot_id(s): i for i, s in enumerate(SHOTS)}
    records.sort(key=lambda r: (order[r["id"]], r["mode"]))
    wall = time.monotonic() - t_start

    # Sheets: still shots side by side per mode; bursts on their own sheet.
    stills = [s for s in wanted if s[6] != "burst"]
    cells = []
    for sh in stills:
        for m in modes:
            f = out / m / (shot_id(sh) + ".png")
            cells.append(("%s  [%s]" % (shot_id(sh), m), f if f.is_file() else None))
    label_sheet(cells, 2 * len(modes) if len(modes) > 1 else 4, 480,
                "Redesigned UI captures  %s  %s %s" % (stamp, args.res, args.aspect), out / "contact_sheet.png")
    bursts = [s for s in wanted if s[6] == "burst"]
    if bursts:
        cells = [("%s  [%s]" % (shot_id(s), m), out / m / (shot_id(s) + ".png")) for s in bursts for m in modes]
        label_sheet(cells, 1, 1900, "Motion bursts (every %d frames)" % burst_step, out / "bursts_sheet.png")

    index = {"generated": stamp, "exe": str(exe), "exe_built": datetime.datetime.fromtimestamp(exe.stat().st_mtime).isoformat(),
             "iso": "(user's disc, read-only)", "res": args.res, "aspect": args.aspect, "modes": modes,
             "wall_seconds": round(wall, 1), "contact_sheet": "contact_sheet.png",
             "bursts_sheet": "bursts_sheet.png" if bursts else None, "shots": records}
    for r in records:
        r.pop("probe_scenes", None)
    (out / "index.json").write_text(json.dumps(index, indent=2))
    md = ["# Redesigned UI captures %s" % stamp, "",
          "Resolution %s, aspect %s, modes %s, %.0f s wall. Contact sheet: `contact_sheet.png`%s." %
          (args.res, args.aspect, ", ".join(modes), wall, ", bursts: `bursts_sheet.png`" if bursts else ""), "",
          "| shot | mode | file | state shown | notes |", "|---|---|---|---|---|"]
    for r in records:
        md.append("| %s | %s | %s | %s | %s |" % (r["id"], r["mode"], "`%s`" % r["file"] if r.get("file") else "missed",
                                                  r["description"], r.get("why") or r.get("warning") or
                                                  ("sim frame %s, scene %s" % (r.get("sim_frame"), r.get("scene_at_capture"))
                                                   if r.get("sim_frame") is not None else "")))
    (out / "index.md").write_text("\n".join(md) + "\n", encoding="utf-8")
    if not args.keep_work:
        shutil.rmtree(out / "_bin", ignore_errors=True)
    got = sum(1 for r in records if r.get("file"))
    print("done: %d/%d captured in %.0f s -> %s" % (got, len(records), wall, out))
    return 0 if got == len(records) else 1


if __name__ == "__main__":
    raise SystemExit(main())
