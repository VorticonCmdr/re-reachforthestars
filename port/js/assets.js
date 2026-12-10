// assets.js -- load the original game files and expose what the port needs,
// reusing the asset code the viewer already uses.

import { loadFromServer, loadFromDrop, REQUIRED } from '../../src/lib/loader.js';
import { unexepack } from '../../src/lib/exe.js';
import { analyseRFTS } from '../../src/lib/rfts.js';
import { decodePCX } from '../../src/lib/pcx.js';

export { loadFromServer, loadFromDrop, REQUIRED };

// Turn a Map of raw game files into the assets object the port uses.
export function buildAssets(files) {
  if (!files.has('RFTS.EXE')) throw new Error('RFTS.EXE is required.');
  const pack = unexepack(files.get('RFTS.EXE'));
  const rfts = analyseRFTS(pack.image);

  const fonts = {
    base: files.has('HGC.FNT') ? files.get('HGC.FNT') : null, // 128 x 8x14, codes 0x00-0x7F
    hi14: { ...rfts.glyphs14 },  // custom glyphs 0x80-0xFB, 8x14
    hi8: { ...rfts.glyphs8 },
  };

  const pcx = {};
  for (const [k, name] of [['EGA', 'EGA.PCX'], ['CGA', 'CGA.PCX'], ['HGC', 'HGC.PCX']])
    if (files.has(name)) { try { pcx[k] = decodePCX(files.get(name)); } catch { /* skip */ } }

  return {
    files,
    pack,
    rfts,
    fonts,
    pcx,
    stars: rfts.stars,              // [{ index, name, x, y, cls }]
    starnames: rfts.stars.map((s) => s.name),
    strings: rfts.strings,
    hasBaseFont: !!fonts.base,
  };
}
