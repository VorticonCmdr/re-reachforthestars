// boot.js -- load the game files, start a game, drive the map view.

import { loadFromServer, loadFromDrop, buildAssets } from './assets.js';
import { Screen } from './screen.js';
import { createState, newGame, MAP_ROWS, MAP_COLS, SPEC_NAMES, PLANET_CLASS } from './core.js';
import { drawMap, ensureVisible, starAtCursor } from './mapview.js';
import * as win from './win.js';

const $ = (id) => document.getElementById(id);
const dropEl = $('drop'), stageEl = $('stage'), statusEl = $('status');

const COLS = 80, ROWS = 25;
let scr, S, assets;
const MAP_VIEW = { x: 0, y: 0, w: COLS, h: ROWS - 3 };

function setStatus(msg, err = false) { statusEl.textContent = msg; statusEl.className = err ? 'err' : ''; }

async function tryServer() {
  try {
    const files = await loadFromServer('../game/');
    if (files.has('RFTS.EXE')) return files;
  } catch { /* ignore */ }
  return null;
}

async function start(files) {
  try {
    assets = buildAssets(files);
  } catch (e) { setStatus(e.message, true); return; }
  if (!assets.hasBaseFont) setStatus('Loaded (note: HGC.FNT missing — text 0x00–0x7F will be blank).');

  scr = new Screen(COLS, ROWS, assets, 2);
  win.attachScreen(scr);
  $('screen-wrap').appendChild(scr.canvas);
  dropEl.style.display = 'none';
  stageEl.style.display = 'flex';

  S = createState(assets, { seed: (Date.now() & 0x7fffffff) || 1 });
  newGame(S, { levels: [0, 1, 1, 1], advanced: false });
  const home = S.stars[S.players[1].home];
  S.cursor_col = home.y; S.cursor_row = home.x;   // y = column axis, x = row axis
  S.cur_star = S.players[1].home;
  ensureVisible(S, MAP_VIEW);

  window.addEventListener('keydown', onKey);
  window.S = S; // handy for debugging in the console
  redraw();
  // Authentic star twinkle: the galaxy shimmers while nothing else is open.
  setInterval(() => {
    if (S._panel || document.hidden) return;
    // advance a changing ~1/3 of stars each tick (cosmetic; not the game RNG)
    for (let i = 0; i < 54; i++) if (Math.random() < 0.34) S.twinkle_frame[i] = (S.twinkle_frame[i] + 1) % 3;
    redraw();
  }, 420);
}

function statusBar() {
  const y0 = ROWS - 3;
  for (let x = 0; x < COLS; x++) { scr.put(x, y0, 32, 0x17); scr.put(x, y0 + 1, 32, 0x07); scr.put(x, y0 + 2, 32, 0x07); }
  scr.text(1, y0, `Turn ${S.turn}/${S.game_len}`, 0x1f);
  const s = starAtCursor(S);
  if (s >= 0) {
    const st = S.stars[s];
    const cls = SPEC_NAMES[S.starclass[s]];
    scr.text(16, y0, `${S.starnames[s]}`, 0x1e);
    scr.text(16 + S.starnames[s].length + 2, y0, `${cls}`, 0x1b);
    let info = `${st.nplanets} planet${st.nplanets === 1 ? '' : 's'}`;
    if (st.nplanets > 0) {
      const p = S.planets[st.first_planet];
      if (p.owner) info += `, home of ${S.names[p.owner]}`;
    }
    scr.text(40, y0, info, 0x17);
  } else {
    scr.text(16, y0, `hex col ${S.cursor_col}, row ${S.cursor_row}  — empty space`, 0x17);
  }
  scr.text(1, y0 + 1, 'Arrows: move   Enter: inspect   T: twinkle', 0x08);
}

function redraw() {
  scr.clear(32, 0x07);
  drawMap(scr, S, MAP_VIEW);
  statusBar();
  win.composite(scr);   // overlay any open windows (reports, dialogs)
  scr.render();
}

// A temporary textual star-system panel until sysrep.c is ported.
function inspectStar() {
  const s = starAtCursor(S);
  if (s < 0) return;
  const st = S.stars[s];
  const lines = [];
  lines.push(` ${S.starnames[s]} — ${SPEC_NAMES[S.starclass[s]]} `);
  if (st.nplanets === 0) lines.push(' No planets ');
  for (let p = st.first_planet; p < st.first_planet + st.nplanets; p++) {
    const P = S.planets[p];
    lines.push(` #${P.num} ${PLANET_CLASS[P.klass]}  pop ${P.pop_cur}/${P.pop_max}  ind ${P.industry}/${P.ind_max}  env ${P.soc_env}/${P.planet_env}  pdb ${P.pdbs}${P.owner ? '  owner ' + S.names[P.owner] : ''} `);
  }
  const w = Math.max(...lines.map((l) => l.length)) + 2;
  const h = lines.length + 2;
  const x0 = Math.max(0, Math.floor((COLS - w) / 2));
  const y0 = Math.max(0, Math.floor((MAP_VIEW.h - h) / 2));
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    let ch = 32;
    if (y === 0 || y === h - 1) ch = 0xcd; else if (x === 0 || x === w - 1) ch = 0xba;
    if ((y === 0 || y === h - 1) && (x === 0 || x === w - 1)) ch = y === 0 ? (x === 0 ? 0xc9 : 0xbb) : (x === 0 ? 0xc8 : 0xbc);
    scr.put(x0 + x, y0 + y, ch, 0x1f);
  }
  lines.forEach((l, i) => scr.text(x0 + 1, y0 + 1 + i, l.padEnd(w - 2).slice(0, w - 2), i === 0 ? 0x1e : 0x1f));
  scr.render();
  S._panel = true;
}

function onKey(e) {
  const k = e.key;
  if (S._panel) { S._panel = false; redraw(); e.preventDefault(); return; }
  let moved = false;
  if (k === 'ArrowLeft') { S.cursor_col = (S.cursor_col - 1 + MAP_COLS) % MAP_COLS; moved = true; }
  else if (k === 'ArrowRight') { S.cursor_col = (S.cursor_col + 1) % MAP_COLS; moved = true; }
  else if (k === 'ArrowUp') { S.cursor_row = (S.cursor_row - 1 + MAP_ROWS) % MAP_ROWS; moved = true; }
  else if (k === 'ArrowDown') { S.cursor_row = (S.cursor_row + 1) % MAP_ROWS; moved = true; }
  else if (k === 'Enter') { inspectStar(); e.preventDefault(); return; }
  else if (k === 't' || k === 'T') {
    for (let i = 0; i < 54; i++) S.twinkle_frame[i] = (S.twinkle_frame[i] + 1) % 3;
    redraw(); e.preventDefault(); return;
  }
  if (moved) {
    const s = starAtCursor(S); if (s >= 0) S.cur_star = s;
    ensureVisible(S, MAP_VIEW);
    redraw();
    e.preventDefault();
  }
}

// ---- wiring the loader UI
['dragenter', 'dragover'].forEach((ev) => dropEl.addEventListener(ev, (e) => { e.preventDefault(); dropEl.classList.add('drag'); }));
['dragleave', 'drop'].forEach((ev) => dropEl.addEventListener(ev, (e) => { e.preventDefault(); dropEl.classList.remove('drag'); }));
dropEl.addEventListener('drop', async (e) => {
  setStatus('Reading files…');
  const files = await loadFromDrop(e.dataTransfer);
  if (!files.has('RFTS.EXE')) return setStatus('No RFTS.EXE found in what you dropped.', true);
  start(files);
});
$('pickbtn').addEventListener('click', () => $('file-input').click());
$('file-input').addEventListener('change', async (e) => {
  setStatus('Reading files…');
  const files = await loadFromDrop(e.target.files);
  if (!files.has('RFTS.EXE')) return setStatus('No RFTS.EXE found in that folder.', true);
  start(files);
});

// Auto-load from ../game/ when the dev server serves it.
tryServer().then((files) => { if (files) start(files); });
