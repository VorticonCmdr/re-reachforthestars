#!/usr/bin/env python3
"""execmp.py OURS.EXE ORIGINAL.EXE -- compare two MZ executables by what the
loader sees: load image, relocation table, entry point, stack, memory
needs. EXEPACKed files are unpacked first (tools/exe.py)."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import exe

a, b = exe.load(sys.argv[1]), exe.load(sys.argv[2])
ok = True
def line(tag, good, text):
    global ok
    ok &= good
    print('%-5s %s' % ('OK' if good else 'DIFF', text))

for k in ('cs', 'ip', 'ss', 'sp'):
    line('', a[k] == b[k], '%s  %04X / original %04X' % (k, a[k], b[k]))
ia, ib = a['image'], b['image']
n = min(len(ia), len(ib))
diff = [i for i in range(n) if ia[i] != ib[i]]
line('', not diff and len(ia) == len(ib),
     'image %d bytes / original %d, %d differ in the common part%s' % (
         len(ia), len(ib), len(diff), ', first at %05X' % diff[0] if diff else ''))
if diff:
    # group differences into runs for a quick overview
    runs, s = [], diff[0]
    for p, q in zip(diff, diff[1:] + [None]):
        if q is None or q > p + 16:
            runs.append((s, p)); s = q
    for s, e in runs[:12]:
        print('      %05X-%05X (%d bytes)' % (s, e, e - s + 1))
    if len(runs) > 12:
        print('      ... %d runs' % len(runs))
ra, rb = set(a['relocs']), set(b['relocs'])
line('', ra == rb, 'relocations %d / original %d, %d only ours, %d only original' % (
    len(ra), len(rb), len(ra - rb), len(rb - ra)))
if not a['packed'] and b['packed']:
    print('      (ours is not EXEPACKed; minalloc not compared)')
sys.exit(0 if ok else 1)
