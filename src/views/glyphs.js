import { h, segmented, toggle, button, icon, fmtHex, download, canvasToBlob } from '../ui.js';
import { PixelStage, zoomControls } from './stage.js';
import { PHOSPHORS, hex } from '../lib/palettes.js';

// Code page 437, upper half: what a stock IBM PC shows at these codes.
const CP437_HI = 'ÇüéâäàåçêëèïîìÄÅÉæÆôöòûùÿÖÜ¢£¥₧ƒáíóúñÑªº¿⌐¬½¼¡«»░▒▓│┤╡╢╖╕╣║╗╝╜╛┐└┴┬├─┼╞╟╚╔╩╦╠═╬╧╨╤╥╙╘╒╓╫╪┘┌█▄▌▐▀αßΓπΣσµτΦΘΩδ∞φε∩≡±≥≤⌠⌡÷≈°∙·√ⁿ²■ ';
const CP437_LO = ' ☺☻♥♦♣♠•◘○◙♂♀♪♫☼►◄↕‼¶§▬↨↑↓→←∟↔▲▼';
export const cp437 = (c) => (c < 32 ? CP437_LO[c] : c < 127 ? String.fromCharCode(c) : c === 127 ? '⌂' : CP437_HI[c - 128]);

/** font: { data, height, count, first } */
export function glyphRow(font, code, row) {
  const i = code - font.first;
  if (i < 0 || i >= font.count) return 0;
  return font.data[i * font.height + row];
}

export function mountGlyphs({ stageEl, toolbarEl, app, asset }) {
  const font = asset.data.font;
  const tester = asset.data.tester; // { lower, upper } fonts or null
  const prefs = app.prefs;
  const st = {
    pairs: prefs.get(`gl.pairs.${asset.id}`, asset.data.pairsDefault ?? false),
    phosphor: prefs.get('gl.phosphor', 'amber'),
    sel: null, hover: null,
  };
  const COLS = 16;
  const GUT = 2;

  const layout = () => {
    const cw = 8, chh = font.height;
    const rows = Math.ceil(font.count / COLS);
    // In pair mode, the gutter only appears between pairs.
    const gx = (col) => (st.pairs ? Math.floor(col / 2) * GUT * 2 + GUT : col * GUT + GUT);
    const width = (st.pairs ? (COLS / 2) * (16 + GUT * 2) : COLS * (cw + GUT)) + GUT;
    const height = rows * (chh + GUT * 2) + GUT;
    return { cw, chh, rows, width, height, x: (col) => col * cw + gx(col), y: (row) => row * (chh + GUT * 2) + GUT };
  };

  let L = layout();
  const stage = new PixelStage({
    width: L.width, height: L.height, zoom: 'fit', maxFit: 6,
    onHover: (p) => { st.hover = p ? hit(p) : null; draw(); status(); },
    onClick: (p) => { const c = hit(p); if (c != null) { st.sel = c; draw(); inspector(); } },
  });

  function hit(p) {
    for (let i = 0; i < font.count; i++) {
      const col = i % COLS, row = Math.floor(i / COLS);
      const x = L.x(col), y = L.y(row);
      if (p.x >= x && p.x < x + 8 && p.y >= y - GUT && p.y < y + L.chh + GUT) return font.first + i;
    }
    return null;
  }

  function draw() {
    const ph = PHOSPHORS[st.phosphor];
    const img = new ImageData(L.width, L.height);
    const d = img.data;
    const bg = [0x11, 0x14, 0x1f];
    const cell = ph.off;
    for (let i = 0; i < d.length; i += 4) { d[i] = bg[0]; d[i + 1] = bg[1]; d[i + 2] = bg[2]; d[i + 3] = 255; }
    for (let i = 0; i < font.count; i++) {
      const code = font.first + i;
      const col = i % COLS, row = Math.floor(i / COLS);
      const x0 = L.x(col), y0 = L.y(row);
      const hl = code === st.sel ? [0x2a, 0x3c, 0x66] : code === st.hover ? [0x22, 0x2a, 0x40] : cell;
      for (let y = 0; y < L.chh; y++) {
        const bits = font.data[i * font.height + y];
        for (let x = 0; x < 8; x++) {
          const on = (bits >> (7 - x)) & 1;
          const c = on ? ph.on : hl;
          const o = ((y0 + y) * L.width + x0 + x) * 4;
          d[o] = c[0]; d[o + 1] = c[1]; d[o + 2] = c[2];
        }
      }
    }
    stage.put(img);
  }

  function status() {
    const c = st.hover;
    if (c == null) return app.status(st.sel != null ? `Selected 0x${fmtHex(st.sel, 2)}` : 'Hover a glyph · click to inspect');
    app.status(`char 0x${fmtHex(c, 2)} (${c})  ·  stock CP437 here: “${cp437(c)}”${st.pairs ? `  ·  sprite pair 0x${fmtHex(c & ~1, 2)}–0x${fmtHex(c | 1, 2)}` : ''}`);
  }

  // ---- big glyph preview for the inspector
  function bigGlyph(code, pair) {
    const codes = pair ? [code & ~1, code | 1] : [code];
    const sc = 14;
    const c = h('canvas', { width: codes.length * 8 * sc, height: font.height * sc, class: 'big-glyph' });
    const g = c.getContext('2d');
    const ph = PHOSPHORS[st.phosphor];
    g.fillStyle = hex(ph.off); g.fillRect(0, 0, c.width, c.height);
    codes.forEach((cc, k) => {
      for (let y = 0; y < font.height; y++) {
        const bits = glyphRow(font, cc, y);
        for (let x = 0; x < 8; x++) {
          g.fillStyle = (bits >> (7 - x)) & 1 ? hex(ph.on) : (x + y) % 2 ? 'rgba(255,255,255,0.025)' : 'rgba(0,0,0,0)';
          g.fillRect((k * 8 + x) * sc, y * sc, sc - 1, sc - 1);
        }
      }
    });
    return c;
  }

  function inspector() {
    const sections = [];
    if (st.sel != null) {
      const code = st.sel;
      const rows = Array.from({ length: font.height }, (_, y) => glyphRow(font, code, y));
      sections.push({ title: `Glyph 0x${fmtHex(code, 2)}`, body: h('div', { class: 'glyph-detail' },
        bigGlyph(code, st.pairs),
        h('table', { class: 'bits' }, rows.map((b, y) => h('tr', {},
          h('td', { class: 'muted' }, y), h('td', {}, fmtHex(b, 2)),
          h('td', { class: 'bin' }, b.toString(2).padStart(8, '0').replace(/0/g, '·').replace(/1/g, '█'))))),
        tester ? button('Insert into tester', () => { testInput.value += String.fromCharCode(code); renderTester(); }, { variant: 'subtle' }) : null,
      ) });
      sections.push({ title: 'Code', rows: [
        ['Hex / dec', `0x${fmtHex(code, 2)} / ${code}`],
        ['Stock CP437', `“${cp437(code)}”`],
        ['Bytes at', `+0x${fmtHex(asset.data.offset + (code - font.first) * font.height, 5)}`],
      ] });
    }
    sections.push({ title: 'Glyph set', rows: asset.meta });
    sections.push({ title: 'Notes', body: h('p', { class: 'note' }, asset.notes) });
    app.inspector(sections);
  }

  // ---- type tester (8×14 sets only: HGC.FNT supplies chars 0–127)
  let testInput, testCanvas;
  function renderTester() {
    if (!tester) return;
    const text = testInput.value || ' ';
    const lines = text.split('\n');
    const cols = Math.max(...lines.map((l) => l.length), 1);
    const sc = 2;
    testCanvas.width = cols * 8 * sc; testCanvas.height = lines.length * 14 * sc;
    const g = testCanvas.getContext('2d');
    const ph = PHOSPHORS[st.phosphor];
    g.fillStyle = hex(ph.off); g.fillRect(0, 0, testCanvas.width, testCanvas.height);
    g.fillStyle = hex(ph.on);
    lines.forEach((line, ly) => [...line].forEach((ch, lx) => {
      const code = ch.charCodeAt(0) & 0xff;
      const f = code < 128 ? tester.lower : tester.upper;
      for (let y = 0; y < 14; y++) {
        const bits = glyphRow(f, code, y);
        for (let x = 0; x < 8; x++) if ((bits >> (7 - x)) & 1) g.fillRect((lx * 8 + x) * sc, (ly * 14 + y) * sc, sc, sc);
      }
    }));
  }

  const body = h('div', { class: 'glyph-layout' }, stage.el);
  if (tester) {
    testInput = h('textarea', { class: 'tester-input', rows: 2, spellcheck: 'false', placeholder: 'Type to preview the in-game Hercules font…', oninput: renderTester });
    testInput.value = 'Reach For The Stars  \x80\x81 \x82\x83  Castor · Antares';
    testCanvas = h('canvas', { class: 'tester-canvas' });
    body.append(h('div', { class: 'tester' }, h('div', { class: 'tester-head' }, h('strong', {}, 'Type tester'), h('span', { class: 'muted' }, 'HGC.FNT for 0x00–0x7F, custom glyphs for 0x80 and up. Click a glyph and choose Insert.')), testInput, h('div', { class: 'tester-out' }, testCanvas)));
  }
  stageEl.append(body);

  const pairsT = toggle('Sprite pairs', st.pairs, (v) => { st.pairs = v; prefs.set(`gl.pairs.${asset.id}`, v); L = layout(); stage.resize(L.width, L.height); draw(); inspector(); },
    { hotkey: 'P', title: 'Most custom glyphs are halves of 16-pixel-wide sprites: join them' });
  toolbarEl.append(
    h('div', { class: 'tb-group' }, segmented(Object.entries(PHOSPHORS).map(([k, v]) => ({ value: k, label: k[0].toUpperCase() + k.slice(1), title: v.label })), st.phosphor,
      (v) => { st.phosphor = v; prefs.set('gl.phosphor', v); draw(); inspector(); renderTester(); }, { label: 'Colour' })),
    asset.data.first >= 0x80 ? h('div', { class: 'tb-group' }, pairsT) : null,
    h('div', { class: 'tb-spacer' }),
    zoomControls(stage),
    button([icon('download'), 'PNG'], async () => download(await canvasToBlob(stage.canvas), `${asset.id}.png`)),
  );

  draw(); status(); inspector(); renderTester();
  return {
    destroy: () => stage.destroy(),
    onKey: (e) => {
      const k = e.key.toLowerCase();
      if (k === 'p' && asset.data.first >= 0x80) { pairsT.input.click(); return true; }
      if (k === 'f') { stage.setZoom('fit'); return true; }
      if (k === '+' || k === '=') { stage.zoomBy(1); return true; }
      if (k === '-') { stage.zoomBy(-1); return true; }
      if (['arrowleft', 'arrowright', 'arrowup', 'arrowdown'].includes(k) && st.sel != null && !e.altKey) {
        const step = { arrowleft: -1, arrowright: 1, arrowup: -COLS, arrowdown: COLS }[k];
        const n = st.sel + step;
        if (n >= font.first && n < font.first + font.count) { st.sel = n; draw(); inspector(); }
        return true;
      }
      return false;
    },
  };
}
