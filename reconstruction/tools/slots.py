#!/usr/bin/env python3
"""
slots.py -- predict MSC 4.0 stack-frame layout of auto variables.

MSC 4.0 assigns frame slots by walking its symbol hash table: bucket =
(sum of the name's characters) mod 11, buckets in ascending order, and
within a bucket the most recently declared name first. The first one
walked gets the slot nearest BP.  (Derived experimentally: tools/README.)

  slots.py int:i long:end char[4]:ev ...   (in declaration order)
"""
import sys

SIZES = {'int': 2, 'unsigned': 2, 'char': 1, 'long': 4, 'ptr': 2, 'short': 2, 'double': 8, 'float': 4}


def bucket(name):
    return sum(map(ord, name)) % 11


def layout(decls):
    order = sorted(enumerate(decls), key=lambda kv: (bucket(kv[1][1]), -kv[0]))
    off = 0
    out = []
    for _, (size, name) in order:
        off += size + (size & 1)
        out.append((name, -off, bucket(name)))
    return out


if __name__ == '__main__':
    decls = []
    for a in sys.argv[1:]:
        t, n = a.split(':')
        if '[' in t:
            base, cnt = t.rstrip(']').split('[')
            size = SIZES[base] * int(cnt)
        else:
            size = SIZES[t]
        decls.append((size, n))
    for name, off, b in layout(decls):
        print(f'  [bp{off:+d}]  {name:12s} (bucket {b})')
