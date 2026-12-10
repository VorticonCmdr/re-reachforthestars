#!/usr/bin/env python3
"""objren.py MAP FILE.OBJ... -- rename public, external and communal symbols in
OMF object files, in place. MAP has lines "old new" (# comments allowed).

Used by tools/link.sh with maps/linknames.txt: the link names of the
uninitialised globals (see tools/commons.py). Records are rebuilt with new
lengths and checksums; nothing else changes."""
import struct, sys

def rename_names(body, typ, ren):
    """EXTDEF 8C / PUBDEF 90 / COMDEF B0: rebuild the name list"""
    out = bytearray()
    q = 0
    if typ == 0x90:                     # group index, segment index, [frame]
        def idx(q):
            return q + (2 if body[q] & 0x80 else 1)
        g = body[q]; q = idx(q)
        sidx = body[q] & 0x7F if not body[q] & 0x80 else ((body[q] & 0x7F) << 8) | body[q + 1]
        q = idx(q)
        if sidx == 0:
            q += 2
        out += body[:q]
    while q < len(body):
        n = body[q]
        name = body[q + 1:q + 1 + n].decode('latin-1')
        q += 1 + n
        start = q
        if typ == 0x90:
            q += 2                       # offset
            q += 2 if body[q] & 0x80 else 1   # type index
        elif typ == 0x8C:
            q += 2 if body[q] & 0x80 else 1
        else:                            # COMDEF: type index, data type, length(s)
            q += 2 if body[q] & 0x80 else 1
            dt = body[q]; q += 1
            def ln(q):
                v = body[q]
                return q + {0x81: 3, 0x84: 4, 0x88: 5}.get(v, 1)
            q = ln(q)
            if dt == 0x61:               # FAR: count and element size
                q = ln(q)
        new = ren.get(name, name).encode('latin-1')
        out += bytes([len(new)]) + new + body[start:q]
    return bytes(out)

def process(path, ren):
    d = open(path, 'rb').read()
    out = bytearray(); p = 0; n = 0
    while p < len(d):
        typ = d[p]; ln = struct.unpack_from('<H', d, p + 1)[0]
        body = d[p + 3:p + 2 + ln]
        if typ in (0x8C, 0x90, 0xB0):
            nb = rename_names(body, typ, ren)
            if nb != body:
                n += 1
            body = nb
        r = bytes([typ]) + struct.pack('<H', len(body) + 1) + body
        out += r + bytes([(-sum(r)) & 0xFF])
        p += 3 + ln
    open(path, 'wb').write(out)
    return n

if __name__ == '__main__':
    ren = {}
    for line in open(sys.argv[1]):
        line = line.split('#')[0].split()
        if len(line) == 2:
            ren[line[0]] = line[1]
    for f in sys.argv[2:]:
        process(f, ren)
