#!/usr/bin/env python3
"""The YouTube demo, cut from what tools/film.cpp filmed (the panel at 2.5x, every frame, and its sound).

  edit_film.py FILMDIR OUT.mp4 [section ...]

One minute, 32 bars at 140 BPM, 1920x1080 at 30 fps. No zooming: fixed framings of the real panel, hard cuts on
the beat with a short RGB/slice glitch, split screens, the frame kicked by every kick drum, white flashes on the
drops, big kinetic type wiped in and glitched out, a thin HUD. Rendered in sections of two bars (one MP4 each,
joined without encoding again) so one section can be redone alone.
"""
import csv, math, os, subprocess, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

W, H, FPS, BPM = 1920, 1080, 30, 140.0
FPB = FPS * 60.0 / BPM            # frames a beat
SRC = 2.5                         # the panel's pixels a unit in the filmed frames
PW, PH = 1400, 610                # the panel, in units
CYAN = (232, 168, 44)             # (the accent: HEXENKESSEL's ochre)
ORANGE = (255, 72, 40)            # (the hot accent: the LEDs' red)
BLUE = (70, 110, 200)
FONT_BIG = "/usr/share/fonts/truetype/google-fonts/ofl/anton/Anton-Regular.ttf"
FONT_SUB = "/usr/share/fonts/opentype/inter/InterDisplay-SemiBold.otf"
FONT_MONO = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf"

FILM = sys.argv[1]
OUT = sys.argv[2]
STILLS = OUT == "--stills"
ONLY = set(int(s) for s in sys.argv[3:]) if not STILLS else set()
STILL_FRAMES = [int(s) for s in sys.argv[3:]] if STILLS else []

# ------------------------------------------------------------------------------------------------ framings
X0, CWU = 40.0, 1320.0 / 18.0
def sect(c0, cols): return X0 + CWU * (c0 + cols / 2.0)
CX = {"bd1": sect(0, 2), "bd2": sect(2, 1), "mach": sect(3, 3), "sd": sect(6, 2), "cp": sect(8, 2), "rs": sect(10, 2),
      "hh": sect(12, 2), "cy": sect(14, 2), "master": sect(16, 2)}
SW = {"bd1": 74, "bd2": 38, "mach": 110, "sd": 74, "cp": 74, "rs": 74, "hh": 74, "cy": 74, "master": 74}
def close(cx, w=540, y=34):       # a section, its whole height (540 x 304 units)
    return (cx - w / 2, y, w, w * 9 / 16)
def knobs(cx, w=400, y=58):        # its top rows, closer (400 x 225)
    return (cx - w / 2, y, w, w * 9 / 16)
T = {k: close(v) for k, v in CX.items()}
TK = {k: knobs(v) for k, v in CX.items()}
T.update({
    "keys": (262, 300, 540, 304), "keys_r": (800, 300, 540, 304), "keys_m": (520, 300, 540, 304),
    "display": (230, 330, 480, 270), "fnrow": (540, 330, 480, 270), "bars": (900, 330, 480, 270),
    "volume": (1000, 340, 400, 225), "transport": (30, 360, 400, 225),
})
M = {"left": (0, 0, 1084, 610), "right": (316, 0, 1084, 610), "mid": (158, 0, 1084, 610)}
def pane(cx, w=200, y=34):        # a column for a split screen (portrait)
    return (min(max(cx - w / 2, 0), PW - w), y, w, 304)

# ------------------------------------------------------------------------------------------------ the edit
def C(r, **k): return dict(kind="crop", rect=r, **k)
def S(*rs, **k): return dict(kind="split", rects=rs, **k)
def F(**k): return dict(kind="full", **k)

SHOTS = []
def add(b0, b1, shot): SHOTS.append((b0, b1, shot))

# bars 0-1: the cold open - the gabber kick torn open, a strobe of close framings, then the title slammed in
for i, r in enumerate([TK["bd1"], T["master"], T["display"], TK["master"], T["keys"], TK["bd1"]]):
    add(i, i + 1, dict(kind="strobe", rect=r))
add(6, 8, dict(kind="title"))
# bars 2-3: the whole panel, then running
add(8, 11, F(text="10 MUTANT VOICES", sub="after the Erica Synths x Hexinverter HexDrums", tag="HEXENKESSEL"))
add(11, 12, C(M["left"]))
add(12, 14, C(T["keys"], spot=None))
add(14, 16, S(pane(CX["bd1"]), pane(CX["cp"]), pane(CX["hh"]), tag="ANALOG-STYLE DRUM MACHINE"))
# bars 4-11: the voices, a bar each
inst = [("bd1", "BASS DRUM 1", "VCO KICK · SINE / SQUARE · SUB · CLICK"), ("bd2", "BD 2", "TWIN-T · TONE · DECAY"),
        ("mach", "MACHINE", "TWO MEMBRANES · NOISE · ZAPS"), ("sd", "SNARE DRUM", "SHELL · SNAPPY · RESONANCE"),
        ("cp", "CLAP", "8-BIT NOISE · OWN REVERB"), ("rs", "RIMSHOT", "FILTER ZAPS · CLAVES"),
        ("hh", "HIHATS", "CUTOFF · DECAY · CHOKE MODES"), ("cy", "CYMBALS", "10 SETS · CRUNCHY PITCH")]
for i, (key, name, sub) in enumerate(inst):
    b = 16 + 4 * i
    add(b, b + 2, C(T[key], text=name, sub=sub, tag="%02d / 08" % (i + 1), spot=CX[key], spotw=SW[key]))
    add(b + 2, b + 3, C(TK[key], spot=CX[key], spotw=SW[key] * 0.9))
    if i % 2 == 0:
        add(b + 3, b + 4, S(pane(CX[key]), pane(CX[key], 200, 300), accent=CYAN))
    else:
        add(b + 3, b + 4, C(T["keys"] if i < 4 else T["keys_r"], glitch=3))
# bars 12-13: RATCHETS
add(48, 50, C(T["keys"], text="RATCHETS", sub="1 to 8 hits in a step", tag="PER STEP", accent=ORANGE))
add(50, 51, C(T["fnrow"], accent=ORANGE))
add(51, 52, C(TK["sd"], glitch=3))
for j in range(8):
    add(52 + j * 0.5, 52.5 + j * 0.5, C([T["keys"], TK["hh"], T["keys_m"], TK["sd"]][j % 4], glitch=2))
# bars 14-15: ODDS
add(56, 58, C(T["keys_m"], text="ODDS", sub="1/8 to 7/8 of the passes · 10 to 90 %", tag="NEVER THE SAME TWICE"))
add(58, 59, C(T["fnrow"]))
add(59, 60, C(TK["hh"]))
add(60, 62, S(pane(CX["hh"]), pane(CX["rs"]), pane(CX["mach"])))
add(62, 64, C(T["keys_r"], glitch=3))
# bars 16-17: polymeter
add(64, 66, C(T["keys"], text="POLYMETER", sub="every track its own length, speed and direction", tag="SCALE · DIR · LAST"))
add(66, 67, C(TK["mach"]))
add(67, 68, C(T["display"]))
add(68, 70, S(pane(CX["hh"]), pane(CX["mach"]), pane(CX["rs"]), pane(CX["cy"])))
add(70, 72, C(M["right"], glitch=3))
# bars 18-19: ROLL - stutter cuts
add(72, 74, C(T["transport"], text="ROLL", sub="1/8 · 1/16 · 1/32", tag="LIVE"))
for j in range(12):
    add(74 + j * 0.5, 74.5 + j * 0.5, C([TK["sd"], T["keys"], TK["hh"], T["fnrow"]][j % 4], glitch=2, flash=0.3 * (j / 11)))
# bars 20-21: the compressor
add(80, 82, C(T["master"], text="COMPRESSOR", sub="parallel · up to +40 dB · GR LED", tag="MASTER", spot=CX["master"], spotw=74, accent=ORANGE))
add(82, 83, C(TK["master"], shake=1.8))
add(83, 84, F(shake=2.0))
add(84, 86, C(TK["master"], accent=ORANGE, shake=1.5))
add(86, 88, S(pane(CX["bd1"]), pane(CX["master"]), pane(CX["bd2"]), accent=ORANGE))
# bars 22-23: the breakdown
add(88, 92, C(T["mach"], text="DRONE", sub="the Machine never stops · the ride loops", tag="BREAKDOWN", top=True, spot=CX["mach"], spotw=110, glitch=0))
add(92, 94, C(T["cy"], spot=CX["cy"], spotw=74))
add(94, 95, C(TK["rs"]))
for j in range(4):
    add(95 + j * 0.25, 95.25 + j * 0.25, C([TK["mach"], T["keys"], TK["rs"], TK["bd1"]][j], glitch=3, flash=0.2 * j))
# bars 24-27: THE DROP
drop = [F(flash=1.0, shake=2.8, tag="MASTER DRIVE"), C(TK["bd1"]), S(pane(CX["bd1"]), pane(CX["sd"]), pane(CX["hh"])), C(TK["master"]),
        C(T["keys"]), C(M["left"]), S(pane(CX["mach"]), pane(CX["cp"]), pane(CX["master"])), C(TK["hh"]),
        C(T["keys_r"]), C(TK["sd"]), C(T["display"]), F(shake=2.0),
        C(TK["mach"]), C(TK["bd1"]), S(pane(CX["bd1"]), pane(CX["bd2"]), pane(CX["sd"]), pane(CX["hh"])), C(M["right"])]
for j, sh in enumerate(drop):
    sh.setdefault("glitch", 2)
    sh.setdefault("shake", 1.8)
    add(96 + j, 97 + j, sh)
# bars 28-29: the kits flipped
add(112, 114, F(text="13 KITS", sub="and your own · one click", tag="KIT", glitch=3, shake=1.5))
for j in range(6):
    add(114 + j, 115 + j, ([F(), C(M["left"]), F(), C(M["right"]), S(pane(CX["bd1"]), pane(CX["mach"]), pane(CX["cp"])), F(flash=0.5)][j]) | dict(glitch=3, shake=1.5))
# bars 30-31: the end card
add(120, 128, dict(kind="end"))
SHOTS.sort(key=lambda s: s[0])

# ------------------------------------------------------------------------------------------------ helpers
def font(path, size):
    return ImageFont.truetype(path, size)

meters = []
with open(os.path.join(FILM, "meters.csv")) as f:
    for row in csv.DictReader(f):
        if all(v not in (None, "") for v in row.values()):
            meters.append(row)
NF = len(meters)
kick = np.array([max(float(r["BD1"]), float(r["BD2"])) for r in meters])
onset = np.zeros(NF)
for i in range(1, NF):
    if kick[i] > 0.05 and kick[i] > kick[i - 1] * 1.25 + 0.01:
        onset[i] = min(1.0, kick[i] * 2.0)
# the kick's push, decaying over a few frames
push = np.zeros(NF)
for i in range(NF):
    for k in range(5):
        if i - k >= 0 and onset[i - k] > 0:
            push[i] = max(push[i], onset[i - k] * (1 - k / 5) ** 1.6)

_src_cache = {}
def source(f):
    f = min(max(f, 0), NF - 1)
    if f not in _src_cache:
        if len(_src_cache) > 4:
            _src_cache.clear()
        _src_cache[f] = Image.open(os.path.join(FILM, "f%05d.jpg" % f)).convert("RGB")
    return _src_cache[f]

def crop(src, rect, size):
    x, y, w, h = rect
    x = min(max(x, 0), PW - w)
    y = min(max(y, 0), PH - h)
    im = src.resize(size, Image.LANCZOS, box=(x * SRC, y * SRC, (x + w) * SRC, (y + h) * SRC))
    if size[0] / (w * SRC) > 1.05:
        im = im.filter(ImageFilter.UnsharpMask(radius=1.6, percent=70, threshold=2))
    return im

def full(src):
    """the whole panel, its height filling the frame, on a dark, blurred copy of itself"""
    small = src.resize((240, 105), Image.BILINEAR).filter(ImageFilter.GaussianBlur(6))
    bg = small.resize((int(H * 240 / 105), H), Image.BILINEAR)
    bg = bg.crop(((bg.width - W) // 2, 0, (bg.width - W) // 2 + W, H))
    bg = Image.fromarray((np.asarray(bg).astype(np.float32) * 0.22).astype(np.uint8))
    pw = W - 40
    ph = int(pw * PH / PW)
    pan = src.resize((pw, ph), Image.LANCZOS)
    bg.paste(pan, (20, (H - ph) // 2))
    return bg

def split(src, rects, accent):
    n = len(rects)
    gap = 6
    pw = (W - gap * (n - 1)) // n
    out = Image.new("RGB", (W, H), (0, 0, 0))
    for i, r in enumerate(rects):
        x, y, w, h = r
        # the pane's own shape: keep its framing's height, fit its width
        want_w = h * pw / H
        r2 = (x + (w - want_w) / 2, y, want_w, h)
        out.paste(crop(src, r2, (pw, H)), (i * (pw + gap), 0))
    d = ImageDraw.Draw(out)
    for i in range(1, n):
        x = i * (pw + gap) - gap // 2 - 1
        d.rectangle((x - 1, 0, x + 1, H), fill=accent)
    return out

_vign = None
_grain = None
def finish(a, f):
    """vignette and a little film grain"""
    global _vign, _grain
    if _vign is None:
        yy, xx = np.mgrid[-1:1:H * 1j, -1:1:W * 1j]
        _vign = (1 - 0.30 * np.clip((xx ** 2 * 0.6 + yy ** 2) - 0.3, 0, 1))[..., None].astype(np.float32)
        rng = np.random.default_rng(7)
        _grain = [rng.normal(0, 4.0, (H // 2, W // 2)).astype(np.float32) for _ in range(6)]
    g = np.repeat(np.repeat(_grain[f % 6], 2, 0), 2, 1)[..., None]
    return a * _vign + g

def glitch(a, f, strength):
    """an RGB split and slices of the frame thrown sideways"""
    rng = np.random.default_rng(f * 31 + 5)
    s = int(14 * strength)
    out = a.copy()
    out[..., 0] = np.roll(a[..., 0], s, axis=1)
    out[..., 2] = np.roll(a[..., 2], -s, axis=1)
    for _ in range(int(3 + 5 * strength)):
        y0 = rng.integers(0, H - 20)
        hh = rng.integers(6, 60)
        out[y0:y0 + hh] = np.roll(out[y0:y0 + hh], int(rng.integers(-90, 90) * strength), axis=1)
    return out

def shake(a, amt, f):
    if amt <= 0.05:
        return a
    rng = np.random.default_rng(f)
    dx, dy = int(rng.integers(-1, 2) * amt * 4), int(amt * 5 + rng.integers(-1, 2) * amt * 2)
    return np.roll(np.roll(a, dy, axis=0), dx, axis=1)

_text_cache = {}
def text_layer(text, sub, accent, tag, top=False):
    key = (text, sub, accent, tag, top)
    if key in _text_cache:
        return _text_cache[key]
    lay = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(lay)
    x0, y0 = (110, 130) if top else (110, 700)
    if text:
        size = 170 if len(text) < 12 else 130
        fb = font(FONT_BIG, size)
        tb = d.textbbox((0, 0), text, font=fb)
        # a dark band under it (legible on anything)
        band = Image.new("L", (W, H), 0)
        bd = ImageDraw.Draw(band)
        bd.rectangle((0, 0, W, y0 + 330) if top else (0, y0 - 40, W, H), fill=150)
        band = band.filter(ImageFilter.GaussianBlur(70))
        dark = Image.new("RGBA", (W, H), (0, 0, 0, 255))
        lay = Image.composite(dark, lay, band)
        d = ImageDraw.Draw(lay)
        d.rectangle((x0 - 40, y0 + 18, x0 - 28, y0 + (tb[3] - tb[1]) + 22), fill=accent + (255,))
        d.text((x0, y0 - tb[1] + 10), text, font=fb, fill=(255, 255, 255, 255))
        if sub:
            fs = font(FONT_SUB, 40)
            d.text((x0 + 4, y0 + (tb[3] - tb[1]) + 40), sub.upper(), font=fs, fill=accent + (255,))
    if tag:
        fm = font(FONT_MONO, 26)
        d.rectangle((60, 54, 72, 90), fill=accent + (255,))
        d.text((88, 56), tag, font=fm, fill=(235, 245, 250, 230))
    _text_cache[key] = lay
    return lay

def wipe(layer, t_in, t_out):
    """the text wiped in from the left (6 frames), glitched out (the last 3)"""
    a = np.asarray(layer).astype(np.float32)
    if t_in < 6:
        k = (t_in + 1) / 6.0
        k = 1 - (1 - k) ** 3
        cut = int(W * k)
        a = a.copy()
        a[:, cut:, 3] = 0
        a = np.roll(a, int((1 - k) * -60), axis=1)
    if t_out < 3:
        rng = np.random.default_rng(t_out + 99)
        a = a.copy()
        for _ in range(8):
            y0 = rng.integers(0, H - 30)
            a[y0:y0 + 30] = np.roll(a[y0:y0 + 30], int(rng.integers(-120, 120)), axis=1)
        a[..., 3] *= t_out / 3.0
    return a

def over(base, a):
    al = a[..., 3:4] / 255.0
    return base * (1 - al) + a[..., :3] * al

# the title and the end card: drawn once
def title_card(src, f, t):
    bg = np.asarray(full(src)).astype(np.float32) * 0.35
    lay = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(lay)
    fb = font(FONT_BIG, 300)
    for i, (word, y) in enumerate((("HEXEN", 150), ("KESSEL", 480))):
        tb = d.textbbox((0, 0), word, font=fb)
        x = (W - (tb[2] - tb[0])) // 2
        d.text((x, y - tb[1]), word, font=fb, fill=(CYAN + (255,)) if i == 0 else (255, 255, 255, 255))
    fs = font(FONT_MONO, 30)
    sub = "THE NOISE MACHINE  //  VST3 · AU · LV2"
    tb = d.textbbox((0, 0), sub, font=fs)
    d.text(((W - tb[2]) // 2, 900), sub, font=fs, fill=CYAN + (255,))
    a = np.asarray(lay).astype(np.float32)
    # slammed in: a hard RGB split that settles in 6 frames, a jitter on every kick
    s = int(max(0, 6 - t) * 9 + push[f] * 10)
    out = over(bg, a)
    if s > 0:
        out[..., 0] = np.roll(out[..., 0], s, axis=1)
        out[..., 2] = np.roll(out[..., 2], -s, axis=1)
    return out

_boom_src = None
def end_card(src, f, t):
    global _boom_src
    if _boom_src is None:
        _boom_src = full(src)           # (the panel as it was at the blast: what flies apart)
    bg = explosion(full(src), _boom_src, t)
    k = min(1.0, max(0.0, (t - 34) / 14.0))
    bg *= 1.0 - 0.35 * k
    lay = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(lay)
    fb = font(FONT_BIG, 190)
    tb = d.textbbox((0, 0), "HEXENKESSEL", font=fb)
    d.text(((W - (tb[2] - tb[0])) // 2, 250 - tb[1]), "HEXENKESSEL", font=fb, fill=CYAN + (255,))
    fs = font(FONT_SUB, 46)
    for i, (line, col_) in enumerate((("FREE  ·  VST3 · AU · LV2 · STANDALONE", CYAN), ("WINDOWS  ·  MAC  ·  LINUX", (235, 235, 235)))):
        tb = d.textbbox((0, 0), line, font=fs)
        d.text(((W - tb[2]) // 2, 520 + i * 70), line, font=fs, fill=col_ + (255,))
    fm = font(FONT_MONO, 34)
    line = "swtdr34mz-afk.github.io   ·   link in the description"
    tb = d.textbbox((0, 0), line, font=fm)
    d.text(((W - tb[2]) // 2, 770), line, font=fm, fill=(200, 230, 240, 255))
    a = np.asarray(lay).astype(np.float32)
    a[..., 3] *= min(1.0, max(0.0, (t - 36) / 8.0))
    return over(bg, a)

# ------------------------------------------------------------------------------------------------ the explosion
# At the last hit the machine blows up: a white flash, a fireball rolling out of the panel's middle (white core,
# yellow, orange, deep red, then smoke), a shock ring bending the picture, the panel's own parts - knobs, keys,
# switches - torn out and flung away spinning, sparks, the frame shaking; the smoke clears onto the scorched panel.
BOOM_BEAT = 120.0
_noise = None
def noise_tex():
    global _noise
    if _noise is None:
        rng = np.random.default_rng(11)
        acc = np.zeros((H, W), np.float32)
        amp = 1.0
        for oct_ in range(5):
            n = 6 * 2 ** oct_
            small = rng.random((n * 9 // 16 + 2, n + 2)).astype(np.float32)
            big = np.asarray(Image.fromarray((small * 255).astype(np.uint8)).resize((W, H), Image.BICUBIC)).astype(np.float32) / 255.0
            acc += big * amp
            amp *= 0.55
        acc /= acc.max()
        _noise = acc
    return _noise

_debris = None
def debris_parts(src_full):
    """pieces of the panel (as the full view shows it) to throw: the knobs' and keys' places, and random shards"""
    global _debris
    if _debris is not None:
        return _debris
    rng = np.random.default_rng(23)
    pw = W - 40
    ph = int(pw * PH / PW)
    oy = (H - ph) // 2
    k = pw / PW
    pieces = []
    # the knobs of the sections (4 rows x 18 columns) and the keys
    for c in range(18):
        for r_, ry in enumerate((108, 172, 236, 302)):
            if rng.random() < 0.55:
                cx = 20 + (40 + 1320 / 18 * (c + 0.5)) * k
                cy = oy + (ry + 2) * k
                pieces.append((cx, cy, 30 * k))
    for i in range(16):
        if rng.random() < 0.6:
            pieces.append((20 + (306 + 66 * i) * k, oy + 478 * k, 50 * k))
    for _ in range(26):
        pieces.append((rng.uniform(100, W - 100), rng.uniform(oy + 20, oy + ph - 20), rng.uniform(20, 60)))
    out = []
    for (cx, cy, sz) in pieces:
        box = (int(cx - sz / 2), int(cy - sz / 2), int(cx + sz / 2), int(cy + sz / 2))
        im = src_full.crop(box).convert("RGBA")
        dx, dy = cx - W / 2, cy - H / 2
        dist = math.hypot(dx, dy) + 1
        speed = rng.uniform(28, 70) * (1.4 - min(1.0, dist / 900))
        out.append(dict(im=im, x=cx, y=cy, sz=sz, shard=len(out) >= len(pieces) - 26, vx=dx / dist * speed + rng.normal(0, 6),
                        vy=dy / dist * speed - rng.uniform(4, 22), rot=rng.uniform(-25, 25), scale=rng.uniform(1.0, 1.6)))
    _debris = out
    return out

def explosion(base_img, src_full, t):
    """the frame at t frames after the blast, over base_img (the full panel)"""
    a = np.asarray(base_img).astype(np.float32)
    cx, cy = W / 2, H / 2 + 20
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    dx, dy = xx - cx, yy - cy
    rr = np.sqrt(dx * dx + dy * dy)
    nz = noise_tex()
    # the shock ring: the picture pushed outward round it
    ring_r = 40 + t * 70
    if t < 22:
        w = np.exp(-((rr - ring_r) / 38.0) ** 2) * (1 - t / 22)
        push_ = (w * 42).astype(np.float32)
        sx = np.clip(xx - dx / (rr + 1) * push_, 0, W - 1).astype(np.int32)
        sy = np.clip(yy - dy / (rr + 1) * push_, 0, H - 1).astype(np.int32)
        a = a[sy, sx]
        a = a + (255 - a) * (w * 0.55)[..., None]
    # the scorch left on the panel (grows, stays): black in the middle, soot streaks thrown outward
    ang = np.arctan2(dy, dx)
    streak = 0.55 + 0.45 * np.sin(ang * 23.0 + nz * 6.0) * np.sin(ang * 7.0 + 1.3)
    reach = (260 + min(t, 30) * 22) * (0.75 + 0.45 * streak)
    sc = np.clip(1.15 - rr / reach, 0, 1) ** 0.6 * (0.7 + 0.3 * nz)
    sc *= min(1.0, t / 6.0)
    a = a * (1 - 0.96 * sc)[..., None] + np.array((14, 10, 8), np.float32) * (0.96 * sc)[..., None]
    # the holes: where the knobs and keys were torn out - black sockets, their rims glowing, then cooling
    if t >= 2:
        hole = Image.new("L", (W, H), 0)
        rim = Image.new("L", (W, H), 0)
        hd, rd2 = ImageDraw.Draw(hole), ImageDraw.Draw(rim)
        for d in debris_parts(src_full):
            if d.get("shard"):
                continue
            r0 = d["sz"] * 0.42
            rd2.ellipse((d["x"] - r0 - 3, d["y"] - r0 - 3, d["x"] + r0 + 3, d["y"] + r0 + 3), fill=255)
            hd.ellipse((d["x"] - r0, d["y"] - r0, d["x"] + r0, d["y"] + r0), fill=255)
        hm = np.asarray(hole.filter(ImageFilter.GaussianBlur(1.2))).astype(np.float32)[..., None] / 255.0
        rm = np.asarray(rim.filter(ImageFilter.GaussianBlur(3))).astype(np.float32)[..., None] / 255.0
        glow = max(0.0, 1.0 - t / 60.0)
        a = a * (1 - rm * 0.5) + np.array((255, 110, 20), np.float32) * (rm - hm).clip(0, 1) * glow * 0.9
        a = a * (1 - hm) + np.array((6, 5, 4), np.float32) * hm
    # embers glowing on along the scorch's edge, flickering
    if t > 14:
        band = np.clip(1 - np.abs(sc - 0.45) / 0.2, 0, 1)
        flick = np.clip(np.roll(nz, int(t * 7), axis=0) * 1.6 - 0.75, 0, 1)
        emb = band * flick * max(0.0, 1.0 - (t - 60) / 60.0)
        a = a + np.array((255, 120, 25), np.float32) * (emb * 0.7)[..., None]
    # the fireball: a ragged edge (noise), white core -> yellow -> orange -> red -> smoke
    R = 90 + 640 * (1 - math.exp(-t / 7.0))
    edge = rr / (R * (0.75 + 0.5 * nz))
    life = max(0.0, 1.0 - t / 46.0)
    heat = np.clip(1.15 - edge, 0, 1) * life
    heat = heat * (0.75 + 0.5 * nz)
    def ramp(h):
        # (heat 0..1 -> fire colour)
        c = np.zeros(h.shape + (3,), np.float32)
        c[..., 0] = np.clip(h * 3.0, 0, 1) * 255
        c[..., 1] = np.clip(h * 3.0 - 0.9, 0, 1) * 235
        c[..., 2] = np.clip(h * 3.0 - 2.0, 0, 1) * 220
        return c
    fire = ramp(heat)
    # (a dying fire turns red, never a dim yellow: its green and blue go first)
    fire[..., 1] *= life ** 1.3
    fire[..., 2] *= life ** 2.5
    alpha = np.clip(heat * 2.2, 0, 1)[..., None]
    a = a * (1 - alpha) + fire * alpha + fire * 0.35 * alpha      # (additive glow on top)
    # the smoke: dark, rolling, thinning out
    if t > 10:
        sm = np.clip(1.25 - rr / (R * 1.15 * (0.7 + 0.6 * np.roll(nz, int(t * 3), axis=1))), 0, 1)
        sm *= min(1.0, (t - 10) / 10.0) * max(0.0, 1.0 - (t - 30) / 40.0) * 0.85
        a = a * (1 - sm[..., None]) + np.array((28, 24, 22), np.float32) * sm[..., None]
    # the flash
    if t < 4:
        a = a + (255 - a) * (1.0 - t / 4.0) * 0.95
    out = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))
    # the debris: the panel's parts flying, spinning, falling; glowing hot at first
    g = 1.6
    for d in debris_parts(src_full):
        x = d["x"] + d["vx"] * t
        y = d["y"] + d["vy"] * t + 0.5 * g * t * t
        if x < -200 or x > W + 200 or y > H + 200:
            continue
        im = d["im"].rotate(d["rot"] * t, expand=True, resample=Image.BILINEAR)
        sz = max(4, int(im.width * d["scale"]))
        im = im.resize((sz, sz * im.height // max(1, im.width)))
        out.paste(im, (int(x - im.width / 2), int(y - im.height / 2)), im)
    # sparks: bright streaks flying out
    if t < 30:
        d2 = ImageDraw.Draw(out)
        rng = np.random.default_rng(5)
        for i in range(90):
            ang = rng.uniform(0, 2 * math.pi)
            sp = rng.uniform(30, 95)
            r0 = sp * t
            r1 = r0 - sp * 0.9
            x0, y0 = cx + math.cos(ang) * r0, cy + math.sin(ang) * r0 + 0.8 * t * t
            x1, y1 = cx + math.cos(ang) * r1, cy + math.sin(ang) * r1 + 0.8 * (t - 1) ** 2
            fade = max(0.0, 1 - t / 30.0)
            d2.line((x0, y0, x1, y1), fill=(255, int(200 * fade + 40), int(80 * fade)), width=3 if i % 3 else 5)
    a = np.asarray(out).astype(np.float32)
    # the shake
    amt = max(0.0, 1.0 - t / 30.0) * 26
    if amt > 0.5:
        rng = np.random.default_rng(t + 77)
        a = np.roll(np.roll(a, int(rng.normal(0, amt)), axis=0), int(rng.normal(0, amt)), axis=1)
    if t < 6:
        a = glitch(a, t, 1.0 - t / 6.0)
    return a

# ------------------------------------------------------------------------------------------------ a frame
def frame(f):
    beat = f / FPB
    shot, b0, b1 = None, 0, 0
    for s0, s1, sh in SHOTS:
        if s0 <= beat < s1:
            shot, b0, b1 = sh, s0, s1
    if shot is None:
        shot, b0, b1 = SHOTS[-1][2], SHOTS[-1][0], SHOTS[-1][1]
    f0, f1 = int(round(b0 * FPB)), int(round(b1 * FPB))
    t_in, t_out = f - f0, f1 - 1 - f
    src = source(f)
    kind = shot["kind"]
    accent = shot.get("accent", CYAN)
    if kind == "title":
        a = title_card(src, f, t_in)
        return finish(a, f)
    if kind == "end":
        a = end_card(src, f, t_in)
        return finish(a, f)
    if kind == "strobe":
        # a close framing lit for a few frames on the kick, black between
        a = np.asarray(crop(src, shot["rect"], (W, H))).astype(np.float32)
        k = 1.0 if t_in < 5 else max(0.0, 1.0 - (t_in - 5) / 3.0)
        a *= k
        if t_in < 2:
            a = a + (255 - a) * (0.55 if t_in == 0 else 0.2)
        a = glitch(a, f, 0.8) if t_in < 2 else a
        return finish(shake(a, push[f] * 1.5, f), f)
    if kind == "crop":
        im = crop(src, shot["rect"], (W, H))
    elif kind == "split":
        im = split(src, shot["rects"], accent)
    else:
        im = full(src)
    a = np.asarray(im).astype(np.float32)
    if kind == "crop" and shot.get("spot") is not None:
        # the spotlight: the instrument's column lit, the rest of the panel in shade
        x, y, w, h = shot["rect"]
        x = min(max(x, 0), PW - w)
        cx = (shot["spot"] - x) / w * W
        hw = shot.get("spotw", 62) / w * W
        d = np.abs(np.arange(W, dtype=np.float32) - cx)
        m = np.clip((d - hw) / (hw * 0.6), 0, 1)
        m = m * m * (3 - 2 * m)
        a = a * (1 - 0.55 * m)[None, :, None]
    a = shake(a, push[f] * shot.get("shake", 1.0), f)
    g = shot.get("glitch", 2)
    if t_in < g:
        a = glitch(a, f, 1.0 - t_in / max(1, g))
    fl = shot.get("flash", 0.0)
    if fl > 0 and t_in < 4:
        a = a + (255 - a) * fl * (1 - t_in / 4.0) ** 2
    if shot.get("text") or shot.get("tag"):
        a = over(a, wipe(text_layer(shot.get("text"), shot.get("sub"), accent, shot.get("tag"), shot.get("top", False)), t_in, t_out))
    # the HUD: the bar counter and a thin progress line
    return finish(a, f)

_hud = {}
def hud(a, f):
    bar = int(f / FPB / 4) + 1
    key = bar
    if key not in _hud:
        lay = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        d = ImageDraw.Draw(lay)
        fm = font(FONT_MONO, 22)
        d.text((W - 300, 58), "BAR %02d / 32   140 BPM" % bar, font=fm, fill=(230, 240, 245, 170))
        d.text((W - 200, H - 70), "swtdr34mz", font=fm, fill=(230, 240, 245, 150))
        _hud.clear()
        _hud[key] = np.asarray(lay).astype(np.float32)
    a = over(a, _hud[key])
    p = int(W * f / NF)
    a[H - 6:H - 2, :p] = a[H - 6:H - 2, :p] * 0.3 + np.array(CYAN, np.float32) * 0.7
    return a

# ------------------------------------------------------------------------------------------------ the boom's sound
def add_boom(src_wav, dst_wav):
    """the explosion's sound mixed into the plugin's: the crack, the boom (a falling sine, driven), the rumble
    (dark noise rolling off over seconds), the crackle of debris"""
    import wave
    w = wave.open(src_wav)
    sr, nch, sw, n = w.getframerate(), w.getnchannels(), w.getsampwidth(), w.getnframes()
    raw = np.frombuffer(w.readframes(n), np.uint8).reshape(-1, 3)
    v = (raw[:, 0].astype(np.int32) | (raw[:, 1].astype(np.int32) << 8) | (raw[:, 2].astype(np.int32) << 16))
    v = np.where(v >= 1 << 23, v - (1 << 24), v).astype(np.float32) / 8388607.0
    x = v.reshape(-1, nch)
    t0 = int(BOOM_BEAT * 60.0 / BPM * sr)
    L = min(len(x) - t0, int(3.4 * sr))
    t = np.arange(L) / sr
    rng = np.random.default_rng(3)
    crack = rng.normal(0, 1, L) * np.exp(-t / 0.025) * 1.4
    f = 30 + 95 * np.exp(-t / 0.18)
    boom = np.sin(2 * np.pi * np.cumsum(f) / sr) * np.exp(-t / 0.9) * 2.4
    noise = rng.normal(0, 1, L)
    # (a one-pole low pass, a few times: a dark rumble)
    def lp(sig, fc):
        a_ = math.exp(-2 * math.pi * fc / sr)
        out = np.empty_like(sig)
        z = 0.0
        for i in range(len(sig)):
            z = sig[i] + a_ * (z - sig[i])
            out[i] = z
        return out
    rumble = lp(lp(noise, 180.0), 120.0) * 9.0 * np.exp(-t / 1.4) * (1 - np.exp(-t / 0.03))
    crackle = np.zeros(L)
    for _ in range(140):
        i = int(rng.exponential(0.5) * sr)
        if i < L - 200:
            crackle[i:i + 200] += rng.normal(0, 1, 200) * np.exp(-np.arange(200) / 30.0) * 0.5 * math.exp(-i / sr / 1.2)
    sig = np.tanh((crack + boom + rumble + crackle) * 1.3) * 0.9
    for c in range(nch):
        pan = 1.0 if c == 0 else 0.92
        x[t0:t0 + L, c] = np.tanh(x[t0:t0 + L, c] * 0.6 + sig * pan)
    out = wave.open(dst_wav, "wb")
    out.setnchannels(nch)
    out.setsampwidth(3)
    out.setframerate(sr)
    q = (np.clip(x.reshape(-1), -0.999, 0.999) * 8388607.0).astype(np.int32)
    b = np.stack([(q & 255), ((q >> 8) & 255), ((q >> 16) & 255)], axis=1).astype(np.uint8).tobytes()
    out.writeframes(b)
    out.close()
    return dst_wav

# ------------------------------------------------------------------------------------------------ render
def render_section(i, f0, f1, path):
    tmp = path + ".part.mp4"
    p = subprocess.Popen(["ffmpeg", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", "%dx%d" % (W, H),
                          "-r", str(FPS), "-i", "-", "-c:v", "libx264", "-crf", "17", "-preset", "veryfast",
                          "-pix_fmt", "yuv420p", "-r", str(FPS), tmp], stdin=subprocess.PIPE)
    for f in range(f0, f1):
        a = frame(f)
        beat = f / FPB
        if beat < 120 and beat >= 8:
            a = hud(a, f)
        p.stdin.write(np.clip(a, 0, 255).astype(np.uint8).tobytes())
    p.stdin.close()
    if p.wait() == 0:
        os.replace(tmp, path)
    else:
        raise SystemExit("ffmpeg failed in section %d" % i)

if __name__ == "__main__" and STILLS:
    for f in STILL_FRAMES:
        a = frame(f)
        if 8 <= f / FPB < 120:
            a = hud(a, f)
        Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).save(os.path.join(FILM, "still_%05d.jpg" % f), quality=90)
        print("still", f)
    sys.exit(0)

if __name__ == "__main__":
    work = os.path.join(FILM, "sections")
    os.makedirs(work, exist_ok=True)
    bounds = [int(round(b * 8 * FPB)) for b in range(17)]
    bounds[-1] = NF
    files = []
    for i in range(16):
        path = os.path.join(work, "s%02d.mp4" % i)
        files.append(path)
        if (not ONLY and not os.path.exists(path)) or i in ONLY:
            render_section(i, bounds[i], bounds[i + 1], path)
            print("section", i, "done", flush=True)
    with open(os.path.join(work, "list.txt"), "w") as f:
        for p in files:
            f.write("file '%s'\n" % os.path.abspath(p))
    video = os.path.join(work, "video.mp4")
    subprocess.check_call(["ffmpeg", "-y", "-loglevel", "error", "-f", "concat", "-safe", "0", "-i", os.path.join(work, "list.txt"), "-c", "copy", video])
    # the sound: as the plugin played it, the explosion on top, brought to YouTube's loudness
    wav = add_boom(os.path.join(FILM, "audio.wav"), os.path.join(work, "audio_boom.wav"))
    subprocess.check_call(["ffmpeg", "-y", "-loglevel", "error", "-i", video, "-i", wav, "-map", "0:v", "-map", "1:a",
                           "-c:v", "copy", "-af", "loudnorm=I=-14:TP=-1.0:LRA=9", "-ar", "48000", "-c:a", "aac", "-b:a", "320k", "-shortest", OUT])
    print("done:", OUT)
