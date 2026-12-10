// Knowledge about RFTS.EXE v3.01 (EXEPACK-unpacked image), found by reverse
// engineering. Offsets are into the *unpacked* load image unless noted
// otherwise. See docs/assets.md for how each one was found.

import { indexOfAscii, extractStrings } from './exe.js';

export const KNOWN_IMAGE_LENGTH = 152240;

const COPYRIGHT = 'C Library - (C)Copyright Microsoft Corp 1986';

export function locateDGROUP(image) {
  const i = indexOfAscii(image, COPYRIGHT);
  if (i < 0) throw new Error('DGROUP not found (C runtime banner missing)');
  return i - 8; // MSC 4.0: DGROUP begins with 8 bytes of null-pointer check area
}

export function analyseRFTS(image) {
  const DG = locateDGROUP(image);
  const w = (o) => image[DG + o] | (image[DG + o + 1] << 8);
  const cstr = (o) => {
    let e = DG + o;
    while (image[e]) e++;
    return String.fromCharCode(...image.subarray(DG + o, e));
  };

  // ---- Star map: 54 stars, (x, y) words at DGROUP:08C4, class at DGROUP:099C
  const classNames = [0, 1, 2, 3, 4].map((c) => cstr(w(0x35a + c * 2)));
  const planetOdds = [0, 1, 2, 3, 4].map((c) => [0, 1, 2].map((k) => w(0xada + c * 6 + k * 2)));
  const stars = [];
  for (let i = 0; i < 54; i++) {
    stars.push({
      index: i,
      name: cstr(w(0x38c + i * 2)),
      x: w(0x8c4 + i * 4),
      y: w(0x8c6 + i * 4),
      cls: w(0x99c + i * 2),
    });
  }
  const debris = [];
  for (let i = 0; i < 35; i++) {
    debris.push({ x: w(0xa08 + i * 4), y: w(0xa0a + i * 4), type: w(0xa94 + i * 2) });
  }

  // ---- Custom upper-half glyph sets (chars 0x80..0xFB), in a far data segment
  const glyphs8 = { offset: 0x22ea8, count: 124, height: 8, first: 0x80 };
  const glyphs14 = { offset: 0x227e0, count: 124, height: 14, first: 0x80 };
  for (const g of [glyphs8, glyphs14]) {
    g.data = image.slice(g.offset, g.offset + g.count * g.height);
  }

  // ---- Strings in DGROUP
  const strings = extractStrings(image, DG, image.length, 3).map((s) => ({ ...s, dgOffset: s.offset - DG }));

  return {
    DG, stars, classNames, planetOdds, debris, glyphs8, glyphs14, strings,
    imageLength: image.length,
    lengthMatches: image.length === KNOWN_IMAGE_LENGTH,
  };
}

// ---------------------------------------------------------------------------
// PC speaker sound effects. All live in code segment 12A1 (image 0x12A10).
// Each effect is a list of tone(freq, ticks) calls; a "tick" is one BIOS
// timer tick (1/18.2065 s). Formulas below are transcribed from the code;
// 1305480 / n is a long division done by the C runtime (_aFldiv).
// ---------------------------------------------------------------------------
const ld = (n) => Math.trunc(1305480 / n);

export const SFX = [
  {
    id: 'sfx-0048', addr: '12A1:0048', name: 'Double warble',
    calls: 1, note: 'Two fast octave flips, 440 Hz ↔ 220 Hz.',
    tones: [[440, 1], [220, 1], [440, 1], [220, 1]],
  },
  {
    id: 'sfx-009b', addr: '12A1:009B', name: 'Turn fanfare',
    calls: 1, note: 'Called from the routine that draws the turn counter, so it probably marks a new turn or phase.',
    tones: [[440, 6], [586, 18]],
  },
  {
    id: 'sfx-00ca', addr: '12A1:00CA', name: 'High trill',
    calls: 1, note: '3000/2000/3000 Hz chirp: the highest pitches in the game.',
    tones: [[3000, 1], [2000, 1], [3000, 1]],
  },
  {
    id: 'sfx-010b', addr: '12A1:010B', name: 'Falling growl',
    calls: 1, note: 'Loop i = 0..9: f = 1305480 / (15·i² + 7913), each tone lasts i/2 + 1 ticks.',
    tones: Array.from({ length: 10 }, (_, i) => [ld(15 * i * i + 7913), Math.trunc(i / 2) + 1]),
  },
  {
    id: 'sfx-0161', addr: '12A1:0161', name: 'Two-note call',
    calls: 1, note: 'D5 → A5 → D5 → A5, with the second A held longer.',
    tones: [[586, 1], [879, 6], [586, 1], [879, 9]],
  },
  {
    id: 'sfx-01b4', addr: '12A1:01B4', name: 'Descending steps',
    calls: 2, note: 'Loop i = 0..4: f = 1305480 / (50·i + 742), 2 ticks each. Also reached through the alias at 12A1:0241.',
    tones: Array.from({ length: 5 }, (_, i) => [ld(50 * i + 742), 2]),
  },
  {
    id: 'sfx-01f9', addr: '12A1:01F9', name: 'Double buzz',
    calls: 1, note: 'Calls the error buzz with count 2.',
    tones: [[440, 2], [220, 2], [440, 2], [220, 2]],
  },
  {
    id: 'sfx-0210', addr: '12A1:0210', name: 'Combat blip',
    calls: 1, note: 'Loop f = 2000; f < 2500; f += 400 (2 tones). Called from the planet-attack screen ("Planet %1d  ATK").',
    tones: [[2000, 1], [2400, 1]],
  },
  {
    id: 'sfx-0254', addr: '12A1:0254', name: 'Zap',
    calls: 5, note: '3518 Hz for 2 ticks, then i = 1..9: f = 1305480 / (50·i² + 371) with a duration of 0 ticks: a sweep as fast as the CPU can run it.',
    tones: [[3518, 2], ...Array.from({ length: 9 }, (_, k) => [ld(50 * (k + 1) * (k + 1) + 371), 0])],
  },
  {
    id: 'sfx-02ad', addr: '12A1:02AD', name: 'Ping',
    calls: 1, note: 'A single A5 (879 Hz) held for 4 ticks.',
    tones: [[879, 4]],
  },
  {
    id: 'sfx-02cb', addr: '12A1:02CB', name: 'High ping',
    calls: 1, note: 'A single A6 (1759 Hz) held for 3 ticks.',
    tones: [[1759, 3]],
  },
  {
    id: 'sfx-0366', addr: '12A1:0366', name: 'Error buzz',
    calls: 12, note: 'buzz(n): n × (440 Hz, 220 Hz, 2 ticks each). The most-used sound: 10 call sites use n = 1, one uses n = 5, and "Double buzz" uses n = 2. Shown here with n = 1.',
    tones: [[440, 2], [220, 2]],
    repeatable: true,
  },
];

export const SILENT_SFX = ['02E8', '02F6', '0304', '0312', '0320', '032E', '033C', '034A', '0358', '03A4', '03B2', '03C0'];

export const TICK_MS = 1000 / (1193182 / 65536); // 54.925 ms
export const PIT_HZ = 1193180; // constant 0x1234DC used by the game

/** The real frequency the PIT produces for a requested one. */
export function pitFrequency(f) {
  const div = Math.floor(PIT_HZ / f) & 0xffff;
  return { divisor: div, hz: PIT_HZ / (div || 0x10000) };
}

export const DISPLAY_CARDS = ['CGA', 'TandyCGA', 'HGC', 'EGA', 'MCGA', 'VGA'];
