#!/usr/bin/env python3
"""
names.py -- pick local-variable names that give a wanted MSC 4.0 frame.

  names.py NAME... (in the order the slots should be walked: the
                    variable nearest BP first; size via type:NAME)

Walk order is by hash bucket (sum of characters mod 11), ties broken by
declaration order reversed. So the result keeps each preferred name when
its bucket is not below the previous one, else tries small variations,
and prints the declaration to use: in reverse walk order.
"""
import sys

def bucket(n):
    return sum(map(ord, n)) % 11

ALT = {}

def variants(n):
    """(name, cost): the name itself, then small variations."""
    yield n, 0
    for suf in ('s', 'n', '1', '2', '0', 'x', 'p', 'c', 'v', 'i', 'k', 'w'):
        yield n + suf, 1
    for pre in ('n', 'c', 'i', 'k', 'p', 'v', 't'):
        yield pre + n, 1
    for a in 'abcdefghijklmnopqrstuvwxyz':
        yield n + '_' + a, 2


def main(args):
    roles = [(a.rpartition(':')[0] or 'int', a.rpartition(':')[2]) for a in args]
    # DP over roles: state = bucket of the last chosen name (non-decreasing)
    INF = 1 << 30
    best = {-1: (0, [])}
    for typ, name in roles:
        nxt = {}
        for pb, (cost, chosen) in best.items():
            seen = set()
            for v, c in variants(name):
                b = bucket(v)
                if b < max(pb, 0) or b in seen or v in chosen:
                    continue
                seen.add(b)
                k = (cost + c, chosen + [v])
                if b not in nxt or k[0] < nxt[b][0]:
                    nxt[b] = k
        best = nxt
    if not best:
        sys.exit('no assignment')
    cost, chosen = min(best.values())
    for (typ, _), v in zip(roles, chosen):
        print('  %-10s %-8s bucket %2d' % (v, typ, bucket(v)))
    print('declare (in this order):', ', '.join(reversed(chosen)))


if __name__ == '__main__':
    main(sys.argv[1:])
