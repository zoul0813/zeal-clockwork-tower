"""Drive the real build in zeal-headless: keys in, memory and frames out."""
import json, os, re, shutil, subprocess, tempfile
HERE = os.path.dirname(os.path.abspath(__file__)); BIN = os.path.join(HERE, '..', '..', 'bin')
ROM = os.environ.get('ZEAL_ROM', os.path.expanduser('~/.zeal8bit/roms/default.img'))   # copied, never written
FRAME = 166667
class Emu:
    def __init__(s, bindir=BIN):
        s.dir = tempfile.mkdtemp(prefix='clockwork-'); s.host = os.path.join(s.dir, 'host'); os.mkdir(s.host)
        for f in ('clockwork.bin', 'clockwork.zar'): shutil.copy(os.path.join(bindir, f), s.host)
        s.sym = {m[2]: int(m[1], 16) for m in re.finditer(r'^\s+([0-9A-F]{8})\s+(_\w+)', open(os.path.join(bindir, 'clockwork.map')).read(), re.M)}
        rom = os.path.join(s.dir, 'rom.img'); shutil.copy(ROM, rom)
        s.err = open(os.path.join(s.dir, 'stderr'), 'w')
        s.p = subprocess.Popen(['zeal-headless', '--isolated', '--format=jsonl', '--rom', rom, '--hostfs', s.host], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=s.err, text=True, cwd=s.dir)
        s.down = set()
    def cmd(s, c):
        s.p.stdin.write(c + '\n'); s.p.stdin.flush(); l = s.p.stdout.readline()
        if not l: raise RuntimeError('emulator exited after ' + c)
        r = json.loads(l)
        if not r['ok']: raise RuntimeError((c, r))
        return r.get('data', {})
    def run(s, frames=1): return s.cmd(f'run {int(frames * FRAME)}')
    def type(s, text):
        for ch in text:
            n = {' ': 'SPACE', '/': 'SLASH', '.': 'PERIOD', '\n': 'ENTER'}.get(ch, ch.upper())
            if ch == ':': s.cmd('press SHIFT'); s.run(1); s.cmd('tap SEMICOLON'); s.run(1); s.cmd('release SHIFT')
            else: s.cmd('tap ' + n)
            s.run(2)
    def boot(s): s.run(200); s.type('cd h:/\n'); s.run(20); s.type('./clockwork.bin\n'); s.run(150)
    def keys(s, *want):
        want = set(want)
        for k in s.down - want: s.cmd('release ' + k)
        for k in want - s.down: s.cmd('press ' + k)
        s.down = want
    def mem(s, name, n=1, off=0):
        d = s.cmd(f'rb 0x{s.sym[name] + off:x} {n}'); v = d.get('bytes', d); return bytes(v if isinstance(v, list) else bytes.fromhex(v.replace(' ', '')))
    def shot(s, path):
        from PIL import Image
        ppm = os.path.join(s.dir, 'f.ppm'); s.cmd(f'frame 1000000 {ppm}'); Image.open(ppm).save(path)
    def close(s): s.p.kill(); s.err.close(); shutil.rmtree(s.dir)
class Game(Emu):
    """clockwork-specific: closed-loop input from the robot's own position"""
    def start(s):
        s.boot()
        s.run(150); s.cmd('press ENTER'); s.run(3); s.cmd('release ENTER')
        for n in range(400):
            s.run(1)
            if s.mem('_spring')[0]: break
        s.sync(); return n
    def sync(s): return s.cmd(f"until 0x{s.sym['_read_input']:x} 3000000")
    def state(s):
        i16 = lambda b, o: int.from_bytes(b[o:o+2], 'little', signed=True)
        b = s.mem('_robot', 21); s.x, s.y, s.vx, s.vy = (i16(b, 9) >> 4, i16(b, 11) >> 4, i16(b, 13), i16(b, 15)); s.st = b[19]
        m = s.mem('_spring', 3); s.spring, s.gears, s.floor = m[0], m[1], m[2]; s.out = s.mem('_outcome')[0]; return s
    def step(s, *k):
        s.keys(*k); s.period = s.sync()['elapsed_tstates']; return s.state()
