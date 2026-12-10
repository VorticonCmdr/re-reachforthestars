// Zoomable, pannable pixel canvas with CRT aspect correction, pixel grid and
// scanline overlays. Used by every bitmap view.

import { h } from '../ui.js';

export const ZOOMS = [1, 2, 3, 4, 6, 8, 12, 16, 24, 32];

export class PixelStage {
  constructor({ width, height, aspect = 1, zoom = 'fit', grid = false, scanlines = false, onHover, onClick, onZoom, maxFit = 8 }) {
    this.w = width; this.h = height; this.aspect = aspect;
    this.zoomMode = zoom; this.grid = grid; this.scanlines = scanlines;
    this.onHover = onHover; this.onClick = onClick; this.onZoom = onZoom; this.maxFit = maxFit;
    this.canvas = h('canvas', { width, height, class: 'pixels' });
    this.ctx = this.canvas.getContext('2d');
    this.gridEl = h('div', { class: 'overlay grid-overlay' });
    this.scanEl = h('div', { class: 'overlay scan-overlay' });
    this.frame = h('div', { class: 'pixel-frame' }, this.canvas, this.gridEl, this.scanEl);
    this.el = h('div', { class: 'pixel-viewport', tabindex: '0' }, h('div', { class: 'pixel-center' }, this.frame));
    this.#bind();
    this.ro = new ResizeObserver(() => this.layout());
    this.ro.observe(this.el);
  }

  get zoom() {
    if (this.zoomMode !== 'fit') return this.zoomMode;
    const pad = 48;
    const availW = Math.max(50, this.el.clientWidth - pad);
    const availH = Math.max(50, this.el.clientHeight - pad);
    const z = Math.min(availW / this.w, availH / (this.h * this.aspect));
    // Prefer integer zoom when it fits, otherwise fractional (still crisp via pixelated).
    const zi = Math.floor(z);
    return Math.min(this.maxFit, zi >= 1 ? zi : Math.max(0.25, z));
  }

  setZoom(z) { this.zoomMode = z; this.layout(); this.onZoom?.(this.zoom, this.zoomMode); }
  zoomBy(dir) {
    const cur = this.zoom;
    const next = dir > 0 ? ZOOMS.find((z) => z > cur + 1e-6) : [...ZOOMS].reverse().find((z) => z < cur - 1e-6);
    if (next) this.setZoom(next);
  }
  setAspect(a) { this.aspect = a; this.layout(); }
  setGrid(on) { this.grid = on; this.layout(); }
  setScanlines(on) { this.scanlines = on; this.layout(); }

  resize(w, h) { this.w = w; this.h = h; this.canvas.width = w; this.canvas.height = h; this.layout(); }

  layout() {
    const z = this.zoom;
    const W = Math.round(this.w * z);
    const H = Math.round(this.h * z * this.aspect);
    Object.assign(this.frame.style, { width: `${W}px`, height: `${H}px` });
    const cw = z, ch = z * this.aspect;
    this.gridEl.style.display = this.grid && cw >= 4 ? 'block' : 'none';
    this.gridEl.style.backgroundSize = `${cw}px ${ch}px`;
    this.scanEl.style.display = this.scanlines && ch >= 2 ? 'block' : 'none';
    this.scanEl.style.backgroundSize = `100% ${ch}px`;
  }

  put(imageData) { this.ctx.putImageData(imageData, 0, 0); }

  #toPixel(e) {
    const r = this.canvas.getBoundingClientRect();
    const x = Math.floor(((e.clientX - r.left) / r.width) * this.w);
    const y = Math.floor(((e.clientY - r.top) / r.height) * this.h);
    return x >= 0 && y >= 0 && x < this.w && y < this.h ? { x, y } : null;
  }

  #bind() {
    let drag = null;
    this.el.addEventListener('pointerdown', (e) => {
      if (e.button !== 0) return;
      drag = { x: e.clientX, y: e.clientY, sl: this.el.scrollLeft, st: this.el.scrollTop, moved: false };
    });
    window.addEventListener('pointermove', (e) => {
      if (drag) {
        const dx = e.clientX - drag.x, dy = e.clientY - drag.y;
        if (Math.abs(dx) + Math.abs(dy) > 3) { drag.moved = true; this.el.classList.add('panning'); }
        this.el.scrollLeft = drag.sl - dx; this.el.scrollTop = drag.st - dy;
      }
    });
    window.addEventListener('pointerup', (e) => {
      if (drag && !drag.moved && this.onClick) { const p = this.#toPixel(e); if (p) this.onClick(p); }
      drag = null; this.el.classList.remove('panning');
    });
    this.canvas.addEventListener('pointermove', (e) => this.onHover?.(this.#toPixel(e)));
    this.canvas.addEventListener('pointerleave', () => this.onHover?.(null));
    this.el.addEventListener('wheel', (e) => {
      if (!(e.ctrlKey || e.metaKey)) return;
      e.preventDefault();
      this.zoomBy(e.deltaY < 0 ? 1 : -1);
    }, { passive: false });
  }

  destroy() { this.ro.disconnect(); }
}

/** Standard zoom toolbar cluster bound to a stage. */
export function zoomControls(stage) {
  const label = h('span', { class: 'zoom-label', title: 'Current zoom' });
  const update = () => { label.textContent = stage.zoomMode === 'fit' ? `Fit · ${fmtZ(stage.zoom)}` : fmtZ(stage.zoom); };
  const prev = stage.onZoom;
  stage.onZoom = (...a) => { update(); prev?.(...a); };
  const btn = (txt, title, fn) => h('button', { type: 'button', class: 'btn icon-btn', title, onclick: fn }, txt);
  const el = h('div', { class: 'zoom' },
    btn('−', 'Zoom out ( - )', () => stage.zoomBy(-1)),
    label,
    btn('+', 'Zoom in ( + )', () => stage.zoomBy(1)),
    btn('Fit', 'Fit to window ( F )', () => stage.setZoom('fit')),
    btn('1:1', 'Actual pixels ( 1 )', () => stage.setZoom(1)),
  );
  requestAnimationFrame(update);
  new ResizeObserver(update).observe(stage.el);
  return el;
}
const fmtZ = (z) => (Number.isInteger(z) ? `${z}×` : `${z.toFixed(2)}×`);
