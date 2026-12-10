// mapview.js -- draw the hex-map galaxy onto the text screen.
//
// Ported from map.c. Each hex (col hx, row hy) occupies a 2x2 block of cells;
// its top-left screen cell is (hx*2, hy*2 + oddCol(hx)). Odd columns sit half a
// hex lower. A star is four glyphs ch..ch+3 from the custom font. The map is a
// 23x34 torus; we render a viewport scrolled to (map_x0, map_y0).

import { oddCol, STAR_GLYPH, STAR_ATTR, MAP_ROWS, MAP_COLS, NEB } from './core.js';

// Draw everything into screen `scr`. `view` is the cell rectangle to draw in
// {x, y, w, h}. The viewport top-left hex is (S.map_x0, S.map_y0).
export function drawMap(scr, S, view) {
  // background
  for (let y = 0; y < view.h; y++)
    for (let x = 0; x < view.w; x++) scr.put(view.x + x, view.y + y, 32, 0x07);

  const nebSet = new Set(NEB.map(([r, c]) => c * 100 + r));

  // cell position on screen for a hex, or null if off the viewport
  const cellOf = (hx, hy) => {
    const relx = hx - S.map_x0;
    const rely = hy - S.map_y0;
    const cx = relx * 2;
    const cy = rely * 2 + (oddCol(hx) ? 1 : 0);
    return { cx, cy };
  };
  const putCell = (cx, cy, ch, attr) => {
    if (cx < 0 || cy < 0 || cx >= view.w || cy >= view.h) return;
    scr.put(view.x + cx, view.y + cy, ch, attr);
  };

  // solar debris (nebula) hexes: faint dot block
  for (const [row, col] of NEB) {
    const { cx, cy } = cellOf(col, row);
    for (let i = 0; i < 2; i++) { putCell(cx, cy, 0xb0 + i, 0x08); putCell(cx, cy + 1, 0xb0 + 2 + i, 0x08); }
  }

  // stars (2x2 glyph block)
  for (let s = 0; s < 54; s++) {
    const st = S.stars[s];
    const { cx, cy } = cellOf(st.x, st.y);
    if (cx < -2 || cy < -2 || cx >= view.w || cy >= view.h) continue;
    const ch = STAR_GLYPH[S.starclass[s]][S.twinkle_frame[s] % 3];
    const attr = STAR_ATTR[S.starclass[s]];
    putCell(cx, cy, ch, attr);
    putCell(cx + 1, cy, ch + 1, attr);
    putCell(cx, cy + 1, ch + 2, attr);
    putCell(cx + 1, cy + 1, ch + 3, attr);
    // owner tint: colour the name by the home owner if colonised
    const fp = st.first_planet;
    let ownerAttr = 0x07;
    if (st.nplanets > 0 && S.planets[fp] && S.planets[fp].owner)
      ownerAttr = [0x07, 0x0a, 0x0e, 0x0d, 0x0b][S.planets[fp].owner] || 0x07;
    // star name to the right
    const name = (S.starnames[s] || '').slice(0, 10);
    for (let k = 0; k < name.length; k++) putCell(cx + 2 + k, cy, name.charCodeAt(k), ownerAttr);
  }

  // cursor frame around the hex under the cursor
  const { cx, cy } = cellOf(S.cursor_x, S.cursor_y);
  const frame = [[0xc9, 0, -1], [0xbb, 2, -1], [0xc8, 0, 2], [0xbc, 2, 2]];
  // simple corner brackets using ASCII so it reads on any font
  putCell(cx - 1, cy, 0x1a, 0x0f);       // left arrow marker
  putCell(cx + 2, cy, 0x1b, 0x0f);       // right
}

// Keep the cursor hex inside the viewport by scrolling map_x0/map_y0.
export function ensureVisible(S, view) {
  const colsHex = Math.floor(view.w / 2);
  const rowsHex = Math.floor((view.h - 1) / 2);
  if (S.cursor_x < S.map_x0 + 1) S.map_x0 = Math.max(0, S.cursor_x - 1);
  if (S.cursor_x > S.map_x0 + colsHex - 2) S.map_x0 = S.cursor_x - colsHex + 2;
  if (S.cursor_y < S.map_y0 + 1) S.map_y0 = Math.max(0, S.cursor_y - 1);
  if (S.cursor_y > S.map_y0 + rowsHex - 2) S.map_y0 = S.cursor_y - rowsHex + 2;
  S.map_x0 = Math.max(0, Math.min(S.map_x0, MAP_COLS - colsHex));
  S.map_y0 = Math.max(0, Math.min(S.map_y0, MAP_ROWS - rowsHex));
  if (S.map_x0 < 0) S.map_x0 = 0;
  if (S.map_y0 < 0) S.map_y0 = 0;
}

// The star at the cursor hex, or -1.
export function starAtCursor(S) {
  for (let s = 0; s < 54; s++)
    if (S.stars[s].x === S.cursor_x && S.stars[s].y === S.cursor_y) return s;
  return -1;
}
