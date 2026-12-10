import { h, segmented, button, icon, download, fmtBytes } from '../ui.js';
import { PHOSPHORS, hex } from '../lib/palettes.js';
import { glyphRow, cp437 } from './glyphs.js';

export function decodeDOS(bytes) {
  let end = bytes.indexOf(0x1a);
  const eof = end >= 0;
  if (!eof) end = bytes.length;
  const text = Array.from(bytes.subarray(0, end), (c) => (c === 13 ? '' : c === 10 || c === 9 ? String.fromCharCode(c) : cp437(c))).join('');
  return { text, eof, padding: bytes.length - end, crlf: bytes.includes(13) };
}

export function mountText({ stageEl, toolbarEl, app, asset }) {
  const { bytes } = asset.data;
  const dec = decodeDOS(bytes);
  const font = app.fonts?.hgc;
  const prefs = app.prefs;
  const st = { mode: font ? prefs.get('txt.mode', 'crt') : 'plain', phosphor: prefs.get('txt.phosphor', 'amber') };
  const out = h('div', { class: 'text-out' });

  function render() {
    if (st.mode === 'plain') {
      out.replaceChildren(h('pre', { class: 'plain-text' }, dec.text));
      return;
    }
    const lines = dec.text.split('\n');
    const cols = 80;
    const sc = 1;
    const c = h('canvas', { width: cols * 8 * sc + 32, height: Math.max(25, lines.length) * 14 * sc + 28, class: 'crt-text' });
    const g = c.getContext('2d');
    const ph = PHOSPHORS[st.phosphor];
    g.fillStyle = hex(ph.off); g.fillRect(0, 0, c.width, c.height);
    g.fillStyle = hex(ph.on);
    lines.forEach((line, ly) => [...line.replace(/\t/g, '        ')].slice(0, cols).forEach((ch, lx) => {
      const code = cp437Index(ch);
      const f = code < 128 ? font : app.fonts.hi14;
      for (let y = 0; y < 14; y++) {
        const bits = glyphRow(f, code, y);
        if (!bits) continue;
        for (let x = 0; x < 8; x++) if ((bits >> (7 - x)) & 1) g.fillRect(16 + (lx * 8 + x) * sc, 14 + (ly * 14 + y) * sc, sc, sc);
      }
    }));
    out.replaceChildren(h('div', { class: `crt-screen ph-${st.phosphor}` }, c));
  }

  toolbarEl.append(
    h('div', { class: 'tb-group' },
      font ? segmented([{ value: 'crt', label: 'Hercules screen', title: 'Rendered with the game’s own HGC.FNT' }, { value: 'plain', label: 'Plain text', title: 'Selectable text' }], st.mode,
        (v) => { st.mode = v; prefs.set('txt.mode', v); render(); }, { label: 'View' }) : null,
      font ? segmented(Object.entries(PHOSPHORS).map(([k, v]) => ({ value: k, label: k[0].toUpperCase() + k.slice(1), title: v.label })), st.phosphor,
        (v) => { st.phosphor = v; prefs.set('txt.phosphor', v); render(); }, { label: 'Phosphor' }) : null),
    h('div', { class: 'tb-spacer' }),
    button([icon('download'), 'UTF-8'], () => download(new Blob([dec.text], { type: 'text/plain' }), asset.data.file.toLowerCase() + '.txt'), { title: 'Save as UTF-8 text' }),
  );
  stageEl.append(h('div', { class: 'page text-page' }, out));
  render();

  const lines = dec.text.split('\n');
  app.inspector([
    { title: 'File', rows: [['Name', asset.data.file], ['Size', fmtBytes(bytes.length)], ['Lines', lines.length], ['Longest line', Math.max(...lines.map((l) => l.length))], ['Line endings', dec.crlf ? 'CR LF (DOS)' : 'LF'], ['EOF marker', dec.eof ? `^Z + ${dec.padding - 1} padding bytes` : 'none']] },
    asset.notes ? { title: 'Notes', body: h('p', { class: 'note' }, asset.notes) } : null,
  ].filter(Boolean));
  app.status(dec.eof && dec.padding > 1 ? `Text ends with a ^Z (0x1A) and ${dec.padding - 1} more 0x1A padding bytes` : '');
  return { destroy() {}, onKey: () => false };
}

const REV = new Map();
function cp437Index(ch) {
  if (!REV.size) for (let i = 0; i < 256; i++) REV.set(cp437(i), i);
  return REV.get(ch) ?? 63;
}
