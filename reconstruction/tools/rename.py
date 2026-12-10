#!/usr/bin/env python3
"""rename.py MAP [--dry] -- rename identifiers across the reconstruction.

MAP has lines "old new" (tab or space separated; # comments). Globals,
functions and macros are renamed as a whole word in include/*.h, src/*.c, maps/symbols.txt,
and with the C underscore (_old -> _new) in src/*.asm.

Struct fields (STRUCT.field) are refused here: a whole-word rename also
hits comments and locals that happen to share the name (it once turned
the word "out" into "lost_vp").  Use tools/fieldren.py, which renames only
member accesses, the declaration and STRUCT.field mentions.

Refuses a new name that already exists as a word anywhere. Afterwards run
tools/commons.py (link names, globals.c), tools/verify.sh and tools/link.sh.
"""
import glob, os, re, sys
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')


def files():
    fs = glob.glob(os.path.join(R, 'include', '*.h')) + glob.glob(os.path.join(R, 'src', '*.c'))
    return fs + [os.path.join(R, 'maps', 'symbols.txt')]


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    dry = '--dry' in sys.argv
    pairs = []
    for line in open(args[0]):
        line = line.split('#')[0].split()
        if len(line) >= 2:
            pairs.append((line[0], line[1]))
    text = {f: open(f).read() for f in files()}
    asms = {f: open(f, newline='').read() for f in glob.glob(os.path.join(R, 'src', '*.asm'))}
    alltext = '\n'.join(text.values()) + '\n'.join(asms.values())
    done = skipped = 0
    for old, new in pairs:
        if '.' in old:
            print('skip %s: struct field, use tools/fieldren.py' % old)
            skipped += 1
            continue
        if re.search(r'\b%s\b' % re.escape(new), alltext):
            print('skip %s -> %s: %s already exists' % (old, new, new))
            skipped += 1
            continue
        if not re.search(r'\b%s\b' % re.escape(old), alltext):
            print('skip %s: not found' % old)
            skipped += 1
            continue
        pat = re.compile(r'\b%s\b' % re.escape(old))
        for f in text:
            text[f] = pat.sub(new, text[f])
        apat = re.compile(r'\b_%s\b' % re.escape(old))
        for f in asms:
            asms[f] = apat.sub('_' + new, asms[f])
        alltext = '\n'.join(text.values()) + '\n'.join(asms.values())
        done += 1
    print('%d renamed, %d skipped' % (done, skipped))
    if not dry:
        for f, t in text.items():
            if open(f).read() != t:
                open(f, 'w').write(t)
        for f, t in asms.items():
            if open(f, newline='').read() != t:
                open(f, 'w', newline='').write(t)


if __name__ == '__main__':
    main()
