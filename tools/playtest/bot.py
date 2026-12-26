"""Plays the real build from the robot's own position, tile by tile. usage: bot.py [first floor] [shots dir]
Needs zeal-headless, a built bin/ and ZEAL_ROM (a Zeal OS image)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu import *
GROUND, CLIMB = 1, 0x80
class Bot(Game):
    trail = []; frames = 0; late = 0
    @property
    def cx(s): return s.x + 5
    @property
    def feet(s): return s.y + 26
    def step(s, *k):
        super().step(*k); s.frames += 1; s.late += s.period > 1.5 * FRAME
        if s.out == 1: raise RuntimeError(f'wound down at tile {s.cx/16:.1f},{s.feet/16:.1f}')
        s.trail.append((round(s.cx/16,2), round(s.feet/16,2), s.vx, s.vy, hex(s.st), s.spring, *sorted(s.down)))
        return s
    def actors(s):
        st = 27; s.sym.setdefault('_storage', int.from_bytes(s.mem('_actors', 2), 'little')); raw = b''.join(s.mem('_storage', min(243, 28*st-o), o) for o in range(0, 28*st, 243)); r = []
        for i in range(28):
            b = raw[i*st:i*st+st]
            if b[2] != 255: r.append((b[2], int.from_bytes(b[9:11], 'little', signed=True)/16, int.from_bytes(b[11:13], 'little', signed=True)/16, int.from_bytes(b[13:15], 'little', signed=True), int.from_bytes(b[15:17], 'little', signed=True), b[26]))
        return r
    def dirto(s, tx, near=2):
        d = tx - s.cx; brake = s.vx * abs(s.vx) / (2*4*16) if s.vx else 0
        d -= brake; return ['RIGHT'] if d > near else ['LEFT'] if d < -near else []
    def go(s, col, jump=True):
        """walk to a tile column, hopping beetles, waiting for steam"""
        tx = col*16+8
        for n in range(1500):
            k = s.dirto(tx)
            if abs(s.cx-tx) <= 4 and s.st & GROUND: return s.step()
            if s.st & GROUND and k:
                way = 1 if k == ['RIGHT'] else -1
                for t, x, y, vx, vy, tm in s.actors():
                    if t == 2 and jump and abs(y+11-s.feet) < 6 and 0 < (x+7-s.cx)*way < 34: s.hop((x+7+way*34)/16-.5); break
                    if t == 4 and abs(y+28-s.feet) < 20 and 4 < (x+4-s.cx)*way < 26 and (tm > 85 or tm < 2): k = []
            s.step(*k)
        raise RuntimeError(f'stuck going to {col}, at {s.cx/16:.1f},{s.feet/16:.1f}')
    def hop(s, col, hold=99, row=None):
        """jump and land on a tile column"""
        tx = col*16+8; s.step(*s.dirto(tx))
        for n in range(200):
            k = s.dirto(tx, 3)
            if n < hold: k = k + ['SPACE']
            s.step(*k)
            if n > 6 and s.st & GROUND: break
        s.step()
        if row is not None and abs(s.feet - row*16) > 5: raise RuntimeError(f'hop to {col},{row} landed at {s.cx/16:.1f},{s.feet/16:.1f}')
    def climb(s, col, row):
        s.go(col)
        for n in range(900):
            if s.feet <= row*16+1 and s.st & GROUND: return s.step()
            s.step('UP')
        raise RuntimeError(f'ladder {col} to row {row}: at {s.cx/16:.1f},{s.feet/16:.1f} state {s.st:x}')
    def lift(s, cond):
        for n in range(900):
            l = [a for a in s.actors() if a[0] == 3 and cond(a)]
            if l: return l
            s.step()
        raise RuntimeError('no lift')
    def need(s, n):
        got = 6 - s.gears
        if got < n: raise RuntimeError(f'expected {n} gears, have {got} at {s.cx/16:.1f},{s.feet/16:.1f}')

def floor1(b):
    b.go(7); b.hop(10, row=35); b.hop(13, row=34); b.go(15); b.need(1); b.go(18); b.go(24); b.hop(26, row=34); b.go(27); b.hop(30, row=32); b.go(31); b.need(2)
    b.climb(36, 28); b.go(32); b.hop(30, row=25); b.go(28); b.hop(25, row=23); b.go(23); b.need(3); b.go(19); b.go(10); b.hop(7, row=26); b.hop(5, row=28); b.climb(3, 19)
    b.go(6); b.hop(9, row=16); b.go(11); b.hop(14, row=15); b.go(15); b.need(4); b.go(18); b.hop(21, row=15); b.go(25); b.hop(28, row=16); b.go(31); b.hop(34); b.need(5); b.climb(37, 10)
    b.go(35); b.hop(32, row=7); b.go(29); b.hop(26, row=5); b.go(24); b.need(6); b.go(20.5); b.hop(17); b.go(8, 1); b.exit(4.5)
def floor2(b):
    b.go(8.6); b.hop(10, row=36); b.hop(12, row=34); b.go(14); b.hop(18, row=33); b.go(19); b.need(1); b.go(21)
    l = b.lift(lambda a: 26*16 > a[1] > 21*16 and a[3] and a[1] > 0 and a[2] > 36*16); b.ridehop(1, 37); b.leave(27)
    b.go(35); b.climb(37, 30); b.go(33.6); b.wait_steam(32); b.hop(30.4); b.go(27.6); b.need(2)
    b.go(27); b.board(24, 30); b.ride(-1); b.hop(18.6, row=24)
    b.hop(16, row=21); b.go(15); b.need(3); b.go(13); b.wait_steam(11); b.go(9); b.climb(2, 17); b.go(4); b.hop(6, row=14); b.need(4); b.go(9); b.go(12)
    b.board(14, 17); b.ride(1); b.hop(24.6, row=17); b.go(27); b.go(30.7); b.hop(32, row=14); b.need(5); b.go(34); b.climb(37, 10)
    b.go(36.5); b.hop(35, row=7); b.go(34); b.need(6); b.go(31.5); b.go(27); b.board(24, 10); b.ride(-1); b.hop(20.5, row=5); b.go(17); b.wait_steam(15); b.go(13); b.exit(7.5)
def exit_(b, col):
    tx = col*16+8
    for n in range(300):
        if b.out == 2: return
        b.step(*b.dirto(tx, 1))
    raise RuntimeError('door did not take us')
Bot.exit = exit_
def wait_steam(b, col):
    """stand clear until the vent has just finished blowing"""
    for n in range(500):
        t = [a for a in b.actors() if a[0] == 4 and abs(a[1]-4-col*16) < 6][0][5]
        if t < 25: return
        b.step()
Bot.wait_steam = wait_steam
def on_lift(b): return any(a[0] == 3 and abs(a[2]-b.feet) < 3 and a[1]-10 < b.cx < a[1]+26 for a in b.actors())
Bot.on_lift = on_lift
def under(b):
    l = [a for a in b.actors() if a[0] == 3 and abs(a[2]-b.feet) < 3 and a[1]-22 < b.cx < a[1]+38]
    if not l: raise RuntimeError(f'not on a lift at {b.cx/16:.1f},{b.feet/16:.1f}')
    return l
def board(b, col, row, side=-1):
    """wait until the lift rests beside us, then jump on"""
    for n in range(1000):
        l = [a for a in b.actors() if a[0] == 3 and abs(a[2]-row*16) < 6 and abs(a[1]-col*16) < 26 and 192 <= a[5] < 205]
        if l: break
        b.guard()
    else: raise RuntimeError(f'lift never came to {col},{row}')
    b.hop((min(a[1] for a in l)+8)/16, hold=12); under(b)
def ride(b, way=0):
    """stay on until the lift rests at the far end, then walk to its edge"""
    for n in range(500):
        l = under(b)
        if 192 <= l[0][5] < 200: break
        b.step()
    for n in range(30):
        l = under(b); x = (max if way > 0 else min)(a[1] for a in l) + 8 + way*3
        if way and abs(b.cx-x) > 3: b.step(*b.dirto(x))
Bot.ride = ride
def guard(b):
    """wait a frame, but stomp a beetle that comes close"""
    for t, x, y, vx, vy, tm in b.actors():
        d = x + 7 - b.cx
        if t == 2 and abs(y+11-b.feet) < 6 and abs(d) < 34 and d*vx < 0:
            back = b.cx
            for n in range(60):
                near = [a for a in b.actors() if a[0] == 2 and abs(a[1]+7-b.cx) < 50 and abs(a[2]+11-b.feet) < 80]
                b.step(*(b.dirto(near[0][1]+7, 1) if near else []), *(['SPACE'] if n < 10 else []))
                if n > 6 and b.st & GROUND: break
            b.go(back/16 - .5, jump=False); return
    b.step()
Bot.guard = guard
def clear(b, col, row):
    """look before jumping: from the lift, wait until it is level and no beetle is near the landing spot"""
    for n in range(2500):
        level = abs(b.feet - row*16) < 10
        busy = any(a[0] == 2 and abs(a[2]+11-row*16) < 6 and (abs(a[1]-col*16) < 24 or (abs(a[1]-col*16) < 72 and (col*16-a[1])*a[3] > 0)) for a in b.actors())
        if level and not busy: return
        b.step()
    raise RuntimeError('never clear')
Bot.clear = clear
Bot.board = board
def ridehop(b, way, row):
    """drop off the girder's end onto the low lift"""
    for n in range(600):
        l = [a for a in b.actors() if a[0] == 3 and a[2] > 36*16]
        x = min(a[1] for a in l)
        if x > 20.2*16 and 192 <= l[0][5] < 215: break
        b.step()
    for n in range(100):
        b.step(*b.dirto(22.1*16+8))
        if b.on_lift(): return
    raise RuntimeError(f'missed low lift {b.cx/16:.1f},{b.feet/16:.1f}')
Bot.ridehop = ridehop
def leave(b, col):
    for n in range(600):
        if min(a[1] for a in b.actors() if a[0] == 3 and a[2] > 36*16) >= 20.9*16: break
        b.step()
    b.hop(col)
Bot.leave = leave
def floor3(b):
    b.go(16); b.hop(11.4); b.climb(10, 31); b.wait_steam(7); b.go(5); b.go(2); b.need(1); b.go(5.4); b.wait_steam(7); b.go(10)
    b.board(12, 31); b.ride(1); b.hop(23.5, row=31); b.go(26); b.hop(31, row=31); b.go(31.4); b.hop(36.4, row=31); b.go(37); b.need(2)
    b.go(36); b.hop(31.6, row=31); b.go(31); b.hop(26, row=31); b.go(23)
    b.board(21.5, 31); b.ride(-1); b.hop(18, row=25); b.go(14); b.need(3); b.go(18); b.board(21.5, 25); b.clear(24.4, 25); b.hop(24.4, row=25)
    b.go(31); b.hop(34, row=22); b.go(36); b.go(34); b.hop(31.8, row=19); b.wait_steam(30); b.go(28); b.go(26); b.need(4); b.go(25)
    b.board(22.5, 19); b.ride(-1); b.hop(13, row=19); b.go(8.6); b.hop(4.6); b.hop(4, row=16) if b.feet > 270 else b.go(4); b.need(5); b.climb(2, 12); b.go(8.4); b.wait_steam(10); b.go(12)
    b.board(15, 12); b.ride(1); b.hop(19); b.hop(20) if b.feet > 60 else b.go(20); b.need(6); b.go(22); b.go(22); b.hop(25.6, row=6); b.wait_steam(27); b.go(29); b.exit(34.5)
if __name__ == '__main__':
    b = Bot(); shots = sys.argv[2] if len(sys.argv) > 2 else None; first = int(sys.argv[1]) if len(sys.argv) > 1 else 1
    try:
        b.start(); b.state()
        for n, f in enumerate((floor1, floor2, floor3), 1):
            if n < first: continue
            if first > 1 and n == first:   # start later for testing: rewrite the floor number and let this floor wind down
                b.cmd(f"wb 0x{b.sym['_floor_no']:x} {n-1}"); b.cmd(f"wb 0x{b.sym['_spring']:x} 1")
                for _ in range(500):
                    b.keys(); b.sync(); Game.state(b)
                    if b.out == 0 and b.spring > 230: break
            t0 = b.frames; f(b); print(f'floor {n} cleared: {(b.frames-t0)/60:.0f} s, spring left {b.spring}, late frames {b.late}')
            if n < 3:
                for _ in range(400):
                    b.keys(); b.sync(); Game.state(b)
                    if b.out == 0 and b.floor == n: break
        if shots: 
            b.run(150); b.shot(shots+'/e0.png'); b.run(110); b.shot(shots+'/e1.png'); b.run(700); b.shot(shots+'/e2.png')
    except Exception as ex:
        if '-v' in sys.argv: print(*b.trail[-int(sys.argv[-1]):], sep='\n')
        print('FAIL', ex, 'spring', b.spring, 'gears', b.gears)
        if shots: b.shot(shots+'/fail.png')
    finally: b.close()
