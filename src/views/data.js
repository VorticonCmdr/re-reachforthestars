import { h, segmented, button, icon, download, fmtHex, fmtBytes, toast } from '../ui.js';

// ------------------------------------------------------------ hex viewer
export class HexView {
  constructor(bytes, { annotations = [], base = 0, onSelect } = {}) {
    this.bytes = bytes; this.ann = annotations; this.base = base; this.onSelect = onSelect;
    this.rowH = 20; this.sel = null;
    this.inner = h('div', { class: 'hex-inner' });
    this.spacer = h('div', { class: 'hex-spacer' }, this.inner);
    this.el = h('div', { class: 'hex-view', tabindex: '0' }, this.spacer);
    this.rows = Math.ceil(bytes.length / 16);
    this.spacer.style.height = `${this.rows * this.rowH}px`;
    this.el.addEventListener('scroll', () => this.render());
    this.el.addEventListener('click', (e) => {
      const b = e.target.closest('[data-o]');
      if (b) this.select(+b.dataset.o);
    });
    new ResizeObserver(() => this.render()).observe(this.el);
  }
  annAt(o) { return this.ann.find((a) => o >= a.start && o < a.end); }
  select(o) { this.sel = o; this.render(); this.onSelect?.(o); }
  jump(o) { this.el.scrollTop = Math.floor(o / 16) * this.rowH - this.rowH * 2; this.select(o); }
  render() {
    const first = Math.max(0, Math.floor(this.el.scrollTop / this.rowH) - 4);
    const count = Math.ceil(this.el.clientHeight / this.rowH) + 8;
    const frag = document.createDocumentFragment();
    for (let r = first; r < Math.min(this.rows, first + count); r++) {
      const o0 = r * 16;
      const hexCells = [], ascCells = [];
      for (let i = 0; i < 16; i++) {
        const o = o0 + i;
        if (o >= this.bytes.length) { hexCells.push(h('span', { class: 'hb empty' }, '  ')); continue; }
        const v = this.bytes[o];
        const a = this.annAt(o);
        const cls = `hb ${v === 0 ? 'z' : ''} ${o === this.sel ? 'sel' : ''}`;
        const style = a ? { background: a.color + '2e', boxShadow: `inset 0 -2px 0 ${a.color}` } : null;
        hexCells.push(h('span', { class: cls, 'data-o': o, style, title: a ? a.label : '' }, fmtHex(v, 2)));
        ascCells.push(h('span', { class: `ha ${o === this.sel ? 'sel' : ''}`, 'data-o': o, style: a ? { color: a.color } : null }, v >= 32 && v < 127 ? String.fromCharCode(v) : '·'));
      }
      frag.append(h('div', { class: 'hex-row', style: { top: `${r * this.rowH}px` } },
        h('span', { class: 'ho' }, fmtHex(this.base + o0, 5)), h('span', { class: 'hh' }, hexCells), h('span', { class: 'hasc' }, ascCells)));
    }
    this.inner.replaceChildren(frag);
  }
}

function inspectBytes(bytes, o) {
  const u8 = bytes[o], u16 = bytes[o] | (bytes[o + 1] << 8), u32 = (u16 + (bytes[o + 2] << 16) + (bytes[o + 3] << 24)) >>> 0;
  return `offset 0x${fmtHex(o, 5)}  ·  u8 ${u8}  ·  u16 ${u16} (0x${fmtHex(u16)})  ·  u32 ${u32}  ·  bin ${u8.toString(2).padStart(8, '0')}`;
}

function annotationList(ann, onJump) {
  return h('div', { class: 'ann-list' }, ann.map((a) => h('button', { type: 'button', class: 'ann', onclick: () => onJump(a.start) },
    h('span', { class: 'dot', style: { background: a.color } }),
    h('span', { class: 'grow' }, a.label),
    h('span', { class: 'mono muted' }, fmtHex(a.start, 5)))));
}

// ------------------------------------------------------------ executable
export function mountExe({ stageEl, toolbarEl, app, asset }) {
  const { bytes, unpacked, annotations, compiler } = asset.data;
  const mz = unpacked.mz, ep = unpacked.header;
  const st = { which: 'image' };
  const hexWrap = h('div', { class: 'hex-wrap' });
  let hv;
  const show = () => {
    const isImg = st.which === 'image';
    hv = new HexView(isImg ? unpacked.image : bytes, {
      annotations: isImg ? annotations : [
        { start: 0, end: mz.headerSize, label: 'MZ header', color: '#7aa2ff' },
        { start: mz.headerSize, end: mz.headerSize + unpacked.packedLen, label: 'Packed program image', color: '#5ce1e6' },
        { start: ep.headerOffset, end: ep.headerOffset + 16, label: 'EXEPACK header (“RB”)', color: '#ffb547' },
        { start: ep.headerOffset + 16, end: bytes.length, label: 'EXEPACK stub + relocations', color: '#ff7ab6' },
      ],
      onSelect: (o) => app.status(inspectBytes(isImg ? unpacked.image : bytes, o)),
    });
    hexWrap.replaceChildren(hv.el);
    requestAnimationFrame(() => hv.render());
    inspector();
  };

  const facts = [
    ['Compiler', compiler],
    ['Packer', 'Microsoft EXEPACK'],
    ['File size', `${bytes.length.toLocaleString()} B`],
    ['Unpacked image', `${unpacked.image.length.toLocaleString()} B`],
  ];
  stageEl.append(h('div', { class: 'exe-page' },
    h('div', { class: 'fact-row' }, facts.map(([k, v]) => h('div', { class: 'fact' }, h('div', { class: 'fact-k' }, k), h('div', { class: 'fact-v' }, v)))),
    hexWrap));

  toolbarEl.append(h('div', { class: 'tb-group' }, segmented([
    { value: 'image', label: 'Unpacked image', title: 'Memory image after EXEPACK decompression' },
    { value: 'file', label: 'File on disk', title: 'Raw bytes as stored' },
  ], st.which, (v) => { st.which = v; show(); }, { label: 'Bytes' })),
  h('div', { class: 'tb-spacer' }),
  button([icon('download'), 'Unpacked .bin'], () => download(new Blob([unpacked.image]), asset.data.file.replace('.EXE', '.unpacked.bin').toLowerCase()), { title: 'Save the decompressed load image for Ghidra/IDA (load at segment 0)' }));

  function inspector() {
    const ann = st.which === 'image' ? annotations : [];
    app.inspector([
      { title: 'MZ header', rows: [['Header', `${mz.headerSize} bytes`], ['Relocations', mz.relocCount], ['Entry CS:IP', `${fmtHex(mz.cs)}:${fmtHex(mz.ip)}`], ['Stack SS:SP', `${fmtHex(mz.ss)}:${fmtHex(mz.sp)}`], ['Min alloc', `${mz.minAlloc} paras`]] },
      { title: 'EXEPACK', rows: [['Real CS:IP', `${fmtHex(ep.realCS)}:${fmtHex(ep.realIP)}`], ['Real SS:SP', `${fmtHex(ep.realSS)}:${fmtHex(ep.realSP)}`], ['Dest length', `${ep.destLen} paras`], ['Relocations', unpacked.relocs.length], ['Packed data', `${unpacked.packedLen.toLocaleString()} B (${((unpacked.packedLen / unpacked.image.length) * 100).toFixed(1)}%)`]] },
      ann.length ? { title: 'Annotated regions', body: annotationList(ann, (o) => hv.jump(o)) } : null,
      asset.notes ? { title: 'Notes', body: h('p', { class: 'note' }, asset.notes) } : null,
    ].filter(Boolean));
  }
  show();
  app.status('Click a byte to decode it');
  return { destroy() {}, onKey: () => false };
}

// ------------------------------------------------------------ strings
export function mountStrings({ stageEl, toolbarEl, app, asset }) {
  const { strings, file } = asset.data;
  const st = { q: '', kind: 'all' };
  const isFmt = (t) => /%[0-9]*[sdx]/.test(t);
  const tbody = h('tbody', {});
  const countEl = h('span', { class: 'muted small' });
  const render = () => {
    const q = st.q.toLowerCase();
    const list = strings.filter((x) => (!q || x.text.toLowerCase().includes(q)) && (st.kind === 'all' || (st.kind === 'fmt' ? isFmt(x.text) : !isFmt(x.text) && /[a-z]{3}/i.test(x.text))));
    countEl.textContent = `${list.length} of ${strings.length}`;
    tbody.replaceChildren(...list.slice(0, 2000).map((x) => h('tr', { onclick: () => { navigator.clipboard?.writeText(x.text); toast('Copied'); } },
      h('td', { class: 'mono muted' }, x.dgOffset != null ? fmtHex(x.dgOffset) : ''),
      h('td', { class: 'mono muted' }, fmtHex(x.offset, 5)),
      h('td', { class: 'num muted' }, x.text.length),
      h('td', { class: 'str' }, highlight(x.text, q)))));
  };
  const search = h('input', { type: 'search', placeholder: 'Filter strings…', class: 'grow-input', oninput: (e) => { st.q = e.target.value; render(); }, onkeydown: (e) => e.stopPropagation() });
  toolbarEl.append(h('div', { class: 'tb-group' }, search, segmented([{ value: 'all', label: 'All' }, { value: 'text', label: 'Words' }, { value: 'fmt', label: 'printf formats' }], 'all', (v) => { st.kind = v; render(); })), h('div', { class: 'tb-spacer' }), countEl);
  stageEl.append(h('div', { class: 'page table-page' }, h('table', { class: 'data-table strings' },
    h('thead', {}, h('tr', {}, h('th', {}, 'DGROUP'), h('th', {}, 'Image'), h('th', {}, 'Len'), h('th', {}, 'Text'))), tbody)));
  render();
  app.inspector([
    { title: 'Strings', rows: [['Source', file], ['Segment', 'DGROUP (initialised data)'], ['Count', strings.length], ['Min length', '3 chars, NUL-terminated']] },
    { title: 'Tip', body: h('p', { class: 'note' }, 'Click a row to copy it. DGROUP offsets match the near pointers in the code: “mov ax, 0x05E0” loads the string at DGROUP:05E0.') },
  ]);
  return { destroy() {}, onKey: (e) => { if (e.key === '/') { search.focus(); return true; } return false; } };
}

function highlight(text, q) {
  if (!q) return text;
  const i = text.toLowerCase().indexOf(q);
  if (i < 0) return text;
  return [text.slice(0, i), h('mark', {}, text.slice(i, i + q.length)), text.slice(i + q.length)];
}

// ------------------------------------------------------------ RFTS.INI
export function mountIni({ stageEl, app, asset }) {
  const b = asset.data.bytes;
  const pathEnd = b.indexOf(0, 13);
  const fields = [
    { start: 0, end: 1, label: 'Display card (?)', value: `${b[0]} → ${asset.data.cards[b[0]] ?? '?'} in SETUP’s list order`, color: '#ffb547' },
    { start: 1, end: 3, label: 'Unknown', value: `${b[1]}, ${b[2]}`, color: '#7aa2ff' },
    { start: 3, end: 12, label: 'Option words / flags (?)', value: Array.from(b.subarray(3, 12)).join(' '), color: '#5ce1e6' },
    { start: 12, end: pathEnd + 1, label: 'Saved game directory', value: `“${String.fromCharCode(...b.subarray(12, pathEnd)).replace(/\0/g, '␀')}”`, color: '#7fe08a' },
    { start: pathEnd + 1, end: b.length, label: 'Trailer', value: Array.from(b.subarray(pathEnd + 1), (x) => fmtHex(x, 2)).join(' '), color: '#ff7ab6' },
  ];
  const hv = new HexView(b, { annotations: fields, onSelect: (o) => app.status(inspectBytes(b, o)) });
  stageEl.append(h('div', { class: 'page' },
    h('div', { class: 'page-head' }, h('div', { class: 'eyebrow' }, 'Configuration'), h('h2', {}, 'RFTS.INI'),
      h('p', { class: 'lede' }, 'A binary settings record written by SETUP.EXE and read by RFTS.EXE at startup (“Please run SETUP” if it is missing). Only the save-directory path is certain; the other fields are best guesses.')),
    h('div', { class: 'card' }, h('table', { class: 'data-table' }, h('thead', {}, h('tr', {}, ['Bytes', 'Field', 'Value'].map((t) => h('th', {}, t)))),
      h('tbody', {}, fields.map((f) => h('tr', {}, h('td', { class: 'mono' }, h('span', { class: 'dot', style: { background: f.color } }), ` ${f.start}–${f.end - 1}`), h('td', {}, f.label), h('td', { class: 'mono' }, f.value)))))),
    h('div', { class: 'card hex-card' }, hv.el)));
  requestAnimationFrame(() => hv.render());
  app.inspector([
    { title: 'SETUP options (from SETUP.EXE)', body: h('ul', { class: 'plain-list' }, ['Display Card: CGA · TandyCGA · HGC · EGA · MCGA · VGA', 'Monitor Type: Color · Mono', 'Graphics Resolution: 320×200 · 640×200', 'Change screens during vertical retrace', 'Composite video monitor', 'Alternate CGA colours', 'Sound', 'Star twinkle', 'Saved game directory'].map((t) => h('li', {}, t))) },
    { title: 'Note', body: h('p', { class: 'note' }, 'The stored path has no drive letter: byte 12 is 0, and the text starts at “:\\”. Mapping each option to its byte is still open; see docs/assets.md.') },
  ]);
  return { destroy() {}, onKey: () => false };
}
