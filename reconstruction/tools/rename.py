#!/usr/bin/env python3
"""rename.py MAP [--dry] -- rename identifiers across the reconstruction.

MAP has lines "old new" (tab or space separated; # comments). An old name
of the form STRUCT._xx renames a struct field: only if no other struct has
a field of that name (otherwise it is reported and skipped). Everything
else is renamed as a whole word in include/*.h, src/*.c, maps/symbols.txt,
and with the C underscore (_old -> _new) in src/*.asm.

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
    header = text[os.path.join(R, 'include', 'rfts.h')]
    done = skipped = 0
    for old, new in pairs:
        if '.' in old:
            old = old.split('.', 1)[1]
            # field declared in more than one struct?
            n = len(re.findall(r'^\s+[^;()]*\b%s\b[^;()]*;' % re.escape(old), header, re.M))
            if n != 1:
                print('skip field %s: declared %d times' % (old, n))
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
