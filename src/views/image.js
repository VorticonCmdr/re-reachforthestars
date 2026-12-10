import { h, segmented, toggle, select, button, icon, fmtBytes, download, canvasToBlob } from '../ui.js';
import { PixelStage, zoomControls } from './stage.js';
import { EGA16, CGA_SETS, PHOSPHORS, cgaPalette, cgaFromPCXHeader, toImageData, hex } from '../lib/palettes.js';

// Real display geometry of the card each PCX was made for.
export const SCREEN = {
  ega: { w: 640, h: 350, label: 'EGA 640×350, 16 colours' },
  cga: { w: 320, h: 200, label: 'CGA 320×200, 4 colours' },
  hgc: { w: 720, h: 348, label: 'Hercules 720×348, monochrome' },
};
const crtAspect = (w, hh) => (w * 3) / (4 * hh);

export function mountImage({ stageEl, toolbarEl, app, asset }) {
  const { pcx, kind } = asset.data;
  const prefs = app.prefs;
  const scr = SCREEN[kind];
  const headerCGA = kind === 'cga' ? cgaFromPCXHeader(pcx.header) : null;

  const st = {
    area: prefs.get('img.area', 'visible'),
    egaPal: prefs.get('img.egaPal', 'header'),
    cgaSet: prefs.get('img.cgaSet', headerCGA?.key || 'p1-low'),
    phosphor: prefs.get('img.phosphor', 'white'),
    crt: prefs.get('img.crt', true),
    grid: prefs.get('img.grid', false),
    scan: prefs.get('img.scan', false),
    isolate: null,
  };

  const palette = () => {
    if (kind === 'ega') return st.egaPal === 'header' ? pcx.header.headerPalette : EGA16;
    if (kind === 'cga') return cgaPalette(st.cgaSet, headerCGA.background);
    const p = PHOSPHORS[st.phosphor];
    return [p.off, p.on];
  };
  const dims = () => (st.area === 'visible' ? { w: scr.w, h: scr.h } : { w: pcx.width, h: pcx.height });

  const stage = new PixelStage({
    ...dimsWH(dims()), aspect: st.crt ? crtAspect(scr.w, scr.h) : 1, grid: st.grid, scanlines: st.scan,
    onHover: (p) => {
      if (!p) return app.status('');
      const idx = pcx.pixels[p.y * pcx.width + p.x];
      const c = palette()[idx];
      app.status(h('span', {}, `x ${p.x}  y ${p.y}`, h('span', { class: 'sw', style: { background: hex(c) } }), `index ${idx}  ${hex(c)}`,
        p.y >= scr.h ? h('span', { class: 'warn-chip' }, 'off-screen buffer') : null));
    },
  });

  function render() {
    const { w, h: hh } = dims();
    if (stage.w !== w || stage.h !== hh) stage.resize(w, hh);
    const pal = palette();
    const sub = new Uint8Array(w * hh);
    for (let y = 0; y < hh; y++) sub.set(pcx.pixels.subarray(y * pcx.width, y * pcx.width + w), y * w);
    const img = toImageData(sub, w, hh, pal);
    if (st.isolate != null) {
      const d = img.data;
      for (let i = 0; i < sub.length; i++) if (sub[i] !== st.isolate) { d[i * 4] *= 0.12; d[i * 4 + 1] *= 0.12; d[i * 4 + 2] *= 0.12; }
    }
    stage.put(img);
    renderInspector();
  }

  // ---- toolbar
  const tools = [
    segmented([
      { value: 'visible', label: 'Screen', title: `The ${scr.w}×${scr.h} area the game shows` },
      { value: 'full', label: 'Full buffer', title: `All ${pcx.width}×${pcx.height} rows stored in the PCX` },
    ], st.area, (v) => { st.area = v; prefs.set('img.area', v); render(); stage.setZoom(stage.zoomMode); }, { label: 'Area' }),
  ];
  if (kind === 'ega') tools.push(segmented([
    { value: 'header', label: 'PCX header', title: 'Palette stored in the file header (colour 6 is dark yellow)' },
    { value: 'hardware', label: 'EGA card', title: 'What a real EGA shows (colour 6 is brown)' },
  ], st.egaPal, (v) => { st.egaPal = v; prefs.set('img.egaPal', v); render(); }, { label: 'Palette' }));
  if (kind === 'cga') tools.push(select(
    Object.entries(CGA_SETS).map(([k, v]) => ({ value: k, label: v.label + (k === headerCGA.key ? ' (file header)' : '') })),
    st.cgaSet, (v) => { st.cgaSet = v; prefs.set('img.cgaSet', v); render(); }, { label: 'Palette' }));
  if (kind === 'hgc') tools.push(segmented(Object.entries(PHOSPHORS).map(([k, v]) => ({ value: k, label: k[0].toUpperCase() + k.slice(1), title: v.label })),
    st.phosphor, (v) => { st.phosphor = v; prefs.set('img.phosphor', v); render(); }, { label: 'Phosphor' }));

  const crtT = toggle('CRT aspect', st.crt, (v) => { st.crt = v; prefs.set('img.crt', v); stage.setAspect(v ? crtAspect(scr.w, scr.h) : 1); }, { hotkey: 'A', title: 'Stretch pixels the way a 4:3 monitor did' });
  const gridT = toggle('Grid', st.grid, (v) => { st.grid = v; prefs.set('img.grid', v); stage.setGrid(v); }, { hotkey: 'G' });
  const scanT = toggle('Scanlines', st.scan, (v) => { st.scan = v; prefs.set('img.scan', v); stage.setScanlines(v); }, { hotkey: 'S' });
  toolbarEl.append(
    h('div', { class: 'tb-group' }, ...tools),
    h('div', { class: 'tb-group' }, crtT, gridT, scanT),
    h('div', { class: 'tb-spacer' }),
    zoomControls(stage),
    button([icon('download'), 'PNG'], async () => download(await canvasToBlob(stage.canvas), asset.data.file.replace('.PCX', `-${st.area}.png`).toLowerCase()), { title: 'Save the current view at 1:1' }),
  );
  stageEl.append(stage.el);

  function renderInspector() {
    const pal = palette();
    const { w, h: hh } = dims();
    const counts = new Map();
    for (let y = 0; y < hh; y++) for (let x = 0; x < w; x++) { const i = pcx.pixels[y * pcx.width + x]; counts.set(i, (counts.get(i) || 0) + 1); }
    const total = w * hh;
    const swatches = h('div', { class: 'swatches' }, pal.map((c, i) => {
      const n = counts.get(i) || 0;
      return h('button', {
        type: 'button', class: `swatch ${st.isolate === i ? 'active' : ''} ${n ? '' : 'unused'}`,
        title: `Index ${i} · ${hex(c)} · ${n.toLocaleString()} px (${((n / total) * 100).toFixed(1)}%)\nClick to isolate`,
        onclick: () => { st.isolate = st.isolate === i ? null : i; render(); },
      }, h('span', { class: 'chip', style: { background: hex(c) } }), h('span', { class: 'swatch-i' }, i), h('span', { class: 'swatch-pct' }, n ? (n / total < 0.0001 ? '<0.01%' : `${((n / total) * 100).toFixed(n / total < 0.01 ? 2 : 0)}%`) : '–'));
    }));
    const hd = pcx.header;
    app.inspector([
      { title: 'Image', rows: [
        ['File', asset.data.file], ['Target', scr.label],
        ['Stored size', `${pcx.width} × ${pcx.height}`], ['Visible', `${scr.w} × ${scr.h}`],
        ['Bits/plane', `${hd.bpp} × ${hd.planes} plane${hd.planes > 1 ? 's' : ''}`],
        ['Bytes/line', hd.bytesPerLine],
      ] },
      { title: 'PCX header', rows: [
        ['Version', `${hd.version} (${({ 0: 'PC Paintbrush 2.5', 2: '2.8 with palette', 3: '2.8 no palette', 5: '3.0' })[hd.version] || '?'})`],
        ['Encoding', hd.encoding === 1 ? 'RLE' : hd.encoding], ['DPI field', `${hd.hdpi} × ${hd.vdpi}`],
        ['File size', fmtBytes(asset.data.bytes.length)],
        ['Packed ratio', `${((asset.data.bytes.length / (hd.bytesPerLine * hd.planes * pcx.height)) * 100).toFixed(0)}% of raw`],
        ...(headerCGA ? [['CGA hint', `bg ${headerCGA.background}, byte 0x${headerCGA.raw.toString(16)} → ${CGA_SETS[headerCGA.key].label}`]] : []),
      ] },
      { title: 'Palette (click to isolate)', body: swatches },
      { title: 'Notes', body: h('p', { class: 'note' }, asset.notes) },
    ]);
  }

  render();
  return {
    destroy: () => stage.destroy(),
    onKey: (e) => {
      const k = e.key.toLowerCase();
      if (k === 'a') { crtT.input.click(); return true; }
      if (k === 'g') { gridT.input.click(); return true; }
      if (k === 's') { scanT.input.click(); return true; }
      if (k === 'f') { stage.setZoom('fit'); return true; }
      if (k === '1') { stage.setZoom(1); return true; }
      if (k === '+' || k === '=') { stage.zoomBy(1); return true; }
      if (k === '-') { stage.zoomBy(-1); return true; }
      return false;
    },
  };
}

function dimsWH({ w, h }) { return { width: w, height: h }; }
