// screen.js -- an authentic text-mode screen rendered to a canvas.
//
// The whole DOS UI is char/attribute cells. A cell is 8x14 pixels, drawn from
// the original fonts: HGC.FNT supplies codes 0x00-0x7F, and the custom glyph
// table inside RFTS.EXE supplies 0x80-0xFB (box frames, star and ship sprites).
// Colours are the 16-entry EGA text palette. Attribute byte: low nibble is the
// foreground colour, high nibble the background (blink bit ignored).

import { EGA16 } from '../../src/lib/palettes.js';

export const CELL_W = 8, CELL_H = 14;

const BLANK = new Uint8Array(CELL_H);

// Build a code -> 14-byte bitmap lookup from the loaded fonts.
export function buildFont(assets) {
  const base = assets.fonts.base;      // Uint8Array, 128 glyphs x 14 rows (HGC.FNT)
  const hi = assets.fonts.hi14;        // { data, first: 0x80, count, height: 14 }
  const rows = new Array(256);
  for (let c = 0; c < 256; c++) {
    if (c < 128 && base) rows[c] = base.subarray(c * 14, c * 14 + 14);
    else if (hi && c >= hi.first && c < hi.first + hi.count)
      rows[c] = hi.data.subarray((c - hi.first) * 14, (c - hi.first) * 14 + 14);
    else rows[c] = BLANK;
  }
  return rows;
}

export class Screen {
  constructor(cols, rows, assets, scale = 2) {
    this.cols = cols;
    this.rows = rows;
    this.scale = scale;
    this.font = buildFont(assets);
    this.ch = new Uint8Array(cols * rows).fill(32);
    this.attr = new Uint8Array(cols * rows).fill(7);
    this.canvas = document.createElement('canvas');
    this.canvas.width = cols * CELL_W;
    this.canvas.height = rows * CELL_H;
    this.canvas.style.width = cols * CELL_W * scale + 'px';
    this.canvas.style.height = rows * CELL_H * scale + 'px';
    this.canvas.style.imageRendering = 'pixelated';
    this.ctx = this.canvas.getContext('2d');
    this.img = this.ctx.createImageData(this.canvas.width, this.canvas.height);
    this._dirty = true;
  }

  clear(ch = 32, attr = 7) { this.ch.fill(ch); this.attr.fill(attr); this._dirty = true; }

  put(x, y, ch, attr) {
    if (x < 0 || y < 0 || x >= this.cols || y >= this.rows) return;
    const i = y * this.cols + x;
    this.ch[i] = ch & 0xff;
    this.attr[i] = attr & 0xff;
    this._dirty = true;
  }

  // Write a string at (x, y) with one attribute; no wrapping.
  text(x, y, str, attr = 7) {
    for (let k = 0; k < str.length; k++) this.put(x + k, y, str.charCodeAt(k), attr);
  }

  render() {
    if (!this._dirty) return;
    const { data } = this.img;
    const W = this.canvas.width;
    for (let cy = 0; cy < this.rows; cy++) {
      for (let cx = 0; cx < this.cols; cx++) {
        const i = cy * this.cols + cx;
        const a = this.attr[i];
        const fg = EGA16[a & 0x0f];
        const bg = EGA16[(a >> 4) & 0x0f];
        const glyph = this.font[this.ch[i]];
        const px0 = cx * CELL_W, py0 = cy * CELL_H;
        for (let ry = 0; ry < CELL_H; ry++) {
          const bits = glyph[ry] | 0;
          let o = ((py0 + ry) * W + px0) * 4;
          for (let rx = 0; rx < CELL_W; rx++) {
            const on = (bits >> (7 - rx)) & 1;
            const c = on ? fg : bg;
            data[o++] = c[0]; data[o++] = c[1]; data[o++] = c[2]; data[o++] = 255;
          }
        }
      }
    }
    this.ctx.putImageData(this.img, 0, 0);
    this._dirty = false;
  }
}
