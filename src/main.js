import './style.css';
import { h, icon, kbd, fmtHex } from './ui.js';
import { loadFromServer, loadFromDrop, GAME_FILES } from './lib/loader.js';
import { unexepack } from './lib/exe.js';
import { decodePCX } from './lib/pcx.js';
import { analyseRFTS, SFX, DISPLAY_CARDS } from './lib/rfts.js';
import { toImageData, cgaPalette, cgaFromPCXHeader } from './lib/palettes.js';
import { mountOverview } from './views/overview.js';
import { mountImage, SCREEN } from './views/image.js';
import { mountGlyphs } from './views/glyphs.js';
import { mountSfx, mountSoundboard } from './views/sound.js';
import { mountMap } from './views/map.js';
import { mountText } from './views/text.js';
import { mountExe, mountStrings, mountIni } from './views/data.js';
import { extractStrings } from './lib/exe.js';

// ------------------------------------------------------------ preferences
const prefs = {
  store: JSON.parse(localStorage.getItem('rfts-viewer') || '{}'),
  get(k, d) { return k in this.store ? this.store[k] : d; },
  set(k, v) { this.store[k] = v; localStorage.setItem('rfts-viewer', JSON.stringify(this.store)); },
};

const root = document.getElementById('app');

// ------------------------------------------------------------ boot
async function boot() {
  root.replaceChildren(h('div', { class: 'boot' }, h('div', { class: 'boot-star' }), h('div', {}, 'Reading game files…')));
  const files = await loadFromServer();
  if (!files.has('RFTS.EXE')) return dropScreen();
  start(files);
}

function dropScreen(error) {
  const input = h('input', { type: 'file', multiple: true, webkitdirectory: true, hidden: true, onchange: async (e) => accept(await loadFromDrop(e.target.files)) });
  const zone = h('div', { class: 'dropzone', tabindex: '0', role: 'button', onclick: () => input.click(), onkeydown: (e) => { if (e.key === 'Enter' || e.key === ' ') input.click(); } },
    h('div', { class: 'drop-icon' }, icon('upload', 28)),
    h('h2', {}, 'Drop the game folder here'),
    h('p', {}, 'Nothing is uploaded: the files are decoded locally in your browser.'),
    h('p', { class: 'muted small' }, 'Expected: ', GAME_FILES.join(' · ')),
    error ? h('p', { class: 'error' }, error) : null,
    input);
  async function accept(files) {
    if (!files.has('RFTS.EXE')) return dropScreen('RFTS.EXE was not among the dropped files.');
    start(files);
  }
  ['dragenter', 'dragover'].forEach((t) => zone.addEventListener(t, (e) => { e.preventDefault(); zone.classList.add('over'); }));
  zone.addEventListener('dragleave', () => zone.classList.remove('over'));
  zone.addEventListener('drop', async (e) => { e.preventDefault(); zone.classList.remove('over'); accept(await loadFromDrop(e.dataTransfer)); });
  root.replaceChildren(h('div', { class: 'drop-page' },
    h('div', { class: 'brand big' }, h('span', { class: 'brand-mark' }), 'RFTS Asset Viewer'),
    zone,
    h('p', { class: 'muted small' }, 'Tip: put the files in ', h('code', {}, './game/'), ' and run ', h('code', {}, 'npm run dev'), ' to load them automatically.')));
}

// ------------------------------------------------------------ catalogue
function buildCatalogue(files) {
  const app = { files, prefs, pcx: {}, fonts: {} };
  const rftsPack = unexepack(files.get('RFTS.EXE'));
  app.rftsPack = rftsPack;
  app.rfts = analyseRFTS(rftsPack.image);
  for (const n of ['EGA.PCX', 'CGA.PCX', 'HGC.PCX']) if (files.has(n)) app.pcx[n] = decodePCX(files.get(n));
  if (files.has('HGC.FNT')) app.fonts.hgc = { data: files.get('HGC.FNT'), height: 14, count: 128, first: 0 };
  app.fonts.hi14 = { ...app.rfts.glyphs14 };
  app.fonts.hi8 = { ...app.rfts.glyphs8 };

  const groups = [];
  const G = (id, title, iconName, items) => { if (items.length) groups.push({ id, title, icon: iconName, items }); };

  G('home', 'Overview', 'home', [{ id: 'overview', title: 'Overview', subtitle: 'Start here', mount: mountOverview }]);

  const screenNotes = {
    ega: 'The stored image is 640×700, twice the height of the EGA screen. The lower 350 rows are a magenta block, probably leftover video memory from the paint program. In the PCX header palette, colour 6 is dark yellow (AA AA 00); on a real EGA card it is brown (AA 55 00).',
    cga: 'Stored as 320×400: the visible title is the top 200 rows. The header asks for palette 1 at low intensity (cyan / magenta / grey). The game also has an “Alternate CGA colours” setting.',
    hgc: 'Stored as 720×696: the top 348 rows are the Hercules screen. The lower half holds what looks like a leftover memory page with a faint diagonal pattern.',
  };
  G('screens', 'Screens', 'image', ['EGA', 'CGA', 'HGC'].filter((k) => app.pcx[`${k}.PCX`]).map((k) => {
    const kind = k.toLowerCase();
    const pcx = app.pcx[`${k}.PCX`];
    return { id: `screen-${kind}`, title: `Title · ${k === 'HGC' ? 'Hercules' : k}`, subtitle: `${k}.PCX`, badge: `${SCREEN[kind].w}×${SCREEN[kind].h}`, thumb: thumbFor(kind, pcx),
      mount: mountImage, data: { pcx, kind, file: `${k}.PCX`, bytes: files.get(`${k}.PCX`) }, notes: screenNotes[kind] };
  }));

  const fontItems = [];
  if (app.fonts.hgc) fontItems.push({ id: 'font-hgc', title: 'Hercules text font', subtitle: 'HGC.FNT', badge: '8×14',
    mount: mountGlyphs, data: { font: app.fonts.hgc, first: 0, offset: 0, tester: { lower: app.fonts.hgc, upper: app.fonts.hi14 } },
    meta: [['File', 'HGC.FNT'], ['Glyphs', '128 (0x00–0x7F)'], ['Cell', '8 × 14'], ['Size', '1792 bytes, no header']],
    notes: 'A Hercules card has no graphics-mode character ROM, so the game ships its own font for codes 0–127. The shapes match the IBM MDA/EGA 8×14 ROM font. Codes 0x80 and up come from the custom glyph table inside RFTS.EXE.' });
  fontItems.push({ id: 'glyphs-14', title: 'Custom glyphs · 8×14', subtitle: 'RFTS.EXE · Hercules', badge: '124',
    mount: mountGlyphs, data: { font: app.fonts.hi14, first: 0x80, offset: app.rfts.glyphs14.offset, pairsDefault: true, tester: app.fonts.hgc ? { lower: app.fonts.hgc, upper: app.fonts.hi14 } : null },
    meta: [['Location', `image +0x${fmtHex(app.rfts.glyphs14.offset, 5)}`], ['Codes', '0x80–0xFB'], ['Cell', '8 × 14'], ['Used on', 'Hercules']],
    notes: 'Map and interface graphics drawn as characters: star symbols in several states, fleet and ship icons facing different ways, double-line window frames, planet boxes and dot patterns. Turn on Sprite pairs to see the 16-pixel-wide shapes whole.' });
  fontItems.push({ id: 'glyphs-8', title: 'Custom glyphs · 8×8', subtitle: 'RFTS.EXE · CGA/EGA/Tandy', badge: '124',
    mount: mountGlyphs, data: { font: app.fonts.hi8, first: 0x80, offset: app.rfts.glyphs8.offset, pairsDefault: true, tester: null },
    meta: [['Location', `image +0x${fmtHex(app.rfts.glyphs8.offset, 5)}`], ['Codes', '0x80–0xFB'], ['Cell', '8 × 8'], ['Used on', 'CGA · Tandy · EGA']],
    notes: 'The same 124 shapes redrawn for 8-pixel character cells. Codes 0–127 come from the BIOS ROM font on these cards, so the game does not include them.' });
  G('fonts', 'Fonts & sprites', 'font', fontItems);

  G('sound', 'Sound', 'sound', [
    { id: 'soundboard', title: 'Sound board', subtitle: 'All effects', badge: String(SFX.length), mount: mountSoundboard },
    ...SFX.map((fx) => ({ id: fx.id, title: fx.name, subtitle: fx.addr, mount: mountSfx, data: { sfx: fx }, indent: true })),
  ]);

  G('maps', 'Maps', 'map', [{ id: 'galaxy', title: 'Galaxy · default map', subtitle: '54 stars · 35 debris', badge: '34×23', mount: mountMap }]);

  const docNotes = {
    'README.DOC': 'The full readme for v3.01: Setup options, corrections to the tutorial, memory requirements (it runs in 256K, but barely), display support and command tips.',
    'README.BAT': 'Prints README1–3.DOC one page at a time, with TYPE and PAUSE.',
    'SOUND.BAT': 'Despite the name, it only runs SETUP.',
  };
  G('text', 'Documents', 'text', ['README.DOC', 'README1.DOC', 'README2.DOC', 'README3.DOC', 'README.BAT', 'SOUND.BAT'].filter((n) => files.has(n)).map((n) => ({
    id: `doc-${n.toLowerCase().replace('.', '-')}`, title: n, subtitle: n.endsWith('.BAT') ? 'Batch file' : 'Readme', mount: mountText, data: { file: n, bytes: files.get(n) }, notes: docNotes[n],
  })));

  const D = app.rfts.DG, img = rftsPack.image;
  const C = { code: '#7aa2ff', snd: '#ff7ab6', glyph: '#ffb547', data: '#5ce1e6', map: '#7fe08a', crt: '#a78bfa' };
  const rftsAnn = [
    { start: 0x1231a, end: 0x12354, label: 'Speaker on/off, set frequency, read ticks', color: C.snd },
    { start: 0x12a10, end: 0x12dde, label: 'Sound effects segment (12A1)', color: C.snd },
    { start: 0x1d630, end: 0x1d64b, label: 'Program entry 1CCD:0960 (MSC startup, mov di, DGROUP)', color: C.crt },
    { start: app.rfts.glyphs14.offset, end: app.rfts.glyphs14.offset + 124 * 14, label: 'Custom glyphs 8×14', color: C.glyph },
    { start: app.rfts.glyphs8.offset, end: app.rfts.glyphs8.offset + 124 * 8, label: 'Custom glyphs 8×8', color: C.glyph },
    { start: D, end: D + 0x50, label: 'DGROUP start · MSC copyright', color: C.crt },
    { start: D + 0xb7, end: D + 0x21b, label: 'Star names', color: C.map },
    { start: D + 0x35a, end: D + 0x364, label: 'Spectral class name pointers', color: C.data },
    { start: D + 0x38c, end: D + 0x38c + 108, label: 'Star name pointers ×54', color: C.data },
    { start: D + 0x8c4, end: D + 0x8c4 + 216, label: 'Star coordinates ×54', color: C.map },
    { start: D + 0x99c, end: D + 0x99c + 108, label: 'Star spectral classes ×54', color: C.map },
    { start: D + 0xa08, end: D + 0xa08 + 140, label: 'Debris hexes ×35', color: C.map },
    { start: D + 0xa94, end: D + 0xa94 + 70, label: 'Debris types ×35', color: C.map },
    { start: D + 0xada, end: D + 0xada + 30, label: 'Planet roll thresholds by class', color: C.data },
  ];
  const exeItems = [{ id: 'exe-rfts', title: 'RFTS.EXE', subtitle: 'Main program', badge: 'MSC 4', mount: mountExe,
    data: { file: 'RFTS.EXE', bytes: files.get('RFTS.EXE'), unpacked: rftsPack, annotations: rftsAnn, compiler: 'Microsoft C 4.0' },
    notes: 'Large-model C program. The packed file is 153 KB and unpacks to a 149 KB load image. Every asset in this viewer apart from the PCX screens and HGC.FNT is pulled from this image.' }];
  if (files.has('SETUP.EXE')) {
    const sp = unexepack(files.get('SETUP.EXE'));
    app.setupPack = sp;
    exeItems.push({ id: 'exe-setup', title: 'SETUP.EXE', subtitle: 'Configuration tool', badge: 'MSC 4', mount: mountExe,
      data: { file: 'SETUP.EXE', bytes: files.get('SETUP.EXE'), unpacked: sp, annotations: [], compiler: 'Microsoft C 4.0' },
      notes: 'Writes RFTS.INI. Shares the window and dialog library with the game (the same “Choose File” and “Uninitialised Dialog Box” strings appear in both).' });
  }
  const dataItems = [
    { id: 'strings-rfts', title: 'Strings · RFTS.EXE', subtitle: `${app.rfts.strings.length} strings`, mount: mountStrings, data: { strings: app.rfts.strings, file: 'RFTS.EXE' } },
  ];
  if (app.setupPack) {
    const i = findDG(app.setupPack.image);
    dataItems.push({ id: 'strings-setup', title: 'Strings · SETUP.EXE', subtitle: 'DGROUP strings', mount: mountStrings,
      data: { strings: extractStrings(app.setupPack.image, i, app.setupPack.image.length, 3).map((x) => ({ ...x, dgOffset: x.offset - i })), file: 'SETUP.EXE' } });
  }
  if (files.has('RFTS.INI')) dataItems.push({ id: 'ini', title: 'RFTS.INI', subtitle: 'Setup record', badge: `${files.get('RFTS.INI').length} B`, mount: mountIni, data: { bytes: files.get('RFTS.INI'), cards: DISPLAY_CARDS } });
  G('data', 'Data', 'data', dataItems);
  G('exe', 'Executables', 'chip', exeItems);

  app.groups = groups;
  app.items = groups.flatMap((g) => g.items.map((i) => ({ ...i, group: g })));
  return app;
}

function findDG(image) {
  const s = 'C Library - (C)Copyright Microsoft Corp 1986';
  for (let i = 0; i < image.length - s.length; i++) {
    let ok = true;
    for (let j = 0; j < s.length && ok; j++) ok = image[i + j] === s.charCodeAt(j);
    if (ok) return i - 8;
  }
  return 0;
}

function thumbFor(kind, pcx) {
  const { w, h: hh } = SCREEN[kind];
  const pal = kind === 'ega' ? pcx.header.headerPalette : kind === 'cga' ? cgaPalette(cgaFromPCXHeader(pcx.header).key) : [[8, 9, 12], [235, 238, 242]];
  const c = document.createElement('canvas');
  c.width = w; c.height = hh;
  c.getContext('2d').putImageData(toImageData(pcx.pixels.subarray(0, w * hh), w, hh, pal), 0, 0);
  return c.toDataURL();
}

// ------------------------------------------------------------ shell
function start(files) {
  let app;
  try { app = buildCatalogue(files); } catch (e) { console.error(e); return dropScreen(`Could not decode the files: ${e.message}`); }

  const searchInput = h('input', { type: 'search', placeholder: 'Search assets', 'aria-label': 'Search assets', class: 'side-search' });
  const nav = h('nav', { class: 'side-nav', 'aria-label': 'Assets' });
  const toolbar = h('div', { class: 'toolbar', role: 'toolbar' });
  const stage = h('div', { class: 'stage' });
  const statusEl = h('div', { class: 'status-text' });
  const inspectorBody = h('div', { class: 'inspector-body' });
  const titleEl = h('div', { class: 'crumb' });
  const inspectorBtn = h('button', { type: 'button', class: 'btn icon-btn', title: 'Toggle inspector (I)', 'aria-pressed': 'true', onclick: () => toggleInspector() }, icon('panel'));
  const shell = h('div', { class: `shell ${prefs.get('ui.inspector', true) ? '' : 'no-inspector'}` },
    h('header', { class: 'topbar' },
      h('div', { class: 'brand' }, h('span', { class: 'brand-mark', 'aria-hidden': 'true' }), h('span', {}, 'Reach for the Stars'), h('span', { class: 'brand-sub' }, 'asset viewer')),
      titleEl,
      h('div', { class: 'top-actions' },
        h('span', { class: 'chip ok', title: [...files.keys()].join(', ') }, `${files.size} files`),
        h('button', { type: 'button', class: 'btn icon-btn', title: 'Keyboard shortcuts (?)', onclick: () => help() }, icon('help')),
        inspectorBtn)),
    h('aside', { class: 'sidebar' }, h('div', { class: 'side-search-wrap' }, icon('search', 14), searchInput, kbd('/')), nav),
    h('main', { class: 'main' }, toolbar, stage, h('footer', { class: 'statusbar' }, statusEl)),
    h('aside', { class: 'inspector', 'aria-label': 'Inspector' }, inspectorBody));
  root.replaceChildren(shell);

  function toggleInspector(force) {
    const on = force ?? shell.classList.contains('no-inspector');
    shell.classList.toggle('no-inspector', !on);
    inspectorBtn.setAttribute('aria-pressed', String(on));
    prefs.set('ui.inspector', on);
  }

  app.status = (content) => statusEl.replaceChildren(content instanceof Node ? content : document.createTextNode(content || ''));
  app.inspector = (sections) => {
    inspectorBody.replaceChildren(...sections.map((sec) => h('section', { class: 'insp-section' },
      h('h4', {}, sec.title),
      sec.rows ? h('dl', { class: 'kv' }, sec.rows.map(([k, v]) => [h('dt', {}, k), h('dd', {}, v)])) : null,
      sec.body || null)));
  };
  app.navigate = (id) => { if (location.hash !== `#/${id}`) location.hash = `#/${id}`; else route(); };

  // ---- sidebar
  let current = null, view = null;
  function renderNav() {
    const q = searchInput.value.trim().toLowerCase();
    nav.replaceChildren(...app.groups.map((g) => {
      const items = g.items.filter((i) => !q || `${i.title} ${i.subtitle || ''} ${g.title}`.toLowerCase().includes(q));
      if (!items.length) return null;
      return h('div', { class: 'nav-group' },
        h('div', { class: 'nav-group-title' }, icon(g.icon, 14), g.title, h('span', { class: 'nav-count' }, g.items.length)),
        items.map((i) => h('a', { href: `#/${i.id}`, class: `nav-item ${i.indent ? 'indent' : ''} ${current?.id === i.id ? 'active' : ''}`, 'aria-current': current?.id === i.id ? 'page' : null },
          i.thumb ? h('img', { class: 'nav-thumb', src: i.thumb, alt: '' }) : null,
          h('span', { class: 'nav-text' }, h('span', { class: 'nav-title' }, i.title), i.subtitle && !i.indent ? h('span', { class: 'nav-sub' }, i.subtitle) : null),
          i.badge ? h('span', { class: 'nav-badge' }, i.badge) : null)));
    }).filter(Boolean));
    if (!nav.children.length) nav.append(h('div', { class: 'nav-empty' }, 'No assets match.'));
    nav.querySelector('.active')?.scrollIntoView({ block: 'nearest' });
  }
  searchInput.addEventListener('input', renderNav);
  searchInput.addEventListener('keydown', (e) => {
    if (e.key === 'Enter') { const first = nav.querySelector('.nav-item'); if (first) { location.hash = first.getAttribute('href'); searchInput.blur(); } }
    if (e.key === 'Escape') { searchInput.value = ''; renderNav(); searchInput.blur(); }
  });

  function route() {
    const id = location.hash.replace(/^#\//, '') || 'overview';
    const item = app.items.find((i) => i.id === id) || app.items[0];
    if (view) { try { view.destroy?.(); } catch (e) { console.error(e); } }
    current = item;
    toolbar.replaceChildren(); stage.replaceChildren(); app.status(''); app.inspector([]);
    toolbar.hidden = item.mount === mountOverview;
    titleEl.replaceChildren(h('span', { class: 'crumb-group' }, item.group.title), h('span', { class: 'crumb-sep' }, '/'), h('span', {}, item.title));
    document.title = `${item.title} · RFTS Asset Viewer`;
    stage.className = `stage view-${item.mount.name}`;
    try {
      view = item.mount({ stageEl: stage, toolbarEl: toolbar, app, asset: item });
    } catch (e) {
      console.error(e);
      stage.replaceChildren(h('div', { class: 'page' }, h('p', { class: 'error' }, `This view failed: ${e.message}`)));
      view = null;
    }
    toolbar.hidden = !toolbar.children.length;
    renderNav();
  }
  window.addEventListener('hashchange', route);

  function step(dir) {
    const vis = [...nav.querySelectorAll('.nav-item')];
    const i = vis.findIndex((a) => a.classList.contains('active'));
    const n = vis[Math.max(0, Math.min(vis.length - 1, i + dir))];
    if (n) location.hash = n.getAttribute('href');
  }

  // ---- keyboard
  document.addEventListener('keydown', (e) => {
    const t = e.target;
    if (t.matches?.('input, textarea, select') ) return;
    if (document.querySelector('.modal')) { if (e.key === 'Escape' || e.key === '?') document.querySelector('.modal').remove(); return; }
    if (e.metaKey || e.ctrlKey) return;
    if (e.key === '/') { e.preventDefault(); searchInput.focus(); searchInput.select(); return; }
    if (e.key === '?') { help(); return; }
    if (view?.onKey?.(e)) { e.preventDefault(); return; }
    if (e.key === 'i' || e.key === 'I') { toggleInspector(); return; }
    if (e.key === 'ArrowDown' || e.key === 'j') { e.preventDefault(); step(1); }
    if (e.key === 'ArrowUp' || e.key === 'k') { e.preventDefault(); step(-1); }
    if (e.key === 'h' || e.key === 'Home') app.navigate('overview');
  });

  function help() {
    const rows = [
      ['General', [['/', 'Search assets'], ['↑ ↓ or J K', 'Previous / next asset'], ['I', 'Toggle inspector'], ['H', 'Overview'], ['?', 'This help']]],
      ['Images & glyphs', [['+ −', 'Zoom'], ['F', 'Fit'], ['1', 'Actual pixels'], ['A', 'CRT aspect'], ['G', 'Pixel grid'], ['S', 'Scanlines'], ['P', 'Sprite pairs'], ['⌘/Ctrl + wheel', 'Zoom'], ['Drag', 'Pan']]],
      ['Sound', [['Space', 'Play / stop'], ['1–9, 0', 'Play effect (board)'], ['← →', 'Select effect (board)'], ['Enter', 'Open selected effect']]],
      ['Map', [['N', 'Names'], ['G', 'Grid'], ['D', 'Debris'], ['F', 'Find star'], ['Esc', 'Clear selection']]],
    ];
    const m = h('div', { class: 'modal', role: 'dialog', 'aria-modal': 'true', 'aria-label': 'Keyboard shortcuts', onclick: (e) => { if (e.target === m) m.remove(); } },
      h('div', { class: 'modal-card' },
        h('div', { class: 'modal-head' }, h('h3', {}, 'Keyboard shortcuts'), h('button', { type: 'button', class: 'btn icon-btn', onclick: () => m.remove(), 'aria-label': 'Close' }, '✕')),
        h('div', { class: 'help-grid' }, rows.map(([title, keys]) => h('div', {}, h('h4', {}, title), h('dl', { class: 'keys' }, keys.map(([k, v]) => [h('dt', {}, k.split(' or ').map((x, i) => [i ? ' or ' : '', kbd(x)])), h('dd', {}, v)])))))));
    document.body.append(m);
  }

  route();
}

boot();
