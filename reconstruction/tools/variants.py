#!/usr/bin/env python3
"""variants.py OBJ HEXIMG LEN -- which functions in OBJ match the image bytes at HEXIMG?"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import omf
img = open(os.environ.get('IMAGE', os.path.join(os.path.dirname(__file__), '..', '..', 'compiler', 'rfts.unpacked.bin')), 'rb').read()
a, n = int(sys.argv[2], 16), int(sys.argv[3])
want = img[a:a + n]
for m in omf.read_file(sys.argv[1]):
    for s in m.segs[1:]:
        if s.cls != 'CODE' or not s.length:
            continue
        p = sorted(s.publics, key=lambda x: x[1]) + [('end', s.length)]
        for (name, o), (_, e) in zip(p, p[1:]):
            got = bytes(s.data[o:e])
            ok = len(got) == n and all(s.mask[o + i] != 1 or got[i] == want[i] for i in range(n))
            first = next((i for i in range(min(n, len(got))) if s.mask[o + i] == 1 and got[i] != want[i]), None)
            print(f'{name:16s} {e - o:4d} {"MATCH" if ok else f"first diff +{first:X}" if first is not None else "length"}')
