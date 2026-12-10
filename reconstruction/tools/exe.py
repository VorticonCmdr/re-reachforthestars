#!/usr/bin/env python3
"""exe.py -- MZ executables, plain or EXEPACKed.

    load(path) -> dict(image, relocs, cs, ip, ss, sp, minalloc, maxalloc, packed)

relocs is a sorted list of image offsets (segment*16 + offset) of the
words the loader patches. For an EXEPACKed file the image is unpacked and
the relocations come from the table in the unpacker stub, and cs:ip/ss:sp
are the real program's, as the stub would set them.
"""
import struct, sys

def u16(b, p):
    return b[p] | b[p + 1] << 8

def parse_mz(b):
    assert b[:2] in (b'MZ', b'ZM'), 'not an MZ file'
    last, pages, nrel, hdr, mina, maxa, ss, sp, _, ip, cs, relo = struct.unpack_from('<12H', b, 2)
    size = pages * 512 - (512 - last if last else 0)
    relocs = []
    for i in range(nrel):
        o, s = struct.unpack_from('<HH', b, relo + 4 * i)
        relocs.append(s * 16 + o)
    return dict(header=hdr * 16, size=size, minalloc=mina, maxalloc=maxa,
                ss=ss, sp=sp, cs=cs, ip=ip, relocs=sorted(relocs))

def unexepack(b, mz):
    ep = mz['header'] + mz['cs'] * 16
    if u16(b, ep + 14) == 0x4252:
        hlen = 16
    elif u16(b, ep + 16) == 0x4252:
        hlen = 18
    else:
        return None
    ip, cs, _, size, sp, ss, dest = (u16(b, ep + 2 * i) for i in range(7))
    skip = u16(b, ep + 14) if hlen == 18 else 1
    packed = mz['cs'] * 16 - (skip - 1) * 16
    out = bytearray(max(dest * 16, packed))
    out[:packed] = b[mz['header']:mz['header'] + packed]
    src, dst = packed - 1, dest * 16 - 1
    while out[src] == 0xff:
        src -= 1
    while True:
        cmd = out[src]; ln = out[src - 1] << 8 | out[src - 2]; src -= 3
        if cmd & 0xfe == 0xb0:
            v = out[src]; src -= 1
            for _ in range(ln):
                out[dst] = v; dst -= 1
        elif cmd & 0xfe == 0xb2:
            for _ in range(ln):
                out[dst] = out[src]; dst -= 1; src -= 1
        else:
            raise ValueError('EXEPACK: bad command %02x' % cmd)
        if cmd & 1:
            break
    msg = b'Packed file is corrupt'
    p = b.find(msg, ep) + len(msg)
    relocs = []
    for s in range(16):
        n = u16(b, p); p += 2
        for _ in range(n):
            relocs.append(s * 0x10000 + u16(b, p)); p += 2
    return dict(image=bytes(out[:dest * 16]), relocs=sorted(relocs), cs=cs, ip=ip,
                ss=ss, sp=sp, stub=ep)

def load(path):
    b = open(path, 'rb').read()
    mz = parse_mz(b)
    up = unexepack(b, mz)
    if up:
        up.update(packed=True, minalloc=mz['minalloc'], maxalloc=mz['maxalloc'])
        return up
    mz['image'] = b[mz['header']:mz['size']]
    mz['packed'] = False
    return mz

if __name__ == '__main__':
    e = load(sys.argv[1])
    print('packed=%s image=%d relocs=%d cs:ip=%04X:%04X ss:sp=%04X:%04X min=%s max=%s' % (
        e['packed'], len(e['image']), len(e['relocs']), e['cs'], e['ip'], e['ss'], e['sp'],
        e.get('minalloc'), e.get('maxalloc')))
