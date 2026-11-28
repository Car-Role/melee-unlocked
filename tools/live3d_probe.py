#!/usr/bin/env python3
"""Hands-off checks for the live 3D fighter in the Redesigned character select
(docs/redesigned-ui/live-3d.md, phase L-A: gate 0 and the nine pass criteria).

Every run is hidden (no window, no real mouse or keyboard) and private (its own settings, user, card
and replay folders), exactly as tools/rui_capture.py runs the game. Pad input comes from a script.

    python tools/live3d_probe.py gate0        # heap 0 free on the select with four doors locked
    python tools/live3d_probe.py shows        # 1: the model shows, and covers 15-60% of its rectangle
    python tools/live3d_probe.py resolution   # 2: the view at the window's resolution (1080p, 1440p, 4K)
    python tools/live3d_probe.py input        # 3: lock-in and Fox -> Falco bursts: never a wrong fighter
    python tools/live3d_probe.py lives        # 4: the idle animation moves and loops; Motion Off holds
    python tools/live3d_probe.py digest       # 5: state digest, seed and heaps 3-5 the same on and off
    python tools/live3d_probe.py leak         # 6: 50 pick / take-back cycles leave heap 0 as it was
    python tools/live3d_probe.py budget       # 7: the budget lines over 20 runs, on and off
    python tools/live3d_probe.py fallbacks    # 8: each forced failure looks exactly like the feature off
    python tools/live3d_probe.py underneath   # 9: the game's own picture stays the erase colour
    python tools/live3d_probe.py all          # everything above; summary.json

Output goes to captures/rui/live3d/ (git-ignored): one folder per run, PNGs, and <check>.json.
Set MELEE_ISO (or rely on tools/melee_iso.py) for the disc.
"""
import argparse
import json
import os
import re
import shutil
import statistics
import subprocess
import sys
from pathlib import Path

from PIL import Image, ImageChops

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import rui_capture as rc  # noqa: E402

OUT = ROOT / "captures/rui/live3d"
EXE = ROOT / "build-host-full/port/Release/melee_source.exe"
ERASE = (10, 15, 24)   # the Redesigned select's erase colour (mncharsel.c mu_css_camera_render)

L3_RE = re.compile(r"rui-budget seq=(\d+) screen=(\d+) .*? us=([\d.]+) vtx=(-?\d+).*? l3sim=(\d+) l3n=(\d+) "
                   r"l3res=([\d.]+) l3show=(\d) l3kind=(-?\d+) l3st=(\d+) l3age=(-?\d+) "
                   r"l3rect=(-?[\d.]+),(-?[\d.]+),(-?[\d.]+),(-?[\d.]+) l3vk=(-?\d+)")
LOAD_RE = re.compile(r"live3d: load kind=(\d+) costume=(\d+) state=(\d+) module=(\d+) us=(\d+) heap0_free=(\d+) "
                     r"anim_frames=(-?[\d.]+)")
FREED_RE = re.compile(r"live3d: freed kind=(\d+) heap0_free=(\d+) module=(\d+)")
ENTER_RE = re.compile(r"live3d: enter on=(\d) flags=([0-9A-F]+) heap0_free=(\d+)")
RESOLVE_RE = re.compile(r"live view (\d) resolved: EFB (\d+)x(\d+) at \((\d+),(\d+)\), x(\d+), into (\d+)x(\d+), (\d+) taps")
HASH_RE = re.compile(r"live3d: heaphash match_frame=0 h3=([0-9A-F]+) h4=([0-9A-F]+) h5=([0-9A-F]+) seed=([0-9A-F]+)")
BAD_LOG_RE = re.compile(r"assert|panic|exception|crash|error|failed|refused|corrupt", re.I)
# Lines a clean run prints anyway (the private card folder starts empty, no Gecko codes file).
BENIGN_RE = re.compile(r"no save file|GeckoCodes\.ini not found|card not mounted")


# ------------------------------------------------------------------------------------------------
# Running the game
# ------------------------------------------------------------------------------------------------
def run(name, script, env_extra, frames, args=None, settings_extra="", capture=None, res="1920x1080",
        mode="rui", timeout=900):
    d = OUT / name
    if d.exists():
        shutil.rmtree(d)
    (d / "user").mkdir(parents=True)
    (d / "settings.ini").write_text(rc.settings_text(mode, res, "16:9") + settings_extra)
    (d / "script.txt").write_text(script.text())
    env = os.environ.copy()
    for k in list(env):
        if k.startswith("MELEE_TEST_"):
            del env[k]
    env.update(env_extra)
    env["MELEE_TEST_RUI_FIXED_DT"] = "1"
    env["MELEE_NO_GC_ADAPTER"] = "1"
    env["MELEE_TEST_BIG_WINDOW"] = "1"
    env.setdefault("MELEE_TEST_RUI_BUDGET", "1")
    iso = rc.find_iso()
    if iso is None:
        raise SystemExit("no disc: set MELEE_ISO")
    cmd = [str(EXE), "--iso", str(iso), "--hidden", "--fast", "--volume", "0", "--no-music",
           "--load-settings", "--settings-path", str(d / "settings.ini"), "--pc-settings",
           "--user-dir", str(d / "user"), "--card-dir", str(d / "card"), "--replay-dir", str(d / "replays"),
           "--log-file", str(d / "game.log"), "--window", res, "--scale", "auto",
           "--rng-seed", "305419896", "--time-base", "1",
           "--script", str(d / "script.txt"), "--frames", str(frames), "--true-widescreen=16:9"]
    if capture:
        cmd += ["--capture", str(d / "cap.ppm"), "--capture-frame", "0", "--capture-sim-frame", str(capture[0])]
        if capture[1] > 1:
            cmd += ["--capture-burst", str(capture[1])]
    cmd += args or []
    (d / "command.txt").write_text(subprocess.list2cmdline(cmd))
    with (d / "stdout.txt").open("w") as so:
        try:
            code = subprocess.run(cmd, cwd=ROOT, env=env, stdout=so, stderr=subprocess.STDOUT, timeout=timeout,
                                  creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0)).returncode
        except subprocess.TimeoutExpired:
            code = "timeout"
    log = (d / "game.log").read_text(errors="replace") if (d / "game.log").is_file() else ""
    out = (d / "stdout.txt").read_text(errors="replace") if (d / "stdout.txt").is_file() else ""
    r = {"name": name, "code": code, "dir": d, "log": log, "lines": l3_lines(out), "css": scene_start(log)}
    if capture:
        if capture[1] <= 1 and (d / "cap.ppm").is_file():
            with Image.open(d / "cap.ppm") as im:
                im.convert("RGB").save(d / "cap.png")
            (d / "cap.ppm").unlink()
            r["png"] = d / "cap.png"
        else:
            pngs = []
            for p in sorted(d.glob("cap_*.ppm")):
                dest = p.with_suffix(".png")
                with Image.open(p) as im:
                    im.convert("RGB").save(dest)
                p.unlink()
                pngs.append(dest)
            r["pngs"] = pngs
    return r


def l3_lines(text):
    out = []
    for m in L3_RE.finditer(text):
        g = m.groups()
        out.append({"seq": int(g[0]), "screen": int(g[1]), "us": float(g[2]), "vtx": int(g[3]), "sim_us": int(g[4]),
                    "n": int(g[5]), "res_us": float(g[6]), "show": int(g[7]), "kind": int(g[8]), "state": int(g[9]),
                    "age": int(g[10]), "rect": tuple(float(v) for v in g[11:15]), "vk": int(g[15])})
    return out


def scene_start(log, key="02:00"):
    for a, b, f in rc.SCENE_RE.findall(log):
        if "%s:%s" % (a.upper(), b.upper()) == key:
            return int(f)
    return None


def bad_log_lines(log):
    return [ln for ln in log.splitlines() if BAD_LOG_RE.search(ln) and not BENIGN_RE.search(ln)]


def line_at(lines, seq):
    for ln in lines:
        if ln["seq"] == seq:
            return ln
    return None


# ------------------------------------------------------------------------------------------------
# Scripts (frames in the 'css' section count from the VS character select's first frame)
# ------------------------------------------------------------------------------------------------
LOCK_AT = 120
SHOT_AT = 180    # a still: a minute after the lock-in, the model long up


def css_lock_ports(s, ports, start=100):
    """Each listed port (1-4), its hand put on a fighter by MELEE_TEST_CSS_CHAR, moves its tip onto the
    icon centre and presses A."""
    for k, port in enumerate(ports):
        f = s.move("css", start + 6 * k, -rc.TIP[0], -rc.TIP[1], port=port)
        s.press("css", f + 2, "A", port=port)
    return s


def lock_script(fighter="fox", lock_at=LOCK_AT):
    """P1's hand is pinned over the fighter's icon (MELEE_TEST_CSS_HAND) and A places the coin."""
    s = rc.to_vs_css(rc.Script())
    s.press("css", lock_at, "A")
    x, y = rc.tip_to_hand(*rc.rui_icon_center(rc.ICON[fighter]))
    return s, {"MELEE_TEST_CSS_HAND": "%.3f,%.3f" % (x, y)}


def swap_script():
    """P1 locks Fox, takes the coin back with B, walks to Falco and locks Falco."""
    s = rc.to_vs_css(rc.Script())
    f = s.move("css", 100, -rc.TIP[0], -rc.TIP[1])
    s.press("css", max(f + 2, LOCK_AT), "A")
    s.press("css", 200, "B")
    fox, falco = rc.rui_icon_center(rc.ICON["fox"]), rc.rui_icon_center(rc.ICON["falco"])
    f = s.move("css", 210, falco[0] - fox[0], falco[1] - fox[1])
    s.press("css", f + 4, "A")
    return s, {"MELEE_TEST_CSS_CHAR": str(rc.EXT["fox"])}, f + 4


def css_frame(base, css_rel):
    return base + css_rel


def probe_css_start():
    s, env = lock_script()
    r = run("_probe", s, env, 760)
    if r["css"] is None:
        raise SystemExit("the probe run never reached the character select")
    return r["css"]


def crop_rect(path, rect):
    with Image.open(path) as im:
        return im.convert("RGB").crop(tuple(int(round(v)) for v in rect))


def diff_fraction(a, b, tol=12):
    d = ImageChops.difference(a, b).convert("L").point(lambda v: 255 if v > tol else 0)
    hist = d.histogram()
    return hist[255] / float(a.width * a.height)


def matte_mask(img):
    """The matte (MELEE_TEST_RUI_LIVE3D_MATTE): white rectangle, the view's alpha in black on it."""
    return img.convert("L").point(lambda v: 255 if v < 128 else 0)


def save_json(name, data):
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / (name + ".json")).write_text(json.dumps(data, indent=2, default=str))
    return data


# ------------------------------------------------------------------------------------------------
# Gate 0 and the nine criteria
# ------------------------------------------------------------------------------------------------
def gate0(_args):
    s = rc.to_vs_css(rc.Script())
    css_lock_ports(s, [1, 2, 3, 4])
    env = {"MELEE_TEST_CSS_CHAR": "%d,%d,%d,%d" % (rc.EXT["fox"], rc.EXT["falco"], rc.EXT["fox"], rc.EXT["falco"]),
           "MELEE_TEST_LIVE3D_LOG": "1", "MELEE_TEST_RUI_NO_LIVE3D": "1"}
    r = run("gate0", s, env, 1200)
    rows = [ln for ln in r["log"].splitlines() if "live3d: heap0" in ln]
    locked4 = [ln for ln in rows if "locked=1111" in ln]
    m = re.search(r"free=(\d+) largest=(\d+) size=(\d+)", locked4[-1]) if locked4 else None
    res = {"exit": r["code"], "rows_with_four_locked": len(locked4),
           "heap0_free": int(m.group(1)) if m else None, "heap0_largest": int(m.group(2)) if m else None,
           "heap0_size": int(m.group(3)) if m else None, "log": str(r["dir"] / "game.log")}
    res["pass"] = bool(m) and int(m.group(1)) >= 7 * 1024 * 1024
    return save_json("gate0", res)


def shows(_args, base=None):
    base = base or probe_css_start()
    s, env = lock_script()
    at = css_frame(base, SHOT_AT)
    on = run("css_live3d_p1", s, env, at + 30, capture=(at, 1))
    off = run("css_live3d_p1_off", s, dict(env, MELEE_TEST_RUI_NO_LIVE3D="1"), at + 30, capture=(at, 1))
    matte = run("css_live3d_p1_matte", s, dict(env, MELEE_TEST_RUI_LIVE3D_MATTE="1"), at + 30, capture=(at, 1))
    s2, env2 = lock_script("falco")
    falco = run("css_live3d_p1_falco", s2, env2, at + 30, capture=(at, 1))
    ln = line_at(on["lines"], at)
    res = {"capture_frame": at, "line": ln}
    if ln and on.get("png") and off.get("png") and matte.get("png"):
        rect = ln["rect"]
        res["rect"] = rect
        res["diff_fraction_on_vs_off"] = round(diff_fraction(crop_rect(on["png"], rect), crop_rect(off["png"], rect)), 4)
        mask = matte_mask(crop_rect(matte["png"], rect))
        res["alpha_coverage"] = round(mask.histogram()[255] / float(mask.width * mask.height), 4)
        res["pass"] = ln["show"] == 1 and res["diff_fraction_on_vs_off"] > 0.05 and 0.15 <= res["alpha_coverage"] <= 0.60
    else:
        res["pass"] = False
    fl = line_at(falco["lines"], at)
    res["falco"] = {"line": fl, "png": str(falco.get("png"))}
    res["files"] = {"on": str(on.get("png")), "off": str(off.get("png")), "matte": str(matte.get("png"))}
    return save_json("c1_shows", res)


def resolution(_args, base=None):
    base = base or probe_css_start()
    s, env = lock_script()
    at = css_frame(base, SHOT_AT)
    out = {}
    ok = True
    for res_s in ("1920x1080", "2560x1440", "3840x2160"):
        r = run("res_" + res_s, s, env, at + 10, res=res_s)
        m = RESOLVE_RE.search(r["log"])
        ln = line_at(r["lines"], at)
        row = {"exit": r["code"], "line": ln}
        if m and ln:
            g = [int(v) for v in m.groups()]
            rect_w, rect_h = ln["rect"][2] - ln["rect"][0], ln["rect"][3] - ln["rect"][1]
            row.update(source=(g[1], g[2]), scale=g[5], texture=(g[6], g[7]), taps=g[8], rect=(rect_w, rect_h))
            row["pass"] = (g[6] >= rect_w and g[7] >= rect_h and g[1] >= g[6] and g[2] >= g[7] and ln["show"] == 1)
        else:
            row["pass"] = False
        ok = ok and row["pass"]
        out[res_s] = row
    out["pass"] = ok
    return save_json("c2_resolution", out)


def input_first(_args, base=None):
    base = base or probe_css_start()
    res = {}
    # Lock-in: 60 frames from the press.
    s, env = lock_script()
    press = css_frame(base, LOCK_AT)
    r = run("burst_css_live3d_lockin", s, env, press + 80, capture=(press, 60))
    seg = [ln for ln in r["lines"] if press <= ln["seq"] < press + 60]
    wrong = [ln["seq"] for ln in seg if ln["show"] and ln["vk"] != ln["kind"]]
    first_ready = next((ln["seq"] for ln in seg if ln["state"] == 2), None)
    first_show = next((ln["seq"] for ln in seg if ln["show"]), None)
    name_frame0 = line_at(r["lines"], press)
    res["lockin"] = {"press": press, "frames": len(seg), "wrong_fighter_frames": wrong, "first_ready": first_ready,
                     "first_show": first_show, "kind_on_press_frame": name_frame0["kind"] if name_frame0 else None,
                     "pngs": len(r.get("pngs", []))}
    res["lockin"]["pass"] = (not wrong and first_ready is not None and first_show is not None and
                             first_show - first_ready <= 3 and name_frame0 is not None and name_frame0["kind"] == 2)
    # Fox -> take back -> Falco.
    s, env, falco_press = swap_script()
    start = css_frame(base, 195)
    count = (falco_press - 195) + 40
    r = run("burst_css_live3d_swap", s, env, start + count + 20, capture=(start, count))
    seg = [ln for ln in r["lines"] if start <= ln["seq"] < start + count]
    wrong = [ln["seq"] for ln in seg if ln["show"] and ln["vk"] != ln["kind"]]
    fox_under_falco = [ln["seq"] for ln in seg if ln["kind"] == 20 and ln["show"] and ln["vk"] == 2]
    falco_shown = [ln["seq"] for ln in seg if ln["kind"] == 20 and ln["show"]]
    res["swap"] = {"start": start, "frames": len(seg), "wrong_fighter_frames": wrong,
                   "fox_under_falco": fox_under_falco, "falco_model_frames": len(falco_shown),
                   "kinds_seen": sorted({ln["kind"] for ln in seg}), "pngs": len(r.get("pngs", []))}
    res["swap"]["pass"] = not wrong and not fox_under_falco and len(falco_shown) > 0
    res["pass"] = res["lockin"]["pass"] and res["swap"]["pass"]
    return save_json("c3_input", res)


def lives(_args, base=None):
    base = base or probe_css_start()
    res = {}
    start = css_frame(base, 200)
    for label, extra in (("full", ""), ("off", "redesigned_ui_motion 2\n")):
        s, env = lock_script()
        env = dict(env, MELEE_TEST_RUI_LIVE3D_MATTE="1", MELEE_TEST_LIVE3D_LOG="1")
        r = run("burst_css_live3d_idle_" + label, s, env, start + 140, capture=(start, 122), settings_extra=extra)
        m = LOAD_RE.search(r["log"])
        loop = int(float(m.group(7))) if m else None
        ln = line_at(r["lines"], start)
        pngs = r.get("pngs", [])
        row = {"frames": len(pngs), "loop_frames": loop}
        if ln and pngs and loop:
            masks = [matte_mask(crop_rect(p, ln["rect"])) for p in pngs]
            changes = sum(1 for a, b in zip(masks, masks[1:]) if ImageChops.difference(a, b).getbbox())
            row["frames_that_change"] = changes
            if loop < len(masks):
                row["first_vs_one_loop_later_identical"] = ImageChops.difference(masks[0], masks[loop]).getbbox() is None
                row["first_vs_one_loop_later_diff"] = round(diff_fraction(masks[0], masks[loop], 0), 5)
        res[label] = row
    full, off = res.get("full", {}), res.get("off", {})
    res["pass"] = (full.get("frames_that_change", 0) > 30 and full.get("first_vs_one_loop_later_identical") is True and
                   off.get("frames_that_change", 1) == 0)
    return save_json("c4_lives", res)


def digest(_args):
    """Select (P1 Fox, P2 Falco), stage select, 600 match frames: state digest, seed and heaps 3-5."""
    def script():
        s = rc.to_vs_css(rc.Script())
        rc.css_pick_both(s, "rui")
        s.press("css", 170, "START")
        s.press("css", 330, "A")      # the stage select's default stage
        return s
    out = {}
    for label, extra in (("on", {}), ("off", {"MELEE_TEST_RUI_NO_LIVE3D": "1"})):
        x, y = rc.tip_to_hand(*rc.rui_icon_center(rc.ICON["fox"]))
        env = {"MELEE_TEST_CSS_HAND": "%.3f,%.3f" % (x, y), "MELEE_TEST_CSS_CHAR": "-,%d" % rc.EXT["falco"],
               "MELEE_TEST_LIVE3D_HEAPHASH": "1", "MELEE_TEST_LIVE3D_LOG": "1"}
        env.update(extra)
        dig = OUT / ("digest_%s.csv" % label)
        r = run("digest_" + label, script(), env, 2600, args=["--state-digest", str(dig)])
        hashes = HASH_RE.findall(r["log"])
        loads = LOAD_RE.findall(r["log"])
        out[label] = {"exit": r["code"], "digest": str(dig), "heaphash_last_frame0": hashes[-1] if hashes else None,
                      "heaphash_rows": len(hashes), "loads": len(loads),
                      "load_states": [int(m[2]) for m in loads], "scenes": rc.scenes(r["log"])}
    cmp_ = subprocess.run([sys.executable, str(ROOT / "tools/digest_compare.py"), out["off"]["digest"], out["on"]["digest"]],
                          capture_output=True, text=True)
    out["digest_compare"] = {"exit": cmp_.returncode, "output": (cmp_.stdout + cmp_.stderr).strip()}
    rows = []
    with open(out["on"]["digest"]) as f:
        for line in f.read().splitlines()[1:]:
            rows.append(line.split(","))
    out["match_frames_in_digest"] = max((int(r[-1], 16) for r in rows if r and r[-1] not in ("", "-")), default=0)
    ho, hf = out["on"]["heaphash_last_frame0"], out["off"]["heaphash_last_frame0"]
    out["pass"] = (cmp_.returncode == 0 and ho is not None and ho == hf and out["on"]["loads"] >= 1 and
                   2 in out["on"]["load_states"] and out["match_frames_in_digest"] >= 600)
    return save_json("c5_digest", out)


HEAPROW_RE = re.compile(r"live3d: heap0 frame=(\d+) free=(\d+) largest=(\d+) size=\d+ module=(\d+) "
                        r"locked=(\d)\d\d\d .*? state=(\d+)")


def leak(_args):
    """50 pick / take-back cycles. The select itself allocates in heap 0 too (coins, text), so heap 0 is
    read every frame with the feature on and off, and the module's share is their difference."""
    cycles = 50

    def script():
        s = rc.to_vs_css(rc.Script())
        for k in range(cycles):
            s.press("css", 100 + 30 * k, "A")
            s.press("css", 115 + 30 * k, "B")
        return s
    x, y = rc.tip_to_hand(*rc.rui_icon_center(rc.ICON["fox"]))
    env = {"MELEE_TEST_CSS_HAND": "%.3f,%.3f" % (x, y), "MELEE_TEST_LIVE3D_LOG": "2"}
    frames = 580 + 100 + 30 * cycles + 120
    on = run("leak_50_cycles", script(), env, frames)
    off = run("leak_50_cycles_off", script(), dict(env, MELEE_TEST_RUI_NO_LIVE3D="1"), frames)
    rows_on = {int(m[0]): (int(m[1]), int(m[3]), int(m[4]), int(m[5])) for m in HEAPROW_RE.findall(on["log"])}
    rows_off = {int(m[0]): (int(m[1]), int(m[3]), int(m[4]), int(m[5])) for m in HEAPROW_RE.findall(off["log"])}
    loads = LOAD_RE.findall(on["log"])
    freed = FREED_RE.findall(on["log"])
    # Frames where the door is empty again (coin taken back, the model freed): the module holds
    # nothing there, so on - off is what it left behind in heap 0.
    empty = [f for f in sorted(rows_on) if f in rows_off and rows_on[f][2] == 0 and rows_on[f][3] == 0 and rows_on[f][1] == 0]
    first_load = min((f for f in rows_on if rows_on[f][3] == 2), default=None)
    before = [f for f in empty if first_load is None or f < first_load]
    after = [f for f in empty if first_load is not None and f > first_load]
    delta_before = sorted({rows_off[f][0] - rows_on[f][0] for f in before})
    delta_after = sorted({rows_off[f][0] - rows_on[f][0] for f in after})
    res = {"exit": [on["code"], off["code"]], "cycles_loaded": len(loads), "cycles_freed": len(freed),
           "load_states": sorted({int(m[2]) for m in loads}), "module_bytes_after_each_free": sorted({int(m[2]) for m in freed}),
           "empty_door_frames_compared": len(empty),
           "heap0_on_minus_off_before_first_load": delta_before,
           "heap0_on_minus_off_after_frees": delta_after,
           "heap0_free_off_after_frees_distinct": len({rows_off[f][0] for f in after}),
           "heap0_free_on_after_frees_distinct": len({rows_on[f][0] for f in after}),
           "first_free_on": rows_on[after[0]][0] if after else None, "last_free_on": rows_on[after[-1]][0] if after else None}
    # Pass: every cycle loads and frees, the module's own blocks are all returned (module 0), and its
    # footprint in heap 0 with the door empty is one constant (HSD object pools grown once on the first
    # load, kept by the pools for the scene: the scene change takes them back) that never grows.
    steps = []
    prev = None
    for f in after:
        d = rows_off[f][0] - rows_on[f][0]
        if d != prev:
            steps.append((f, d))
            prev = d
    res["footprint_steps_with_door_empty"] = steps   # (frame, on - off) each time it changes
    res["cycles_after_last_step"] = sum(1 for m in freed) - len(steps)
    # As the criterion is worded: heap 0's free size back to its starting value after every cycle.
    res["pass"] = (len(loads) == cycles and len(freed) >= cycles and res["module_bytes_after_each_free"] == [0] and
                   delta_before == [0] and delta_after == [0])
    # No growth: the module's own blocks all come back, and what the HSD object pools keep stops
    # changing (pools never give memory back inside a scene; the scene change does).
    res["pass_no_growth"] = (len(loads) == cycles and res["module_bytes_after_each_free"] == [0] and
                             len(steps) <= 2 and res["cycles_after_last_step"] >= cycles - 2)
    return save_json("c6_leak", res)


def budget(_args, base=None, runs=20):
    base = base or probe_css_start()
    s, env = lock_script()
    press = css_frame(base, LOCK_AT)
    out = {"runs": runs}
    per = {"on": [], "off": []}
    for label, extra in (("on", {}), ("off", {"MELEE_TEST_RUI_NO_LIVE3D": "1"})):
        for i in range(runs):
            r = run("budget_%s_%02d" % (label, i), s, dict(env, MELEE_TEST_LIVE3D_LOG="1", **extra), press + 200)
            css = [ln for ln in r["lines"] if ln["screen"] == 3]
            lock = [ln for ln in css if press <= ln["seq"] <= press + 8]
            steady = [ln for ln in css if ln["seq"] > press + 20]
            m = LOAD_RE.search(r["log"])
            per[label].append({
                "load_us": int(m.group(5)) if m else None,
                "sim_us_lockin_worst": max((ln["sim_us"] for ln in lock), default=0),
                "sim_us_steady_worst": max((ln["sim_us"] for ln in steady), default=0),
                "sim_us_steady_median": statistics.median([ln["sim_us"] for ln in steady]) if steady else 0,
                "resolve_us_worst": max((ln["res_us"] for ln in steady), default=0.0),
                "slots": max((ln["n"] for ln in steady), default=0),
                "overlay_us_worst_steady": max((ln["us"] for ln in steady), default=0.0),
                "overlay_us_worst_lockin": max((ln["us"] for ln in lock), default=0.0),
                "menu_frames_over_500us": sum(1 for ln in css if ln["us"] > 500.0),
                "lockin_frames_over_500us": sum(1 for ln in lock if ln["us"] > 500.0),
            })
            shutil.rmtree(r["dir"], ignore_errors=True)
    for label in ("on", "off"):
        rows = per[label]
        out[label] = {k: statistics.median([row[k] for row in rows if row[k] is not None] or [0])
                      for k in rows[0].keys()}
        out[label]["worst_menu_frames_over_500us"] = max(row["menu_frames_over_500us"] for row in rows)
    on, off = out["on"], out["off"]
    out["targets"] = {"sim_steady_per_slot_us": 80, "sim_load_frame_us": 1500, "render_resolve_us_4_slots": 300}
    out["pass"] = (on["sim_us_steady_median"] <= 80 and on["load_us"] <= 1500 and on["sim_us_lockin_worst"] <= 1500 and
                   on["resolve_us_worst"] <= 300 and
                   on["menu_frames_over_500us"] <= off["menu_frames_over_500us"] + 1)
    out["per_run"] = per
    return save_json("c7_budget", out)


def fallbacks(_args, base=None):
    base = base or probe_css_start()
    s, env = lock_script()
    at = css_frame(base, SHOT_AT)
    off = run("css_live3d_fail_ref_off", s, dict(env, MELEE_TEST_RUI_NO_LIVE3D="1"), at + 30, capture=(at, 1))
    res = {"capture_frame": at}
    ok = bool(off.get("png"))
    for mode in ("alloc", "late", "mismatch", "parse"):
        r = run("css_live3d_fail_" + mode, s, dict(env, MELEE_TEST_RUI_LIVE3D_FAIL=mode), at + 30, capture=(at, 1))
        row = {"exit": r["code"]}
        if r.get("png") and off.get("png"):
            with Image.open(r["png"]) as a, Image.open(off["png"]) as b:
                bbox = ImageChops.difference(a.convert("RGB"), b.convert("RGB")).getbbox()
            row["identical_to_off"] = bbox is None
            row["diff_bbox"] = bbox
        else:
            row["identical_to_off"] = False
        ln = line_at(r["lines"], at)
        row["line"] = ln
        # Clean: nothing the feature-off reference run does not print too (that run has the Slippi
        # matchmaking line of an offline machine, for one).
        ref = set(bad_log_lines(off["log"]))
        row["bad_log_lines"] = [ln for ln in bad_log_lines(r["log"]) if ln not in ref]
        row["live3d_log_lines"] = [ln for ln in r["log"].splitlines() if ln.startswith("[game] live3d:") or "d3d12: live view" in ln]
        row["pass"] = row["identical_to_off"] and not row["bad_log_lines"] and ln is not None and ln["show"] == 0
        ok = ok and row["pass"]
        res[mode] = row
    # The Redesigned UI off: the switch changes nothing.
    rui_off = {}
    for label, extra in (("live3d_ini_on", "redesigned_ui_live3d 1\n"), ("live3d_ini_off", "redesigned_ui_live3d 0\n")):
        r = run("css_rui_off_" + label, s, env, at + 30, capture=(at, 1), mode="vanilla", settings_extra=extra)
        rui_off[label] = r.get("png")
    if rui_off["live3d_ini_on"] and rui_off["live3d_ini_off"]:
        with Image.open(rui_off["live3d_ini_on"]) as a, Image.open(rui_off["live3d_ini_off"]) as b:
            res["rui_off_identical"] = ImageChops.difference(a.convert("RGB"), b.convert("RGB")).getbbox() is None
    else:
        res["rui_off_identical"] = False
    res["pass"] = ok and res["rui_off_identical"]
    return save_json("c8_fallbacks", res)


def underneath(_args, base=None):
    base = base or probe_css_start()
    s, env = lock_script()
    at = css_frame(base, SHOT_AT)
    res = {"capture_frame": at}
    pics = {}
    for label, extra in (("on", {}), ("off", {"MELEE_TEST_RUI_NO_LIVE3D": "1"})):
        r = run("css_live3d_game_only_" + label, s, dict(env, MELEE_TEST_CAPTURE_GAME_ONLY="1", **extra), at + 30,
                capture=(at, 1))
        pics[label] = r.get("png")
        ln = line_at(r["lines"], at)
        res[label + "_line"] = ln
        if r.get("png"):
            with Image.open(r["png"]) as im:
                rgb = im.convert("RGB")
            colours = rgb.getcolors(1 << 16)
            res[label + "_colours"] = sorted(colours, reverse=True)[:4] if colours else "many"
            # The game's picture is the 73:60 middle of the 16:9 window (True widescreen pillarboxes the
            # select); the bars beside it are the presentation's, not the game's.
            pic = rgb.point(lambda v: 255 if v > 0 else 0).convert("L").getbbox()
            res[label + "_picture_box"] = pic
            if pic:
                inner = rgb.crop(pic).getcolors(1 << 16)
                res[label + "_picture_colours"] = sorted(inner, reverse=True)[:4] if inner else "many"
                res[label + "_picture_is_erase_colour"] = inner is not None and len(inner) == 1 and inner[0][1] == ERASE
    if pics.get("on") and pics.get("off"):
        with Image.open(pics["on"]) as a, Image.open(pics["off"]) as b:
            res["on_identical_to_off"] = ImageChops.difference(a.convert("RGB"), b.convert("RGB")).getbbox() is None
    res["pass"] = bool(res.get("on_picture_is_erase_colour")) and bool(res.get("on_identical_to_off")) and \
        (res.get("on_line") or {}).get("state") == 2 and (res.get("on_line") or {}).get("show") == 1
    return save_json("c9_underneath", res)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("check", choices=["gate0", "shows", "resolution", "input", "lives", "digest", "leak", "budget",
                                      "fallbacks", "underneath", "all"])
    ap.add_argument("--runs", type=int, default=20, help="budget: runs per side")
    args = ap.parse_args()
    if args.check == "all":
        base = probe_css_start()
        summary = {"gate0": gate0(args)["pass"], "1_shows": shows(args, base)["pass"],
                   "2_resolution": resolution(args, base)["pass"], "3_input": input_first(args, base)["pass"],
                   "4_lives": lives(args, base)["pass"], "5_digest": digest(args)["pass"],
                   "6_leak": leak(args)["pass"], "7_budget": budget(args, base, args.runs)["pass"],
                   "8_fallbacks": fallbacks(args, base)["pass"], "9_underneath": underneath(args, base)["pass"]}
        save_json("summary", summary)
        print(json.dumps(summary, indent=2))
        return
    fn = {"gate0": gate0, "shows": shows, "resolution": resolution, "input": input_first, "lives": lives,
          "digest": digest, "leak": leak, "budget": lambda a: budget(a, None, a.runs), "fallbacks": fallbacks,
          "underneath": underneath}[args.check]
    print(json.dumps(fn(args), indent=2, default=str))


if __name__ == "__main__":
    main()
