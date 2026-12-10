#!/usr/bin/env python3
"""asmfit.py OBJ [LST] -- compare the code segment (UTIL_TEXT) of an assembled
object with the original image at 0F96:1C63, byte for byte (fixup locations
masked), and print the first differences with the listing lines around them.
Exit status 0 when identical."""
import os, re, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import exe

BASE = 0x115C3          # image offset of the module's code
SEGOFF = 0x1C63         # its offset in segment 0F96


def code_of(path, segname=b'UTIL_TEXT'):
    d = open(path, 'rb').read()
    p = 0; names = []; segs = []; out = {}; mask = set(); last = None
    while p < len(d):
        t = d[p]; ln = struct.unpack_from('<H', d, p + 1)[0]; b = d[p + 3:p + 2 + ln]
        if t == 0x96:
            q = 0
            while q < len(b):
                n = b[q]; names.append(b[q + 1:q + 1 + n]); q += 1 + n
        elif t == 0x98:
            segs.append(names[b[3] - 1] if b[0] >> 5 else names[b[3] - 1])
        elif t == 0xA0:
            si = b[0]; off = struct.unpack_from('<H', b, 1)[0]
            last = (si, off) if segs[si - 1] == segname else None
            if last:
                for k, x in enumerate(b[3:]):
                    out[off + k] = x
        elif t == 0x9C and last:
            q = 0
            while q < len(b):
                if b[q] & 0x80:
                    loc = (b[q] >> 2) & 7; o = ((b[q] & 3) << 8) | b[q + 1]; q += 2
                    fd = b[q]; q += 1
                    if not fd & 0x80 and ((fd >> 4) & 7) < 3:
                        q += 2 if b[q] & 0x80 else 1
                    if not fd & 0x08:
                        q += 2 if b[q] & 0x80 else 1
                    if not fd & 0x04:
                        q += 2
                    n = {0: 1, 1: 2, 2: 2, 3: 4, 4: 1}.get(loc, 2)
                    mask.update(range(last[1] + o, last[1] + o + n))
                else:
                    m = (b[q] >> 2) & 7; q += 1
                    if m < 3:
                        q += 2 if b[q] & 0x80 else 1
        p += 3 + ln
    size = max(out) + 1 if out else 0
    return bytes(out.get(i, 0) for i in range(size)), mask


def listing(path):
    """offset -> source text, from a MASM listing (code segment lines)"""
    m = {}
    if not path or not os.path.exists(path):
        return m
    for line in open(path, encoding='latin-1'):
        g = re.match(r'\s*\d*\s+([0-9A-F]{4})\s+((?:[0-9A-F]{2}[ R/E]*)+)\s*(\S.*)?$', line)
        if g and g.group(3):
            m.setdefault(int(g.group(1), 16), line.rstrip())
    return m


def main():
    obj = sys.argv[1]
    lst = sys.argv[2] if len(sys.argv) > 2 else None
    img = exe.load(os.path.join(HERE, '..', '..', 'game', 'RFTS.EXE'))['image']
    code, mask = code_of(obj)
    want = img[BASE:BASE + 0x30B0 - SEGOFF]
    bad = [i for i in range(max(len(code), len(want)))
           if i not in mask and (i >= len(code) or i >= len(want) or code[i] != want[i])]
    print('%d bytes (original %d), %d differ' % (len(code), len(want), len(bad)))
    L = listing(lst)
    shown = 0
    for i in bad:
        if shown >= int(os.environ.get('N', '8')):
            break
        # nearest listing line at or before i
        k = max([o for o in L if o <= i], default=None)
        print('  +%04X (0F96:%04X): ours %s, original %s   %s' % (
            i, i + SEGOFF, code[i:i + 4].hex(), bytes(want[i:i + 4]).hex(),
            L.get(k, '').strip() if k is not None else ''))
        shown += 1
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
