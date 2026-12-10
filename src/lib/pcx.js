// ZSoft PCX decoder (versions 2.8 / 3.0 as written by 1988-era paint programs).
// Produces an indexed bitmap; palette mapping happens in palettes.js.

export function decodePCX(bytes) {
  const u16 = (o) => bytes[o] | (bytes[o + 1] << 8);
  if (bytes[0] !== 0x0a) throw new Error('Not a PCX file');
  const h = {
    version: bytes[1],
    encoding: bytes[2],
    bpp: bytes[3],
    xmin: u16(4), ymin: u16(6), xmax: u16(8), ymax: u16(10),
    hdpi: u16(12), vdpi: u16(14),
    headerPalette: Array.from({ length: 16 }, (_, i) => [bytes[16 + i * 3], bytes[17 + i * 3], bytes[18 + i * 3]]),
    planes: bytes[65],
    bytesPerLine: u16(66),
    paletteInfo: u16(68),
    rawPalette: bytes.subarray(16, 64),
  };
  const width = h.xmax - h.xmin + 1;
  const height = h.ymax - h.ymin + 1;
  const scan = h.planes * h.bytesPerLine;
  const total = scan * height;

  // RLE: top two bits set = run count in low six bits, next byte is the value.
  const raw = new Uint8Array(total);
  let p = 128, o = 0;
  while (o < total && p < bytes.length) {
    const c = bytes[p++];
    if ((c & 0xc0) === 0xc0) {
      const n = c & 0x3f, v = bytes[p++];
      for (let i = 0; i < n && o < total; i++) raw[o++] = v;
    } else raw[o++] = c;
  }

  const px = new Uint8Array(width * height);
  for (let y = 0; y < height; y++) {
    const row = y * scan;
    for (let x = 0; x < width; x++) {
      let idx = 0;
      if (h.planes === 1) {
        const ppb = 8 / h.bpp; // pixels per byte
        const byte = raw[row + Math.floor(x / ppb)];
        const shift = 8 - h.bpp * ((x % ppb) + 1);
        idx = (byte >> shift) & ((1 << h.bpp) - 1);
      } else {
        for (let pl = 0; pl < h.planes; pl++) {
          idx |= ((raw[row + pl * h.bytesPerLine + (x >> 3)] >> (7 - (x & 7))) & 1) << pl;
        }
      }
      px[y * width + x] = idx;
    }
  }
  return { header: h, width, height, pixels: px, bytesConsumed: p, colors: 1 << (h.bpp * h.planes) };
}
