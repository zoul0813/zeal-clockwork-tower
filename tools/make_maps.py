#!/usr/bin/env python3
"""Prototype level builder: lays out the floors in code and writes Tiled maps (assets/*.tmx).
From the prototype on, the TMX files are the source; edit them in Tiled."""
import os, re
HERE = os.path.dirname(os.path.abspath(__file__)); OUT = os.path.join(HERE, '..', 'assets')
T = {m[1].replace('TILE_', ''): int(m[2]) for m in re.finditer(r'#define (\S+)\s+(\d+)', open(os.path.join(HERE, '..', 'src', 'tiles.h')).read())}
W = H = 40
MARK = {'S': 'MARK_START', 'g': 'MARK_GEAR', 'k': 'MARK_KEY', 'b': 'MARK_BEETLE', 'h': 'MARK_LIFT_H', 'v': 'MARK_LIFT_V',
        '^': 'SPIKES', 'V': 'VENT', 'C': 'CRATE', 'L': 'LANTERN', 'c': 'CHAIN', '-': 'PIPE_H', '|': 'PIPE_V'}
class Floor:
    def __init__(s):
        s.g = [['.'] * W for _ in range(H)]; s.stamps = []
        s.fill(0, 0, W, 1); s.fill(0, 0, 1, H); s.fill(W-1, 0, 1, H); s.fill(0, 37, W, 3)
    def fill(s, x, y, w, h, ch='#'):
        for j in range(y, y+h):
            for i in range(x, x+w): s.g[j][i] = ch
    def plank(s, x, y, w): s.fill(x, y, w, 1, '=')
    def girder(s, x, y, w): s.fill(x, y, w, 1, '_')
    def ladder(s, x, top, bottom): s.fill(x, top, 1, bottom-top+1, 'H')
    def put(s, ch, *cells):
        for x, y in cells: s.g[y][x] = ch
    def stamp(s, name, x, y, w, h): s.stamps.append((T[name], x, y, w, h))
    def tiles(s):
        at = lambda x, y: s.g[y][x] if 0 <= x < W and 0 <= y < H else '#'
        solid = lambda x, y: at(x, y) in '#V'
        o = [[-1] * W for _ in range(H)]
        for y in range(H):
            for x in range(W):
                ch = s.g[y][x]
                if ch == '#':
                    m = solid(x, y-1) | solid(x+1, y) << 1 | solid(x, y+1) << 2 | solid(x-1, y) << 3
                    o[y][x] = T['STONE'] + m - 1 if m else T['STONE_BLOCK']
                    if m == 15 and (x * 7 + y * 13) % 5 < 2: o[y][x] = T['STONE_ALT'] + (x + y) % 2
                elif ch in '=_':
                    n = 'PLANK_' if ch == '=' else 'GIRDER_'
                    o[y][x] = T[n + ('L' if at(x-1, y) not in ch + '#H' else 'R' if at(x+1, y) not in ch + '#H' else 'M')]
                elif ch == 'H': o[y][x] = T['LADDER' if at(x, y-1) == 'H' else 'LADDER_TOP']
                elif ch in MARK: o[y][x] = T[MARK[ch]]
        for t, x, y, w, h in s.stamps:
            for j in range(h):
                for i in range(w): o[y+j][x+i] = t + j*16 + i
        return o

def floor1():
    f = Floor()
    # ground: learn to run, jump and collect
    f.put('S', (3, 35)); f.put('C', (9, 36), (10, 36), (10, 35)); f.plank(13, 34, 4); f.put('g', (15, 33)); f.put('b', (21, 36))
    f.plank(25, 34, 3); f.plank(29, 32, 4); f.put('g', (31, 31)); f.put('L', (6, 32), (20, 32)); f.stamp('BANNER', 23, 31, 1, 2)
    f.fill(0, 28, W, 1); f.ladder(36, 28, 36)
    # the store room: a spike pit under the high road
    f.put('^', (24, 27), (25, 27), (26, 27)); f.plank(28, 25, 3); f.plank(21, 23, 5); f.put('g', (23, 22)); f.put('b', (15, 27)); f.put('k', (11, 27))
    f.put('C', (7, 27), (8, 27), (7, 26)); f.put('L', (33, 23), (18, 23), (6, 23)); f.stamp('BANNER', 30, 21, 1, 2)
    f.fill(0, 19, W, 1); f.ladder(3, 19, 27)
    f.fill(16, 19, 4, 1, '.'); f.plank(16, 19, 4)          # a way back up for the bold, a shortcut down for the lost
    # the bench: planks over two beetles
    f.put('b', (12, 18), (27, 18)); f.plank(8, 16, 4); f.plank(14, 15, 5); f.plank(21, 15, 5); f.plank(28, 16, 4); f.put('g', (15, 14)); f.put('g', (34, 18)); f.put('C', (32, 18)); f.put('L', (6, 13), (19, 12), (33, 13))
    f.fill(0, 10, W, 1); f.ladder(37, 10, 18)
    # the attic: the door, and the last gear up in the rafters
    f.put('b', (28, 9)); f.plank(29, 7, 4); f.plank(22, 5, 5); f.put('g', (24, 4)); f.put('^', (18, 9), (19, 9)); f.plank(14, 7, 3); f.put('L', (10, 4), (34, 4)); f.put('k', (15, 6))
    f.stamp('DOOR_SHUT', 4, 7, 2, 3); f.stamp('BANNER', 2, 6, 1, 2); f.stamp('BANNER', 7, 6, 1, 2)
    return f

def floor2():
    f = Floor()
    f.put('S', (2, 35)); f.fill(13, 37, 13, 2, '.'); f.put('^', *[(x, 38) for x in range(13, 26)])
    f.put('h', (15, 37), (16, 37)); f.girder(18, 33, 4); f.put('g', (19, 32)); f.put('L', (5, 32), (33, 33)); f.put('C', (10, 36)); f.girder(11, 34, 4)
    f.put('b', (31, 36)); f.ladder(37, 30, 36)
    f.fill(27, 30, 12, 1); f.ladder(37, 30, 36); f.put('V', (32, 30)); f.put('g', (28, 29)); f.put('L', (35, 26)); f.put('k', (30, 27)); f.girder(29, 28, 3)
    f.put('v', (23, 30), (24, 30))
    f.fill(1, 24, 19, 1); f.put('V', (11, 24)); f.put('b', (6, 23)); f.put('g', (15, 20)); f.girder(14, 21, 3); f.put('L', (8, 20)); f.ladder(2, 17, 23); f.put('C', (17, 23))
    f.fill(1, 17, 12, 1); f.ladder(2, 17, 23); f.put('b', (8, 16)); f.girder(5, 14, 4); f.put('g', (6, 13)); f.put('L', (11, 13)); f.stamp('BANNER', 2, 12, 1, 2)
    f.put('h', (14, 17), (15, 17))
    f.fill(24, 17, 15, 1); f.put('V', (29, 17)); f.put('^', (32, 16), (33, 16)); f.put('k', (26, 16)); f.ladder(37, 10, 16); f.put('g', (32, 13)); f.girder(31, 14, 3); f.put('L', (27, 13))
    f.fill(27, 10, 12, 1); f.ladder(37, 10, 16); f.put('b', (32, 9)); f.put('g', (34, 6)); f.girder(33, 7, 3); f.put('L', (30, 6))
    f.put('v', (23, 10), (24, 10))
    f.fill(5, 5, 17, 1); f.stamp('DOOR_SHUT', 7, 2, 2, 3); f.put('L', (12, 2)); f.put('V', (15, 5)); f.stamp('BANNER', 5, 1, 1, 2); f.stamp('BANNER', 10, 1, 1, 2)
    for y in range(1, 5): f.put('c', (22, y), (26, y))
    for x in range(1, 5): f.put('-', (x, 9))
    for y in range(26, 30): f.put('|', (4, y))
    return f

def floor3():
    f = Floor()
    f.put('S', (19, 35)); f.put('b', (8, 36), (30, 36)); f.put('^', (13, 36), (14, 36), (24, 36), (25, 36)); f.put('L', (17, 33), (21, 33)); f.stamp('BANNER', 19, 32, 1, 2)
    f.girder(4, 34, 4); f.fill(1, 31, 10, 1); f.put('V', (7, 31)); f.put('g', (2, 30)); f.ladder(10, 31, 36); f.put('L', (5, 28))
    f.put('h', (12, 31), (13, 31)); f.fill(23, 31, 16, 1); f.put('^', (28, 30), (29, 30), (33, 30), (34, 30)); f.put('g', (37, 30)); f.put('k', (31, 27)); f.girder(30, 28, 3); f.put('L', (26, 28)); f.ladder(36, 31, 36)
    f.put('v', (21, 31), (22, 31))
    f.girder(24, 25, 8); f.put('b', (27, 24)); f.girder(13, 25, 6); f.put('g', (14, 24)); f.put('L', (30, 21)); f.girder(34, 22, 4); f.put('k', (36, 21))
    f.girder(25, 19, 8); f.put('V', (30, 19)); f.put('g', (26, 18)); f.put('L', (28, 15))
    f.put('h', (16, 19), (17, 19)); f.fill(1, 19, 13, 1); f.put('^', (6, 18), (7, 18)); f.put('b', (11, 18)); f.put('g', (4, 15)); f.girder(3, 16, 3); f.ladder(2, 12, 18); f.put('L', (9, 15))
    f.fill(1, 12, 12, 1); f.fill(2, 12, 1, 1, 'H'); f.put('b', (7, 11)); f.put('V', (10, 12)); f.put('L', (5, 8)); f.put('k', (12, 9)); f.girder(11, 10, 2)
    f.put('v', (15, 12), (16, 12))
    f.fill(18, 6, 21, 1); f.put('^', (23, 5), (24, 5)); f.put('V', (27, 6)); f.put('b', (30, 5)); f.put('g', (20, 2)); f.girder(19, 3, 3); f.stamp('DOOR_SHUT', 34, 3, 2, 3); f.put('L', (30, 2)); f.stamp('BANNER', 32, 2, 1, 2); f.stamp('BANNER', 37, 2, 1, 2)
    for x in (17, 22, 33, 38):
        for y in range(7, 10): f.put('c', (x, y))
    return f

BW, BH = 30, 28
def back(gears, cogs, windows, roses, pillars, beams):
    o = [[T['BG_WALL'] + (x * 5 + y * 3 + x * y) % 4 for x in range(BW)] for y in range(BH)]
    for y in beams: o[y] = [T['BG_BEAM']] * BW
    for x in pillars:
        for y in range(BH): o[y][x] = T['BG_CAPITAL'] if y in beams else T['BG_PILLAR']
    for name, w, h, cells in (('BG_WINDOW', 2, 3, windows), ('BG_ROSE', 5, 5, roses), ('BG_GEAR', 5, 5, gears), ('BG_COG', 3, 3, cogs)):
        for cx, cy in cells:
            for j in range(h):
                for i in range(w): o[cy+j][cx+i] = T[name] + j*16 + i
    return o
B1 = back([(2, 13), (22, 4)], [(6, 17), (20, 8)], [(9, 22), (13, 22), (17, 22), (24, 22), (10, 13), (15, 13), (20, 14), (25, 14), (3, 4), (8, 4), (13, 4), (17, 4)], [], (1, 7, 12, 16, 28), (2, 11, 20))
B2 = back([(4, 20), (17, 19), (9, 10), (20, 5), (2, 2)], [(8, 18), (21, 23), (6, 13), (24, 9), (6, 6), (13, 15)], [(25, 14), (11, 3), (15, 3), (1, 11), (13, 23), (26, 22)], [], (0, 29), (9, 18))
B3 = back([(1, 20), (24, 12)], [(5, 18), (22, 16)], [(9, 22), (15, 22), (20, 22), (25, 22), (2, 12), (6, 12), (18, 4), (25, 4), (17, 13)], [(9, 11), (11, 3), (20, 5)], (0, 8, 29), (2, 10, 20))

def tmx(name, o):
    h, w = len(o), len(o[0]); rows = ',\n'.join(','.join(str(t + 1) for t in r) for r in o)
    open(os.path.join(OUT, name), 'w').write(f'''<?xml version="1.0" encoding="UTF-8"?>
<map version="1.10" tiledversion="1.11.0" orientation="orthogonal" renderorder="right-down" width="{w}" height="{h}" tilewidth="16" tileheight="16" infinite="0" nextlayerid="2" nextobjectid="1">
 <tileset firstgid="1" source="tileset.tsx"/>
 <layer id="1" name="tiles" width="{w}" height="{h}">
  <data encoding="csv">
{rows}
</data>
 </layer>
</map>
''')
if __name__ == '__main__':
    open(os.path.join(OUT, 'tileset.tsx'), 'w').write('<?xml version="1.0" encoding="UTF-8"?>\n<tileset version="1.10" tiledversion="1.11.0" name="tileset" tilewidth="16" tileheight="16" tilecount="208" columns="16">\n <image source="tileset.gif" width="256" height="208"/>\n</tileset>\n')
    for i, (f, b) in enumerate(((floor1(), B1), (floor2(), B2), (floor3(), B3)), 1):
        tmx(f'floor{i}.tmx', f.tiles()); tmx(f'back{i}.tmx', b)
        n = sum(r.count('g') for r in f.g); assert n == 6, (i, n)
