// mapview.js -- draw the hex-map galaxy onto the text screen (from map.c).
//
// Coordinate convention (verified against fleet.c / map.c / newgame.c):
//   STAR.x is the 23-tall "row" axis (0..22); STAR.y is the 34-wide staggered
//   "column" axis (0..32). A hex is drawn at screen column = star.y, row =
//   star.x; odd columns (odd star.y) sit half a hex lower (odd_col(hx), hx=y).
//   Each hex is a 2x2 block of glyphs ch..ch+3 from the custom font.
// The viewport scrolls to (S.map_col0 [leftmost y], S.map_row0 [topmost x]).

import { oddCol, STAR_GLYPH, STAR_ATTR, MAP_ROWS, MAP_COLS, NEB } from './core.js';

const OWNER_ATTR = [0x07, 0x0a, 0x0e, 0x0d, 0x0b]; // 0 none, players 1..4

// cell position (within the viewport) for a hex given its star-space (x row, y col)
function cellOf(S, x, y) {
  const cx = (y - S.map_col0) * 2;
  const cy = (x - S.map_row0) * 2 + (oddCol(y) ? 1 : 0);
  return { cx, cy };
}

export function drawMap(scr, S, view) {
  for (let yy = 0; yy < view.h; yy++)
    for (let xx = 0; xx < view.w; xx++) scr.put(view.x + xx, view.y + yy, 32, 0x07);

  const putCell = (cx, cy, ch, attr) => {
    if (cx < 0 || cy < 0 || cx >= view.w || cy >= view.h) return;
    scr.put(view.x + cx, view.y + cy, ch, attr);
  };

  // solar-debris (nebula) hexes: faint dot block. NEB entries are {x(row), y(col)}.
  for (const [nx, ny] of NEB) {
    const { cx, cy } = cellOf(S, nx, ny);
    putCell(cx, cy, 0xb0, 0x08); putCell(cx + 1, cy, 0xb1, 0x08);
    putCell(cx, cy + 1, 0xb2, 0x08); putCell(cx + 1, cy + 1, 0xb3, 0x08);
  }

  // stars (2x2 glyph block) and their names
  for (let s = 0; s < 54; s++) {
    const st = S.stars[s];
    const { cx, cy } = cellOf(S, st.x, st.y);
    if (cx < -2 || cy < -2 || cx >= view.w || cy >= view.h) continue;
    const ch = STAR_GLYPH[S.starclass[s]][S.twinkle_frame[s] % 3];
    const attr = STAR_ATTR[S.starclass[s]];
    putCell(cx, cy, ch, attr);
    putCell(cx + 1, cy, ch + 1, attr);
    putCell(cx, cy + 1, ch + 2, attr);
    putCell(cx + 1, cy + 1, ch + 3, attr);
    let nameAttr = 0x07;
    const fp = st.first_planet;
    if (st.nplanets > 0 && S.planets[fp] && S.planets[fp].owner)
      nameAttr = OWNER_ATTR[S.planets[fp].owner] || 0x07;
    const name = (S.starnames[s] || '').slice(0, 10);
    for (let k = 0; k < name.length; k++) putCell(cx + 2 + k, cy, name.charCodeAt(k), nameAttr);
  }

  // xenophobes (Xenophobes option), when active: a bright marker block.
  // A xenophobe's .x is the column axis and .y the row axis (see turn.js).
  if (S.xeno) for (let i = 0; i < 2; i++) {
    const X = S.xeno[i];
    if (X && X.on) {
      const c = cellOf(S, X.y, X.x);
      putCell(c.cx, c.cy, 0x0f, 0x0d); putCell(c.cx + 1, c.cy, 0x0f, 0x0d);
      putCell(c.cx, c.cy + 1, 0x0f, 0x0d); putCell(c.cx + 1, c.cy + 1, 0x0f, 0x0d);
    }
  }

  // selection box around the 2x2 block under the cursor
  const { cx, cy } = cellOf(S, S.cursor_row, S.cursor_col);
  putCell(cx - 1, cy - 1, 0xda, 0x0f);
  putCell(cx + 2, cy - 1, 0xbf, 0x0f);
  putCell(cx - 1, cy + 2, 0xc0, 0x0f);
  putCell(cx + 2, cy + 2, 0xd9, 0x0f);
}

// Scroll (map_col0 over the y-axis, map_row0 over the x-axis) to keep the cursor
// hex inside the viewport.
export function ensureVisible(S, view) {
  const colsHex = Math.floor(view.w / 2);          // hexes across (y)
  const rowsHex = Math.floor((view.h - 1) / 2);    // hexes down (x)
  if (S.cursor_col < S.map_col0 + 1) S.map_col0 = S.cursor_col - 1;
  if (S.cursor_col > S.map_col0 + colsHex - 2) S.map_col0 = S.cursor_col - colsHex + 2;
  if (S.cursor_row < S.map_row0 + 1) S.map_row0 = S.cursor_row - 1;
  if (S.cursor_row > S.map_row0 + rowsHex - 2) S.map_row0 = S.cursor_row - rowsHex + 2;
  S.map_col0 = Math.max(0, Math.min(S.map_col0, MAP_COLS - colsHex));
  S.map_row0 = Math.max(0, Math.min(S.map_row0, MAP_ROWS - rowsHex));
  if (S.map_col0 < 0) S.map_col0 = 0;
  if (S.map_row0 < 0) S.map_row0 = 0;
}

// The star at the cursor hex (cursor_col over y, cursor_row over x), or -1.
export function starAtCursor(S) {
  for (let s = 0; s < 54; s++)
    if (S.stars[s].y === S.cursor_col && S.stars[s].x === S.cursor_row) return s;
  return -1;
}
