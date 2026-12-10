// boot.js -- load the game files, start a game, drive the map view.

import { loadFromServer, loadFromDrop, buildAssets } from './assets.js';
import { Screen } from './screen.js';
import { createState, newGame, MAP_ROWS, MAP_COLS, SPEC_NAMES, PLANET_CLASS } from './core.js';
import { drawMap, ensureVisible, starAtCursor } from './mapview.js';
import * as win from './win.js';
import { createShell } from './shell.js';
import { save_bytes, load_bytes } from './save.js';
import { enable as enableSound } from './sound.js';

const $ = (id) => document.getElementById(id);
const dropEl = $('drop'), stageEl = $('stage'), statusEl = $('status');

const COLS = 80, ROWS = 25;
let scr, S, assets, shell;
const MAP_VIEW = { x: 0, y: 0, w: COLS, h: ROWS - 3 };

function setStatus(msg, err = false) { statusEl.textContent = msg; statusEl.className = err ? 'err' : ''; }

async function tryServer() {
  try {
    const files = await loadFromServer('../game/');
    if (files.has('RFTS.EXE')) return files;
  } catch { /* ignore */ }
  return null;
}

// After files load, present the new-game options panel.
function showOpts(files) {
  try { assets = buildAssets(files); }
  catch (e) { setStatus(e.message, true); return; }
  if (!assets.hasBaseFont) setStatus('Loaded (note: HGC.FNT missing — text 0x00–0x7F will be blank).');
  dropEl.style.display = 'none';
  const optsEl = $('opts'); optsEl.style.display = 'block';
  const tut = $('o-tutorial');
  const sync = () => optsEl.classList.toggle('tut', tut.checked);
  tut.addEventListener('change', sync); sync();
  $('o-start').addEventListener('click', () => {
    const opts = {
      tutorial: tut.checked,
      length: Math.max(5, Math.min(400, parseInt($('o-length').value, 10) || 40)),
      level: parseInt($('o-level').value, 10),
      advanced: $('o-advanced').checked, taskForce: $('o-taskforce').checked,
      novas: $('o-novas').checked, disasters: $('o-disasters').checked,
      xeno: $('o-xeno').checked, debris: $('o-debris').checked,
      randomMap: $('o-randommap').checked, autoExp: $('o-autoexp').checked,
      hiddenVp: $('o-hiddenvp').checked, enhVet: $('o-enhvet').checked,
      variableVp: $('o-varvp').checked,
    }, _ = optsEl.style.display = 'none';
    start(assets, opts);
  }, { once: true });
}

function start(a, opts) {
  assets = a;
  scr = new Screen(COLS, ROWS, assets, 2);
  win.attachScreen(scr);
  $('screen-wrap').appendChild(scr.canvas);
  stageEl.style.display = 'flex';

  S = createState(assets, { seed: (Date.now() & 0x7fffffff) || 1 });
  if (opts.tutorial) {
    // Tutorial: the fixed seed (srand 23) + standard home placement reproduce
    // the known map (player 1 -> Furud, player 2 -> Megrez). No task force.
    newGame(S, { levels: [3, 2, 2, 2], tutorial: true });
  } else {
    // Player 1 is the human (level 3); the three opponents play at the chosen
    // difficulty (0 Beginner / 1 Experienced / 2 Veteran).
    const levels = [3, opts.level, opts.level, opts.level];
    newGame(S, {
      levels, advanced: opts.advanced, taskForce: opts.taskForce,
      randomMap: opts.randomMap, variableVp: opts.variableVp,
    });
    S.options[1] = opts.novas ? 1 : 0;
    S.options[2] = opts.disasters ? 1 : 0;
    S.options[3] = opts.xeno ? 1 : 0;
    S.options[4] = opts.debris ? 1 : 0; S.debris = S.options[4];
    S.options[7] = opts.autoExp ? 1 : 0;
    S.options[8] = opts.hiddenVp ? 1 : 0;
    S.options[9] = opts.enhVet ? 1 : 0;
    S.game_len = opts.length;
  }
  const home = S.stars[S.players[1].home];
  S.cursor_col = home.y; S.cursor_row = home.x;   // y = column axis, x = row axis
  S.cur_star = S.players[1].home;
  ensureVisible(S, MAP_VIEW);
  shell = createShell(S, scr, redraw);

  // Save/Restore: the DOS file I/O becomes a browser download / file-pick.
  S.hooks.save_game = () => {
    const bytes = save_bytes(S);
    const url = URL.createObjectURL(new Blob([bytes], { type: 'application/octet-stream' }));
    const a = document.createElement('a');
    a.href = url; a.download = 'RFTS.RFS'; a.click();
    setTimeout(() => URL.revokeObjectURL(url), 1000);
  };
  S.hooks.restore_game = () => {
    const inp = document.createElement('input');
    inp.type = 'file'; inp.accept = '.RFS,.rfs,application/octet-stream';
    inp.addEventListener('change', async () => {
      const f = inp.files && inp.files[0]; if (!f) return;
      const bytes = new Uint8Array(await f.arrayBuffer());
      if (load_bytes(S, bytes)) {
        const h = S.stars[S.players[1].home];
        S.cursor_col = h.y; S.cursor_row = h.x;
        ensureVisible(S, MAP_VIEW);
        redraw();
      }
    });
    inp.click();
  };

  window.addEventListener('keydown', onKey);
  window.S = S; // handy for debugging in the console
  shell.startCycle();   // pick the first player (hands control to the human)
  redraw();
  // Authentic star twinkle: the galaxy shimmers while nothing modal is open.
  setInterval(() => {
    if (document.hidden || shell.overlaysOpen()) return;
    // advance a changing ~1/3 of stars each tick (cosmetic; not the game RNG)
    for (let i = 0; i < 54; i++) if (Math.random() < 0.34) S.twinkle_frame[i] = (S.twinkle_frame[i] + 1) % 3;
    redraw();
  }, 420);
}

function statusBar() {
  const y0 = ROWS - 3;                       // two rows above the command bar
  for (let x = 0; x < COLS; x++) { scr.put(x, y0, 32, 0x17); scr.put(x, y0 + 1, 32, 0x07); }
  scr.text(1, y0, `Turn ${S.turn}/${S.game_len}`, 0x1f);
  const s = starAtCursor(S);
  if (s >= 0) {
    const st = S.stars[s];
    scr.text(16, y0, `${S.starnames[s]}`, 0x1e);
    scr.text(16 + S.starnames[s].length + 2, y0, `${SPEC_NAMES[S.starclass[s]]}`, 0x1b);
    let info = `${st.nplanets} planet${st.nplanets === 1 ? '' : 's'}`;
    if (st.nplanets > 0) { const p = S.planets[st.first_planet]; if (p.owner) info += `, home of ${S.names[p.owner]}`; }
    scr.text(44, y0, info, 0x17);
  } else {
    scr.text(16, y0, `hex col ${S.cursor_col}, row ${S.cursor_row}  — empty space`, 0x17);
  }
  scr.text(1, y0 + 1, 'Arrows move · Enter inspects · F File · S Status (reports)', 0x08);
}

function redraw() {
  scr.clear(32, 0x07);
  drawMap(scr, S, MAP_VIEW);
  statusBar();
  shell.drawChrome();                        // command bar + transient messages
  win.composite(scr);                        // overlay open windows (reports, menus)
  scr.render();
}

function onKey(e) {
  enableSound();   // AudioContext needs a user gesture; idempotent after first
  const k = e.key;
  if (shell.routeKey(k)) { e.preventDefault(); return; }  // menus, reports, commands, Enter
  let moved = false;
  if (k === 'ArrowLeft') { S.cursor_col = (S.cursor_col - 1 + MAP_COLS) % MAP_COLS; moved = true; }
  else if (k === 'ArrowRight') { S.cursor_col = (S.cursor_col + 1) % MAP_COLS; moved = true; }
  else if (k === 'ArrowUp') { S.cursor_row = (S.cursor_row - 1 + MAP_ROWS) % MAP_ROWS; moved = true; }
  else if (k === 'ArrowDown') { S.cursor_row = (S.cursor_row + 1) % MAP_ROWS; moved = true; }
  else if (k === 't' || k === 'T') {
    for (let i = 0; i < 54; i++) S.twinkle_frame[i] = (S.twinkle_frame[i] + 1) % 3;
    redraw(); e.preventDefault(); return;
  }
  if (moved) {
    const s = starAtCursor(S); if (s >= 0) S.cur_star = s;
    ensureVisible(S, MAP_VIEW);
    shell.onCursorMoved();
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
  showOpts(files);
});
$('pickbtn').addEventListener('click', () => $('file-input').click());
$('file-input').addEventListener('change', async (e) => {
  setStatus('Reading files…');
  const files = await loadFromDrop(e.target.files);
  if (!files.has('RFTS.EXE')) return setStatus('No RFTS.EXE found in that folder.', true);
  showOpts(files);
});

// Auto-load from ../game/ when the dev server serves it.
tryServer().then((files) => { if (files) showOpts(files); });
