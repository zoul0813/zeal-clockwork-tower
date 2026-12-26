#!/usr/bin/env python3
"""Draws every image in assets/. The GIFs are the game's source art; this script only exists so the
prototype can be redrawn quickly. Needs numpy and Pillow.

tileset.gif  208 tiles, shared palette      font.gif  48 glyphs, loaded after the tileset
title.gif    320x240 screen                 dawn.gif  swatch: title palette for the ending
gears.gif    swatch: 4 x 64 colour-cycle phases for the background gears
"""
import math, os, random
from collections import Counter
import numpy as np
from PIL import Image

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'assets')
os.makedirs(OUT, exist_ok=True)

# ---------------------------------------------------------------- palette
def h(s): return tuple(int(s[i:i+2], 16) for i in (0, 2, 4))
RAMPS = {   # dark -> light
    'text':  ['2a1a2e', 'd89a3a', 'fff3cf'],
    'stone': ['191626', '2a2540', '3f3858', '5a5074', '7a7092', 'a197b2', 'cfc7d4'],
    'wall':  ['14121f', '1b1829', '242036', '2e2944', '3a3454', '484164'],
    'brass': ['2b1710', '55300f', '8a5314', 'b97a1e', 'dda531', 'f6d05c', 'fff2ae'],
    'copper':['2c0f14', '5c1f1f', '92362a', 'c25a38', 'e58a55', 'ffc08a'],
    'steel': ['12161f', '273040', '45536a', '6f8199', 'a3b4c4', 'dbe6ec'],
    'teal':  ['06202b', '0b4a55', '12808a', '2cc0b8', '86f0d6', 'e6fff2'],
    'wood':  ['1f120f', '3d2318', '633a22', '8c5730', 'b57d48', 'd8a86c'],
    'sky':   ['0b1030', '131c4a', '1f2f6b', '34508f', '5b83b8', 'a8cfe0'],
    'red':   ['4a0d1c', '9c1f2e', 'e2483d', 'ff9a6b'],
    'steam': ['6d7690', '9aa6bb', 'c9d5e0', 'f7fbff'],
}
PAL = [(0, 0, 0)]
IDX = {}
for name, cols in RAMPS.items():
    IDX[name] = [len(PAL) + i for i in range(len(cols))]
    PAL += [h(c) for c in cols]
K = IDX['stone'][0]
CYCLE = 192
PAL += [(0, 0, 0)] * (256 - len(PAL))

def c(ramp, t):
    r = IDX[ramp]
    return r[max(0, min(len(r) - 1, int(round(t))))]

# ---------------------------------------------------------------- supersampled shapes
SS = 8
class Canvas:
    """ramp id + shade at 8x, reduced to one ramp entry per pixel"""
    def __init__(self, w, hh):
        self.w, self.h = w, hh
        self.r = np.full((hh * SS, w * SS), -1, int)
        self.s = np.zeros((hh * SS, w * SS))
        yy, xx = np.mgrid[0:hh * SS, 0:w * SS]
        self.x, self.y = (xx + .5) / SS, (yy + .5) / SS
    def put(self, mask, ramp, shade):
        self.r[mask] = list(RAMPS).index(ramp)
        self.s[mask] = shade[mask] if isinstance(shade, np.ndarray) else shade
    def disc(self, cx, cy, r, ramp, lo=1, hi=5):
        dx, dy = (self.x - cx) / r, (self.y - cy) / r
        d = dx * dx + dy * dy
        nz = np.sqrt(np.clip(1 - d, 0, 1))
        self.put(d <= 1, ramp, lo + (hi - lo) * np.clip(.55 * nz - .45 * dx - .6 * dy, 0, 1))
    def flat(self, cx, cy, r, ramp, shade): self.put((self.x - cx) ** 2 + (self.y - cy) ** 2 <= r * r, ramp, shade)
    def ring(self, cx, cy, r0, r1, ramp, lo, hi):
        dx, dy = self.x - cx, self.y - cy
        d = np.hypot(dx, dy)
        lit = (-.6 * dx - .8 * dy) / np.maximum(d, .01)
        side = np.clip((d - r0) / max(r1 - r0, .1), 0, 1) * 2 - 1
        self.put((d >= r0) & (d <= r1), ramp, lo + (hi - lo) * np.clip(.5 + .5 * lit * side, 0, 1))
    def rect(self, x0, y0, x1, y1, ramp, shade): self.put((self.x >= x0) & (self.x < x1) & (self.y >= y0) & (self.y < y1), ramp, shade)
    def line(self, x0, y0, x1, y1, w, ramp, shade):
        L = max(math.hypot(x1 - x0, y1 - y0), .01); ux, uy = (x1 - x0) / L, (y1 - y0) / L
        a = (self.x - x0) * ux + (self.y - y0) * uy; b = -(self.x - x0) * uy + (self.y - y0) * ux
        self.put((a >= 0) & (a <= L) & (abs(b) <= w / 2), ramp, shade)
    def gear(self, cx, cy, r, teeth, ang, ramp, lo, hi, depth=.18, hub=.28, spokes=5, rim=.66):
        dx, dy = self.x - cx, self.y - cy
        d, a = np.hypot(dx, dy), np.arctan2(dy, dx) - ang
        ph = (a * teeth / (2 * math.pi)) % 1
        t = np.clip((.30 - abs(ph - .5)) / .09, 0, 1)
        edge = r * (1 - depth) + r * depth * t
        body = d <= edge
        sp = (a * spokes / (2 * math.pi)) % 1
        half = .10 * r / np.maximum(d, .1) * spokes / (2 * math.pi) * 1.1
        solid = (d >= r * rim * .98) | (d <= r * hub) | (abs(sp - .5) < half)
        lit = (-.6 * dx - .8 * dy) / np.maximum(d, .01)
        sh = lo + (hi - lo) * np.clip(.5 + .28 * lit, 0, 1)
        sh = np.where(d > edge - r * .06, sh + (hi - lo) * .35 * lit, sh)
        sh = np.where((d > r * rim) & (d < r * rim * 1.10), sh - (hi - lo) * .35 * lit, sh)
        self.put(body & solid, ramp, np.clip(sh, lo, hi))
        self.put(d <= r * .10, ramp, np.full_like(d, lo))
    def out(self, outline=None, thresh=.5):
        o = np.zeros((self.h, self.w), np.uint8)
        names = list(RAMPS)
        for y in range(self.h):
            for x in range(self.w):
                r = self.r[y*SS:(y+1)*SS, x*SS:(x+1)*SS].ravel(); s = self.s[y*SS:(y+1)*SS, x*SS:(x+1)*SS].ravel()
                on = r >= 0
                if on.mean() < thresh: continue
                m = np.bincount(r[on]).argmax()
                o[y, x] = c(names[m], s[r == m].mean())
        if outline is not None:
            src = o.copy()
            for y in range(self.h):
                for x in range(self.w):
                    if src[y, x]: continue
                    for ax, ay in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                        if 0 <= x+ax < self.w and 0 <= y+ay < self.h and src[y+ay, x+ax]: o[y, x] = outline
        return o

KEYCH = {'.': 0, 'k': K}
for ch, (r, i) in {'H': ('brass', 6), 'B': ('brass', 5), 'b': ('brass', 4), 'n': ('brass', 3), 'd': ('brass', 2), 'D': ('brass', 1),
                   'O': ('copper', 5), 'C': ('copper', 4), 'c': ('copper', 3), 'e': ('copper', 2), 'E': ('copper', 1),
                   'W': ('steel', 5), 'S': ('steel', 4), 's': ('steel', 3), 'z': ('steel', 2), 'Z': ('steel', 1),
                   'w': ('teal', 5), 'T': ('teal', 4), 't': ('teal', 3), 'q': ('teal', 2), 'Q': ('teal', 1),
                   'R': ('red', 2), 'r': ('red', 1), 'y': ('red', 3)}.items(): KEYCH[ch] = IDX[r][i]
def art(s): return np.array([[KEYCH[ch] for ch in l] for l in s.strip().split('\n')], np.uint8)
def blit(dst, src, x, y):
    for j in range(src.shape[0]):
        for i in range(src.shape[1]):
            if src[j, i] and 0 <= y+j < dst.shape[0] and 0 <= x+i < dst.shape[1]: dst[y+j, x+i] = src[j, i]
def split(img): return [img[y:y+16, x:x+16] for y in range(0, img.shape[0], 16) for x in range(0, img.shape[1], 16)]

# ---------------------------------------------------------------- masonry
rng = random.Random(1912)
def bricks(ramp, lo, seed, chip=.12):
    r = random.Random(seed); t = np.zeros((16, 16), np.uint8)
    for row in range(4):
        off = 0 if row % 2 else 8
        for col in range(-1, 2):
            base = lo + r.choice([1, 1, 2, 1])
            x0 = col * 16 + off
            for y in range(row * 4, row * 4 + 4):
                for x in range(x0, x0 + 16):
                    if not 0 <= x < 16: continue
                    ly, lx = y - row * 4, x - x0
                    v = base
                    if ly == 0: v = base + 1
                    if lx == 0: v = base + 1
                    if ly == 3 or lx == 15: v = lo - 1
                    elif ly == 2: v = base - .4
                    if r.random() < chip * .4 and ly in (1, 2): v -= 1
                    t[y, x] = c(ramp, v)
    return t
def solid(mask, seed=3):
    """mask bits: 1 up, 2 right, 4 down, 8 left are solid neighbours"""
    t = bricks('stone', 1.6, seed)
    if not mask & 8:
        t[:, 0] = c('stone', 0); t[:, 1] = c('stone', 4); t[:, 2] = c('stone', 3)
    if not mask & 2:
        t[:, 15] = c('stone', 0); t[:, 14] = c('stone', 1); t[:, 13] = c('stone', 2)
    if not mask & 4:
        t[15, :] = c('stone', 0); t[14, :] = c('stone', 1); t[13, :] = c('stone', 2)
    if not mask & 1:   # a walkable top: pale slab with a riveted brass lip
        t[0, :] = c('stone', 6); t[1, :] = c('stone', 5); t[2, :] = c('stone', 4)
        t[3, :] = c('brass', 5); t[4, :] = c('brass', 3); t[5, :] = c('brass', 1); t[6, :] = c('stone', 0)
        for x in (3, 11): t[3, x] = c('brass', 6); t[4, x] = c('brass', 1)
        t[0:3, 7] = c('stone', 3); t[1, 12] = c('stone', 6); t[2, 4] = c('stone', 3)
        if not mask & 8: t[0:6, 0] = c('stone', 0); t[0, 1] = c('stone', 5)
        if not mask & 2: t[0:6, 15] = c('stone', 0); t[0, 14] = c('stone', 5); t[3:5, 14] = c('brass', 2)
    return t

def plank(l, r):
    t = np.zeros((16, 16), np.uint8)
    for x in range(16):
        g = [5, 4, 3, 3, 1][:]
        for y in range(5): t[y, x] = c('wood', g[y] - (1 if (x * 7 + y * 5) % 11 == 0 and y in (1, 2) else 0))
        t[5, x] = c('wood', 0)
    t[1:5, 8] = c('wood', 1)
    for x in ((3, 12)): t[2, x] = c('steel', 4); t[3, x] = c('steel', 1)
    if l:
        t[0:6, 0] = c('wood', 0)
        for i in range(6): t[6 + i, 2:max(3, 8 - i)] = c('wood', 2); t[6 + i, max(3, 8 - i)] = c('wood', 0); t[6+i, 1] = c('wood', 0); t[6+i, 2] = c('wood', 3)
        t[12, 1:4] = c('wood', 0)
    if r:
        t[0:6, 15] = c('wood', 0)
        for i in range(6): t[6 + i, min(13, 8 + i):14] = c('wood', 2); t[6 + i, min(13, 7 + i)] = c('wood', 0); t[6+i, 14] = c('wood', 0)
        t[12, 12:15] = c('wood', 0)
    return t
def girder(l, r):
    t = np.zeros((16, 16), np.uint8)
    t[0, :] = c('brass', 6); t[1, :] = c('brass', 4); t[2, :] = c('brass', 2); t[3, :] = c('brass', 0)
    for x in range(16):
        y = 4 + (x if x < 8 else 15 - x) * 5 // 7
        t[y, x] = c('brass', 3); t[y+1, x] = c('brass', 1)
    t[10, :] = c('brass', 4); t[11, :] = c('brass', 2); t[12, :] = c('brass', 0)
    for x in (0, 8): t[1, x] = c('brass', 1); t[2, x] = c('brass', 5)
    if l: t[0:13, 0] = c('brass', 1); t[1:12, 1] = c('brass', 5); t[1:12, 2] = c('brass', 2)
    if r: t[0:13, 15] = c('brass', 0); t[1:12, 14] = c('brass', 2); t[1:12, 13] = c('brass', 4)
    return t
def ladder(top):
    t = np.zeros((16, 16), np.uint8)
    for x, v in ((1, 0), (2, 5), (3, 3), (4, 0), (11, 0), (12, 5), (13, 3), (14, 0)): t[:, x] = c('brass', v)
    for y0 in (2, 7, 12) if not top else (7, 12):
        t[y0, 5:11] = c('steel', 5); t[y0+1, 5:11] = c('steel', 3); t[y0+2, 5:11] = c('steel', 1)
    if top:
        t[0, :] = c('brass', 6); t[1, :] = c('brass', 4); t[2, :] = c('brass', 2); t[3, :] = c('brass', 0)
    return t
def spikes():
    t = np.zeros((16, 16), np.uint8)
    for k in range(3):
        cx = 2.5 + k * 5
        for y in range(3, 14):
            w = (y - 2) * .22
            for x in range(16):
                d = x + .5 - cx - .5
                if abs(d) <= w: t[y, x] = c('steel', 5 if d < -w * .3 else 3 if d < w * .4 else 2)
            for x in range(16):
                if t[y, x] == 0 and ((x and t[y, x-1]) or (x < 15 and t[y, x+1])) and t[y,x]==0: pass
    t[13, :] = c('steel', 4); t[14, :] = c('steel', 2); t[15, :] = c('steel', 0)
    return t
def vent():
    t = solid(0b1110, 5)
    t[0:9, 2:14] = c('steel', 1)
    t[0, 1:15] = c('copper', 5); t[1, 1:15] = c('copper', 4); t[2, 1:15] = c('copper', 2); t[3, 1:15] = c('copper', 0)
    t[1:3, 1] = c('copper', 3); t[1:3, 14] = c('copper', 1)
    for y in (5, 7): t[y, 4:12] = c('steel', 4); t[y+1, 4:12] = c('steel', 0)
    t[0, 5:11] = c('steel', 0)
    return t
def crate():
    t = np.zeros((16, 16), np.uint8)
    for y in range(16):
        for x in range(16): t[y, x] = c('wood', 3 - (y % 5 == 4) * 2 + ((x * 3 + y) % 13 == 0))
    for i in range(16):
        for k in (-1, 0, 1):
            if 0 <= i + k < 16: t[i, i + k] = c('wood', 4 if k < 1 else 1)
    for a, v in ((0, 1), (1, 5), (2, 4), (13, 3), (14, 2), (15, 0)):
        t[a, :] = c('wood', v)
    for a, v in ((0, 1), (1, 5), (2, 4), (13, 3), (14, 2), (15, 0)):
        t[max(0, 0 if a < 2 else 1):16, a] = c('wood', v)
    for y in (2, 13):
        for x in (2, 13): t[y, x] = c('brass', 6); t[min(15, y+1), x] = c('brass', 1)
    t[15, :] = c('wood', 0); t[0, :] = c('wood', 5)
    return t
def pipe(kind):
    cv = Canvas(16, 16); g = lambda u: 1 + 4 * np.clip(1 - abs((u - 6) / 5), 0, 1)
    if kind == 'h': cv.rect(0, 3, 16, 13, 'copper', g(cv.y)); cv.rect(6, 2, 10, 14, 'copper', g(cv.y) + .8)
    if kind == 'v': cv.rect(3, 0, 13, 16, 'copper', g(cv.x)); cv.rect(2, 6, 14, 10, 'copper', g(cv.x) + .8)
    if kind in ('dr', 'dl'):
        X = cv.x if kind == 'dr' else 16 - cv.x
        d = np.hypot(X - 16, cv.y - 16)
        cv.put((d >= 3) & (d <= 13), 'copper', g(16 - d if kind == 'dr' else 16 - d))
    t = cv.out(); return edge_dark(t, 'copper')
def edge_dark(t, ramp):
    s = t.copy()
    for y in range(16):
        for x in range(16):
            if s[y, x] and any(0 <= x+a < 16 and 0 <= y+b < 16 and not s[y+b, x+a] for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))): t[y, x] = c(ramp, 0)
    return t
def chain():
    t = np.zeros((16, 16), np.uint8)
    for y0 in (0, 8):
        for y, r in enumerate(('.kSk.', 'kS.sk', 'kS.zk', 'ks.zk', '.ksk.', '..W..', '..s..', '..z..')):
            for x, ch in enumerate(r):
                if ch != '.': t[y0 + y, 5 + x] = KEYCH[ch]
    return t
LANTERN = art('''
.......kk.......
.......sk.......
......kSsk......
.....kbbbnk.....
....kBbbbnDk....
....kkkkkkkk....
....kywHHwyk....
....kyHwwHyk....
....kRywwyRk....
....kRyHwyRk....
....kryHHyrk....
....kkkkkkkk....
.....kbnnDk.....
......kddk......
.......kk.......
................''')

def door(opened):
    w, hh = 32, 48; cv = Canvas(w, hh)
    arch = lambda m: ((cv.y >= 16) & (abs(cv.x - 16) <= 16 - m)) | (np.hypot(cv.x - 16, cv.y - 16) <= 16 - m)
    cv.put(arch(0), 'stone', 0); cv.put(arch(.8), 'stone', np.clip(5.6 - (cv.x + cv.y) * .07, 2, 6)); cv.put(arch(3.6), 'brass', np.clip(6 - (cv.x + cv.y * .6) * .1, 1, 6)); cv.put(arch(5), 'stone', 0)
    if opened:
        g = 5 - np.hypot(cv.x - 16, (cv.y - 26) * .7) * .22
        cv.put(arch(5.8), 'teal', np.clip(g, 1, 5))
        for s in range(4): cv.rect(8 + s, 43 - s * 5 + 0, 24 - s, 44.4 - s * 5, 'teal', 5 - s)
    else:
        cv.put(arch(5.8), 'wood', 2.6 + .9 * np.sin(cv.x * 1.57)); 
        for y in (13, 37): cv.put(arch(5.8) & (cv.y > y) & (cv.y < y + 3), 'steel', np.clip(4 - (cv.y - y) * 1.1, 1, 4))
        cv.rect(15.4, 1, 16.4, 48, 'wood', 0)
        cv.gear(16, 26, 8.6, 8, .2, 'brass', 1, 6, hub=.34, spokes=4, rim=.62); cv.flat(16, 26, 2.2, 'red', 2)
    t = cv.out(); t[47] = np.where(t[47] > 0, c('stone', 0), 0); return t
def banner():
    cv = Canvas(16, 32); cv.rect(0, 0, 16, 2, 'brass', 5 - cv.y)
    m = (cv.x > 2) & (cv.x < 14) & (cv.y >= 2) & (cv.y < 30 - 4 * (1 - abs(cv.x - 8) / 6) )
    cv.put(m, 'red', np.clip(1.4 + np.sin(cv.x * .9) * .7, 0, 2)); cv.put(m & ((cv.x < 3.6) | (cv.x > 12.4)), 'brass', 4)
    cv.gear(8, 13, 4.6, 6, 0, 'brass', 3, 6, hub=.3, spokes=3, rim=.6)
    return cv.out()

# ---------------------------------------------------------------- background (wall ramp, deliberately quiet)
def bg_wall(seed): return bricks('wall', 1.2, seed, .2)
def bg_pillar(k):
    t = bg_wall(9)
    for x in range(2, 14): t[:, x] = c('wall', [0, 5, 4, 4, 3, 3, 3, 2, 2, 2, 1, 0][x - 2])
    if k: 
        t[0:16, 0:16] = np.where(np.add.outer(np.arange(16), np.zeros(16)) < 7, t, t)
        for y, v in ((3, 5), (4, 4), (5, 3), (6, 2), (7, 0), (9, 4), (10, 2), (11, 0)): t[y, 1:15] = c('wall', v)
    return t
def bg_beam():
    t = bg_wall(12)
    for y, v in ((4, 0), (5, 5), (6, 4), (7, 3), (8, 3), (9, 2), (10, 1), (11, 0)): t[y] = c('wall', v)
    for x in (4, 12): t[7, x] = c('wall', 5); t[8, x] = c('wall', 0)
    return t
def window():
    w, hh = 32, 48; cv = Canvas(w, hh)
    base = np.vstack([np.hstack([bg_wall(4), bg_wall(6)]) for _ in range(3)])
    arch = lambda m: ((cv.y >= 16) & (cv.y < 47 - m) & (abs(cv.x - 16) <= 14 - m)) | ((np.hypot(cv.x - 16, cv.y - 16) <= 14 - m))
    cv.put(arch(0), 'wall', np.clip(5.5 - (cv.x + cv.y) * .05, 2, 5)); cv.put(arch(2), 'wall', 0)
    cv.put(arch(3), 'sky', np.clip(.6 + cv.y * .075, 0, 3.6))
    cv.put(arch(3) & (np.hypot(cv.x - 21, cv.y - 15) < 4.3), 'sky', 5); cv.put(arch(3) & (np.hypot(cv.x - 19.3, cv.y - 13.8) < 3.6), 'sky', 1.4)
    for x, y in ((9, 12), (13, 22), (22, 27), (10, 31), (19, 9)): cv.rect(x, y, x + 1, y + 1, 'sky', 5)
    for x, top in ((6, 40), (10, 37), (14, 41), (18, 36), (23, 39)): cv.put(arch(3) & (cv.x >= x) & (cv.x < x + 5) & (cv.y > top), 'sky', 0)
    cv.put(arch(3) & (abs(cv.x - 16) < .6), 'wall', 0); cv.put(arch(3) & ((abs(cv.y - 18.5) < .6) | (abs(cv.y - 32.5) < .6)), 'wall', 0)
    cv.rect(0, 45, 32, 47, 'wall', 5); cv.rect(0, 47, 32, 48, 'wall', 0)
    o = cv.out(); return np.where(o > 0, o, base)
def rose():
    """the clock face seen from inside: moonlight through milk glass"""
    n = 80; cv = Canvas(n, n); base = np.vstack([np.hstack([bg_wall(4 + (i * j) % 3) for i in range(5)]) for j in range(5)])
    m = 40; cv.flat(m, m, 39.5, 'wall', 0); cv.ring(m, m, 34, 39, 'brass', 0, 3.4); cv.flat(m, m, 34, 'wall', 0)
    d = np.hypot(cv.x - m, cv.y - m); cv.put(d <= 33, 'sky', np.clip(4.9 - d * .055 - (cv.y - m) * .012, 2, 5))
    for i in range(12):
        a = i * math.pi / 6; w = 2.6 if i % 3 == 0 else 1.4; r0 = 24 if i % 3 == 0 else 27
        cv.line(m + r0 * math.sin(a), m - r0 * math.cos(a), m + 31 * math.sin(a), m - 31 * math.cos(a), w, 'sky', 0)
    cv.ring(m, m, 20.5, 21.5, 'sky', 1, 2)
    for a, L, w in ((-.10, 27, 2.2), (-.62, 17, 3.2)): cv.line(m, m, m + L * math.sin(a), m - L * math.cos(a), w, 'sky', 0)
    cv.flat(m, m, 3.4, 'brass', 2)
    o = cv.out(); return np.where(o > 0, o, base)

GEAR_COLS = [h(x) for x in ('0c0a14', '3a2413', '6b4218', '9a6a26', 'c99a45')]
def cyc_gear(n, r, teeth, spokes, direction, seed):
    base = np.vstack([np.hstack([bg_wall(4 + (i + j * 2 + seed) % 3) for i in range(n)]) for j in range(n)])
    fr = []
    for p in range(4):
        cv = Canvas(n * 16, n * 16); m = n * 8
        cv.flat(m, m, n * 8 - .3, 'wall', 0)
        cv.gear(m, m, r, teeth, direction * p * 2 * math.pi / teeth / 4, 'stone', 1, 4, hub=.26, spokes=teeth if spokes == 0 else spokes, rim=.70)
        fr.append(cv.out())
    S0 = IDX['stone'][0]
    combos = np.stack([np.where(f == 0, 99, np.where(f >= S0 + 7, 0, np.where(f >= S0, f - S0, 0))) for f in fr], -1)
    return base, combos
def cycles():
    gs = [cyc_gear(5, 38, 10, 5, 1, 0), cyc_gear(3, 22.5, 8, 4, -1, 1)]
    cnt = Counter(tuple(p) for _, cb in gs for p in cb.reshape(-1, 4) if p[0] != 99)
    keep = [k for k, _ in cnt.most_common(64)]
    lut = {k: (keep.index(k) if k in keep else min(range(len(keep)), key=lambda i: sum((int(a) - int(b)) ** 2 for a, b in zip(k, keep[i])))) for k in cnt}
    tiles = []
    for base, cb in gs:
        o = base.copy()
        for y in range(o.shape[0]):
            for x in range(o.shape[1]):
                k = tuple(cb[y, x])
                if k[0] != 99: o[y, x] = CYCLE + lut[k]
        tiles.append(o)
    phases = [[GEAR_COLS[k[p]] for k in keep] + [(0, 0, 0)] * (64 - len(keep)) for p in range(4)]
    return tiles, phases, len(cnt)

# ---------------------------------------------------------------- the robot, 16x32, feet on the last row
HEAD = art('''
...kkkkkk...
.kkBHHBBbkk.
.kBHBBBbbdk.
kbBBkkkkkkdk
kbBkqtTTTtkk
kbBkqtTwTtqk
kdbkQqtttqkk
kddbkkkkkkdk
.kddbbbbndk.
..kkkkkkkk..''')
HEAD_BLINK = HEAD.copy(); HEAD_BLINK[4:7] = art('''
kbBkQQQQQQkk
kbBkQqtttqqk
kdbkQQQQQQkk''')
HEAD_OFF = HEAD.copy()
for a, b in (('T', 'z'), ('t', 'Z'), ('q', 'Z'), ('w', 's'), ('Q', 'k')): HEAD_OFF[HEAD_OFF == KEYCH[a]] = KEYCH[b]
TORSO = art('''
.kkkkkkkk.
kOCCcccEk.
kCcHBbcek.
kCcBkbcEk.
kccbbDceEk
kccccceEk.
kecceeEEk.
.kkkkkkkk.''')
KEYA = art('''
kkk.
kHbk
kkbk
kHbk
kkk.''')
KEYB = art('''
....
.kkk
kBbk
.kkk
....''')
def limb(img, x0, y0, x1, y1, ch):
    n = max(abs(x1 - x0), abs(y1 - y0), 1)
    pts = [(round(x0 + (x1 - x0) * i / n), round(y0 + (y1 - y0) * i / n)) for i in range(n + 1)]
    for x, y in pts:
        for a in (-1, 0, 1, 2):
            if 0 <= x + a < 16 and 0 <= y < 32 and not img[y, x + a]: img[y, x + a] = K
    for x, y in pts:
        if 0 <= y < 32:
            if 0 <= x < 16: img[y, x] = KEYCH[ch[0]]
            if 0 <= x + 1 < 16: img[y, x + 1] = KEYCH[ch[1]]
def boot(img, x, y, back, tilt=0):
    a, b, d = ('n', 'd', 'D') if back else ('B', 'b', 'd')
    for i in range(-1, 5):
        for j in range(-1, 3):
            if 0 <= x+i < 16 and 0 <= y+j < 32 and (i in (-1, 4) or j in (-1, 2)) and not (i in (-1, 4) and j == -1): img[y+j, x+i] = K
    for i in range(4):
        if 0 <= x+i < 16:
            if y < 32: img[y, x+i] = KEYCH[a if i < 3 else b]
            if y+1 < 32: img[y+1, x+i] = KEYCH[b if i < 3 else d]
def robot(front, back, arm, bob=0, key=0, head=None, lean=0):
    img = np.zeros((32, 16), np.uint8); ty = 14 + bob
    limb(img, 9, ty + 7, back[0] + 1, back[1], 'zZ'); boot(img, back[0], back[1], True)
    blit(img, KEYA if key == 0 else KEYB, 0, ty + 1)
    limb(img, 6, ty + 7, front[0] + 1, front[1], 'Ss'); 
    blit(img, TORSO, 4, ty)
    boot(img, front[0], front[1], False)
    blit(img, HEAD if head is None else head, 3 + lean, ty - 9)
    limb(img, 7, ty + 3, arm[0], arm[1], 'Ss')
    ax, ay = arm
    for i, ch in ((0, 'B'), (1, 'b')):
        if 0 <= ax + i < 16 and 0 <= ay + 1 < 32: img[ay + 1, ax + i] = KEYCH[ch]
    return img
G = 29
ROBOT = {
    'IDLE1': robot((4, G), (9, G), (7, 21)), 'IDLE2': robot((4, G), (9, G), (7, 22), bob=1, key=1, head=HEAD_BLINK),
    'RUN1': robot((10, G - 1), (2, G - 2), (4, 21), key=0, lean=1), 'RUN2': robot((7, G), (4, G - 4), (6, 22), bob=1, key=1, lean=1),
    'RUN3': robot((4, G), (8, G - 4), (9, 21), bob=0, key=0, lean=1), 'RUN4': robot((2, G - 2), (10, G - 1), (11, 20), key=1, lean=1),
    'RUN5': robot((4, G - 4), (7, G), (9, 21), bob=1, key=0, lean=1), 'RUN6': robot((8, G - 4), (4, G), (6, 22), key=1, lean=1),
    'JUMP': robot((8, G - 4), (3, G - 1), (11, 14), bob=-1, key=1, lean=1), 'FALL': robot((9, G - 2), (3, G - 3), (11, 13), bob=0, key=0),
    'OFF': robot((3, G), (9, G), (8, 23), bob=3, key=0, head=HEAD_OFF, lean=1),
}
def climb(flip):
    """from behind: the key faces the player"""
    img = np.zeros((32, 16), np.uint8)
    a, b = (19, 14) if flip else (14, 19)
    limb(img, 2, a - 4, 3, 20, 'Ss'); limb(img, 12, b - 4, 11, 20, 'sz')
    limb(img, 5, 22, 5, 26 if flip else 29, 'zZ'); limb(img, 9, 22, 9, 29 if flip else 26, 'zZ')
    boot(img, 3, 26 if flip else G, False); boot(img, 9, G if flip else 26, True)
    head = art('''
..kkkkkkkk..
.kBHBBBbbnk.
kBHBBBbbbndk
kBBBbbbbnndk
kBbbbbbnnndk
kbbbbnnnnddk
kbnbnnnndddk
kdddddddddDk
.kkkkkkkkkk.''')
    torso = art('''
kOCCccccek
kCccccccEk
kCckHHkceE
kCkHkkBkeE
kcckHBkceE
kccckbkceE
kcceeeeEEk
.kkkkkkkk.''')
    torso[torso == KEYCH['E']] = KEYCH['E']
    blit(img, torso, 3, 15); blit(img, head, 2, 6)
    return img
ROBOT['CLIMB1'] = climb(0); ROBOT['CLIMB2'] = climb(1)

BEETLE = '''
................
................
......kkkkk.....
....kkCOCcckk...
...kCOCckcceek..
..kCOCcckcceeEk.
..kCCcccBcceeEk.
.kkcccckHkceeEkk
kbBkcccckcceeEk.
kRykkkkkkkkkkkk.
kbbnndDDDDDDDk..
.kkkkkkkkkkkk...
'''
def beetle(k):
    img = np.zeros((16, 16), np.uint8); blit(img, art(BEETLE), 0, 1 + (k == 1))
    for i, x in enumerate((3, 7, 11)):
        s = [(-1, 0), (0, 0), (1, 1)][(i + k) % 3][0]
        for y in range(13 + (k == 1), 16):
            xx = x + (s if y > 13 else 0)
            img[y, xx] = c('steel', 4); img[y, xx + 1] = c('steel', 1)
    return img
def pickup_gear(p):
    cv = Canvas(16, 16); cv.gear(8, 8, 7, 8, p * math.pi / 4 / 4 + .1, 'brass', 2.4, 6.2, depth=.26, hub=.20, spokes=8, rim=.36)
    cv.flat(8, 8, 1.7, 'brass', 0); return cv.out(outline=c('brass', 0), thresh=.45)
def pickup_key(sx):
    cv = Canvas(16, 16); X = lambda x: 8 + (x - 8) * sx
    for cx in (4.6, 11.4):
        d = np.hypot((cv.x - X(cx)) / max(sx, .3), cv.y - 5); cv.put(d <= 3.6, 'teal', np.clip(4.8 - (cv.y - 2) * .4 - (cv.x - X(cx)) * .15, 2, 5))
        if sx > .5: cv.put(d <= 1.3, 'teal', 0)
    cv.rect(8 - 1.3, 5, 8 + 1.3, 15, 'teal', np.clip(5 - (cv.x - 6.7) * 1.1, 2, 5)); cv.rect(8 - .5, 11, 8 + 1 + 2.6 * sx, 12.4, 'teal', 3); cv.rect(8 - .5, 13.4, 8 + 1 + 2 * sx, 14.7, 'teal', 3)
    return cv.out(outline=c('teal', 0), thresh=.45)
def lift():
    t = np.zeros((16, 16), np.uint8)
    for y, v in enumerate((5, 4, 3, 2, 1, 0)): t[y] = c('steel', v)
    for x in range(16):
        if (x // 2) % 2 == 0: t[2, x] = c('brass', 5); t[3, x] = c('brass', 3)
    t[0:6, 0] = c('steel', 1); t[0:6, 15] = c('steel', 1); t[0, 1:15] = c('steel', 5)
    for y, r in enumerate(('kBbbbDk', '.kbHdk.', '..knk..', '...k...')):
        for x, ch in enumerate(r):
            if ch != '.': t[6 + y, 4 + x] = KEYCH[ch]
    return t
def steam(k):
    r = random.Random(40 + k); cv = Canvas(16, 32)
    for i in range(11):
        y = 30 - i * 2.7 + r.random(); rad = 1.8 + (30 - y) * .15 + r.random(); x = 8 + math.sin(i * 1.3 + k * 2.6) * (30 - y) * .10
        cv.disc(x, max(y, rad), rad, 'steam', .2, 3.2)
    return cv.out(thresh=.55)
def puff(k):
    cv = Canvas(16, 16)
    for x, y, r in (((8, 13, 2.2), (6, 10, 1.6)), ((7, 11, 2.8), (11, 8, 2), (8, 5, 1.4)))[k]: cv.disc(x, y, r, 'steam', .2, 3)
    return cv.out()
def spark(k):
    t = np.zeros((16, 16), np.uint8); L = (3, 6, 7)[k]; s = (0, 1, 4)[k]
    for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)):
        for i in range(s, L): t[8 + b * i - (b < 0), 8 + a * i - (a < 0)] = c('brass', 6 - (i - s) // 2)
    for a, b in ((1, 1), (-1, 1), (1, -1), (-1, -1)):
        for i in range(max(0, s - 1), max(1, L - 3)): t[8 + b * i - (b < 0), 8 + a * i - (a < 0)] = c('brass', 5 - (i - s) // 2)
    return t
def gauge(level, cap=0):
    """HUD spring tube, `level` of 4 coils lit"""
    t = np.zeros((16, 16), np.uint8)
    t[3, :] = c('brass', 1); t[4, :] = c('brass', 5); t[5, :] = c('stone', 0); t[6:10, :] = c('stone', 1); t[10, :] = c('stone', 0); t[11, :] = c('brass', 3); t[12, :] = c('brass', 0)
    for i in range(4):
        x = i * 4 + 1; on = i < level
        for j, y in enumerate((6, 7, 8, 9)):
            t[y, x] = c('teal', 4 if on else 0); t[y, x + 1] = c('teal', (5, 4, 3, 2)[j] if on else 0); t[y, x+2] = c('teal', 2) if on else c('stone', 1)
    return t
def icon():
    t = np.zeros((16, 16), np.uint8); blit(t, pickup_key(1.0), 0, 0); return t

# ---------------------------------------------------------------- font: 7x10 strokes with a drop shade
FONT = {'A':'0110100110011111100110011001','B':'1110100110011110100110011110','C':'0111100010001000100010000111','D':'1110100110011001100110011110','E':'1111100010001110100010001111','F':'1111100010001110100010001000','G':'0111100010001011100110010111','H':'1001100110011111100110011001','I':'1110010001000100010001001110','J':'0011000100010001000110010110','K':'1001101011001000110010101001','L':'1000100010001000100010001111','M':'1001111111111001100110011001','N':'1001110111011011101110011001','O':'0110100110011001100110010110','P':'1110100110011110100010001000','Q':'0110100110011001101110100101','R':'1110100110011110101010011001','S':'0111100010000110000100011110','T':'1111010001000100010001000100','U':'1001100110011001100110010110','V':'1001100110011001100101100110','W':'1001100110011001111111111001','X':'1001100101100110011010011001','Y':'1001100101100100010001000100','Z':'1111000100100100100010001111',
'0':'0110100110111101100110010110','1':'0100110001000100010001001110','2':'0110100100010010010010001111','3':'1110000100010110000100011110','4':'1001100110011111000100010001','5':'1111100010001110000100011110','6':'0110100010001110100110010110','7':'1111000100010010010001000100','8':'0110100110010110100110010110','9':'0110100110010111000100010110',
'/':'0001000100100010010001001000',':':'0000010001000000010001000000','!':'0100010001000100010000000100','.':'0000000000000000000001000100','-':'0000000000001111000000000000',"'":'0100010010000000000000000000','?':'0110100100010010010000000100',' ':'0'*28}
ORDER = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ/:!.-'? "
def glyph(ch):
    """4x7 cells drawn 2 px wide and 1.5 px tall: bold, 8 px wide, 11 px high"""
    t = np.zeros((16, 16), np.uint8); bits = FONT[ch]; rows = [0, 1, 3, 4, 6, 7, 9]; hgt = [1, 2, 1, 2, 1, 2, 1]
    on = np.zeros((16, 16), bool)
    for r in range(7):
        for q in range(4):
            if bits[r * 4 + q] == '1': on[2 + rows[r]:2 + rows[r] + hgt[r], 1 + q * 2:3 + q * 2] = True
    lo, mid, hi = IDX['text']
    for y in range(16):
        for x in range(16):
            if on[y, x]: t[y, x] = hi if y < 6 else mid if y > 9 else hi
    for y in range(16):
        for x in range(16):
            if not on[y, x] and any(0 <= y-b < 16 and 0 <= x-a < 16 and on[y-b, x-a] for a in (-1, 0, 1) for b in (-1, 0, 1)): t[y, x] = lo
    return t

# ---------------------------------------------------------------- pack
def save(name, img, pal):
    im = Image.fromarray(img.astype(np.uint8), 'P'); im.putpalette([v for col in pal for v in col]); im.save(os.path.join(OUT, name), optimize=False)
def sheet(tiles, cols=16):
    rows = -(-len(tiles) // cols); s = np.zeros((rows * 16, cols * 16), np.uint8)
    for i, t in enumerate(tiles): s[i//cols*16:i//cols*16+16, i%cols*16:i%cols*16+16] = t
    return s

def main():
    """The sheet keeps big pictures whole, so they can be stamped from the Tiled palette."""
    grid = np.zeros((13 * 16, 16 * 16), np.uint8); used = np.zeros((13, 16), bool); N = {}
    def at(name, cx, cy, img):
        w, hh = img.shape[1] // 16, img.shape[0] // 16
        assert not used[cy:cy+hh, cx:cx+w].any(), name
        used[cy:cy+hh, cx:cx+w] = True; grid[cy*16:(cy+hh)*16, cx*16:(cx+w)*16] = img; N[name] = cy * 16 + cx
    pos = [0, 9]
    def run(name, tiles):   # consecutive tiles; a tall sprite's halves must be neighbours
        if isinstance(tiles, np.ndarray): tiles = [tiles]
        if pos[0] + len(tiles) > 16: pos[0] = 0; pos[1] += 1
        frames = len(tiles) > 1 and name[4:] not in ROBOT and name not in ('SPR_STEAM', 'SPR_GAUGE')
        for i, t in enumerate(tiles):
            label = f'{name}{i + 1}' if frames else name if i == 0 else 'SPR_STEAM2' if (name, i) == ('SPR_STEAM', 2) else f'_{name}{i}'
            at(label, pos[0] + i, pos[1], t)
        pos[0] += len(tiles)
    row = np.hstack
    # row 0: stone with its top exposed or buried, indexed by neighbour mask. Mask 0 (no neighbours) sits at 16
    at('EMPTY', 0, 0, np.zeros((16, 16), np.uint8))
    for m in range(1, 16): at('STONE' if m == 1 else f'_STONE{m}', m, 0, solid(m, 3 + m % 2))
    at('STONE_BLOCK', 0, 1, solid(0)); at('STONE_ALT', 1, 1, row([solid(15, 21), solid(15, 33)]))
    at('PLANK_L', 3, 1, plank(1, 0)); at('PLANK_M', 4, 1, plank(0, 0)); at('PLANK_R', 5, 1, plank(0, 1))
    at('GIRDER_L', 6, 1, girder(1, 0)); at('GIRDER_M', 7, 1, girder(0, 0)); at('GIRDER_R', 8, 1, girder(0, 1))
    at('LADDER_TOP', 9, 1, ladder(1)); at('LADDER', 9, 2, ladder(0)); at('SPIKES', 10, 1, spikes()); at('VENT', 11, 1, vent())
    at('CRATE', 0, 2, crate()); at('PIPE_H', 1, 2, pipe('h')); at('PIPE_V', 2, 2, pipe('v')); at('PIPE_DR', 3, 2, pipe('dr')); at('PIPE_DL', 4, 2, pipe('dl'))
    at('CHAIN', 5, 2, chain()); at('LANTERN', 6, 2, LANTERN); at('BANNER', 7, 2, banner())
    at('DOOR_SHUT', 12, 1, door(0)); at('DOOR_OPEN', 14, 1, door(1))
    at('BG_WALL', 0, 3, row([bg_wall(s) for s in (4, 5, 6, 7)])); at('BG_PILLAR', 4, 3, bg_pillar(0)); at('BG_CAPITAL', 5, 3, bg_pillar(1)); at('BG_BEAM', 6, 3, bg_beam())
    (big, small), phases, ncomb = cycles()
    at('BG_GEAR', 0, 4, big); at('BG_ROSE', 5, 4, rose()); at('BG_COG', 10, 4, small); at('BG_WINDOW', 13, 4, window())
    for k in ('IDLE1', 'IDLE2', 'RUN1', 'RUN2', 'RUN3', 'RUN4', 'RUN5', 'RUN6', 'JUMP', 'FALL', 'CLIMB1', 'CLIMB2', 'OFF'): run('SPR_' + k, [ROBOT[k][:16], ROBOT[k][16:]])
    st = [steam(0), steam(1)]
    run('SPR_STEAM', [st[0][:16], st[0][16:], st[1][:16], st[1][16:]]); run('SPR_PUFF', [puff(0), puff(1)])
    run('SPR_GEAR', [pickup_gear(p) for p in range(4)]); run('SPR_KEY', [pickup_key(s) for s in (1, .62, .2)]); run('SPR_BEETLE', [beetle(k) for k in range(3)])
    run('SPR_LIFT', lift()); run('SPR_SPARK', [spark(k) for k in range(3)])
    run('SPR_GAUGE', [gauge(n) for n in range(5)]); 
    # markers: only seen in Tiled. The game swaps them for sprites when a floor loads
    def mark(img, ramp): 
        t = img[:16].copy(); e = c(ramp, 9); t[0, ::2] = e; t[15, 1::2] = e; t[::2, 0] = e; t[1::2, 15] = e; return t
    pos[:] = [10, 7]
    lh = mark(lift(), 'red'); lv = mark(lift(), 'sky')
    run('MARK_START', mark(ROBOT['IDLE1'][5:21], 'red')); run('MARK_GEAR', mark(pickup_gear(0), 'red')); run('MARK_KEY', mark(pickup_key(1), 'red'))
    run('MARK_BEETLE', mark(beetle(0), 'red')); run('MARK_LIFT_H', lh); run('MARK_LIFT_V', lv)
    print(int(used.sum()), 'of 208 tiles,', ncomb, 'gear colour combinations')
    for i, col in enumerate(phases[0]): PAL[CYCLE + i] = col
    save('tileset.gif', grid, PAL)
    save('font.gif', sheet([glyph(ch) for ch in ORDER] + [np.zeros((16, 16), np.uint8)] * (48 - len(ORDER))), PAL)
    save('gears.gif', np.zeros((16, 16), np.uint8), [col for p in phases for col in p])
    with open(os.path.join(OUT, '..', 'src', 'tiles.h'), 'w') as f:
        f.write('/* Where each picture starts in assets/tileset.gif, 16 tiles to a row.\n * Tall sprites use two neighbouring tiles. */\n#ifndef TILES_H\n#define TILES_H\n\n')
        for k, v in N.items():
            if k[0] != '_': f.write(f'#define {k if k[:3] == "SPR" else "TILE_" + k:<20} {v}U\n')
        f.write('\n#define FONT_FIRST           208U  /* 0-9 A-Z / : ! . - \' ? space */\n#define FONT_SPACE           251U\n#define GEAR_COLORS          192U  /* palette slots that turn the background gears */\n#define GEAR_SHADES          64\n\n#endif\n')
    title_screen()
    return N

# ---------------------------------------------------------------- title and ending: one picture, two palettes
NIGHT = {
    'text': RAMPS['text'],
    'sky': ['0a0d2a', '10143a', '181b4c', '25245e', '3a2f6e', '573a78', '7a477c', 'a05a78', 'c77a70', 'e8a56e'],
    'star': ['6f78b8', 'e8ecff'], 'moon': ['c9c3a8', 'f4eccb', 'fffbe6'],
    'hill': ['1a1740', '231d4c'], 'town': ['0c0b20', '15122e', '211b3f'], 'lamp': ['b8702a', 'ffd36a'],
    'stone': ['14101f', '231c35', '372d4e', '4f4268', '6d5d84', '9484a6'], 'roof': ['0d1a26', '16303c', '23505a', '3d7d7f'],
    'brass': ['2b1710', '6b3d12', 'a86a18', 'd8982c', 'f6c84e', 'fff2ae'],
    'face': ['3b3550', '5a5270', '7d7490'], 'handA': ['14101f'], 'handB': ['7d7490'], 'handC': ['14101f'], 'tick': ['1d182c'],
}
DAWN = dict(NIGHT,
    sky=['2f6fb0', '4a8cc4', '68a6d2', '8bbddb', 'aed0de', 'cfdfda', 'eee3c4', 'fbdca0', 'ffc97c', 'ffb56a'],
    star=['68a6d2', '8bbddb'], moon=['8bbddb', 'aed0de', 'cfdfda'], hill=['6f86a8', '5f7699'], town=['3a3550', '4c4562', '6b5f78'], lamp=['8a7a86', 'a99a9c'],
    stone=['30283c', '54465c', '7f6a78', 'a88f92', 'cfb6a8', 'f0dcc4'], roof=['1c4a50', '2c7a78', '49a89c', '8cd8c0'],
    face=['f2c860', 'ffe9a4', 'fffbe0'], handA=['fffbe0'], handB=['30283c'], tick=['5a3a20'])

def letters(cv, text, x, y, w, hh, s, gap):
    """slab capitals from strokes; an O becomes a gear"""
    m = np.zeros_like(cv.x, bool); gears = []
    def ln(x0, y0, x1, y1, t=s):
        L = math.hypot(x1-x0, y1-y0); ux, uy = (x1-x0)/L, (y1-y0)/L
        a = (cv.x-x0)*ux + (cv.y-y0)*uy; b = -(cv.x-x0)*uy + (cv.y-y0)*ux
        return (a >= 0) & (a <= L) & (abs(b) <= t/2)
    def serif(cx, cy, k=1.0): return (abs(cv.x-cx) <= s*k) & (abs(cv.y-cy) <= s*.24)
    for ch in text:
        l, r, t, b = x + s/2, x + w - s/2, y, y + hh; q = s*.24
        if ch == 'O': gears.append((x + w/2, y + hh/2, hh*.56)); x += w + gap; continue
        if ch == 'C':
            rx, ry = w/2, hh/2; d = np.hypot((cv.x-x-rx)/rx, (cv.y-y-ry)/ry); di = np.hypot((cv.x-x-rx)/(rx-s), (cv.y-y-ry)/(ry-s*.8))
            m |= (d <= 1) & (di >= 1) & ~((cv.x > x+rx*1.15) & (abs(cv.y-y-ry) < hh*.17)); m |= (abs(cv.x-r) <= s*.5) & (abs(cv.y-(y+hh*.27)) < hh*.08)
        if ch in 'LKRE': m |= ln(l+s*.2, t, l+s*.2, b) | serif(l+s*.2, t+q) | serif(l+s*.2, b-q)
        if ch == 'L': m |= ln(l, b-s*.4, x+w, b-s*.4, s*.8) | ln(r+s*.1, b-hh*.28, r+s*.1, b)
        if ch == 'K': m |= ln(l+s*.4, y+hh*.58, r, t+q) | ln(l+s*.9, y+hh*.42, r, b-q) | serif(r-s*.1, t+q, .8) | serif(r-s*.1, b-q, .8)
        if ch == 'W':
            m |= ln(x+s*.3, t, x+w*.27, b, s*.72) | ln(x+w*.27, b, x+w*.5, t+hh*.34, s*.5) | ln(x+w*.5, t+hh*.34, x+w*.73, b, s*.72) | ln(x+w*.73, b, x+w-s*.3, t, s*.5) | serif(x+s*.3, t+q, .62) | serif(x+w-s*.3, t+q, .62)
        if ch == 'R':
            d = np.hypot((cv.x-(x+w*.5))/(w*.46), (cv.y-(y+hh*.28))/(hh*.28)); di = np.hypot((cv.x-(x+w*.5))/(w*.46-s), (cv.y-(y+hh*.28))/(hh*.28-s*.75))
            m |= (cv.x >= x+w*.5) & (d <= 1) & (di >= 1); m |= ln(l, t+s*.38, x+w*.52, t+s*.38, s*.76) | ln(l, y+hh*.56-s*.38, x+w*.52, y+hh*.56-s*.38, s*.76) | ln(x+w*.48, y+hh*.5, r, b-q) | serif(r, b-q, .7)
        if ch == 'E': m |= ln(l, t+s*.4, x+w, t+s*.4, s*.8) | ln(l, b-s*.4, x+w, b-s*.4, s*.8) | ln(l, y+hh/2, x+w*.75, y+hh/2, s*.7) | ln(r+s*.1, t, r+s*.1, t+hh*.25) | ln(r+s*.1, b-hh*.25, r+s*.1, b)
        x += w + gap
    return m, gears
def tee(cv, x, y, w, hh, s):
    a = (cv.x >= x) & (cv.x <= x+w) & (cv.y >= y) & (cv.y <= y+s*.8); b = (abs(cv.x-x-w/2) <= s/2) & (cv.y >= y) & (cv.y <= y+hh)
    return a | b | ((abs(cv.x-x-w/2) <= s) & (abs(cv.y-(y+hh-s*.24)) <= s*.24)) | (((abs(cv.x-x-s*.3) <= s*.3) | (abs(cv.x-x-w+s*.3) <= s*.3)) & (cv.y >= y) & (cv.y <= y+hh*.27))

def title_screen():
    global RAMPS, IDX
    keep = RAMPS, IDX
    RAMPS = NIGHT; IDX = {}; n = 1
    for k, v in RAMPS.items(): IDX[k] = list(range(n, n + len(v))); n += len(v)
    W, H = 320, 240; img = np.zeros((H, W), np.uint8)
    bay = np.array([[0, 2], [3, 1]]) / 4
    for y in range(H):   # the gradient repeats every two pixels, so whole rows of sky share tiles
        v = y / 206 * 9.2
        for x in range(W): img[y, x] = c('sky', math.floor(v + (bay[y % 2, x % 2] if (v % 1) > .5 else 0) * .99))
    r = random.Random(7)
    for tx, ty in r.sample([(a, b) for a in range(20) for b in range(8)], 11):
        x, y = tx*16 + 7, ty*16 + 6; img[y, x] = c('star', 1)
        if (tx + ty) % 3 == 0:
            for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)): img[y+b, x+a] = c('star', 0)
    cv = Canvas(W, H)
    mx, my = 40, 128; d = np.hypot(cv.x-mx, cv.y-my); cv.put((d < 15), 'moon', np.clip(2.6 - np.hypot(cv.x-mx+5, cv.y-my+5)*.09, 0, 2))
    for a, b, rr in ((44, 124, 3), (35, 133, 2.4), (45, 135, 1.6)): cv.flat(a, b, rr, 'moon', 0)
    hill = 176 + 12*np.sin(cv.x*.021+1) + 6*np.sin(cv.x*.055); cv.put(cv.y > hill, 'hill', 1); cv.put(cv.y > 192, 'hill', 0)
    # the tower
    tx = 248
    def block(x0, x1, y0, y1, lo=1.2, hi=4.6): cv.rect(x0, y0, x1, y1, 'stone', hi - (hi-lo)*np.clip((cv.x-x0)/(x1-x0), 0, 1)**.8)
    block(tx-30, tx+30, 128, 240); block(tx-36, tx+36, 122, 130, 1.8, 5); block(tx-33, tx+33, 206, 214, 1.6, 5); block(tx-38, tx+38, 46, 124)
    block(tx-42, tx+42, 40, 48, 1.8, 5)
    for sx in (-38, 30): block(tx+sx, tx+sx+8, 48, 122, 1.8, 5)
    roof = (cv.y < 41) & (cv.y > 0) & (abs(cv.x-tx) < 44 * ((cv.y + 6)/47)**1.5); cv.put(roof, 'roof', np.clip(2.6 - (cv.x-tx)*.06 + .7*(np.sin(cv.y*1.55) > .4), 0, 3))
    for sx in (-41, 41): cv.put((cv.y > 22) & (cv.y < 42) & (abs(cv.x-tx-sx) < (cv.y-20)*.28), 'roof', 2 if sx < 0 else 1)
    cv.line(tx, 0, tx, 6, 1.6, 'brass', 4)
    fx, fy = tx, 85
    cv.ring(fx, fy, 29, 35, 'brass', 0, 5); cv.flat(fx, fy, 29, 'stone', 0); d = np.hypot(cv.x-fx, cv.y-fy); cv.put(d < 28, 'face', np.clip(2.4 - d*.05 - (cv.x-fx+cv.y-fy)*.012, 0, 2))
    for i in range(12):
        a = i*math.pi/6; w, r0 = (3.2, 20) if i % 3 == 0 else (1.8, 23); cv.line(fx+r0*math.sin(a), fy-r0*math.cos(a), fx+26*math.sin(a), fy-26*math.cos(a), w, 'tick', 0)
    def hand(L, w, a):
        ux, uy = math.sin(a), -math.cos(a); t = (cv.x-fx)*ux + (cv.y-fy)*uy; b = abs(-(cv.x-fx)*uy + (cv.y-fy)*ux)
        return (t > -5) & (t < L) & (b < w*np.clip((L-t)/7, 0, 1) + .3)
    A = hand(23, 2.2, 3.55) | hand(15, 2.8, 4.0); B = hand(24, 2.4, 0) | hand(15, 3.4, 0)
    cv.put(A & ~B, 'handA', 0); cv.put(B & ~A, 'handB', 0); cv.put(A & B, 'handC', 0); cv.disc(fx, fy, 3.2, 'brass', 1, 5)
    for wx, wy in ((0, 143), (0, 175)):
        arch = ((abs(cv.x-tx-wx) < 7) & (cv.y >= wy) & (cv.y < wy+15)) | (np.hypot(cv.x-tx-wx, cv.y-wy) < 7); cv.put(arch, 'stone', 0)
        arch = ((abs(cv.x-tx-wx) < 5) & (cv.y >= wy) & (cv.y < wy+13)) | (np.hypot(cv.x-tx-wx, cv.y-wy) < 5); cv.put(arch, 'lamp', np.clip((cv.y-wy+4)*.12, 0, 1)); cv.put(arch & ((abs(cv.x-tx-wx) < .6) | (abs(cv.y-wy-4) < .6)), 'stone', 0)
    # town roofs in front
    r = random.Random(23); street = [(r.choice((22, 26, 30, 34)), r.randint(208, 219), r.choice((0, 1, 1)), r.random(), r.random(), r.random()) for _ in range(6)]
    street[-1] = (160 - sum(w for w, *_ in street[:-1]),) + street[-1][1:]   # the street repeats every ten tiles
    x = -160
    for w, top, sh, r0, r1, r2 in street * 4:
        cv.rect(x, top, x+w, 240, 'town', sh); cv.put((cv.y > top-w*.36) & (cv.y <= top) & (abs(cv.x-x-w/2) < (cv.y-top+w*.36)*1.55), 'town', sh+1)
        if r0 < .5: cv.rect(x+w*.7, top-w*.36-1, x+w*.7+4, top, 'town', sh)
        for k in range(2):
            if (r1, r2)[k] < .75: cv.rect(x+5+k*(w-14), top+5, x+9+k*(w-14), top+11, 'lamp', 1)
        x += w
    o = cv.out(); img = np.where(o > 0, o, img)
    # masonry courses on the tower
    st = IDX['stone']
    for y in range(48, 206):
        for x in range(tx-38, tx+38):
            if img[y, x] in st[2:5] and np.hypot(x-fx, y-fy) > 36:
                off = 0 if (y//6) % 2 else 7
                if y % 6 == 0 or (x+off) % 14 == 0: img[y, x] -= 1
    # logo
    lg = Canvas(W, H)
    def lay(m, y, hh): lg.put(m, 'brass', np.clip(5.3 - (lg.y-y)/hh*3.6 + ((lg.y-y)/hh > .52)*1.1, 1, 5))
    m, g = letters(lg, 'CLOCKWORK', 12, 22, 17.5, 30, 6, 2.6); lay(m, 22, 30)
    gs = [(a, 22, b) for a, b in [(q[0], q) for q in g]]
    for q in g: lg.gear(q[0], q[1], 10.6, 8, .2, 'brass', 1.6, 5, depth=.22, hub=.24, spokes=4, rim=.52)
    lay(tee(lg, 12, 60, 31, 46, 9.5), 60, 46)
    m, g = letters(lg, 'OWER', 46, 60, 33, 46, 9.5, 4); lay(m, 60, 46)
    for q in g: lg.gear(q[0], q[1], 19.5, 10, .1, 'brass', 1.6, 5, depth=.2, hub=.24, spokes=5, rim=.58)
    L = lg.out(outline=IDX['brass'][0]); L2 = L.copy()
    for y in range(H):
        for x in range(W):
            if L[y, x]: 
                for a, b in ((1, 1), (0, 2), (1, 2), (0, 1), (-1, 1)):
                    if y+b < H and x+a < W and not L[y+b, x+a]: L2[y+b, x+a] = IDX['brass'][0]
    img = np.where(L2 > 0, L2, img)
    pal = lambda d: ([(0, 0, 0)] + [h(z) for v in d.values() for z in v] + [(0, 0, 0)] * 256)[:256]
    tiles = {img[y:y+16, x:x+16].tobytes() for y in range(0, H, 16) for x in range(0, W, 16)}
    print(len(tiles), 'unique title tiles')
    save('title.gif', img, pal(NIGHT)); save('dawn.gif', np.zeros((16, 16), np.uint8), pal(DAWN))
    RAMPS, IDX = keep
    return img, pal(DAWN)
if __name__ == '__main__': main()
