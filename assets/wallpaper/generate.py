#!/usr/bin/env python3
"""Writes dark.svg and light.svg, the main window's background, next to this file.

One drawing, two palettes: streamlines of a flow field (the motion), a slanted scan line with coarse
pixels behind it (the filter passing over the frame) and a cascade of frames with generated ones in
between. The middle column stays calm, the cards sit there. Plain SVG only (no filters or masks).
"""
import math, random
from pathlib import Path

W, H = 1600, 900
SKEW = math.tan(math.radians(14))  # the icon's slant

PALETTES = {
    "dark": dict(bg0="#222b35", bg1="#0b0f14", veil="#121820", veil_op=0.74,
                 glow=[("#5fd014", 150, 860, 720, 0.26), ("#8fb4d8", 1500, 40, 760, 0.20), ("#76e01f", 1380, 780, 420, 0.10)],
                 line="#c9d2dc", hi="#ffffff", green="#8cf02a", line_op=1.0,
                 block="#c9d2dc", block_op=1.0, scan="#a6ff3d", frame="#c9d2dc", frame_fill=0.035),
    "light": dict(bg0="#f3f6f8", bg1="#c3cdd7", veil="#d3dbe2", veil_op=0.70,
                  glow=[("#8be63a", 150, 860, 720, 0.34), ("#ffffff", 1500, 40, 760, 0.85), ("#76e01f", 1380, 780, 420, 0.14)],
                  line="#55626f", hi="#ffffff", green="#35a30c", line_op=0.85,
                  block="#3b4753", block_op=0.9, scan="#3fb50e", frame="#55626f", frame_fill=0.05),
}


def angle(x, y):
    return -0.36 + 0.42 * math.sin(x / 270 + y / 410) + 0.26 * math.cos(y / 170 - x / 520)


def streamline(x, y, length, step=22):
    pts = [(x, y)]
    for _ in range(int(length / step)):
        a = angle(x, y)
        x += step * math.cos(a); y += step * math.sin(a)
        pts.append((x, y))
    return pts


def smooth(pts):
    # quadratic curves through the midpoints: a smooth line out of few points
    d = f"M{pts[0][0]:.0f},{pts[0][1]:.0f}"
    for (x0, y0), (x1, y1) in zip(pts[1:-1], pts[2:]):
        d += f"Q{x0:.0f},{y0:.0f} {(x0 + x1) / 2:.0f},{(y0 + y1) / 2:.0f}"
    return d + f"L{pts[-1][0]:.0f},{pts[-1][1]:.0f}"


def build(p):
    rnd = random.Random(5)  # the same drawing for both palettes
    defs, body = [], []
    defs.append(f'<linearGradient id="bg" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="{p["bg0"]}"/>'
                f'<stop offset="1" stop-color="{p["bg1"]}"/></linearGradient>')
    body.append(f'<rect width="{W}" height="{H}" fill="url(#bg)"/>')
    for i, (c, cx, cy, r, op) in enumerate(p["glow"]):
        defs.append(f'<radialGradient id="glow{i}" gradientUnits="userSpaceOnUse" cx="{cx}" cy="{cy}" r="{r}">'
                    f'<stop offset="0" stop-color="{c}" stop-opacity="{op}"/><stop offset="0.5" stop-color="{c}" stop-opacity="{op * 0.3:.3f}"/>'
                    f'<stop offset="1" stop-color="{c}" stop-opacity="0"/></radialGradient>')
        body.append(f'<rect width="{W}" height="{H}" fill="url(#glow{i})"/>')

    # coarse pixels left of the scan line, on the line's slanted grid
    scan_x, cell = 512, 32
    blocks = []
    for col in range(1, 13):
        for row in range(-1, H // cell + 1):
            op = rnd.random() ** 2 * 0.22 * (1 - col / 13) ** 1.3 * p["block_op"]
            if rnd.random() < 0.55 and op > 0.012:
                blocks.append(f'<rect x="{scan_x - col * cell}" y="{row * cell}" width="{cell - 2}" height="{cell - 2}" rx="3" opacity="{op:.3f}"/>')
    body.append(f'<g transform="skewX(-14)" fill="{p["block"]}">' + "".join(blocks) + "</g>")

    # the frames: two real ones and the generated ones between them
    fx, fy, fw, fh, n = 1120, 655, 236, 133, 5
    frames = []
    for i in range(n):
        x, y = fx + i * 50, fy - i * 34
        real = i in (0, n - 1)
        frames.append(f'<rect x="{x}" y="{y}" width="{fw}" height="{fh}" rx="14" fill="{p["frame"]}" fill-opacity="{p["frame_fill"]}" '
                      + (f'stroke="{p["frame"]}" stroke-width="2" stroke-opacity="0.55"/>' if real else
                         f'stroke="{p["green"]}" stroke-width="2" stroke-opacity="0.6" stroke-dasharray="3 9" stroke-linecap="round"/>'))
    body.append("<g>" + "".join(reversed(frames)) + "</g>")

    # streamlines: thin trails that brighten toward the head, a few thick capsules like the icon's streaks
    lines = []
    for i in range(120):
        x, y = rnd.uniform(-250, W), rnd.uniform(-60, H + 260)
        capsule = i % 7 == 0
        pts = streamline(x, y, rnd.uniform(70, 200) if capsule else rnd.uniform(260, 980))
        (x0, y0), (x1, y1) = pts[0], pts[-1]
        kind = rnd.random()
        color = p["green"] if kind < 0.28 else p["hi"] if kind < 0.40 else p["line"]
        width = rnd.uniform(9, 15) if capsule else rnd.choice([1, 1, 1.4, 1.4, 2, 3])
        op = (rnd.uniform(0.10, 0.24) if capsule else rnd.uniform(0.25, 0.8)) * p["line_op"]
        if capsule:
            lines.append(f'<path d="{smooth(pts)}" stroke="{color}" stroke-width="{width:.1f}" stroke-opacity="{op:.2f}"/>')
            continue
        head = i % 4 == 1  # a particle leading the trail
        defs.append(f'<linearGradient id="l{i}" gradientUnits="userSpaceOnUse" x1="{x0:.0f}" y1="{y0:.0f}" x2="{x1:.0f}" y2="{y1:.0f}">'
                    f'<stop offset="0" stop-color="{color}" stop-opacity="0"/><stop offset="0.85" stop-color="{color}" stop-opacity="{op:.2f}"/>'
                    f'<stop offset="1" stop-color="{color}" stop-opacity="{op if head else 0:.2f}"/></linearGradient>')
        lines.append(f'<path d="{smooth(pts)}" stroke="url(#l{i})" stroke-width="{width}"/>')
        if head:
            lines.append(f'<circle cx="{x1:.0f}" cy="{y1:.0f}" r="{width + 1.5}" fill="{color}" fill-opacity="{min(1, op + 0.2):.2f}" stroke="none"/>'
                         f'<circle cx="{x1:.0f}" cy="{y1:.0f}" r="{width * 3 + 5}" fill="{color}" fill-opacity="0.08" stroke="none"/>')
    body.append('<g fill="none" stroke-linecap="round" stroke-linejoin="round">' + "".join(lines) + "</g>")

    # the scan line, glowing: wide faint strokes under a thin bright one
    x_top, x_bot = scan_x, scan_x - SKEW * H
    defs.append(f'<linearGradient id="scan" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="{p["scan"]}" stop-opacity="0"/>'
                f'<stop offset="0.3" stop-color="{p["scan"]}"/><stop offset="0.75" stop-color="{p["scan"]}"/>'
                f'<stop offset="1" stop-color="{p["scan"]}" stop-opacity="0"/></linearGradient>')
    for width, op in [(w, 0.022) for w in range(64, 4, -6)] + [(2, 0.9)]:
        body.append(f'<line x1="{x_top}" y1="0" x2="{x_bot:.0f}" y2="{H}" stroke="url(#scan)" stroke-width="{width}" stroke-opacity="{op}"/>')

    # the calm middle
    defs.append(f'<linearGradient id="calm" x1="0" y1="0" x2="1" y2="0"><stop offset="0.17" stop-color="{p["veil"]}" stop-opacity="0"/>'
                f'<stop offset="0.34" stop-color="{p["veil"]}" stop-opacity="{p["veil_op"]}"/><stop offset="0.66" stop-color="{p["veil"]}" stop-opacity="{p["veil_op"]}"/>'
                f'<stop offset="0.83" stop-color="{p["veil"]}" stop-opacity="0"/></linearGradient>')
    body.append(f'<rect width="{W}" height="{H}" fill="url(#calm)"/>')
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" width="{W}" height="{H}">\n<defs>\n'
            + "\n".join(defs) + "\n</defs>\n" + "\n".join(body) + "\n</svg>\n")


for name, palette in PALETTES.items():
    Path(__file__).with_name(name + ".svg").write_text(build(palette))
