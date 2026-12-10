#!/usr/bin/env python3
"""
omf.py -- read Intel/Microsoft OMF object files (.OBJ) and libraries (.LIB)
as produced by MSC 4.0 / MASM, and match their code against the RFTS.EXE
load image.

Every byte covered by a FIXUPP record (far call targets, segment bases,
DGROUP offsets ...) is *masked*: the linker fills it in, so it cannot be
compared before linking. All other bytes must match exactly.

Usage:
  omf.py dump  FILE.OBJ|FILE.LIB                 list modules, segments, publics
  omf.py match IMAGE.bin FILE.OBJ|LIB [...]      find each module's code in the image
  omf.py verify IMAGE.bin FILE.OBJ HEXADDR [-v]  compare a compiled module at its known address
"""
import struct
import sys


def _idx(d, p):
    b = d[p]
    if b & 0x80:
        return ((b & 0x7F) << 8) | d[p + 1], p + 2
    return b, p + 1


class Segment:
    def __init__(self, name, cls, length):
        self.name, self.cls, self.length = name, cls, length
        self.data = bytearray(length)
        self.mask = bytearray(length)      # 1 = defined byte, 2 = fixup (don't compare)
        self.publics = []                  # (name, offset)
        self.fixups = []

    def __repr__(self):
        return f'<{self.name}/{self.cls} {self.length}B>'


class Module:
    def __init__(self):
        self.name = None
        self.lnames = [None]
        self.segs = [None]
        self.groups = [None]
        self.externs = [None]
        self.comments = []


FIX_LEN = {0: 1, 1: 2, 2: 2, 3: 4, 4: 1, 5: 2}


def parse_module(d, p):
    """Parse one module starting at d[p]. Returns (Module, position after MODEND)."""
    m = Module()
    last = None  # (seg, base offset, positions written) for FIXUPP
    frame_threads, target_threads = {}, {}
    while p < len(d):
        typ = d[p]
        ln = struct.unpack_from('<H', d, p + 1)[0]
        body = d[p + 3:p + 3 + ln - 1]
        p += 3 + ln
        if typ == 0x80:                                   # THEADR
            m.name = body[1:1 + body[0]].decode('latin1')
        elif typ == 0x88:                                 # COMENT
            m.comments.append(bytes(body[2:]))
        elif typ == 0x96:                                 # LNAMES
            q = 0
            while q < len(body):
                n = body[q]
                m.lnames.append(body[q + 1:q + 1 + n].decode('latin1'))
                q += 1 + n
        elif typ == 0x98:                                 # SEGDEF
            acbp = body[0]
            q = 1
            if (acbp >> 5) == 0:
                q += 3
            length = struct.unpack_from('<H', body, q)[0]
            if acbp & 2 and length == 0:
                length = 0x10000
            q += 2
            ni, q = _idx(body, q)
            ci, q = _idx(body, q)
            m.segs.append(Segment(m.lnames[ni], m.lnames[ci], length))
        elif typ == 0x9A:                                 # GRPDEF
            gi, q = _idx(body, 0)
            m.groups.append(m.lnames[gi])
        elif typ == 0x8C:                                 # EXTDEF
            q = 0
            while q < len(body):
                n = body[q]
                name = body[q + 1:q + 1 + n].decode('latin1')
                q += 1 + n
                _, q = _idx(body, q)
                m.externs.append(name)
        elif typ == 0xB0:                                 # COMDEF (tentative
            q = 0                                         # definitions): these
            while q < len(body):                          # count as externals
                n = body[q]
                name = body[q + 1:q + 1 + n].decode('latin1')
                q += 1 + n
                _, q = _idx(body, q)
                kind = body[q]
                q += 1
                for _ in range(2 if kind == 0x61 else 1):  # FAR: count, size
                    b = body[q]
                    q += 1 + {0x81: 2, 0x84: 3, 0x88: 4}.get(b, 0)
                m.externs.append(name)
        elif typ in (0x90, 0x91):                         # PUBDEF
            gi, q = _idx(body, 0)
            si, q = _idx(body, q)
            if si == 0:
                q += 2
            while q < len(body):
                n = body[q]
                name = body[q + 1:q + 1 + n].decode('latin1')
                q += 1 + n
                off = struct.unpack_from('<H', body, q)[0]
                q += 2
                _, q = _idx(body, q)
                if si:
                    m.segs[si].publics.append((name, off))
        elif typ == 0xA0:                                 # LEDATA
            si, q = _idx(body, 0)
            off = struct.unpack_from('<H', body, q)[0]
            data = body[q + 2:]
            seg = m.segs[si]
            seg.data[off:off + len(data)] = data
            for i in range(len(data)):
                seg.mask[off + i] = 1
            last = (seg, off)
        elif typ == 0xA2:                                 # LIDATA
            si, q = _idx(body, 0)
            off = struct.unpack_from('<H', body, q)[0]
            q += 2
            out = bytearray()

            def block(q):
                rep, cnt = struct.unpack_from('<HH', body, q)
                q += 4
                if cnt == 0:
                    n = body[q]
                    content = body[q + 1:q + 1 + n]
                    q += 1 + n
                else:
                    content = bytearray()
                    for _ in range(cnt):
                        c, q = block(q)
                        content += c
                return bytes(content) * rep, q
            while q < len(body):
                c, q = block(q)
                out += c
            seg = m.segs[si]
            seg.data[off:off + len(out)] = out
            for i in range(len(out)):
                seg.mask[off + i] = 1
            last = None  # fixups on LIDATA are rare in this code; ignored
        elif typ == 0x9C:                                 # FIXUPP
            q = 0
            while q < len(body):
                b = body[q]
                if not (b & 0x80):                        # THREAD
                    is_frame = bool(b & 0x40)
                    method = (b >> 2) & 7
                    num = b & 3
                    q += 1
                    datum = None
                    if method < 3:
                        datum, q = _idx(body, q)
                    elif not is_frame and method == 3:
                        q += 2
                    (frame_threads if is_frame else target_threads)[num] = (method, datum)
                    continue
                locat = (b << 8) | body[q + 1]
                q += 2
                loc = (locat >> 10) & 0x0F
                seg_rel = bool(locat & 0x4000)
                drec = locat & 0x3FF
                fixdat = body[q]
                q += 1
                if fixdat & 0x80:
                    fm, fd = frame_threads.get((fixdat >> 4) & 3, (None, None))
                else:
                    fm = (fixdat >> 4) & 7
                    fd = None
                    if fm < 3:
                        fd, q = _idx(body, q)
                if fixdat & 0x08:
                    tm, td = target_threads.get(fixdat & 3, (None, None))
                    tm = (tm or 0) & 3
                else:
                    tm = fixdat & 3
                    td, q = _idx(body, q)
                disp = 0
                if not fixdat & 0x04:
                    disp = struct.unpack_from('<H', body, q)[0]
                    q += 2
                if last:
                    seg, base = last
                    pos = base + drec
                    n = FIX_LEN.get(loc, 2)
                    addend = int.from_bytes(bytes(seg.data[pos:pos + min(n, 2)]), 'little')
                    seg.fixups.append(dict(pos=pos, loc=loc, seg_rel=seg_rel, frame=(fm, fd),
                                           tm=tm, td=td, disp=disp, addend=addend))
                    for i in range(n):
                        if pos + i < seg.length:
                            seg.mask[pos + i] = 2
        elif typ in (0x8A, 0x8B):                         # MODEND
            return m, p
    return m, p


def read_file(path):
    d = open(path, 'rb').read()
    mods = []
    if d[0] == 0xF0:                                      # library
        page = struct.unpack_from('<H', d, 1)[0] + 3
        p = page
        while p < len(d) and d[p] == 0x80:
            m, p = parse_module(d, p)
            mods.append(m)
            p = (p + page - 1) // page * page
    else:
        p = 0
        while p < len(d) and d[p] == 0x80:
            m, p = parse_module(d, p)
            mods.append(m)
    return mods


DG_PARA = 0x233C


def load_symbols(here=None):
    """Code symbols from maps/symbols.txt (SEG:OFF name; DDDD = DGROUP data)
    plus data symbols from include/rfts.h comments ("DGROUP:XXXX")."""
    import os
    import re
    here = here or os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
    syms = {}
    for line in open(os.path.join(here, 'maps', 'symbols.txt')):
        line = line.split(';')[0].strip()
        if line and not line.startswith('#'):
            a, n = line.split()[:2]
            sg, o = a.split(':')
            syms[n] = (int(sg, 16), int(o, 16))
    for m in re.finditer(r'^extern[^;]*?\b(\w+)((?:\[[^\]]*\])*);\s*/\*\s*DGROUP:([0-9A-Fa-f]{4})',
                         open(os.path.join(here, 'include', 'rfts.h')).read(), re.M):
        syms[m.group(1)] = (0xDDDD, int(m.group(3), 16))
    # globals defined in the modules (main.c, newgame.c, globals.c ...)
    import glob
    for f in glob.glob(os.path.join(here, 'src', '*.c')):
        for m in re.finditer(r'^(?:[A-Za-z_][\w ]*?[\s*]+)(g_\w+)(?:\[[^\]]*\])*\s*;\s*/\*\s*DGROUP:([0-9A-Fa-f]{4})',
                             open(f).read(), re.M):
            syms.setdefault(m.group(1), (0xDDDD, int(m.group(2), 16)))
    return syms


def lookup(syms, name):
    for n in (name, name[1:] if name.startswith('_') else None):
        if n and n in syms:
            return syms[n]
    return None


# Floating-point emulator fixups: absolute constants that LINK adds to the
# FWAIT/ESC bytes MSC emits, turning them into INT 34h-3Dh calls of the
# emulator (values from the MSC runtime's emulator.inc).
FP_FIXUPS = {'FIWRQQ': 0xA23D, 'FIDRQQ': 0x5C32, 'FIERQQ': 0x1632, 'FISRQQ': 0x0632,
             'FJSRQQ': 0x8000, 'FIARQQ': 0xFE32, 'FJARQQ': 0x4000, 'FICRQQ': 0x0E32,
             'FJCRQQ': 0xC000}


def check_fixups(image, m, seg, base, syms, code_seg):
    """Resolve every fixup of code segment seg (placed at image offset base,
    frame paragraph code_seg) and compare with what the linker put in the
    image. Data segments of the module (_DATA, CONST) are located from the
    references to them and compared whole. Returns a list of problem
    strings (empty = all references agree)."""
    probs = []
    w = lambda p: struct.unpack_from('<H', image, base + p)[0]
    dbase = {}                      # data segment index -> DGROUP offset
    for f in seg.fixups:
        pos, loc, add = f['pos'], f['loc'], f['addend'] + f['disp']
        tm, td = f['tm'], f['td']
        if tm == 2 and m.externs[td] in FP_FIXUPS:
            ours = struct.unpack_from('<H', bytes(seg.data), pos)[0]
            v = (ours + FP_FIXUPS[m.externs[td]]) & 0xFFFF
            if w(pos) != v:
                probs.append(f'+{pos:04X} {m.externs[td]}: image has {w(pos):04X}, expected {v:04X}')
            continue
        if tm == 2:
            name = m.externs[td]
            t = lookup(syms, name)
            if t is None:
                got = (f'{w(pos + 2):04X}:{w(pos):04X}' if loc == 3 else f'{w(pos):04X}')
                probs.append(f'+{pos:04X} {name}: unknown symbol (image has {got})')
                continue
            tseg, toff = t
            if tseg == 0xDDDD:
                tseg = DG_PARA
            want = {3: [(0, (toff + add) & 0xFFFF), (2, tseg)], 1: [(0, (toff + add) & 0xFFFF)],
                    5: [(0, (toff + add) & 0xFFFF)], 2: [(0, tseg)]}.get(loc, [])
            for d, v in want:
                if w(pos + d) != v:
                    probs.append(f'+{pos:04X} {name}: image has {w(pos + d):04X}, expected {v:04X}')
        elif tm == 0 and not f['seg_rel'] and m.segs[td].cls == 'CODE' and loc == 1:
            # self-relative (MASM: near call or jump to a label in this segment)
            v = (add - (pos + 2)) & 0xFFFF
            if w(pos) != v:
                probs.append(f'+{pos:04X} {m.segs[td].name}+{add:X} (relative): image has {w(pos):04X}, expected {v:04X}')
        elif tm == 0:
            ts = m.segs[td]
            if ts.cls == 'CODE':
                want = {3: [(0, (base - code_seg * 16 + add) & 0xFFFF), (2, code_seg)],
                        1: [(0, (base - code_seg * 16 + add) & 0xFFFF)], 2: [(0, code_seg)]}.get(loc, [])
                for d, v in want:
                    if w(pos + d) != v:
                        probs.append(f'+{pos:04X} {ts.name}+{add:X}: image has {w(pos + d):04X}, expected {v:04X}')
            elif loc in (1, 5):
                # data in our _DATA/CONST: where the segment must be, from
                # this reference; all references must agree
                b = (w(pos) - add) & 0xFFFF
                if dbase.setdefault(td, b) != b:
                    probs.append(f'+{pos:04X} {ts.name}+{add:X}: places segment at {b:04X}, '
                                 f'other references at {dbase[td]:04X}')
        elif tm == 1 and loc == 2:
            if w(pos) != DG_PARA:
                probs.append(f'+{pos:04X} DGROUP: image has {w(pos):04X}')
    for td, b in dbase.items():
        ts = m.segs[td]
        if ts.cls == 'BSS':             # no contents; all references agreed on b
            print(f'      {ts.name}: {ts.length} bytes at DGROUP:{b:04X}')
            continue
        ours = bytearray(ts.data[:ts.length])
        dg = DG_PARA * 16 + b
        theirs = image[dg:dg + len(ours)]
        # relocate pointers stored in the data (initialised char *x[] etc.)
        for f in ts.fixups:
            pos, loc, add = f['pos'], f['loc'], f['addend'] + f['disp']
            v = None
            if f['tm'] == 0 and f['td'] in dbase and loc in (1, 5):
                v = dbase[f['td']] + add
            elif f['tm'] == 0 and m.segs[f['td']] is seg and loc in (1, 5):
                v = (base - code_seg * 16 + add) & 0xFFFF   # near pointer into this code
            elif f['tm'] == 2 and loc in (1, 5):
                t = lookup(syms, m.externs[f['td']])
                if t and t[0] == 0xDDDD:
                    v = t[1] + add
            if v is None:
                probs.append(f'{ts.name}+{pos:X}: cannot resolve data fixup')
                ours[pos:pos + 2] = theirs[pos:pos + 2]
            else:
                struct.pack_into('<H', ours, pos, v & 0xFFFF)
        ours = bytes(ours)
        if ours != theirs:
            k = next(i for i in range(len(ours)) if ours[i] != theirs[i])
            probs.append(f'{ts.name} at DGROUP:{b:04X} ({len(ours)} bytes) differs at +{k:X}: '
                         f'{ours[k:k + 8].hex()} vs image {theirs[k:k + 8].hex()}')
        else:
            print(f'      {ts.name}: {len(ours)} bytes identical at DGROUP:{b:04X}')
    return probs


def masked_find(image, seg, lo=0, hi=None):
    """All image offsets where seg's defined, non-fixup bytes match exactly."""
    hi = len(image) if hi is None else hi
    n = seg.length
    # anchor: longest run of comparable bytes
    best, cur, start = (0, 0), 0, 0
    for i in range(n):
        if seg.mask[i] == 1:
            if cur == 0:
                start = i
            cur += 1
            if cur > best[1]:
                best = (start, cur)
        else:
            cur = 0
    a_off, a_len = best
    if a_len < 6:
        return []
    anchor = bytes(seg.data[a_off:a_off + a_len])
    hits = []
    pos = image.find(anchor, lo)
    while 0 <= pos < hi:
        base = pos - a_off
        if base >= 0 and base + n <= len(image):
            ok = all(seg.mask[i] != 1 or image[base + i] == seg.data[i] for i in range(n))
            if ok:
                hits.append(base)
        pos = image.find(anchor, pos + 1)
    return hits


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        return 1
    cmd = sys.argv[1]
    if cmd == 'dump':
        for m in read_file(sys.argv[2]):
            print(m.name)
            for s in m.segs[1:]:
                pubs = ', '.join(f'{n}@{o:04X}' for n, o in s.publics)
                print(f'   {s.name:12s} {s.cls:8s} {s.length:6d}  {pubs}')
    elif cmd == 'match':
        image = open(sys.argv[2], 'rb').read()
        total = found = 0
        for path in sys.argv[3:]:
            for m in read_file(path):
                for s in m.segs[1:]:
                    if s.cls != 'CODE' or s.length < 8:
                        continue
                    total += 1
                    hits = masked_find(image, s)
                    if len(hits) == 1:
                        found += 1
                        pubs = ' '.join(f'{n}={hits[0] + o:05X}' for n, o in s.publics)
                        print(f'MATCH  {hits[0]:05X}  {m.name:12s} {s.length:5d}B  {pubs}')
                    elif len(hits) > 1:
                        print(f'MULTI  {",".join(f"{h:05X}" for h in hits[:4])}  {m.name}')
        print(f'# {found} of {total} code segments matched exactly (fixups masked)', file=sys.stderr)
    elif cmd == 'funcs':
        # funcs IMAGE OBJ SYMBOLS [-v] : compare each public function at the
        # address that maps/symbols.txt gives for its name (SEG:OFF).
        image = open(sys.argv[2], 'rb').read()
        addr = {}
        for line in open(sys.argv[4]):
            line = line.split(';')[0].strip()
            if line and not line.startswith('#'):
                a, n = line.split()[:2]
                s, o = a.split(':')
                addr[n] = int(s, 16) * 16 + int(o, 16)
        status = 0
        ok = bad = 0
        for m in read_file(sys.argv[3]):
            for s in m.segs[1:]:
                if s.cls != 'CODE' or not s.length:
                    continue
                pubs = sorted(s.publics, key=lambda x: x[1])
                for k, (name, off) in enumerate(pubs):
                    end = pubs[k + 1][1] if k + 1 < len(pubs) else s.length
                    c = name[1:] if name.startswith('_') else name
                    if c not in addr:
                        print(f'??    {c}: not in symbols.txt')
                        status = 1
                        continue
                    base = addr[c] - off
                    diffs = [i for i in range(off, end) if s.mask[i] == 1 and image[base + i] != s.data[i]]
                    if not diffs:
                        ok += 1
                        print(f'ok    {c:24s} {end - off:5d} bytes')
                    else:
                        bad += 1
                        status = 1
                        i = diffs[0]
                        print(f'BAD   {c:24s} {end - off:5d} bytes, {len(diffs)} diffs, first at +{i - off:04X}')
                        if '-v' in sys.argv:
                            lo = max(off, i - 6)
                            print('        want', image[base + lo:base + i + 10].hex(' '))
                            print('        got ', bytes(s.data[lo:i + 10]).hex(' '))
        print(f'# {ok} ok, {bad} differ', file=sys.stderr)
        return status
    elif cmd == 'verify':
        # verify IMAGE OBJ HEXADDR : compare the OBJ's code segment at a known image address
        image = open(sys.argv[2], 'rb').read()
        base = int(sys.argv[4], 16)
        status = 0
        for m in read_file(sys.argv[3]):
            for s in m.segs[1:]:
                if s.cls != 'CODE' or not s.length:
                    continue
                diffs = [i for i in range(s.length) if s.mask[i] == 1 and image[base + i] != s.data[i]]
                fix = sum(1 for i in range(s.length) if s.mask[i] == 2)
                pubs = sorted(s.publics, key=lambda x: x[1])
                syms = load_symbols()
                first = min(s.publics, key=lambda x: x[1]) if s.publics else None
                cs = (syms.get(first[0].lstrip('_'), (base // 16, 0))[0]) if first else base // 16
                probs = check_fixups(image, m, s, base, syms, cs)
                unknown = [p for p in probs if 'unknown symbol' in p]
                wrong = [p for p in probs if 'unknown symbol' not in p]
                for p in probs:
                    print('      ' + ('?    ' if 'unknown' in p else 'REF  ') + p)
                if wrong:
                    status = 1
                if not diffs:
                    print(f'{"OK  " if not wrong else "REFS"}  {m.name} {s.name}: {s.length} bytes identical, '
                          f'{len(s.fixups) - len(probs)}/{len(s.fixups)} references resolved'
                          f'{f", {len(unknown)} unknown" if unknown else ""}{f", {len(wrong)} WRONG" if wrong else ""} at {base:05X}')
                else:
                    status = 1
                    print(f'DIFF  {m.name} {s.name}: {len(diffs)} differing bytes, first at +{diffs[0]:04X} (image {base + diffs[0]:05X})')
                    for name, off in pubs:
                        end = next((o for n, o in pubs if o > off), s.length)
                        bad = [i for i in diffs if off <= i < end]
                        print(f'      {"ok  " if not bad else "BAD "} {name:24s} +{off:04X}..{end:04X}' + (f'  {len(bad)} diffs' if bad else ''))
                    if len(sys.argv) > 5:
                        i = diffs[0]
                        lo = max(0, i - 8)
                        print('      want', image[base + lo:base + i + 8].hex(' '))
                        print('      got ', bytes(s.data[lo:i + 8]).hex(' '))
        return status
    return 0


if __name__ == '__main__':
    sys.exit(main())
