#!/usr/bin/env python3
"""
annotate.py -- disassemble part of the RFTS.EXE image with symbol names.

  annotate.py SEG:OFF [SEG:OFF ...]     one function each (until retf/ret,
                                        or the next known entry point)
  annotate.py --range IMGSTART IMGEND   raw range (hex image offsets)

Far calls resolve via maps/symbols.txt; [0xNNNN] memory operands are
labelled as DGROUP offsets (ds = DGROUP in medium model). Needs capstone
(compiler/venv/bin/python).
"""
import os
import re
import struct
import sys

import capstone

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, '..', '..')
IMAGE = os.environ.get('IMAGE', os.path.join(ROOT, 'compiler', 'rfts.unpacked.bin'))
DG = 0x233C0


def load_syms():
    syms = {}
    for line in open(os.path.join(HERE, '..', 'maps', 'symbols.txt')):
        line = line.split(';')[0].strip()
        if not line or line.startswith('#'):
            continue
        a, n = line.split()[:2]
        s, o = a.split(':')
        syms[(int(s, 16), int(o, 16))] = n
    return syms


def fmt(ins, syms, seg):
    op = ins.op_str
    if ins.mnemonic == 'lcall':
        m = re.match(r'0x([0-9a-f]+), 0x([0-9a-f]+)', op)
        if m:
            k = (int(m.group(1), 16), int(m.group(2), 16))
            op = syms.get(k, f'{k[0]:04X}:{k[1]:04X}')
    elif ins.mnemonic == 'call' and op.startswith('0x'):
        k = (seg, int(op, 16))
        op = syms.get(k, f'near {k[1]:04X}')
    else:
        def dg(m):
            off = int(m.group(1), 16)
            name = syms.get((0xDDDD, off))
            return f'[{name or f"DG:{off:04X}"}]'
        op = re.sub(r'\[0x([0-9a-f]+)\]', dg, op)
    return f'{ins.mnemonic} {op}'


def fpemu(code):
    """MSC floating-point emulator calls (INT 34h-3Bh = ESC D8-DF opcodes,
    INT 3Dh = FWAIT) back into 8087 instructions so they disassemble; the
    length is unchanged (CD xx -> 9B Dx). Walks instruction by instruction
    so that CD bytes inside other instructions are left alone."""
    code = bytearray(code)
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)
    i = 0
    while i < len(code) - 1:
        ins = next(md.disasm(bytes(code[i:i + 16]), i, 1), None)
        if ins is None:
            i += 1
            continue
        if code[i] == 0xCD and 0x34 <= code[i + 1] <= 0x3B:
            code[i], code[i + 1] = 0x9B, 0xD8 + code[i + 1] - 0x34
            continue                      # decode the FP instruction next
        if code[i] == 0xCD and code[i + 1] == 0x3D:
            code[i], code[i + 1] = 0x90, 0x9B
        i += ins.size
    return bytes(code)


def func(image, seg, off, syms, entries):
    base = seg * 16
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)
    nxt = min([o for s, o in entries if s == seg and o > off] + [off + 0x2000])
    code = fpemu(image[base + off:base + nxt])
    name = syms.get((seg, off), f'f_{seg:04X}_{off:04X}')
    print(f'; ---- {seg:04X}:{off:04X}  {name}   (image {base + off:05X}, {nxt - off} bytes)')
    for ins in md.disasm(code, off):
        print(f'  {ins.address:04X}  {ins.bytes.hex():14s} {fmt(ins, syms, seg)}')


def main():
    image = open(IMAGE, 'rb').read()
    syms = load_syms()
    # entry points: all far-call targets + known symbols
    entries = set(k for k in syms if k[0] != 0xDDDD)
    for i in range(len(image) - 5):
        if image[i] == 0x9A:
            o, s = struct.unpack_from('<HH', image, i + 1)
            entries.add((s, o))
    for m in re.finditer(rb'\x55\x8b\xec(\xb8..|\x33\xc0)\x9a\x28\x09\xcd\x1c', image, re.S):
        p = m.start()
        # attribute prologue to the enclosing segment of the nearest entry
        for s, o in entries:
            if s * 16 <= p < s * 16 + 0x10000 and s * 16 + o == p:
                break
        else:
            segs = sorted({s for s, _ in entries if s * 16 <= p})
            if segs:
                entries.add((segs[-1], p - segs[-1] * 16))
    args = sys.argv[1:]
    if args and args[0] == '--seg':
        # --seg SEG ENDIMG : every entry point of segment SEG below image ENDIMG
        sg, end = int(args[1], 16), int(args[2], 16)
        offs = sorted(o for s2, o in entries if s2 == sg and sg * 16 + o < end)
        for o in offs:
            func(image, sg, o, syms, entries | {(sg, (end - sg * 16))})
        return
    if args and args[0] == '--range':
        a, b = int(args[1], 16), int(args[2], 16)
        md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)
        for ins in md.disasm(image[a:b], a):
            print(f'  {ins.address:05X}  {ins.bytes.hex():14s} {fmt(ins, syms, 0)}')
        return
    for a in args:
        s, o = a.split(':')
        func(image, int(s, 16), int(o, 16), syms, entries)


if __name__ == '__main__':
    main()
