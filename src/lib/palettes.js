// Period-correct display palettes.

export const EGA16 = [
  [0x00, 0x00, 0x00], [0x00, 0x00, 0xaa], [0x00, 0xaa, 0x00], [0x00, 0xaa, 0xaa],
  [0xaa, 0x00, 0x00], [0xaa, 0x00, 0xaa], [0xaa, 0x55, 0x00], [0xaa, 0xaa, 0xaa],
  [0x55, 0x55, 0x55], [0x55, 0x55, 0xff], [0x55, 0xff, 0x55], [0x55, 0xff, 0xff],
  [0xff, 0x55, 0x55], [0xff, 0x55, 0xff], [0xff, 0xff, 0x55], [0xff, 0xff, 0xff],
];

// CGA 320x200 four-colour palettes: index 0 is the background colour.
export const CGA_SETS = {
  'p0-low':  { label: 'Palette 0 · low',  idx: [2, 4, 6] },
  'p0-high': { label: 'Palette 0 · high', idx: [10, 12, 14] },
  'p1-low':  { label: 'Palette 1 · low',  idx: [3, 5, 7] },
  'p1-high': { label: 'Palette 1 · high', idx: [11, 13, 15] },
  'mode5-low':  { label: 'Mode 5 (cyan/red/grey) · low',  idx: [3, 4, 7] },
  'mode5-high': { label: 'Mode 5 (cyan/red/white) · high', idx: [11, 12, 15] },
};

export function cgaPalette(setKey, background = 0) {
  return [EGA16[background], ...CGA_SETS[setKey].idx.map((i) => EGA16[i])];
}

/** Decode the CGA palette hints stored in a PCX header (ZSoft spec). */
export function cgaFromPCXHeader(header) {
  const bg = header.rawPalette[0] >> 4;
  const info = header.rawPalette[3];
  const pal = (info >> 6) & 1;      // P: 0 = green/red/yellow, 1 = cyan/magenta/white
  const intensity = (info >> 5) & 1; // I
  return { background: bg, key: `p${pal}-${intensity ? 'high' : 'low'}`, raw: info };
}

export const PHOSPHORS = {
  white: { label: 'White (P4)', on: [0xf0, 0xf2, 0xf5], off: [0x0a, 0x0b, 0x0d] },
  amber: { label: 'Amber (P3)', on: [0xff, 0xb0, 0x30], off: [0x14, 0x0b, 0x02] },
  green: { label: 'Green (P1)', on: [0x55, 0xff, 0x77], off: [0x03, 0x12, 0x06] },
};

export function toImageData(pixels, w, h, palette) {
  const img = new ImageData(w, h);
  const d = img.data;
  for (let i = 0; i < w * h; i++) {
    const c = palette[pixels[i]] || [255, 0, 255];
    d[i * 4] = c[0]; d[i * 4 + 1] = c[1]; d[i * 4 + 2] = c[2]; d[i * 4 + 3] = 255;
  }
  return img;
}

export const hex = (rgb) => '#' + rgb.map((v) => v.toString(16).padStart(2, '0')).join('');
