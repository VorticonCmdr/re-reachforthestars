"""fieldren.py -- rename struct fields (all field renames go through here).

    python3 -I tools/fieldren.py MAP [--dry]

MAP lines: STRUCT.old<TAB>new.  Several structs may share a field name
(_02, _08 ...), so each use `base[...].old` or `base->old` is assigned to
a struct by its base: a global array (BASES below) or a local declared as
`STRUCT name` / `STRUCT *name` in the same file.  Uses whose base is not
known are listed and left alone.  The declaration inside the struct's
typedef in include/rfts.h (or a .c file) is renamed too, never a comment
there; elsewhere comments change only where they say STRUCT.old.  Afterwards run
tools/verify.sh: a wrong guess breaks the compile or the bytes.
"""
import re, sys, glob, os

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BASES = {'g_planets': 'PLANET', 'g_players': 'PLAYER', 'g_plans': 'PLAN',
         'g_ai': 'AI', 'g_stars': 'STAR', 'g_combat': 'COMBAT',
         'g_fleets': 'FLEET', 'g_xeno': 'MARK'}

def load(path):
    m = {}
    for l in open(path):
        p = l.split()
        if len(p) == 2 and '.' in p[0]:
            s, f = p[0].split('.')
            m[(s, f)] = p[1]
    return m

def base_of(t, i):
    """t[i] is the '.' or '-' of the member access; return the base name."""
    j = i - 1
    while j >= 0:
        while j >= 0 and t[j] in ' \t':
            j -= 1
        if j >= 0 and t[j] == ']':
            d = 0
            while j >= 0:
                if t[j] == ']': d += 1
                elif t[j] == '[':
                    d -= 1
                    if d == 0: break
                j -= 1
            j -= 1
            continue
        if j >= 0 and t[j] == ')':
            return None
        k = j
        while k >= 0 and (t[k].isalnum() or t[k] == '_'):
            k -= 1
        return t[k + 1:j + 1] or None
    return None

def locals_of(t, structs):
    v = {}
    for s in structs:
        for m in re.finditer(r'\b%s\s+([^;(){}]*);' % s, t):
            for name in re.findall(r'\*?\s*([A-Za-z_]\w*)', m.group(1)):
                v[name] = s
    return v

def rename_decl(t, s, f, n):
    e = re.search(r'\}\s*%s\s*;' % s, t)
    if not e:
        return t, False
    b = t.rfind('typedef struct', 0, e.start())
    if b < 0:
        return t, False
    body = t[b:e.end()]
    parts = re.split(r'(/\*.*?\*/)', body, flags=re.S)   # never touch comments
    k = 0
    for i in range(0, len(parts), 2):
        parts[i], k = re.subn(r'\b%s\b' % re.escape(f), n, parts[i], count=1)
        if k: break
    nb = ''.join(parts)
    return t[:b] + nb + t[e.end():], k == 1

def main():
    mp = load(sys.argv[1]); dry = '--dry' in sys.argv
    fields = {f for (_, f) in mp}
    structs = sorted({s for (s, _) in mp} | set(BASES.values()))
    files = sorted(glob.glob(HERE + '/include/*.h') + glob.glob(HERE + '/src/*.c'))
    done = {}; unknown = []
    for fn in files:
        t = open(fn).read(); o = t
        for (s, f), n in mp.items():
            t, ok = rename_decl(t, s, f, n)
            if ok: done[('decl', s, f)] = fn
        loc = locals_of(t, structs)
        pat = re.compile(r'(\.|->)\s*(%s)\b' % '|'.join(map(re.escape, fields)))
        out = []; last = 0
        for m in pat.finditer(t):
            b = base_of(t, m.start())
            s = BASES.get(b) or loc.get(b) or (b if b in structs else None)
            n = mp.get((s, m.group(2)))
            if n:
                out.append(t[last:m.start(2)]); out.append(n); last = m.end(2)
                done[(s, m.group(2))] = done.get((s, m.group(2)), 0) + 1
            elif (s is None) and not t[:m.start()].rstrip().endswith('*'):
                line = t.count('\n', 0, m.start()) + 1
                unknown.append('%s:%d %s%s (base %s)' % (os.path.relpath(fn, HERE), line, m.group(1), m.group(2), b))
        out.append(t[last:]); t = ''.join(out)
        if t != o and not dry:
            open(fn, 'w').write(t)
    for k, v in sorted(done.items(), key=str):
        print(k, v if not isinstance(v, str) else os.path.relpath(v, HERE))
    for (s, f) in mp:
        if ('decl', s, f) not in done:
            print('no declaration found:', s, f)
    for u in unknown:
        print('unknown base:', u)

main()
