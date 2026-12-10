#!/usr/bin/env python3
"""commons.py -- lay out the uninitialised globals (communal variables) the
way the original link did, and write

    maps/linknames.txt    readable name -> link name, where they differ
    src/globals.c         the definitions not made in main.c or newgame.c

Why: MSC 4.0 makes every uninitialised global a communal variable (COMDEF)
and LINK 3.05 gives them addresses in c_common in the order of its symbol
table: 256 hash buckets in ascending order, the newest symbol first within
a bucket. The bucket is the low byte of

    hash(name) = len(name) + sum((c | 0x20) << (i & 3) for i, c in name, i from 1)

(LINK.EXE 3.05 at image 0x2CAA; the walk at 0x2F3D). So the addresses in
the original depend on the original names, which are unknown. Our names are
readable; where a name falls in the wrong bucket, maps/linknames.txt gives
it a link name with a short suffix that lands in the right one, and
tools/objren.py renames it in the object files before linking. The library's
own communals (__bufout, __bufin) fix two buckets.

Addresses and types come from the declarations' "DGROUP:xxxx" comments in
include/rfts.h, src/main.c and src/newgame.c. Bytes between declared
variables become filler variables g_XXXX (unknown, never named in the C code).

    commons.py [--check]
"""
import itertools, os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
R = os.path.join(HERE, '..')

START, END = 0x1FA0, 0x6220            # c_common in the original; STACK at 6220
LIBRARY = {'__bufout': (0x2AEE, 512), '__bufin': (0x2F92, 512)}
SIZE = {'int': 2, 'unsigned': 2, 'char': 1, 'unsigned char': 1, 'long': 4,
        'ITEM': 16, 'EVENT': 8, 'POINT': 4, 'RECT': 8, 'WINDOW': 0x36, 'HEXPOS': 4,
        'STAR': 30, 'FLEET': 22, 'PLANET': 26, 'PLAYER': 22, 'PLAN': 42, 'AI': 26,
        'MARK': 6, 'COMBAT': 26}
DEFINED_IN = ('src/main.c', 'src/newgame.c')   # these define their own

def h(name):
    v = len(name)
    for i, c in enumerate(name, 1):
        v += (ord(c) | 0x20) << (i & 3)
    return v & 0xFF

DECL = re.compile(r'^(extern\s+)?((?:unsigned\s+)?[A-Za-z_]\w*)\s*(\*?)\s*(g_\w+)((?:\[[^\]]*\])*)\s*;'
                  r'[^\n]*?DGROUP:([0-9A-Fa-f]{4})', re.M)

def declarations():
    out = {}
    for f in ['include/rfts.h'] + list(DEFINED_IN):
        for m in DECL.finditer(open(os.path.join(R, f)).read()):
            ext, typ, ptr, name, dims, addr = m.groups()
            a = int(addr, 16)
            if not START <= a < END:
                continue
            d = out.setdefault(name, dict(name=name, addr=a, type=typ, ptr=ptr, dims=dims, own=None))
            if not ext and f in DEFINED_IN:
                d.update(own=f, type=typ, ptr=ptr, dims=dims)
    return out

def elem_size(d):
    return 2 if d['ptr'] else SIZE[d['type']]

def fixed_size(d):
    """size of a definition we cannot stretch (made in main.c / newgame.c)"""
    n = elem_size(d)
    for k in re.findall(r'\[(\d+)\]', d['dims']):
        n *= int(k)
    return n

def layout():
    decl = declarations()
    items = sorted(decl.values(), key=lambda d: d['addr'])
    for n, (a, s) in LIBRARY.items():
        items.append(dict(name=n, addr=a, size=s, lib=True))
    items.sort(key=lambda d: d['addr'])
    out = []
    for i, d in enumerate(items):
        nxt = items[i + 1]['addr'] if i + 1 < len(items) else END
        gap = nxt - d['addr']
        if d.get('lib'):
            size = d['size']
        elif d['own']:
            size = fixed_size(d)
        else:                                   # ours to define: fill what fits
            e = elem_size(d)
            inner = re.findall(r'\[(\d*)\]', d['dims'])
            per = e
            for k in inner[1:]:
                per *= int(k)
            if inner:                           # array: as many elements as fit
                cnt = gap // per
                d['dims'] = '[%d]' % cnt + ''.join('[%s]' % k for k in inner[1:])
                size = cnt * per
            else:
                size = e
        assert size <= gap, (d['name'], size, gap)
        d['size'] = size
        out.append(d)
        if size < gap:                          # unknown variable(s) in between
            a = d['addr'] + size
            out.append(dict(name='g_%04X' % a, addr=a, size=gap - size, type='char',
                            ptr='', dims='[%d]' % (gap - size), own=None, filler=True))
    return out

ALPHA = 'abcdefghijklmnopqrstuvwxyz0123456789_'

def assign(items):
    """link names with ascending buckets in address order.

    A filler normally takes the bucket of the variable after it: within a
    bucket the newest symbol comes first, and fillers are only ever seen in
    globals.c, which is linked last and defines them last."""
    lib = {d['addr']: h(d['name']) for d in items if d.get('lib')}
    shares = set()
    for i, d in enumerate(items):
        if d.get('filler') and i + 1 < len(items) and not items[i + 1].get('lib') \
                and not items[i + 1].get('filler'):
            shares.add(i)
    taken, names, bucket = set(), {}, {}
    prev = -1
    def suffixed(base):
        for n in (1, 2, 3):
            for t in itertools.product(ALPHA, repeat=n):
                yield base + '_' + ''.join(t)
    def pick(base, lo, hi, exact=None):
        """the readable name if its bucket fits (without using up more than
        a quarter of the free buckets), else the suffixed name with the
        lowest fitting bucket; with exact, a name in exactly that bucket"""
        if exact is not None:
            lo = hi = exact
        b = h(base)
        if base.upper() not in taken and lo <= b <= lo + (hi - lo) // 4:
            return b, base
        best = None
        for c in suffixed(base):
            b = h(c)
            if lo <= b <= hi and c.upper() not in taken and (best is None or b < best[0]):
                best = (b, c)
                if b == lo:
                    break
        return best
    for i, d in enumerate(items):
        if d.get('lib'):
            b = lib[d['addr']]
            assert b > prev, 'library bucket order broken at %s' % d['name']
            prev = b; names[d['name']] = d['name']; bucket[i] = b
            continue
        if i in shares:
            continue
        nlib = next((a for a in sorted(lib) if a > d['addr']), None)
        top = lib[nlib] if nlib else 256
        remaining = sum(1 for j in range(i + 1, len(items))
                        if not items[j].get('lib') and j not in shares
                        and (nlib is None or items[j]['addr'] < nlib))
        lo, hi = prev + 1, top - 1 - remaining
        assert lo <= hi, 'no room for %s (buckets %d..%d)' % (d['name'], lo, hi)
        r = pick('_' + d['name'], lo, hi)
        assert r, 'no name for %s in buckets %d..%d' % (d['name'], lo, hi)
        b, c = r
        prev = b; taken.add(c.upper()); names[d['name']] = c[1:]; bucket[i] = b
    for i in sorted(shares):
        r = pick('_' + items[i]['name'], 0, 0, exact=bucket[i + 1])
        assert r, items[i]['name']
        b, c = r
        taken.add(c.upper()); names[items[i]['name']] = c[1:]
    return names

def write(items, names):
    out = ['# readable name -> link name (generated by tools/commons.py; do not edit)',
           '#',
           '# LINK 3.05 places the uninitialised globals by a hash of their names, and',
           '# the original names are unknown. tools/objren.py renames these symbols in',
           '# the object files before linking, so that the layout comes out as in the',
           '# original. The C sources keep the readable names.']
    for d in items:
        n = d['name']
        if not d.get('lib') and names[n] != n:
            out.append('_%-20s _%s' % (n, names[n]))
    open(os.path.join(R, 'maps', 'linknames.txt'), 'w').write('\n'.join(out) + '\n')
    src = ['/*',
           ' * globals.c -- definitions of the uninitialised globals that no other',
           ' * module defines (generated by tools/commons.py; do not edit).',
           ' *',
           ' * The original module that defined each one is not known. Their order',
           ' * here does not matter: LINK assigns the addresses from the names (see',
           ' * tools/commons.py and maps/linknames.txt), except that the g_XXXX arrays',
           ' * must come last. Those are bytes no reconstructed code names; each may be',
           ' * several variables.',
           ' */',
           '',
           '#include "rfts.h"',
           '']
    for d in [d for d in items if not d.get('filler')] + [d for d in items if d.get('filler')]:
        if d.get('lib') or d['own']:
            continue
        typ = d['type'] + (' *' if d['ptr'] else ' ')
        decl = '%s%s%s;' % (typ, d['name'], d['dims'])
        src.append('%-40s /* DGROUP:%04X, %d bytes */' % (decl, d['addr'], d['size']))
    open(os.path.join(R, 'src', 'globals.c'), 'w').write('\n'.join(src) + '\n')

if __name__ == '__main__':
    items = layout()
    names = assign(items)
    if '--check' in sys.argv:
        for d in items:
            print('%04X %4X b=%3d %-16s %s%s' % (d['addr'], d['size'], h('_' + names[d['name']]) if not d.get('lib') else h(d['name']),
                  d['name'], names[d['name']], ' (own: %s)' % d['own'] if d.get('own') else ''))
    else:
        write(items, names)
        print('%d variables, %d renamed for the link (maps/linknames.txt)' % (
            len(items), sum(1 for d in items if not d.get('lib') and names[d['name']] != d['name'])))
