#!/usr/bin/env python3
"""asmblob.py OUT.OBJ -- a stand-in object for the hand-written assembly of
segment 0F96 (0F96:1C63-30AF) and its two far data segments (frames 217E
and 227E), built from the original bytes.

It lets the whole program be linked before the assembly is reconstructed
as source: code bytes are copied from the image, public names come from
maps/symbols.txt, and every word the EXE header relocates becomes a FIXUPP,
so LINK recomputes it. This is scaffolding, not a reconstruction.
"""
import os, re, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import exe

ROOT = os.path.join(HERE, '..', '..')
CODE_SEG = os.environ.get('UTIL_SEG', 'UTIL_TEXT')
CODE = (0x115C3, 0x12A10)            # image range, = 0F96:1C63-30AF
FRAME = 0x0F96
FAR = [('ASM_BUF', 0x217E, 0x1000),   # 4 KB buffer, all zero
       ('ASM_TAB', 0x227E, 0x0AB0)]   # tables up to the emulator's data
DATA = (0x0FD2, 0x10BE)              # its _DATA in DGROUP (CRTC tables, jump table)
DG = 0x233C

def rec(typ, body):
    body = bytes(body)
    r = bytes([typ]) + struct.pack('<H', len(body) + 1) + body
    return r + bytes([(-sum(r)) & 0xFF])

def name(s):
    s = s.encode()
    return bytes([len(s)]) + s

def idx(i):
    return bytes([i]) if i < 0x80 else bytes([0x80 | i >> 8, i & 0xFF])

def main(out):
    e = exe.load(os.path.join(ROOT, 'game', 'RFTS.EXE'))
    img = e['image']
    syms = {}
    for line in open(os.path.join(HERE, '..', 'maps', 'symbols.txt')):
        m = re.match(r'([0-9A-F]{4}):([0-9A-F]{4})\s+(\S+)', line)
        if m:
            syms[int(m.group(1), 16) * 16 + int(m.group(2), 16)] = m.group(3)
    cname = lambda n: n if n.startswith('_') else '_' + n

    lnames = ['', CODE_SEG, 'CODE', 'FAR_DATA'] + [f[0] for f in FAR] + ['_DATA', 'DATA']
    L = {n: i for i, n in enumerate(lnames)}          # 1-based below
    o = bytearray()
    o += rec(0x80, name('asmblob'))
    o += rec(0x96, b''.join(name(n) for n in lnames))
    # SEGDEF 1: code, byte aligned, public; 2..: far data, para aligned, private
    clen = CODE[1] - CODE[0]
    o += rec(0x98, bytes([0x28]) + struct.pack('<H', clen) + idx(L[CODE_SEG] + 1) + idx(L['CODE'] + 1) + idx(1))
    for n, fr, ln in FAR:
        o += rec(0x98, bytes([0x60]) + struct.pack('<H', ln) + idx(L[n] + 1) + idx(L['FAR_DATA'] + 1) + idx(1))
    dlen = DATA[1] - DATA[0]
    o += rec(0x98, bytes([0x48]) + struct.pack('<H', dlen) + idx(L['_DATA'] + 1) + idx(L['DATA'] + 1) + idx(1))
    DSEG = len(FAR) + 2
    segof = {FRAME: 1}
    segof.update({fr: i + 2 for i, (n, fr, ln) in enumerate(FAR)})

    relocs = [r for r in e['relocs'] if CODE[0] <= r < CODE[1]]
    externs = []
    fix = {}
    for r in relocs:
        v = img[r] | img[r + 1] << 8
        if v in segof:
            fix[r] = ('seg', segof[v])
        else:                       # far pointer to another module: name the target
            off = img[r - 2] | img[r - 1] << 8
            n = cname(syms[v * 16 + off])
            if n not in externs:
                externs.append(n)
            fix[r] = ('ext', externs.index(n) + 1)
    if externs:
        o += rec(0x8C, b''.join(name(n) + idx(0) for n in externs))
    pubs = [(cname(n), a - FRAME * 16 - (CODE[0] - FRAME * 16)) for a, n in sorted(syms.items())
            if CODE[0] <= a < CODE[1]]
    for i in range(0, len(pubs), 20):
        o += rec(0x90, idx(0) + idx(1) + b''.join(name(n) + struct.pack('<H', off) + idx(0)
                                                for n, off in pubs[i:i + 20]))
    # LEDATA + FIXUPP in 1 KB chunks
    for start in range(0, clen, 1024):
        chunk = bytearray(img[CODE[0] + start:CODE[0] + min(clen, start + 1024)])
        for r in fix:                    # LINK adds the segment to the word: start from 0
            p = r - CODE[0] - start
            if 0 <= p < len(chunk):
                chunk[p:p + 2] = b'\0\0'
        o += rec(0xA0, idx(1) + struct.pack('<H', start) + bytes(chunk))
        fx = bytearray()
        for r in sorted(fix):
            p = r - CODE[0] - start
            if 0 <= p < len(chunk):
                assert p + 2 <= len(chunk), 'fixup across a record boundary'
                kind, i = fix[r]
                fx += bytes([0x80 | 0x40 | (2 << 2) | p >> 8, p & 0xFF])      # seg-relative, base
                fx += bytes([0x50 | 0x04 | (0 if kind == 'seg' else 2)]) + idx(i)  # F5, T0/T2, no disp
        if fx:
            o += rec(0x9C, fx)
    # far data: the table segment's bytes (the buffer is all zero)
    for k, (n, fr, ln) in enumerate(FAR):
        data = img[fr * 16:fr * 16 + ln]
        if any(data):
            for start in range(0, ln, 1024):
                o += rec(0xA0, idx(k + 2) + struct.pack('<H', start) + data[start:start + 1024])
    o += rec(0xA0, idx(DSEG) + struct.pack('<H', 0) + img[DG * 16 + DATA[0]:DG * 16 + DATA[1]])
    o += rec(0x8A, b'\x00')
    open(out, 'wb').write(o)
    print('%s: %d bytes code, %d publics, %d fixups, externs %s' % (out, clen, len(pubs), len(fix), externs))

if __name__ == '__main__':
    main(sys.argv[1])
