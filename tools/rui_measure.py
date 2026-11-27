"""Measures Redesigned UI captures with code (review rounds: lens keep-out, pause right ends).

    python tools/rui_measure.py lens captures/rui/p1_r4/rui/hud_lens_plate.png --port 2 --aspect 4:3
    python tools/rui_measure.py pause captures/rui/p1_r4/rui/pause.png --aspect 4:3

`lens` finds the overlay's port-colour ring on a lens (a RANSAC circle fit on the ring's colour), and
reports its centre and its outer edge (the 3u void outside the 6u colour band) in the 1080-unit grid,
plus the boundary of the lens picture's black interior at 360 angles: the picture is cleared to
black, so where that black meets the ring's inner void is where the picture reaches at least.
`pause` measures, for the Camera, Z and Quit rows, the horizontal gap between the rightmost button
or label pixel and the blade's edge at the same height, in u.
`--aspect` says how the picture sits in the image: 4:3 (pillarboxed, height-filling) or anything
else (the picture fills the image). Original code. SPDX-License-Identifier: GPL-2.0-or-later
"""
import argparse
import json
import math
import random
import sys

import numpy as np
from PIL import Image

PORT_RGB = {1: (0xFF, 0x47, 0x57), 2: (0x3F, 0x8C, 0xFF), 3: (0xFF, 0xC5, 0x3D), 4: (0x35, 0xD0, 0x7F)}
TAN10 = math.tan(math.radians(10.0))


def picture(img_w, img_h, aspect):
    if aspect == "4:3":
        w = img_h * 4.0 / 3.0
        x0 = (img_w - w) / 2.0
        return x0, 0.0, x0 + w, float(img_h)
    return 0.0, 0.0, float(img_w), float(img_h)


def grid(img_w, img_h, aspect):
    px0, py0, px1, py1 = picture(img_w, img_h, aspect)
    W, H = px1 - px0, py1 - py0
    u = H / 1080.0
    safe_w = min(W, H * 16.0 / 9.0)
    safe_x0 = px0 + (W - safe_w) / 2.0
    return {"px0": px0, "py0": py0, "px1": px1, "py1": py1, "W": W, "H": H, "u": u, "safe_x0": safe_x0,
            "cx": safe_x0 + safe_w / 2.0, "narrow": W / H < 1.55}


def fit_circle(xs, ys):
    A = np.c_[2 * xs, 2 * ys, np.ones(len(xs))]
    b = xs ** 2 + ys ** 2
    (cx, cy, c), *_ = np.linalg.lstsq(A, b, rcond=None)
    return cx, cy, math.sqrt(max(0.0, c + cx * cx + cy * cy))


def ring_fit(im, rgb, g, tol=40):
    d = np.abs(im[:, :, :3].astype(int) - np.array(rgb)).sum(axis=2)
    ys, xs = np.nonzero(d < tol)
    if len(xs) < 50:
        return None
    xs, ys = xs.astype(float), ys.astype(float)
    u = g["u"]
    r_lo, r_hi = 55.0 * u, 75.0 * u
    best, rng = None, random.Random(7)
    pts = list(range(len(xs)))
    for _ in range(4000):
        i, j, k = rng.sample(pts, 3)
        try:
            cx, cy, r = fit_circle(xs[[i, j, k]], ys[[i, j, k]])
        except np.linalg.LinAlgError:
            continue
        if not (r_lo <= r <= r_hi):
            continue
        n = int((np.abs(np.hypot(xs - cx, ys - cy) - r) < 3.5 * u).sum())
        if best is None or n > best[0]:
            best = (n, cx, cy, r)
    if best is None:
        return None
    _, cx, cy, r = best
    for _ in range(3):
        m = np.abs(np.hypot(xs - cx, ys - cy) - r) < 4.0 * u
        cx, cy, r = fit_circle(xs[m], ys[m])
    return cx, cy, r, int(m.sum())


def interior(im, cx, cy, r_band_mid, u):
    """The black interior's boundary at 360 angles (radius of the last near-black pixel)."""
    bx, by, radii = [], [], []
    for a in range(360):
        t = math.radians(a)
        last = None
        rr = 0.45 * r_band_mid
        while rr < r_band_mid:
            x, y = int(round(cx + rr * math.cos(t))), int(round(cy + rr * math.sin(t)))
            if not (0 <= y < im.shape[0] and 0 <= x < im.shape[1]):
                break
            p = im[y, x, :3]
            if int(p.max()) <= 2:
                last = rr
            rr += 0.25
        if last is not None:
            radii.append(last)
            bx.append(cx + last * math.cos(t))
            by.append(cy + last * math.sin(t))
    if len(bx) < 30:
        return None
    # Angles where the fighter in the picture stops the black short are left out of the fit.
    top = max(radii)
    keep = [i for i, r in enumerate(radii) if r >= top - 1.5 * u]
    fx, fy, fr = fit_circle(np.array(bx)[keep], np.array(by)[keep])
    kept = [radii[i] for i in keep]
    return {"angles": len(keep), "r_min_u": round(min(kept) / u, 2), "r_max_u": round(max(kept) / u, 2),
            "centre_offset_px": round(math.hypot(fx - cx, fy - cy), 2)}


def cmd_lens(a):
    im = np.asarray(Image.open(a.image).convert("RGB"))
    g = grid(im.shape[1], im.shape[0], a.aspect)
    f = ring_fit(im, PORT_RGB[a.port], g)
    if not f:
        return {"image": a.image, "ring": None}
    cx, cy, r, n = f
    u = g["u"]
    outer = r + 6.0 * u   # the colour band's middle is 3u outside the picture's rim; 3u + 3u void beyond
    out = {"image": a.image, "u": u, "ring_pixels": n,
           "centre_u": [round((cx - g["safe_x0"]) / u, 1), round((cy - g["py0"]) / u, 1)],
           "centre_from_centre_line_u": round((cx - g["cx"]) / u, 1),
           "band_radius_u": round(r / u, 2),
           "outer_top_u": round((cy - outer - g["py0"]) / u, 1), "outer_bottom_u": round((cy + outer - g["py0"]) / u, 1)}
    out["interior"] = interior(im, cx, cy, r, u)
    return out


def cmd_pause(a):
    im = np.asarray(Image.open(a.image).convert("RGB")).astype(int)
    g = grid(im.shape[1], im.shape[0], a.aspect)
    u = g["u"]
    if g["narrow"]:
        bottom_x, rows_y, row_h = 400.0, 330.0, 68.0
    else:
        bottom_x, rows_y, row_h = 665.0, 362.0, 84.0
    lum = im.mean(axis=2)
    edge_at = lambda y: g["safe_x0"] + bottom_x * u + (g["py1"] - y) * TAN10   # blade edge, sheared about the bottom
    rows = {}
    for i, name in ((1, "camera"), (2, "z"), (3, "quit")):
        mid = g["py0"] + (rows_y + row_h * (i + 0.5)) * u
        best = None
        for y in range(int(mid - 0.3 * row_h * u), int(mid + 0.3 * row_h * u) + 1):
            e = edge_at(y + 0.5)
            x_hi = int(e - 2.0 * u)
            seg = lum[y, int(e - 400 * u):x_hi]
            hits = np.nonzero(seg > a.threshold)[0]
            if len(hits) == 0:
                continue
            x_end = int(e - 400 * u) + hits[-1] + 1   # the pixel's right side
            gap = (e - x_end) / u
            if best is None or gap < best[0]:
                best = (gap, y)
        # where the blade's edge stripe actually starts on this row (a saturated pauser colour)
        y = int(mid)
        e = edge_at(y + 0.5)
        found = None
        for x in range(int(e - 8 * u), int(e + 8 * u)):
            p = im[y, x]
            if p.max() - p.min() > 120:
                found = x
                break
        rows[name] = {"gap_u": round(best[0], 2) if best else None,
                      "edge_offset_px": (round(found - e, 1) if found is not None else None)}
    gaps = [v["gap_u"] for v in rows.values() if v["gap_u"] is not None]
    return {"image": a.image, "u": u, "rows": rows, "spread_u": round(max(gaps) - min(gaps), 2) if gaps else None}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    l = sub.add_parser("lens")
    l.add_argument("image")
    l.add_argument("--port", type=int, default=2)
    l.add_argument("--aspect", default="4:3")
    p = sub.add_parser("pause")
    p.add_argument("image")
    p.add_argument("--aspect", default="4:3")
    p.add_argument("--threshold", type=float, default=100.0, help="luminance a button or label pixel is over")
    a = ap.parse_args()
    print(json.dumps(cmd_lens(a) if a.cmd == "lens" else cmd_pause(a)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
