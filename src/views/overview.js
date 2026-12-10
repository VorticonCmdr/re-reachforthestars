import { h, icon } from '../ui.js';
import { toImageData } from '../lib/palettes.js';

export function mountOverview({ stageEl, app }) {
  const ega = app.pcx['EGA.PCX'];
  const hero = h('div', { class: 'hero' });
  if (ega) {
    const c = h('canvas', { width: 640, height: 350, class: 'hero-art' });
    const sub = ega.pixels.subarray(0, 640 * 350);
    c.getContext('2d').putImageData(toImageData(sub, 640, 350, ega.header.headerPalette), 0, 0);
    hero.append(c);
  }
  hero.append(h('div', { class: 'hero-copy' },
    h('div', { class: 'eyebrow' }, 'Strategic Studies Group · MS-DOS · v3.01 · 1988'),
    h('h1', {}, 'Reach for the Stars'),
    h('p', { class: 'hero-sub' }, 'The Conquest of the Galaxy. An asset archive built directly from the original binaries: the title screens, fonts, sprites, PC speaker sounds and built-in star map, all decoded in your browser.'),
    h('div', { class: 'hero-actions' },
      h('button', { type: 'button', class: 'btn primary', onclick: () => app.navigate('screen-ega') }, icon('image'), 'Title screens'),
      h('button', { type: 'button', class: 'btn', onclick: () => app.navigate('galaxy') }, icon('map'), 'Galaxy map'),
      h('button', { type: 'button', class: 'btn', onclick: () => app.navigate('soundboard') }, icon('sound'), 'Sound board'))));

  const groups = app.groups.filter((g) => g.id !== 'home');
  const cards = h('div', { class: 'cat-grid' }, groups.map((g) => h('button', { type: 'button', class: 'cat-card', onclick: () => app.navigate(g.items[0].id) },
    h('div', { class: 'cat-icon' }, icon(g.icon, 20)),
    h('div', { class: 'cat-title' }, g.title),
    h('div', { class: 'cat-count' }, `${g.items.length} item${g.items.length > 1 ? 's' : ''}`),
    h('div', { class: 'cat-list' }, g.items.slice(0, 4).map((i) => i.title).join(' · ') + (g.items.length > 4 ? ' …' : '')))));

  const findings = [
    ['Toolchain', 'Built with Microsoft C 4.0 (1986), then compressed with Microsoft EXEPACK.'],
    ['Graphics', 'Three title screens, one per video card. Each PCX is twice the height of the screen; the lower half holds leftover off-screen memory.'],
    ['Glyphs', 'Most of the game screen is drawn with text characters: 124 custom glyphs (0x80–0xFB) in 8×8 and 8×14 versions. Most are halves of 16-pixel sprites.'],
    ['Sound', '12 PC speaker effects in code segment 12A1, plus 12 empty “silent” hooks that the game still calls.'],
    ['Map', 'A built-in 54-star galaxy with spectral classes and 35 debris hexes. The planet odds per class favour yellow G stars.'],
  ];

  stageEl.append(h('div', { class: 'page overview' }, hero,
    h('section', {}, h('h3', { class: 'section-title' }, 'Browse the archive'), cards),
    h('section', {}, h('h3', { class: 'section-title' }, 'Key findings'),
      h('dl', { class: 'findings' }, findings.map(([k, v]) => [h('dt', {}, k), h('dd', {}, v)]))),
    h('p', { class: 'muted small' }, 'Keyboard: ', h('kbd', {}, '/'), ' search  ', h('kbd', {}, '↑'), h('kbd', {}, '↓'), ' browse  ', h('kbd', {}, '?'), ' all shortcuts'),
  ));
  app.inspector([
    { title: 'Loaded files', body: h('ul', { class: 'file-list' }, [...app.files.entries()].map(([n, b]) => h('li', {}, h('span', { class: 'mono' }, n), h('span', { class: 'muted' }, `${b.length.toLocaleString()} B`)))) },
    { title: 'Data integrity', rows: [['RFTS image', app.rfts.lengthMatches ? 'Matches v3.01 ✓' : 'Unexpected size! Offsets may be wrong'], ['DGROUP', `0x${app.rfts.DG.toString(16).toUpperCase()}`]] },
  ]);
  app.status('');
  return { destroy() {}, onKey: () => false };
}
