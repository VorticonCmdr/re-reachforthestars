import { h, s, segmented, toggle, button, icon, download } from '../ui.js';

export const CLASS_COLORS = ['#ff5f52', '#ffa24a', '#ffe36e', '#7fe08a', '#6fa8ff'];
export const QUALITY = ['Primary', 'Secondary', 'Tertiary', 'Hostile'];
const COLS = 34, ROWS = 23; // y: 0..33 (screen columns), x: 0..22 (screen rows)

/** Thresholds t0..t2 are compared with random(100): value v is the first with t_v >= r. */
export function qualityOdds(t) {
  return [t[0] + 1, t[1] - t[0], t[2] - t[1], 99 - t[2]];
}

export function mountMap({ stageEl, toolbarEl, app }) {
  const R = app.rfts;
  const prefs = app.prefs;
  const st = {
    layout: prefs.get('map.layout', 'odd'),
    labels: prefs.get('map.labels', true),
    grid: prefs.get('map.grid', true),
    debris: prefs.get('map.debris', true),
    sel: null, classFilter: null, query: '',
  };
  const cell = 26;
  const geo = () => {
    if (st.layout === 'square') {
      return { W: COLS * cell + cell, H: ROWS * cell + cell, at: (col, row) => [cell * 0.5 + col * cell + cell / 2, cell * 0.5 + row * cell + cell / 2], hex: false };
    }
    const size = cell / Math.sqrt(3) * 1.02; // flat-top hex radius
    const dx = size * 1.5, dy = Math.sqrt(3) * size;
    const shiftOdd = st.layout === 'odd';
    return {
      W: COLS * dx + size * 1.5, H: ROWS * dy + dy, size, hex: true,
      at: (col, row) => [size + col * dx, dy / 2 + row * dy + ((col % 2 === 1) === shiftOdd ? dy / 2 : 0) + 2],
    };
  };
  const hexPath = (cx, cy, r) => {
    let d = '';
    for (let i = 0; i < 6; i++) { const a = (Math.PI / 3) * i; d += `${i ? 'L' : 'M'}${(cx + r * Math.cos(a)).toFixed(2)},${(cy + r * Math.sin(a)).toFixed(2)}`; }
    return d + 'Z';
  };
  const toCube = (col, row) => {
    const q = col;
    const r = row - (st.layout === 'odd' ? (col - (col & 1)) / 2 : (col + (col & 1)) / 2);
    return [q, r, -q - r];
  };
  const dist = (a, b) => {
    if (st.layout === 'square') return Math.max(Math.abs(a.y - b.y), Math.abs(a.x - b.x));
    const A = toCube(a.y, a.x), B = toCube(b.y, b.x);
    return Math.max(Math.abs(A[0] - B[0]), Math.abs(A[1] - B[1]), Math.abs(A[2] - B[2]));
  };

  const tip = h('div', { class: 'map-tip', role: 'tooltip' });
  const svgWrap = h('div', { class: 'map-wrap' });
  const legend = h('div', { class: 'map-legend' });
  const search = h('input', { type: 'search', class: 'map-search', placeholder: 'Find a star…', 'aria-label': 'Find a star',
    oninput: (e) => { st.query = e.target.value.trim().toLowerCase(); draw(); },
    onkeydown: (e) => {
      if (e.key === 'Enter') { const m = R.stars.find((x) => x.name.toLowerCase().startsWith(st.query)) || R.stars.find((x) => x.name.toLowerCase().includes(st.query)); if (m) selectStar(m); }
      if (e.key === 'Escape') { e.target.value = ''; st.query = ''; draw(); e.target.blur(); }
      e.stopPropagation();
    } });

  function draw() {
    const G = geo();
    const svg = s('svg', { viewBox: `0 0 ${G.W.toFixed(1)} ${G.H.toFixed(1)}`, class: 'map-svg', role: 'img', 'aria-label': 'Default galaxy map' });
    const defs = s('defs', {},
      s('radialGradient', { id: 'glow' }, s('stop', { offset: '0%', 'stop-color': '#fff', 'stop-opacity': 0.9 }), s('stop', { offset: '35%', 'stop-color': '#fff', 'stop-opacity': 0.35 }), s('stop', { offset: '100%', 'stop-color': '#fff', 'stop-opacity': 0 })),
      s('pattern', { id: 'dust', width: 4, height: 4, patternUnits: 'userSpaceOnUse' }, s('circle', { cx: 1, cy: 1, r: 0.7, fill: '#c9a26b', opacity: 0.55 }), s('circle', { cx: 3, cy: 3, r: 0.5, fill: '#c9a26b', opacity: 0.35 })),
    );
    svg.append(defs);
    const gGrid = s('g', { class: 'map-grid' });
    if (st.grid) {
      for (let col = 0; col < COLS; col++) for (let row = 0; row < ROWS; row++) {
        const [cx, cy] = G.at(col, row);
        gGrid.append(G.hex ? s('path', { d: hexPath(cx, cy, G.size * 0.97) }) : s('rect', { x: cx - cell / 2, y: cy - cell / 2, width: cell, height: cell }));
      }
    }
    svg.append(gGrid);
    if (st.debris) {
      const gD = s('g', { class: 'map-debris' });
      for (const d of R.debris) {
        const [cx, cy] = G.at(d.y, d.x);
        const shape = G.hex ? s('path', { d: hexPath(cx, cy, G.size * 0.97) }) : s('rect', { x: cx - cell / 2, y: cy - cell / 2, width: cell, height: cell });
        shape.append(s('title', {}, `Debris hex (${d.x}, ${d.y}), type ${d.type}`));
        gD.append(shape);
      }
      svg.append(gD);
    }
    // links from the selected star to its nearest neighbours
    if (st.sel) {
      const near = nearest(st.sel, 4);
      const gL = s('g', { class: 'map-links' });
      const [sx, sy] = G.at(st.sel.y, st.sel.x);
      for (const n of near) {
        const [nx, ny] = G.at(n.star.y, n.star.x);
        gL.append(s('line', { x1: sx, y1: sy, x2: nx, y2: ny }));
        gL.append(s('text', { x: (sx + nx) / 2, y: (sy + ny) / 2 - 3, class: 'map-dist', 'text-anchor': 'middle' }, n.d));
      }
      svg.append(gL);
    }
    const gS = s('g', {});
    for (const star of R.stars) {
      const [cx, cy] = G.at(star.y, star.x);
      const col = CLASS_COLORS[star.cls];
      const dim = (st.classFilter != null && st.classFilter !== star.cls) || (st.query && !star.name.toLowerCase().includes(st.query));
      const isSel = st.sel === star;
      const g = s('g', { class: `map-star ${dim ? 'dim' : ''} ${isSel ? 'sel' : ''}`, transform: `translate(${cx.toFixed(2)},${cy.toFixed(2)})`, tabindex: '-1',
        onmouseenter: (e) => showTip(star, e), onmousemove: (e) => moveTip(e), onmouseleave: hideTip, onclick: () => selectStar(star) });
      g.append(
        s('circle', { r: 11, fill: 'url(#glow)', style: `color:${col}`, class: 'halo' }),
        s('circle', { r: 11, fill: col, opacity: 0.18 }),
        s('circle', { r: 3.6 + (4 - star.cls) * 0.25, fill: col, class: 'core' }),
      );
      if (isSel) g.append(s('circle', { r: 9, class: 'sel-ring' }));
      if (st.labels) g.append(s('text', { y: 17, 'text-anchor': 'middle', class: 'map-label' }, star.name));
      gS.append(g);
    }
    svg.append(gS);
    svgWrap.replaceChildren(svg, tip);
    drawLegend();
  }

  function drawLegend() {
    const counts = [0, 0, 0, 0, 0];
    R.stars.forEach((x) => counts[x.cls]++);
    legend.replaceChildren(
      ...R.classNames.map((name, c) => h('button', {
        type: 'button', class: `legend-item ${st.classFilter === c ? 'active' : ''}`, title: 'Click to highlight this class',
        onclick: () => { st.classFilter = st.classFilter === c ? null : c; draw(); },
      }, h('span', { class: 'dot', style: { background: CLASS_COLORS[c], boxShadow: `0 0 10px ${CLASS_COLORS[c]}` } }), name.replace(/\s+/, ' · '), h('span', { class: 'count' }, counts[c]))),
      st.debris ? h('span', { class: 'legend-item static' }, h('span', { class: 'dot dust' }), 'Debris', h('span', { class: 'count' }, R.debris.length)) : null,
    );
  }

  function showTip(star, e) {
    const odds = qualityOdds(R.planetOdds[star.cls]);
    tip.replaceChildren(
      h('div', { class: 'tip-name' }, h('span', { class: 'dot', style: { background: CLASS_COLORS[star.cls] } }), star.name),
      h('div', { class: 'tip-row' }, `Class ${R.classNames[star.cls].replace(/\s+/, ' · ')}`),
      h('div', { class: 'tip-row muted' }, `Map (x ${star.x}, y ${star.y}) · star #${star.index}`),
      oddsBar(odds, true),
    );
    tip.classList.add('show');
    moveTip(e);
  }
  function moveTip(e) {
    const r = svgWrap.getBoundingClientRect();
    let x = e.clientX - r.left + 14, y = e.clientY - r.top + 14;
    if (x + 230 > r.width) x -= 250;
    tip.style.transform = `translate(${x + svgWrap.scrollLeft}px, ${y + svgWrap.scrollTop}px)`;
  }
  function hideTip() { tip.classList.remove('show'); }

  function nearest(star, n) {
    return R.stars.filter((o) => o !== star).map((o) => ({ star: o, d: dist(star, o) })).sort((a, b) => a.d - b.d).slice(0, n);
  }

  function selectStar(star) {
    st.sel = st.sel === star ? null : star;
    draw();
    inspector();
  }

  function oddsBar(odds, compact) {
    return h('div', { class: `odds ${compact ? 'compact' : ''}` },
      h('div', { class: 'odds-bar' }, odds.map((p, i) => h('span', { class: `q${i}`, style: { flexBasis: `${p}%` }, title: `${QUALITY[i]} ${p}%` }))),
      compact ? null : h('div', { class: 'odds-legend' }, odds.map((p, i) => h('span', {}, h('i', { class: `q${i}` }), `${QUALITY[i]} ${p}%`))));
  }

  function inspector() {
    const sections = [];
    if (st.sel) {
      const x = st.sel;
      sections.push({ title: x.name, rows: [['Star #', x.index], ['Map x / y', `${x.x} / ${x.y}`], ['Spectral class', R.classNames[x.cls].replace(/\s+/, ' · ')]] });
      sections.push({ title: 'Planet roll odds', body: oddsBar(qualityOdds(R.planetOdds[x.cls])) });
      sections.push({ title: 'Nearest stars', body: h('ol', { class: 'near' }, nearest(x, 6).map((n) => h('li', {},
        h('button', { type: 'button', class: 'link', onclick: () => selectStar(n.star) }, h('span', { class: 'dot', style: { background: CLASS_COLORS[n.star.cls] } }), n.star.name),
        h('span', { class: 'muted' }, ` ${n.d} hex${n.d === 1 ? '' : 'es'}`)))) });
    } else {
      sections.push({ title: 'Galaxy', rows: [['Stars', R.stars.length], ['Debris hexes', R.debris.length], ['Grid', `${COLS} × ${ROWS} hexes`], ['Source', 'DGROUP:08C4 / 099C / 0A08']] });
      sections.push({ title: 'Planet odds by class', body: h('div', { class: 'odds-table' }, R.classNames.map((n, c) => h('div', {}, h('div', { class: 'odds-name' }, h('span', { class: 'dot', style: { background: CLASS_COLORS[c] } }), n.replace(/\s+/, ' · ')), oddsBar(qualityOdds(R.planetOdds[c]), true)))) });
    }
    sections.push({ title: 'About this map', body: h('p', { class: 'note' },
      'This is the built-in galaxy, used when “Random star map” is off: 54 named stars with fixed coordinates and spectral classes, plus 35 debris hexes. With the random option on, the game moves each star and steps it past debris hexes (y wraps at 34). ',
      h('strong', {}, 'Still to verify: '), 'which hex columns are offset. Use Layout to compare. The four planet categories are inferred from the order of the in-game labels “Primary / Sec / Tert’ry / Hostile”.') });
    app.inspector(sections);
  }

  const lay = segmented([
    { value: 'odd', label: 'Hex · odd↓', title: 'Flat-top hexes, odd columns shifted down' },
    { value: 'even', label: 'Hex · even↓', title: 'Flat-top hexes, even columns shifted down' },
    { value: 'square', label: 'Grid', title: 'Raw stored coordinates on a square grid' },
  ], st.layout, (v) => { st.layout = v; prefs.set('map.layout', v); draw(); inspector(); }, { label: 'Layout' });
  const labelsT = toggle('Names', st.labels, (v) => { st.labels = v; prefs.set('map.labels', v); draw(); }, { hotkey: 'N' });
  const gridT = toggle('Grid', st.grid, (v) => { st.grid = v; prefs.set('map.grid', v); draw(); }, { hotkey: 'G' });
  const debT = toggle('Debris', st.debris, (v) => { st.debris = v; prefs.set('map.debris', v); draw(); }, { hotkey: 'D' });
  toolbarEl.append(h('div', { class: 'tb-group' }, lay), h('div', { class: 'tb-group' }, labelsT, gridT, debT), h('div', { class: 'tb-spacer' }), search,
    button([icon('download'), 'SVG'], () => {
      const svg = svgWrap.querySelector('svg').cloneNode(true);
      svg.setAttribute('xmlns', 'http://www.w3.org/2000/svg');
      const style = `<style>.map-grid path,.map-grid rect{fill:none;stroke:#1d2640;stroke-width:.6}.map-debris path,.map-debris rect{fill:url(#dust);stroke:#6b5534;stroke-width:.6}.map-label{font:600 7px system-ui,sans-serif;fill:#c8cfe6}.map-links line{stroke:#ffb547;stroke-dasharray:2 2}.map-dist{font:7px system-ui;fill:#ffb547}.sel-ring{fill:none;stroke:#fff}</style>`;
      svg.insertAdjacentHTML('afterbegin', style + `<rect width="100%" height="100%" fill="#070912"/>`);
      download(new Blob([svg.outerHTML], { type: 'image/svg+xml' }), 'rfts-galaxy.svg');
    }));

  stageEl.append(h('div', { class: 'map-page' }, legend, svgWrap));
  draw(); inspector();
  app.status('Hover a star for details · click to select · Enter in search jumps to a match');

  return {
    destroy() {},
    onKey: (e) => {
      const k = e.key.toLowerCase();
      if (k === 'n') { labelsT.input.click(); return true; }
      if (k === 'g') { gridT.input.click(); return true; }
      if (k === 'd') { debT.input.click(); return true; }
      if (k === 'escape' && st.sel) { selectStar(st.sel); return true; }
      if (k === 'f' && !e.metaKey && !e.ctrlKey) { search.focus(); return true; }
      return false;
    },
  };
}
