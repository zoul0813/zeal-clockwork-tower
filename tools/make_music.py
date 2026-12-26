#!/usr/bin/env python3
"""Writes the songs as Zeal Music Tracker files. 32 sixteenth steps a pattern, voices 0-2 only:
voice 3 belongs to the sound effects. "." holds, "-" is note off, k s h are drum hits."""
import os, struct
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'assets')
SEMI = dict(C=0, D=2, E=4, F=5, G=7, A=9, B=11); OFF = 108
WAV = dict(square=0, triangle=1, saw=2, noise=3); VOL = {25: 0xF2, 37: 0xF3, 50: 0xF4, 75: 0xF6, 100: 0xF8}; DRUM = dict(k=24, s=64, h=96, t=90, o=78)
def steps(line, drums):
    tk = line.split(); assert len(tk) == 32, (len(tk), line); o = []
    for i, t in enumerate(tk):
        if t == '.': o.append(OFF if drums and i and tk[i-1] in DRUM else None)
        elif t == '-': o.append(OFF)
        elif drums: o.append(DRUM[t])
        else: o.append(int(t[-1]) * 12 + SEMI[t[0]] + (t[1] == '#') - (t[1] == 'b'))
    return o
def pattern(*voices):
    out = bytearray([(1 << len(voices)) - 1])
    for wave, vol, line in voices:
        bits = 0; cells = b''
        for i, n in enumerate(steps(line, wave == 'noise')):
            head = 0; data = []
            if n is not None: head |= 1; data.append(n)
            if i == 0: head |= 6; data += [WAV[wave], VOL[vol]]
            if head: bits |= 1 << i; cells += bytes([head] + data)
        out += struct.pack('<I', bits) + cells
    return bytes(out)
def song(name, title, tempo, order, *patterns):
    b = (1 << len(order)) - 1
    d = b'ZMT\0' + title.ljust(12).encode() + bytes([tempo, len(patterns)]) + struct.pack('<Q', b) + b''.join(bytes([p, 255]) for p in order) + b''.join(patterns)
    assert len(d) <= 900, (name, len(d)); open(os.path.join(OUT, name), 'wb').write(d); print(name, len(d))

# a music box that has nearly run down
song('title.zmt', 'STOPPED', 36, [0, 1],
  pattern(('triangle', 75, 'A5 . . E5 . . C5 . B4 . . E5 . . . . F5 . . C5 . . A4 . G#4 . . E5 . . . .'),
          ('square', 25, 'A3 . E4 . A4 . E4 . G#3 . E4 . B4 . E4 . F3 . C4 . A4 . C4 . E3 . B3 . G#4 . B3 .'),
          ('triangle', 50, 'A2 . . . . . . . E2 . . . . . . . F2 . . . . . . . E2 . . . . . . .')),
  pattern(('triangle', 75, 'D5 . . A5 . . F5 . E5 . . C6 . . . . B5 . . G#5 . . E5 . A5 . . . . . - .'),
          ('square', 25, 'D3 . A3 . F4 . A3 . A3 . E4 . C5 . E4 . E3 . B3 . G#4 . B3 . A3 . E4 . A4 . E4 .'),
          ('triangle', 50, 'D2 . . . . . . . A2 . . . . . . . E2 . . . . . . . A2 . . . . . - .')))
# tick-tock bass under a climbing tune
TT = 't . . . o . . . t . . . o . . . t . . . o . . . t . t . o . . .'
TK = 'k . t . s . t . k . t . s . t t k . t . s . t . k . k . s . t t'
song('tower.zmt', 'TICK TOCK', 24, [0, 0, 1, 2, 0, 1, 3, 2],
  pattern(('square', 37, 'D4 . F4 . A4 . . . G4 . F4 . E4 . . . D4 . F4 . A4 . D5 . C#5 . A4 . E4 . - .'),
          ('triangle', 100, 'D2 . . D3 . . A2 . D2 . . D3 . . A2 . Bb1 . . Bb2 . . F2 . A1 . . A2 . . E2 .'), ('noise', 25, TT)),
  pattern(('square', 37, 'F4 . A4 . C5 . . . Bb4 . A4 . G4 . . . E4 . G4 . Bb4 . . . A4 . G4 . F4 . E4 .'),
          ('triangle', 100, 'F2 . . F3 . . C3 . G2 . . G3 . . D3 . C2 . . C3 . . G2 . F2 . . C3 . . A2 .'), ('noise', 25, TK)),
  pattern(('square', 37, 'D5 . . C5 . . A4 . Bb4 . . G4 . . . . A4 . F4 . D4 . F4 . E4 . C#4 . A3 . - .'),
          ('triangle', 100, 'D2 . . D3 . . A2 . G2 . . G3 . . D3 . D2 . . D3 . . F2 . A1 . . A2 . . C#3 .'), ('noise', 25, TK)),
  pattern(('square', 25, 'D5 A4 F4 A4 D5 A4 F4 A4 D5 Bb4 G4 Bb4 D5 Bb4 G4 Bb4 C5 G4 E4 G4 C5 G4 E4 G4 C#5 A4 E4 A4 C#5 A4 E4 A4'),
          ('triangle', 100, 'D2 . . . D3 . . . G2 . . . G3 . . . C2 . . . C3 . . . A1 . . . A2 . . .'), ('noise', 25, TT)))
# morning: the title tune turned to the major
song('dawn.zmt', 'MORNING', 28, [0, 1],
  pattern(('square', 37, 'A5 . . E5 . . C#5 . B4 . . E5 . . . . F#5 . . C#5 . . A4 . G#4 . . B4 . . . .'),
          ('triangle', 75, 'A3 . E4 . A4 . E4 . E3 . B3 . G#4 . B3 . F#3 . C#4 . A4 . C#4 . E3 . B3 . G#4 . B3 .'),
          ('triangle', 75, 'A2 . . . . . . . E2 . . . . . . . F#2 . . . . . . . E2 . . . . . . .')),
  pattern(('square', 37, 'D5 . . A5 . . F#5 . E5 . . C#6 . . . . B5 . . G#5 . . E5 . A5 . . . . . - .'),
          ('triangle', 75, 'D3 . A3 . F#4 . A3 . A3 . E4 . C#5 . E4 . E3 . B3 . G#4 . B3 . A3 . E4 . A4 . E4 .'),
          ('triangle', 75, 'D2 . . . . . . . A2 . . . . . . . E2 . . . . . . . A2 . . . . . - .')))
