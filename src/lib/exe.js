// MZ executable parsing and Microsoft EXEPACK decompression.

const u16 = (b, o) => b[o] | (b[o + 1] << 8);

export function parseMZ(bytes) {
  if (bytes[0] !== 0x4d || bytes[1] !== 0x5a) throw new Error('Not an MZ executable');
  const lastPage = u16(bytes, 2);
  const pages = u16(bytes, 4);
  const imageEnd = lastPage ? (pages - 1) * 512 + lastPage : pages * 512;
  return {
    headerSize: u16(bytes, 8) * 16,
    relocCount: u16(bytes, 6),
    minAlloc: u16(bytes, 10),
    maxAlloc: u16(bytes, 12),
    ss: u16(bytes, 14),
    sp: u16(bytes, 16),
    ip: u16(bytes, 20),
    cs: u16(bytes, 22),
    imageEnd,
  };
}

/**
 * Unpack a Microsoft EXEPACK-compressed program image.
 * EXEPACK is backwards RLE: commands are read from the end of the packed
 * image and written from the end of the destination buffer.
 * Returns null if the file is not EXEPACKed.
 */
export function unexepack(bytes) {
  const mz = parseMZ(bytes);
  const ep = mz.headerSize + mz.cs * 16;
  let hlen;
  if (u16(bytes, ep + 14) === 0x4252) hlen = 16;       // "RB" signature, 16-byte header
  else if (u16(bytes, ep + 16) === 0x4252) hlen = 18;  // variant with skip_len
  else return null;

  const H = {
    realIP: u16(bytes, ep),
    realCS: u16(bytes, ep + 2),
    exepackSize: u16(bytes, ep + 6),
    realSP: u16(bytes, ep + 8),
    realSS: u16(bytes, ep + 10),
    destLen: u16(bytes, ep + 12),
    skipLen: hlen === 18 ? u16(bytes, ep + 14) : 1,
    headerOffset: ep,
  };
  const packedLen = mz.cs * 16 - (H.skipLen - 1) * 16;
  const outLen = Math.max(H.destLen * 16, packedLen);
  const out = new Uint8Array(outLen);
  out.set(bytes.subarray(mz.headerSize, mz.headerSize + packedLen));

  let src = packedLen - 1;
  let dst = H.destLen * 16 - 1;
  while (out[src] === 0xff) src--;
  for (;;) {
    const cmd = out[src--];
    const len = (out[src--] << 8) | out[src--];
    if ((cmd & 0xfe) === 0xb0) {
      const v = out[src--];
      for (let i = 0; i < len; i++) out[dst--] = v;
    } else if ((cmd & 0xfe) === 0xb2) {
      for (let i = 0; i < len; i++) out[dst--] = out[src--];
    } else {
      throw new Error(`EXEPACK: bad command 0x${cmd.toString(16)} at ${src}`);
    }
    if (cmd & 1) break;
  }

  // Relocation table follows the "Packed file is corrupt" message in the stub.
  const msg = 'Packed file is corrupt';
  let p = indexOfAscii(bytes, msg, ep);
  const relocs = [];
  if (p >= 0) {
    p += msg.length;
    for (let s = 0; s < 16; s++) {
      const n = u16(bytes, p); p += 2;
      for (let i = 0; i < n; i++) { relocs.push([s * 0x1000, u16(bytes, p)]); p += 2; }
    }
  }
  return { image: out.subarray(0, H.destLen * 16), header: H, mz, relocs, packedLen };
}

export function indexOfAscii(bytes, str, from = 0) {
  const first = str.charCodeAt(0);
  outer: for (let i = from; i <= bytes.length - str.length; i++) {
    if (bytes[i] !== first) continue;
    for (let j = 1; j < str.length; j++) if (bytes[i + j] !== str.charCodeAt(j)) continue outer;
    return i;
  }
  return -1;
}

/** Null-terminated printable strings of at least `min` chars in [start, end). */
export function extractStrings(bytes, start = 0, end = bytes.length, min = 3) {
  const res = [];
  let s = -1;
  for (let i = start; i < end; i++) {
    const c = bytes[i];
    const printable = c >= 32 && c < 127;
    if (printable) { if (s < 0) s = i; continue; }
    if (s >= 0 && i - s >= min && c === 0) {
      res.push({ offset: s, text: String.fromCharCode(...bytes.subarray(s, i)) });
    }
    s = -1;
  }
  return res;
}
