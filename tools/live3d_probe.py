#!/usr/bin/env python3
"""Hands-off checks for the live 3D fighter in the Redesigned character select
(docs/redesigned-ui/live-3d.md, phase L-A: gate 0 and the nine pass criteria).

Every run is hidden (no window, no real mouse or keyboard) and private (its own settings, user, card
and replay folders), exactly as tools/rui_capture.py runs the game. Pad input comes from a script.

    python tools/live3d_probe.py gate0        # heap 0 free on the select with four doors locked
    python tools/live3d_probe.py shows        # 1: the model shows, and covers 15-60% of its rectangle
    python tools/live3d_probe.py resolution   # 2: pixel-exact at 1080p, 1200 lines, 1440p and 4K
    python tools/live3d_probe.py input        # 3: lock-in and Fox -> Falco bursts: never a wrong fighter
    python tools/live3d_probe.py lives        # 4: the idle animation moves and loops; Motion Off holds
    python tools/live3d_probe.py digest       # 5: state digest, seed and heaps 3-5 the same on and off
    python tools/live3d_probe.py leak         # 6: no growth over 50 pick / take-back cycles; re-entry equal
    python tools/live3d_probe.py budget       # 7: l3sim, l3draw, l3rt, l3gpu over 20 runs, on and off
    python tools/live3d_probe.py fallbacks    # 8: each forced failure looks exactly like the feature off
    python tools/live3d_probe.py underneath   # 9: the game's own picture stays the erase colour
    python tools/live3d_probe.py session      # 5.10: a session from frame N stops the module (L2, X1)
    python tools/live3d_probe.py rvz --rvz D  # 3.5: the load's time from a compressed image (RVZ, WIA) vs the ISO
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
# L-B step 0 (review L1): the draw on the simulation thread, the render thread's span, the GPU's, the
# tagged copies in the frame, the view's sequence byte, playing or still, draws in the span.
L3B_RE = re.compile(r"rui-budget seq=(\d+) .*? l3draw=(\d+) l3rt=([\d.]+) l3gpu=(-?[\d.]+) l3tok=(\d+) l3seq=(-?\d+) "
                    r"l3anim=(-?\d+) l3rtd=(\d+)")
HASH_RE = re.compile(r"live3d: heaphash match_frame=0 h3=([0-9A-F]+) h4=([0-9A-F]+) h5=([0-9A-F]+) seed=([0-9A-F]+)")
BAD_LOG_RE = re.compile(r"assert|panic|exception|crash|error|failed|refused|corrupt", re.I)
# Lines a clean run prints anyway (the private card folder starts empty, no Gecko codes file).
BENIGN_RE = re.compile(r"no save file|GeckoCodes\.ini not found|card not mounted")


# ------------------------------------------------------------------------------------------------
# Running the game
# ------------------------------------------------------------------------------------------------
def run(name, script, env_extra, frames, args=None, settings_extra="", capture=None, res="1920x1080",
        mode="rui", timeout=900, aspect="16:9", iso=None):
    d = OUT / name
    if d.exists():
        shutil.rmtree(d)
    (d / "user").mkdir(parents=True)
    (d / "settings.ini").write_text(rc.settings_text(mode, res, aspect) + settings_extra)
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
    iso = iso or rc.find_iso()
    if iso is None:
        raise SystemExit("no disc: set MELEE_ISO")
    cmd = [str(EXE), "--iso", str(iso), "--hidden", "--fast", "--volume", "0", "--no-music",
           "--load-settings", "--settings-path", str(d / "settings.ini"), "--pc-settings",
           "--user-dir", str(d / "user"), "--card-dir", str(d / "card"), "--replay-dir", str(d / "replays"),
           "--log-file", str(d / "game.log"), "--window", res, "--scale", "auto",
           "--rng-seed", "305419896", "--time-base", "1",
           "--script", str(d / "script.txt"), "--frames", str(frames),
           "--true-widescreen=fit" if aspect == "fit" else "--true-widescreen=16:9"]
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
    extra = {}
    for m in L3B_RE.finditer(text):
        g = m.groups()
        extra[int(g[0])] = {"draw_us": int(g[1]), "rt_us": float(g[2]), "gpu_us": float(g[3]), "tok": int(g[4]),
                            "vseq": int(g[5]), "anim": int(g[6]), "rt_draws": int(g[7])}
    for m in L3_RE.finditer(text):
        g = m.groups()
        row = {"seq": int(g[0]), "screen": int(g[1]), "us": float(g[2]), "vtx": int(g[3]), "sim_us": int(g[4]),
               "n": int(g[5]), "res_us": float(g[6]), "show": int(g[7]), "kind": int(g[8]), "state": int(g[9]),
               "age": int(g[10]), "rect": tuple(float(v) for v in g[11:15]), "vk": int(g[15])}
        row.update(extra.get(row["seq"], {}))
        out.append(row)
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
    """Criterion 2 as reworded by the L-A review: at 1080p, 1200 lines (16:10, True widescreen fitted),
    1440p and 4K the rectangle has whole edges in screen pixels, the texture is exactly its size, and the
    source is at least as large."""
    base = base or probe_css_start()
    s, env = lock_script()
    at = css_frame(base, SHOT_AT)
    out = {}
    ok = True
    for res_s, aspect in (("1920x1080", "16:9"), ("1920x1200", "fit"), ("2560x1440", "16:9"), ("3840x2160", "16:9")):
        r = run("res_" + res_s, s, env, at + 10, res=res_s, aspect=aspect)
        m = RESOLVE_RE.search(r["log"])
        ln = line_at(r["lines"], at)
        row = {"exit": r["code"], "aspect": aspect, "line": ln}
        if m and ln:
            g = [int(v) for v in m.groups()]
            rect = ln["rect"]
            whole = all(float(v).is_integer() for v in rect)
            rect_w, rect_h = rect[2] - rect[0], rect[3] - rect[1]
            row.update(source=(g[1], g[2]), scale=g[5], texture=(g[6], g[7]), taps=g[8], rect=(rect_w, rect_h),
                       whole_edges=whole)
            row["pass"] = (whole and g[6] == rect_w and g[7] == rect_h and g[1] >= g[6] and g[2] >= g[7] and
                           ln["show"] == 1)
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


HEAPROW2_RE = re.compile(r"live3d: heap0 frame=(\d+) free=(\d+) largest=\d+ size=\d+ module=(\d+) .*? state=(\d+) "
                         r"draws=(\d+) hash=([0-9A-F]+)")
BOUNDS_RE = re.compile(r"rui: css bounds (\S+) hash=([0-9A-F]+)")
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
    # The L-A wording (heap 0 back to its starting value after every cycle), kept for the record.
    res["pass_la_wording"] = (len(loads) == cycles and len(freed) >= cycles and res["module_bytes_after_each_free"] == [0] and
                              delta_before == [0] and delta_after == [0])
    # Criterion 6 as reworded by the L-A review, "no growth": every block the module allocated is
    # returned (module bytes 0 after each take-back); heap 0's free size with the door empty, against
    # the feature off, stops changing by the third cycle; what stays is under 256 KB per door; and heap
    # 0's free size at the next entry to the select equals the first entry's.
    third_cycle_frame = 100 + 30 * 2 + 15   # select frame of the third take-back
    late_steps = [f for f, _ in steps if f > third_cycle_frame + 5]
    stays = max((d for _, d in steps), default=0)
    res["footprint_bytes"] = stays
    res["steps_after_third_cycle"] = late_steps
    reent = reentry()
    res["reentry"] = reent
    res["pass"] = (len(loads) == cycles and len(freed) >= cycles and res["module_bytes_after_each_free"] == [0] and
                   not late_steps and stays < 256 * 1024 and reent.get("pass", False))
    return save_json("c6_leak", res)


def reentry():
    """Lock Fox, take the coin back, leave to the menu, come back, lock Fox again: heap 0's free size
    at the second entry to the select equals the first entry's (the scene change took everything back)."""
    s, env = lock_script()               # css 120: A (lock Fox)
    s.press("css", 200, "B", hold=120)   # take back, then hold: back to the menu
    s.press("css", 420, "A")             # Melee -> the select again
    s.press("css", 560, "A")             # lock Fox again (hand pinned)
    env = dict(env, MELEE_TEST_LIVE3D_LOG="1")
    r = run("reenter", s, env, 580 + 700)
    enters = [(int(m[0]), int(m[2])) for m in ENTER_RE.findall(r["log"])]
    loads = LOAD_RE.findall(r["log"])
    out = {"exit": r["code"], "enters": enters, "loads": len(loads), "load_states": [int(m[2]) for m in loads]}
    out["pass"] = len(enters) >= 2 and enters[0][1] == enters[1][1] and len(loads) >= 2
    return out


def budget_run(name, s, env, frames, press, **kw):
    """One budget run: the lines of section 6 over its select frames (lock-in and steady state)."""
    r = run(name, s, env, frames, **kw)
    css = [ln for ln in r["lines"] if ln["screen"] == 3]
    lock = [ln for ln in css if press <= ln["seq"] <= press + 8]
    steady = [ln for ln in css if ln["seq"] > press + 20]
    m = LOAD_RE.search(r["log"])

    def med(key):
        vals = [ln[key] for ln in steady if key in ln and ln[key] >= 0]
        return statistics.median(vals) if vals else 0

    def worst(key, rows=steady):
        return max((ln[key] for ln in rows if key in ln), default=0)
    row = {
        "load_us": int(m.group(5)) if m else None,
        "sim_us_lockin_worst": worst("sim_us", lock),
        "sim_us_steady_worst": worst("sim_us"),
        "sim_us_steady_median": med("sim_us"),
        "draw_us_steady_median": med("draw_us"),
        "draw_us_steady_worst": worst("draw_us"),
        "rt_us_steady_median": med("rt_us"),
        "rt_us_steady_worst": worst("rt_us"),
        "gpu_us_steady_median": med("gpu_us"),
        "rt_draws": worst("rt_draws"),
        "frames_drawn_steady": sum(1 for ln in steady if ln.get("draw_us", 0) > 0),
        "frames_steady": len(steady),
        "resolve_us_worst": worst("res_us"),
        "slots": worst("n"),
        "overlay_us_worst_steady": worst("us"),
        "overlay_us_worst_lockin": worst("us", lock),
        "menu_frames_over_500us": sum(1 for ln in css if ln["us"] > 500.0),
        "lockin_frames_over_500us": sum(1 for ln in lock if ln["us"] > 500.0),
    }
    row["cpu_us_steady_median"] = row["sim_us_steady_median"] + row["draw_us_steady_median"] + row["rt_us_steady_median"]
    shutil.rmtree(r["dir"], ignore_errors=True)
    return row


def summarize(rows):
    out = {k: statistics.median([row[k] for row in rows if row[k] is not None] or [0]) for k in rows[0].keys()}
    out["worst_menu_frames_over_500us"] = max(row["menu_frames_over_500us"] for row in rows)
    return out


def budget(_args, base=None, runs=20):
    """Criterion 7 with the L-A review's lines (L1): l3sim (the module's frame), l3draw (the camera
    callback: the model's draws and the host's decode of them, simulation thread), l3rt (render thread,
    the slot's span between its two tagged copies, resolve included), l3gpu (timestamps over the same
    span). 1080p on and off over `runs` runs each; then fewer runs of: four fighters' draws
    (MELEE_TEST_LIVE3D_DRAW_REPEAT=4, the one model drawn four times: the draw cost of four playing doors),
    a still model (Motion Off: drawn once, nothing in steady state), 4K, and 4K with MSAA 8."""
    base = base or probe_css_start()
    s, env = lock_script()
    press = css_frame(base, LOCK_AT)
    env = dict(env, MELEE_TEST_LIVE3D_LOG="1")
    out = {"runs": runs}
    per = {}
    variants = [
        ("on", {}, {}, runs),
        ("off", {"MELEE_TEST_RUI_NO_LIVE3D": "1"}, {}, runs),
        ("four_draws", {"MELEE_TEST_LIVE3D_DRAW_REPEAT": "4"}, {}, max(3, runs // 4)),
        ("still_motion_off", {}, {"settings_extra": "redesigned_ui_motion 2\n"}, max(3, runs // 4)),
        ("on_4k", {}, {"res": "3840x2160"}, max(3, runs // 4)),
        ("off_4k", {"MELEE_TEST_RUI_NO_LIVE3D": "1"}, {"res": "3840x2160"}, max(3, runs // 4)),
        ("on_4k_msaa8", {}, {"res": "3840x2160", "settings_extra": "msaa 8\n", "args": ["--msaa", "8"]}, max(3, runs // 4)),
        ("four_draws_4k_msaa8", {"MELEE_TEST_LIVE3D_DRAW_REPEAT": "4"},
         {"res": "3840x2160", "settings_extra": "msaa 8\n", "args": ["--msaa", "8"]}, max(3, runs // 4)),
    ]
    for label, extra, kw, n in variants:
        per[label] = [budget_run("budget_%s_%02d" % (label, i), s, dict(env, **extra), press + 200, press, **kw)
                      for i in range(n)]
        out[label] = summarize(per[label])
    on, off, four, still = out["on"], out["off"], out["four_draws"], out["still_motion_off"]
    # Section 6 as revised by the L-A review: 0.6 ms of CPU for one playing fighter, 2.0 ms for four
    # (both threads); a still fighter costs nothing in steady state; the load inside 1.5 ms; the
    # overlay's frames over 0.5 ms no more than with the feature off (one allowed per lock-in).
    out["per_fighter_cpu_us"] = on["cpu_us_steady_median"]
    out["four_fighters_cpu_us"] = four["cpu_us_steady_median"] + 3 * on["sim_us_steady_median"]
    out["targets"] = {"one_fighter_cpu_us": 600, "four_fighters_cpu_us": 2000, "per_fighter_allowance_us": 155,
                      "sim_load_frame_us": 1500, "still_steady_draws": 0}
    out["pass"] = (on["cpu_us_steady_median"] <= 600 and out["four_fighters_cpu_us"] <= 2000 and
                   on["load_us"] <= 1500 and on["sim_us_lockin_worst"] <= 1500 and
                   still["frames_drawn_steady"] == 0 and still["draw_us_steady_median"] == 0 and
                   on["menu_frames_over_500us"] <= off["menu_frames_over_500us"] + 1)
    out["inside_per_fighter_allowance"] = on["cpu_us_steady_median"] <= 155
    out["per_run"] = per
    return save_json("c7_budget", out)


def session(_args, base=None):
    """Section 5 rule 10 and review X1/L2: a session made active on select frame N with the model on
    show (MELEE_TEST_LIVE3D_SESSION_AT=N). From N no 0xF9 token is sent, the module loads, frees and
    draws nothing, the select's hit boxes are the vanilla table, and the overlay draws no select of
    its own (whole screens). Heap 0: its free size stops changing; its hash (every allocated cell)
    is compared against the same run with the feature off."""
    base = base or probe_css_start()
    s, env = lock_script()
    n_rel = SHOT_AT                     # the session begins a minute after the lock-in
    at = css_frame(base, n_rel)
    env = dict(env, MELEE_TEST_LIVE3D_LOG="3", MELEE_TEST_LIVE3D_SESSION_AT=str(n_rel),
               MELEE_TEST_RUI_BOUNDS_LOG="1")
    res = {"session_from_select_frame": n_rel, "session_from_seq": at}
    runs = {}
    for label, extra in (("on", {}), ("off", {"MELEE_TEST_RUI_NO_LIVE3D": "1"})):
        r = run("session_" + label, s, dict(env, **extra), at + 120, capture=(at + 60, 1))
        rows = [m for m in HEAPROW2_RE.findall(r["log"])]
        heap = {int(m[0]): (int(m[1]), int(m[2]), int(m[3]), int(m[4]), m[5]) for m in rows}   # free, module, state, draws, hash
        css = [ln for ln in r["lines"] if ln["screen"] == 3]
        before = [ln for ln in css if at - 30 <= ln["seq"] < at]
        after = [ln for ln in css if ln["seq"] >= at + 5]
        bounds = BOUNDS_RE.findall(r["log"])
        frames_after = sorted(f for f in heap if f > n_rel)
        runs[label] = {
            "exit": r["code"], "png": str(r.get("png")),
            "tokens_before": sum(ln.get("tok", 0) for ln in before),
            "shown_before": sum(ln["show"] for ln in before),
            "tokens_after": sum(ln.get("tok", 0) for ln in after),
            "shown_after": sum(ln["show"] for ln in after),
            "overlay_vtx_before_max": max((ln["vtx"] for ln in before), default=0),
            "overlay_vtx_after_max": max((ln["vtx"] for ln in after), default=0),
            "draws_after": sum(heap[f][3] for f in frames_after),
            "module_bytes_after": sorted({heap[f][1] for f in frames_after}),
            "states_after": sorted({heap[f][2] for f in frames_after}),
            "heap0_free_after": sorted({heap[f][0] for f in frames_after}),
            "heap0_hash_changes_after": sum(1 for a, b in zip(frames_after, frames_after[1:]) if heap[a][4] != heap[b][4]),
            "heap0_hash_changes_before": sum(1 for f in range(n_rel - 40, n_rel - 1)
                                             if f in heap and f + 1 in heap and heap[f][4] != heap[f + 1][4]),
            "bounds_lines": bounds,
            "stopped_line": [ln for ln in r["log"].splitlines() if "live3d: stopped" in ln],
        }
        runs[label]["_hashes_after"] = [heap[f][4] for f in frames_after]
    on, off = runs["on"], runs["off"]
    vanilla = [h for what, h in on["bounds_lines"] if what == "vanilla-saved"]
    last = on["bounds_lines"][-1] if on["bounds_lines"] else None
    on["bounds_vanilla_after"] = bool(vanilla) and last is not None and last[0] == "vanilla" and last[1] == vanilla[0]
    # The hashes differ between the runs (the module's blocks and the pools it grew stay until the scene
    # change, by rule); what must hold is that from N the on run's heap 0 changes exactly when the off
    # run's does: the module writes nothing more.
    ch_on = [a != b for a, b in zip(on["_hashes_after"], on["_hashes_after"][1:])]
    ch_off = [a != b for a, b in zip(off["_hashes_after"], off["_hashes_after"][1:])]
    res["heap0_change_pattern_equal_after"] = ch_on == ch_off
    for v in runs.values():
        v.pop("_hashes_after", None)
    res.update(runs)
    res["pass"] = (on["tokens_before"] > 0 and on["shown_before"] > 0 and on["tokens_after"] == 0 and
                   on["shown_after"] == 0 and on["draws_after"] == 0 and len(on["module_bytes_after"]) == 1 and
                   on["overlay_vtx_before_max"] > 1000 and on["overlay_vtx_after_max"] < 100 and
                   len(on["heap0_free_after"]) == 1 and on["bounds_vanilla_after"] and
                   res["heap0_change_pattern_equal_after"] and bool(on["stopped_line"]))
    return save_json("session", res)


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


def rvz(args, base=None, runs=10):
    """Section 3.5 (L-A review): the load's time on the simulation thread from a compressed disc image
    against the plain ISO, `runs` runs each. Over 1.5 ms means the host worker of 3.5."""
    if not args.rvz:
        raise SystemExit("rvz: pass --rvz <image>")
    base = base or probe_css_start()
    s, env = lock_script()
    press = css_frame(base, LOCK_AT)
    env = dict(env, MELEE_TEST_LIVE3D_LOG="1")
    out = {"image": args.rvz}
    for label, iso in (("iso", None), ("image", Path(args.rvz))):
        loads = []
        for i in range(runs):
            r = run("rvz_%s_%02d" % (label, i), s, env, press + 40, iso=iso)
            m = LOAD_RE.search(r["log"])
            loads.append({"exit": r["code"], "load_us": int(m.group(5)) if m else None,
                          "state": int(m.group(3)) if m else None,
                          "disc_line": next((ln for ln in r["log"].splitlines() if "rvz" in ln.lower() or "disc:" in ln.lower()), None)})
            shutil.rmtree(r["dir"], ignore_errors=True)
        us = [row["load_us"] for row in loads if row["load_us"] is not None]
        out[label] = {"runs": loads, "load_us_median": statistics.median(us) if us else None,
                      "load_us_worst": max(us) if us else None, "loaded": sum(1 for row in loads if row["state"] == 2)}
    img = out["image"]
    out["pass"] = img["loaded"] == runs and img["load_us_worst"] is not None and img["load_us_worst"] <= 1500
    return save_json("rvz_load", out)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("check", choices=["gate0", "shows", "resolution", "input", "lives", "digest", "leak", "budget",
                                      "fallbacks", "underneath", "session", "rvz", "all"])
    ap.add_argument("--runs", type=int, default=20, help="budget: runs per side")
    ap.add_argument("--rvz", help="rvz: a compressed image of the same disc (RVZ or WIA)")
    args = ap.parse_args()
    if args.check == "all":
        base = probe_css_start()
        summary = {"gate0": gate0(args)["pass"], "1_shows": shows(args, base)["pass"],
                   "2_resolution": resolution(args, base)["pass"], "3_input": input_first(args, base)["pass"],
                   "4_lives": lives(args, base)["pass"], "5_digest": digest(args)["pass"],
                   "6_leak": leak(args)["pass"], "7_budget": budget(args, base, args.runs)["pass"],
                   "8_fallbacks": fallbacks(args, base)["pass"], "9_underneath": underneath(args, base)["pass"],
                   "5.10_session": session(args, base)["pass"]}
        save_json("summary", summary)
        print(json.dumps(summary, indent=2))
        return
    fn = {"gate0": gate0, "shows": shows, "resolution": resolution, "input": input_first, "lives": lives,
          "digest": digest, "leak": leak, "budget": lambda a: budget(a, None, a.runs), "fallbacks": fallbacks,
          "underneath": underneath, "session": session, "rvz": rvz}[args.check]
    print(json.dumps(fn(args), indent=2, default=str))


if __name__ == "__main__":
    main()
