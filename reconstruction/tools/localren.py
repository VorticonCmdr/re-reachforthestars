#!/usr/bin/env python3
"""localren.py -- rename local variables without changing the stack frame.

    python3 -I tools/localren.py MAP [--dry]

MAP lines:  file.c  function  old  new   (# comments allowed)

MSC 4.0 gives the locals of a function's outer block their frame slots by
walking its symbol hash table (see tools/slots.py): bucket = sum of the
name's characters mod 11, ascending, the later declaration first within a
bucket.  A rename therefore keeps the code only if every variable keeps its
slot.  For each function this tool

  - computes the slots of the outer-block locals before the rename;
  - with the new names, keeps the declarations as they are if the slots
    come out the same, otherwise looks for a declaration order that gives
    the same slots (possible exactly when the new buckets do not decrease
    along the old slot order) and rewrites the declarations one per line
    in that order, keeping the relative order of `register` variables
    (the first gets SI, the second DI);
  - refuses the function's renames if neither works, or if a new name is
    already used in the function, is a global, or is a C keyword.

Parameters are renamed too (their positions are fixed).  Renames apply in
the function only: never to member names (.x, ->x), strings or comments.
Run tools/verify.sh afterwards: the slot model covers the frame, not
everything C1 does with names.
"""
import os, re, sys

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SIZES = {'int': 2, 'unsigned': 2, 'char': 1, 'long': 4, 'short': 2,
         'double': 8, 'float': 4}
STRUCTS = {'RECT': 8, 'POINT': 4, 'EVENT': 8, 'HEXPOS': 4, 'SIT': 22, 'WANT': 32}
KEYWORDS = set('auto break case char const continue default do double else enum '
               'extern float for goto if int long register return short signed '
               'sizeof static struct switch typedef union unsigned void volatile while'.split())


def bucket(name):
    return sum(map(ord, name)) % 11


def slot_order(decls):
    """decls: list of (name, size) in declaration order -> names by slot."""
    order = sorted(range(len(decls)), key=lambda i: (bucket(decls[i][0]), -i))
    return [decls[i][0] for i in order]


def split_code(t):
    """Mask comments and strings with spaces (same length) to find code."""
    out = list(t)
    for m in re.finditer(r'/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', t, re.S):
        for i in range(m.start(), m.end()):
            if out[i] != '\n':
                out[i] = ' '
    return ''.join(out)


def find_function(t, masked, name):
    m = re.search(r'^[^\n;{}]*\b%s\s*\(([^)]*)\)\s*\n' % re.escape(name), masked, re.M)
    if not m:
        return None
    brace = masked.index('{', m.end())
    depth = 0
    for i in range(brace, len(masked)):
        if masked[i] == '{':
            depth += 1
        elif masked[i] == '}':
            depth -= 1
            if depth == 0:
                return m.start(), brace, i + 1
    return None


DECL_RE = re.compile(r'^([ \t]+)((?:register\s+)?(?:unsigned\s+|signed\s+)?'
                     r'(?:int|char|long|short|unsigned|double|float|WINDOW|ITEM|RECT|POINT|EVENT|'
                     r'HEXPOS|PLAN|PLANET|PLAYER|STAR|FLEET|SIT|WANT|struct\s+\w+))\s+([^;]*);([^\n]*)\n', re.M)


def parse_decls(t, masked, brace):
    """Declaration statements right after the opening brace."""
    pos = masked.index('\n', brace) + 1
    stmts = []
    while True:
        m = DECL_RE.match(masked, pos)
        if not m or '(' in m.group(3):
            break
        stmts.append((m.start(), m.end(), m.group(1), m.group(2), m.group(3),
                      t[m.start(4):m.end(4)]))
        pos = m.end()
    return stmts, pos


def declarators(typ, text):
    out = []
    for d in text.split(','):
        d = d.strip()
        mm = re.match(r'^(\**)\s*(\w+)\s*((?:\[[^\]]*\])*)\s*(=.*)?$', d)
        if not mm:
            return None
        ptr, name, arr, init = mm.groups()
        if init:
            return None                  # initialisers: leave the function alone
        base = typ.replace('register', '').split()[-1]
        if ptr:
            size = 2 if not arr else None
        elif base in SIZES:
            size = SIZES[base]
        elif base in STRUCTS:
            size = STRUCTS[base]
        else:
            size = None
        if arr and size:
            n = 1
            for a in re.findall(r'\[(\d+)\]', arr):
                n *= int(a)
            size *= n
        out.append(dict(name=name, ptr=ptr, arr=arr, typ=typ.strip(),
                        register='register' in typ, size=size or 2))
    return out


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    dry = '--dry' in sys.argv
    plan = {}
    for line in open(args[0]):
        line = line.split('#')[0].split()
        if len(line) == 4:
            plan.setdefault((line[0], line[1]), []).append((line[2], line[3]))
    globals_ = set(l.split()[1] for l in open(os.path.join(HERE, 'maps', 'symbols.txt'))
                   if len(l.split()) >= 2 and not l.startswith('#'))
    hdr = open(os.path.join(HERE, 'include', 'rfts.h')).read()
    globals_ |= set(re.findall(r'^extern\b[^;(]*?\b(\w+)\s*(?:\[[^\]]*\])*\s*;', hdr, re.M))
    globals_ |= set(re.findall(r'^#define\s+(\w+)', hdr, re.M))
    globals_ |= set(re.findall(r'^\w[\w\s\*]*?\b(\w+)\s*\(', hdr, re.M))
    done = refused = 0
    by_file = {}
    for (fn, func), ren in plan.items():
        by_file.setdefault(fn, []).append((func, ren))
    for fn, funcs in by_file.items():
        path = os.path.join(HERE, 'src', fn)
        t = open(path).read()
        for func, ren in funcs:
            masked = split_code(t)
            loc = find_function(t, masked, func)
            if not loc:
                print('%s %s: function not found' % (fn, func)); refused += 1; continue
            start, brace, end = loc
            stmts, body0 = parse_decls(t, masked, brace)
            decls = []
            bad = False
            for s in stmts:
                d = declarators(s[3], s[4])
                if d is None:
                    bad = True; break
                decls += d
            if bad:
                print('%s %s: declarations too complex, skipped' % (fn, func)); refused += 1; continue
            names = [d['name'] for d in decls]
            params = re.findall(r'\w+', masked[start:brace].split('(', 1)[1].split(')', 1)[0])
            unplaced = [o for o, n in ren if o not in names and o not in params]
            if unplaced:
                print('%s %s: refused, not an outer-block local or parameter: %s' % (fn, func, ' '.join(unplaced))); refused += 1; continue
            fmasked = masked[start:end]
            used = set(re.findall(r'(?<![.>\w])\s*\b([A-Za-z_]\w*)\b', fmasked))
            used = {u for u in re.findall(r'\b[A-Za-z_]\w*\b', fmasked)
                    if re.search(r'(?<!\.)(?<!->)\b%s\b' % u, fmasked)}
            m = dict(ren)
            problems = [n for o, n in ren if n in KEYWORDS or (n in used and n not in m) or n in globals_]
            problems += [o for o, n in ren if not re.search(r'\b%s\b' % re.escape(o), fmasked)]
            if problems:
                print('%s %s: refused, name clash or not found: %s' % (fn, func, ' '.join(problems))); refused += 1; continue
            old_slots = slot_order([(d['name'], d['size']) for d in decls])
            new_decls = [(m.get(d['name'], d['name']), d['size']) for d in decls]
            new_slots = [m.get(n, n) for n in old_slots]
            rewrite = None
            if slot_order(new_decls) != new_slots:
                # need a declaration order: slot order must have non-decreasing buckets
                bs = [bucket(n) for n in new_slots]
                if any(bs[i] > bs[i + 1] for i in range(len(bs) - 1)):
                    print('%s %s: refused, slots would change (buckets %s)' % (fn, func, bs)); refused += 1; continue
                # declaration order: by bucket, within a bucket reverse slot order
                order = sorted(range(len(new_slots)), key=lambda i: (bs[i], -i))
                byname = {m.get(d['name'], d['name']): d for d in decls}
                newdecl = [byname[new_slots[i]] for i in reversed(order)]
                regs_old = [m.get(d['name'], d['name']) for d in decls if d['register']]
                regs_new = [m.get(d['name'], d['name']) for d in newdecl if d['register']]
                if regs_old != regs_new:
                    # registers must keep their order: try to fix within equal buckets
                    print('%s %s: refused, register order would change' % (fn, func)); refused += 1; continue
                if slot_order([(m.get(d['name'], d['name']), d['size']) for d in newdecl]) != new_slots:
                    print('%s %s: refused, no order found' % (fn, func)); refused += 1; continue
                rewrite = newdecl
            # apply renames in the function's code (not members, strings, comments)
            seg = t[start:end]
            mseg = fmasked
            out = []; last = 0
            pat = re.compile(r'\b(%s)\b' % '|'.join(re.escape(o) for o, _ in ren))
            for mm in pat.finditer(mseg):
                pre = mseg[:mm.start()].rstrip()
                if pre.endswith('.') or pre.endswith('->'):
                    continue
                out.append(seg[last:mm.start()]); out.append(m[mm.group(1)]); last = mm.end()
            out.append(seg[last:]); seg = ''.join(out)
            if rewrite:
                # replace the declaration block (offsets relative to start; lengths of
                # the declaration lines may have changed, so re-find it)
                smask = split_code(seg)
                b = smask.index('{')
                st2, body = parse_decls(seg, smask, b)
                indent = stmts[0][2] if stmts else '    '
                comments = [s[5].strip() for s in st2 if s[5].strip()]
                lines = ''.join('%s%s %s%s%s;\n' % (indent, d['typ'], d['ptr'], m.get(d['name'], d['name']), d['arr'])
                                for d in rewrite)
                if comments:
                    lines = indent + '/* ' + ' '.join(c.strip('/* ').strip(' */') for c in comments) + ' */\n' + lines
                first = smask.index('\n', b) + 1
                seg = seg[:first] + lines + seg[body:]
            t = t[:start] + seg + t[end:]
            done += 1
            print('%s %s: %d renamed%s' % (fn, func, len(ren), ', declarations reordered' if rewrite else ''))
        if not dry:
            open(path, 'w').write(t)
    print('%d functions renamed, %d refused' % (done, refused))


if __name__ == '__main__':
    main()
