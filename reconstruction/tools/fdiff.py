#!/usr/bin/env python3
"""fdiff.py OBJ FUNC -- side-by-side disassembly: compiled function vs the
original (address from maps/symbols.txt). Run with compiler/venv/bin/python."""
import difflib, os, sys
import capstone
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import omf
HERE = os.path.dirname(os.path.abspath(__file__))
img = open(os.path.join(HERE, '..', '..', 'compiler', 'rfts.unpacked.bin'), 'rb').read()
addr = {}
for line in open(os.path.join(HERE, '..', 'maps', 'symbols.txt')):
    line = line.split(';')[0].strip()
    if line and not line.startswith('#'):
        a, n = line.split()[:2]; s, o = a.split(':'); addr[n] = int(s, 16) * 16 + int(o, 16)
name = sys.argv[2]
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)
import re
def norm(ins):
    m, op = ins.mnemonic, ins.op_str
    if m == 'lcall' and op.startswith('0x') or m == 'lcall' and op.startswith('0,'):
        op = '<far>'
    elif m.startswith('j') or m == 'call':
        op = '<target>' if op.startswith('0x') else op
    op = re.sub(r'\[0x[0-9a-f]+\]|\[0\]', '[<dg>]', op)
    return f'{m} {op}'
for m in omf.read_file(sys.argv[1]):
    for s in m.segs[1:]:
        if s.cls != 'CODE': continue
        p = sorted(s.publics, key=lambda x: x[1]) + [('end', s.length)]
        for (n, o), (_, e) in zip(p, p[1:]):
            if n.lstrip('_') != name: continue
            got = [f'{i.address:04X} ' + norm(i) for i in md.disasm(bytes(s.data[o:e]), 0)]
            base = addr[name]
            want = [f'{i.address:04X} ' + norm(i) for i in md.disasm(img[base:base + (e - o) + 64], 0)]
            want = want[:len(got) + 8]
            strip = lambda L: [x[5:] for x in L]
            g, w = strip(got), strip(want)
            for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, w, g, autojunk=False).get_opcodes():
                if tag == 'equal':
                    continue
                print(f'--- {tag}: original {want[i1][:4] if i1 < len(want) else "end"} / ours {got[j1][:4] if j1 < len(got) else "end"}')
                for x in want[i1:i2]: print('   -', x)
                for x in got[j1:j2]: print('   +', x)
