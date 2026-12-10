#!/usr/bin/env python3
"""asmgen.py OUT.ASM -- first draft of the hand-written assembly of segment
0F96 (0F96:1C63-30AF), its _DATA (DGROUP 0FD2-10BD) and its two far data
segments, disassembled from the original image as MASM source.

Bootstrap only: src/asm.asm was made with this and then edited by hand.
Needs capstone (compiler/venv/bin/python).

  DB      instructions at these offsets are written as db (MASM would encode
          them differently); found by tools/asmfit.py
  NEARJ   jmp at these offsets is a near (E9) jump to a target in short range
"""
import os, re, struct, sys
from capstone import Cs, CS_ARCH_X86, CS_MODE_16
from capstone.x86 import X86_GRP_JUMP, X86_GRP_CALL, X86_OP_IMM

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import exe, omf, commons

R = os.path.join(HERE, '..')
B = 0xF960                       # image offset of segment 0F96
LO, CO, HI = 0x1C63, 0x1C73, 0x30B0
DLO, DHI = 0x0FD2, 0x10BE        # the module's _DATA in DGROUP
DG = 0x233C0
FAR = {0x217E: ('ASM_BUF', 0x1000), 0x227E: ('ASM_TAB', 0x0AB0)}
LIB = {0x1A6A: '_psp'}         # (without the C underscore)          # C runtime variables (from the link map)
CODEDATA = {0x2B42: 'dw', 0x2B44: 'db'}   # variables kept in the code segment
OFFSETS = {0x2A31, 0x2699}
LOOPS = {'loop', 'loope', 'loopne', 'jcxz'}       # instructions whose immediate is a code offset


def hx(v, w=0):
    s = '%X' % v
    if w:
        s = s.rjust(w, '0')
    return ('0' + s if s[0] in 'ABCDEF' else s) + 'h' if v > 9 else str(v)


def main(out, nodb=(), nearj=()):
    e = exe.load(os.path.join(R, '..', 'game', 'RFTS.EXE'))
    img = e['image']
    relocs = {r - B for r in e['relocs'] if B + LO <= r < B + HI}
    syms = omf.load_symbols(R)
    pubs = {o: n for n, (s, o) in syms.items() if s == 0x0F96 and o >= LO}
    farpubs = {o: n for n, (s, o) in syms.items() if s != 0xDDDD and s != 0x0F96}
    data = {o: n for n, (s, o) in syms.items() if s == 0xDDDD}
    data.update(LIB)
    lay = [(d['addr'], d['size'], d['name']) for d in commons.layout() if not d.get('filler')]

    md = Cs(CS_ARCH_X86, CS_MODE_16)
    md.detail = True
    tab = [img[DG + a] | img[DG + a + 1] << 8 for a in range(0x0FEB, 0x0FFB, 2)]
    # recursive descent from the public entries, the jump table, the handler
    todo = list(pubs) + tab + [0x2A49]
    seen = {}
    labels = set(tab) | {0x2A49}
    while todo:
        o = todo.pop()
        while CO <= o < HI and o not in seen:
            i = next(md.disasm(bytes(img[B + o:B + o + 8]), o))
            seen[o] = i
            g = set(i.groups)
            if (X86_GRP_JUMP in g or X86_GRP_CALL in g or i.mnemonic in LOOPS) \
                    and i.operands[0].type == X86_OP_IMM and i.mnemonic != 'lcall':
                labels.add(i.operands[0].imm)
                todo.append(i.operands[0].imm)
            if i.mnemonic in ('ret', 'retf', 'iret', 'jmp', 'ljmp'):
                break
            o += i.size
    # dead code after the reached code: decode it linearly too
    o = CO
    while o < HI:
        if o in seen:
            o += seen[o].size
            continue
        if o in CODEDATA:
            o += 2 if CODEDATA[o] == 'dw' else 1
            continue
        i = next(md.disasm(bytes(img[B + o:B + o + 8]), o))
        seen[o] = i
        o += i.size

    externs = {}           # name -> type
    owndata = set()        # referenced offsets in _DATA

    def dname(a, size='byte'):
        if DLO <= a < DHI:
            owndata.add(a)
            return 'D%04X' % a
        if a in data:
            n = '_' + data[a]
            externs.setdefault(n, size)
            return n
        for x, s, n in lay:
            if x < a < x + s:
                externs.setdefault('_' + n, size)
                return '_%s+%d' % (n, a - x)
        raise SystemExit('no name for DGROUP:%04X' % a)

    def lab(t):
        return '_' + pubs[t] if t in pubs else 'L%04X' % t

    def operand(s, i):
        size = 'word' if 'word ptr' in s else 'byte'
        cs = 'cs:[' in s
        def mem(m):
            a = int(m.group(1), 16)
            if cs:
                return 'C%04X' % a
            return dname(a, size)
        s = re.sub(r'cs:\[0x([0-9a-f]+)\]', mem, s)
        s = re.sub(r'(?<![:\w])\[0x([0-9a-f]+)\]', mem, s)
        s = re.sub(r'([es]s|ds):\[0x([0-9a-f]+)\]', lambda m: '%s:%s' % (m.group(1), hx(int(m.group(2), 16))), s)
        s = re.sub(r'\[([^\]]*)\]', lambda m: '[' + m.group(1).replace(' ', '') + ']', s)
        s = re.sub(r'0x([0-9a-f]+)', lambda m: hx(int(m.group(1), 16)), s)
        s = re.sub(r', ptr ', ', dword ptr ', s)          # les/lds: "ptr [..]"
        s = s.replace(' ptr ', ' ptr ')
        return s

    lines = []
    def emit(t=''):
        lines.append(t)

    STR = {'movsb', 'movsw', 'stosb', 'stosw', 'lodsb', 'lodsw', 'scasb', 'scasw', 'cmpsb', 'cmpsw'}

    def ins_text(i):
        o = i.address
        b = bytes(img[B + o:B + o + i.size])
        mn, ops = i.mnemonic, i.op_str
        has_reloc = any(o < r < o + i.size for r in relocs)
        if o in nodb:
            return None
        if mn == 'lcall':
            seg, off = [int(x, 16) for x in ops.split(', ')]
            if seg == 0x0F96:
                return 'call\tfar ptr %s' % lab(off)
            n = '_' + farpubs[off] if off in farpubs else None
            for nn, (s, oo) in syms.items():
                if (s, oo) == (seg, off):
                    n = nn if nn.startswith('_') else '_' + nn
            externs[n] = 'far'
            return 'call\t%s' % n
        if has_reloc:
            m = re.match(r'mov (\w+), 0x([0-9a-f]+)$', ops and (mn + ' ' + ops))
            v = img[B + o + i.size - 2] | img[B + o + i.size - 1] << 8
            if v in FAR:
                ops = re.sub(r'0x[0-9a-f]+$', 'seg ' + FAR[v][0], ops)
                return '%s\t%s' % (mn, operand(ops, i))
            raise SystemExit('reloc in %04X %s %s' % (o, mn, ops))
        g = set(i.groups)
        if (X86_GRP_JUMP in g or X86_GRP_CALL in g or mn in LOOPS) and i.operands[0].type == X86_OP_IMM:
            t = lab(i.operands[0].imm)
            if mn == 'jmp':
                if b[0] == 0xEB:
                    nop = bytes(img[B + o + 2:B + o + 3]) == b'\x90' and i.operands[0].imm > o
                    return 'jmp\t%s' % t if nop else 'jmp\tshort %s' % t
                if o in nearj:
                    return 'jmp\tnear ptr %s' % t
            return '%s\t%s' % (mn, t)
        if o in OFFSETS:
            return '%s\t%s' % (mn, re.sub(r'0x([0-9a-f]+)$', lambda m: 'offset ' + lab(int(m.group(1), 16)), ops))
        base = mn.split()[-1]
        if base in STR:
            pre = ' '.join(mn.split()[:-1])
            segs = re.findall(r'(\w\w):\[', ops)
            over = [s for s in segs if s not in ('es', 'ds')] or ([s for s in segs if s == 'es'] if base in ('lodsb', 'lodsw', 'movsb', 'movsw', 'cmpsb', 'cmpsw') and 'es:[si]' in ops else [])
            if over:
                return None
            return (pre + ' ' + base).strip()
        if mn in ('ret', 'retf') and not ops:
            return 'ret'                 # far or near from the PROC
        if mn == 'xlatb':
            return 'xlat\tbyte ptr cs:[bx]' if b[0] == 0x2E else 'xlat'
        if mn == 'xchg' and b[0] in (0x86, 0x87) and b[1] >= 0xC0:
            a, c = ops.split(', ')
            ops = c + ', ' + a
        if mn in ('ljmp',) or 'movd' in mn:
            return None
        txt = mn + ('\t' + operand(ops, i) if ops else '')
        return txt

    # forward jmp written without SHORT: MASM pads it with a nop itself
    padnop = {o + 2 for o, i in seen.items() if img[B + o] == 0xEB and img[B + o + 2] == 0x90
              and i.operands[0].imm > o and o + 2 in seen}
    # near subroutines: targets of near calls
    nearsubs = {i.operands[0].imm for i in seen.values() if i.mnemonic == 'call'
                and i.operands and i.operands[0].type == X86_OP_IMM}
    curproc = None
    body = []
    o = CO
    while o < HI:
        if o in CODEDATA:
            k = CODEDATA[o]
            n = 2 if k == 'dw' else 1
            v = img[B + o] | (img[B + o + 1] << 8 if n == 2 else 0)
            body.append(('C%04X\t%s\t%s' % (o, k, hx(v)), None))
            o += n
            continue
        i = seen[o]
        if o in pubs or o in nearsubs:
            if curproc:
                body.append(('%s\tendp' % curproc, None))
            curproc = lab(o)
            body.append(('', None))
            body.append(('; 0F96:%04X' % o, None))
            body.append(('%s\tproc\t%s' % (curproc, 'far' if o in pubs else 'near'), None))
        elif o in labels:
            body.append(('L%04X:' % o, None))
        if o in padnop:
            o += i.size
            continue
        t = ins_text(i)
        if t is None:
            bb = bytes(img[B + o:B + o + i.size])
            t = 'db\t%s\t; %s %s' % (', '.join(hx(x, 2) for x in bb), i.mnemonic, i.op_str)
        body.append(('\t' + t, o))
        o += i.size

    # ---- data
    dl = []
    for a in range(DLO, DHI):
        pass
    tabset = set(range(0x0FEB, 0x0FFB, 2))
    a = DLO
    dlines = []
    while a < DHI:
        if a in tabset:
            v = img[DG + a] | img[DG + a + 1] << 8
            dlines.append('D%04X\tdw\toffset %s' % (a, lab(v)) if a in owndata or a == 0x0FEB else '\tdw\toffset %s' % lab(v))
            a += 2
            continue
        if a in owndata:
            dlines.append('D%04X\tlabel\tbyte' % a)
        # bytes up to next label / table / 8 per line
        run = []
        while a < DHI and a not in tabset and (not run or a not in owndata) and len(run) < 8:
            run.append(img[DG + a]); a += 1
        dlines.append('\tdb\t' + ', '.join(hx(x, 2) for x in run))

    emit('; asm.asm -- the hand-written assembly of segment 0F96 (generated draft)')
    emit()
    emit('UTIL_TEXT\tsegment byte public \'CODE\'')
    emit('UTIL_TEXT\tends')
    emit('_DATA\tsegment word public \'DATA\'')
    for n, t in sorted(externs.items()):
        if t != 'far':
            emit('\textrn\t%s:%s' % (n, t))
    emit('_DATA\tends')
    emit('DGROUP\tgroup\t_DATA')
    emit()
    for n, t in sorted(externs.items()):
        if t == 'far':
            emit('\textrn\t%s:far' % n)
    for o in sorted(pubs):
        emit('\tpublic\t_%s' % pubs[o])
    emit()
    emit('_DATA\tsegment')
    lines.extend(dlines)
    emit('_DATA\tends')
    emit()
    for v, (n, ln) in sorted(FAR.items()):
        emit("%s\tsegment para 'FAR_DATA'" % n)
        fb = img[v * 16:v * 16 + ln]
        if not any(fb):
            emit('\tdb\t%s dup (0)' % hx(ln))
        else:
            for k in range(0, ln, 16):
                emit('\tdb\t' + ', '.join(hx(x, 2) for x in fb[k:k + 16]))
        emit('%s\tends' % n)
        emit()
    emit('UTIL_TEXT\tsegment')
    emit('\tassume\tcs:UTIL_TEXT, ds:DGROUP')
    emit()
    emit('; 0F96:1C63 -- pixel doubling table: 2 bits -> 4 bits')
    emit('L1C63\tdb\t' + ', '.join(hx(x, 2) for x in img[B + LO:B + LO + 8]))
    emit('\tdb\t' + ', '.join(hx(x, 2) for x in img[B + LO + 8:B + CO]))
    for t, o in body:
        lines.append(t)
    emit('%s\tendp' % curproc)
    emit()
    emit('UTIL_TEXT\tends')
    emit('\tend')
    open(out, 'w', newline='\r\n').write('\n'.join(lines) + '\n')


if __name__ == '__main__':
    args = sys.argv[1:]
    def lst(k):
        v = os.environ.get(k, '')
        return {int(x, 16) for x in v.split(',') if x}
    main(args[0], lst('DB'), lst('NEARJ'))
