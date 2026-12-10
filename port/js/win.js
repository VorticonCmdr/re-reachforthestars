// win.js -- text-window / menu / item / dialog library.
//
// Faithful but idiomatic JS port of win.c (RFTS.EXE segment 0F96) plus the
// cell-buffer half of asm.asm. Each window owns a char/attribute cell buffer;
// drawing primitives write into the *current* window's buffer, and a
// module-level manager composites the window stack onto a Screen (screen.js).
//
// The one place that is NOT a literal translation is INPUT: the C uses
// blocking modal loops (win_getkey/win_dialog/win_input/poll_event). The
// browser cannot block, so the modal logic of win_input/win_dialog is
// re-expressed as an event model: handleKey(key) routes a key to the top
// window, and winDialog(win, cb) returns a Promise that resolves with the
// chosen button's item index.

import { Screen } from './screen.js';  // eslint-disable-line no-unused-vars -- contract/type ref

/* ---- ITEM.flags bits (rfts.h) --------------------------------------- */
export const ITEM_NOLIMITS = 0x0080;   // number shown without "(min-max)"
export const ITEM_BRIGHT   = 0x0100;   // enabled / selectable
export const ITEM_TICK     = 0x0200;   // marker: check (0xFB)
export const ITEM_TEXT     = 0x0400;   // label left of x, string value at x
export const ITEM_ARROW    = 0x0800;   // marker: 0x09 (radio)
export const ITEM_DOT      = 0x1000;   // marker: 0xFA (checkbox toggles TICK)
export const ITEM_BUTTON   = 0x2000;   // selectable, drawn highlighted
export const ITEM_NUMBER   = 0x4000;   // numeric field with min/max
export const ITEM_OFF      = 0x8000;   // set while not highlighted (edit mode)

/* ---- double-line frame glyphs (frame_draw, asm.asm 0F96:1F25) -------- */
const TL = 0xc9, TR = 0xbb, BL = 0xc8, BR = 0xbc, HOR = 0xcd, VERT = 0xba;

/* ================================================================= *
 *  WINDOW / ITEM                                                    *
 * ================================================================= */

// 0F96:0181 win_create -- a window with a cell buffer. The C takes the full
// frame/view geometry; here the idiomatic form derives both from a simple
// (top,left,rows,cols) content box plus border width.
export class WINDOW {
  constructor(top, left, rows, cols, title, attr, border) {
    const b = border ? 1 : 0;
    this.rows = rows;                         // +10 buffer size (cells)
    this.cols = cols;                         // +12
    this.title = title || '';                 // +14
    this.attr = attr & 0xff;                  // +1A current text attribute
    this.border = b;                          // +20 border width (0/1)
    this.view  = { top: 0, left: 0, bottom: rows, right: cols };   // +08 shown region
    this.frame = { top, left,                                      // +00 on screen
                   bottom: top + 2 * b + rows, right: left + 2 * b + cols };
    this.ch = new Uint8Array(rows * cols).fill(0x20);   // +18 char cells
    this.ca = new Uint8Array(rows * cols).fill(this.attr); // attribute cells
    this.items = [];                          // +32 item list (array; each has .next)
    this.cur = null;                          // +34 selected item
    this.btnmode = 0;                         // +22 navigate buttons(1) or fields(0)
    this.row = 0;                             // +24 cursor row (y)
    this.col = 0;                             // +26 cursor col (x)
    this.flags = 0;                           // +1E bit 0x10 highlight
    this.shown = false;                       // +16 nonzero while on screen
    this.next = null;                         // +2C list link (manager also holds stack)
    this._dialog = null;                      // active winDialog state (JS-only)
    winSelect(this);
  }
}

// ITEM mirrors struct item (rfts.h): y,x,label,flags,value,min,max,next.
class ITEM {
  constructor(x, y, label, flags, value, min, max) {
    this.y = y; this.x = x;
    this.label = label || '';
    this.flags = flags >>> 0;
    this.value = value;                 // number, or string for ITEM_TEXT
    this.min = min | 0; this.max = max | 0;
    this.next = null;
  }
}

/* ================================================================= *
 *  Module state: current window + window manager                    *
 * ================================================================= */

let current = null;                     // g_curwin (DGROUP:58C8)
const manager = { scr: null, stack: [], dirty: true };

// 0F96:03C7 win_select -- make w the current drawing target.
export function winSelect(w) { current = w; }
// 0F96:03EE win_current -- the current window.
export function winCurrent() { return current; }

export function attachScreen(scr) { manager.scr = scr; }
export function markDirty() { manager.dirty = true; }

// Add w to the manager stack (top = last) and show it.
export function pushWindow(w) {
  if (manager.stack.indexOf(w) < 0) manager.stack.push(w);
  w.shown = true; markDirty();
}
// Remove the top window from the stack.
export function popWindow() {
  const w = manager.stack.pop();
  if (w) w.shown = false;
  markDirty();
  return w || null;
}

// 0F96:1DFC win_show / 0F96:1FA9 win_hide / 0F96:1F83 win_redraw.
// Compositing is done by composite(); these just toggle visibility / dirty.
export function winShow(w) { pushWindow(w); }
export function winHide(w) { w.shown = false; markDirty(); }
export function winRedraw(w) { if (w.shown) markDirty(); }

// 0F96:04D8 win_unlink -- drop w from the stack.
export function winUnlink(w) {
  const i = manager.stack.indexOf(w);
  if (i >= 0) manager.stack.splice(i, 1);
  w.shown = false;
  if (w === current) current = manager.stack[manager.stack.length - 1] || null;
  markDirty();
}
// 0F96:0476 win_close -- unlink and forget the window.
export function winClose(w) { winUnlink(w); w.items = []; w.cur = null; }

/* ================================================================= *
 *  Drawing primitives -> current window's cell buffer               *
 *  (asm.asm cell-buffer behaviour only; per-card output omitted)    *
 * ================================================================= */

// 0F96:1C73 gotoxy(x,y) -- move the current window's cursor.
export function gotoxy(x, y) { current.col = x; current.row = y; }

function cellPut(c, attr) {
  const w = current;
  if (w.row >= 0 && w.row < w.rows && w.col >= 0 && w.col < w.cols) {
    const i = w.row * w.cols + w.col;
    w.ch[i] = c & 0xff;
    w.ca[i] = attr & 0xff;
  }
  w.col++;                 // cur_inside guards the write; the cursor still advances
}

// 0F96:1D09 win_putc(c) -- write c with the window's attribute, advance.
export function winPutc(c) { cellPut(c, current.attr); }
// 0F96:1D49 win_putca(c,attr) -- write c with an explicit attribute, advance.
export function winPutca(c, attr) { cellPut(c, attr); }
// 0F96:036B win_puts -- write a string at the cursor.
export function winPuts(s) { s = String(s); for (let i = 0; i < s.length; i++) winPutc(s.charCodeAt(i)); }

// 0F96:03A4 str_len / 0F96:1C40 str_len2 (two identical copies in the C).
export function strLen(s) { return s ? String(s).length : 0; }
export const strLen2 = strLen;

// 0F96:1427 rect_set.
export function rectSet(r, left, top, right, bottom) { r.left = left; r.top = top; r.right = right; r.bottom = bottom; }

// 0F96:064D rect_clear -- blank a rectangle (buffer coords).
export function rectClear(r) {
  for (let y = r.top; y < r.bottom; y++) { gotoxy(r.left, y); for (let x = r.left; x < r.right; x++) winPutc(0x20); }
}

// 0F96:2186 rect_attr -- recolour a rectangle (buffer coords).
export function rectAttr(r, attr) {
  const w = current;
  for (let y = r.top; y < r.bottom; y++) for (let x = r.left; x < r.right; x++)
    if (y >= 0 && y < w.rows && x >= 0 && x < w.cols) w.ca[y * w.cols + x] = attr & 0xff;
  markDirty();
}
// 0F96:2191 rect_invert -- swap fg/bg nibbles over a rectangle.
export function rectInvert(r) {
  const w = current;
  for (let y = r.top; y < r.bottom; y++) for (let x = r.left; x < r.right; x++)
    if (y >= 0 && y < w.rows && x >= 0 && x < w.cols) {
      const i = y * w.cols + x, a = w.ca[i];
      w.ca[i] = ((a & 0x0f) << 4) | ((a >> 4) & 0x0f);
    }
  markDirty();
}

// 0F96:06A5 win_pad -- pad with spaces to content column n.
export function winPad(n) { while (current.col < n) winPutc(0x20); }

function pad3(n) { let s = String(n | 0); while (s.length < 3) s = ' ' + s; return s; }

/* ================================================================= *
 *  Items                                                            *
 * ================================================================= */

// 0F96:06E3 item_add -- append an item to w's list.
export function itemAdd(w, x, y, label, flags, value = 0, min = 0, max = 0) {
  const it = new ITEM(x, y, label, flags, value, min, max);
  const n = w.items.length;
  if (n) w.items[n - 1].next = it;
  w.items.push(it);
  return it;
}

// 0F96:0782 item_setflags -- change item n's flags and redraw it.
export function itemSetflags(w, n, flags) {
  const it = w.items[n];
  if (!it) return;
  it.flags = flags >>> 0;
  const old = current; winSelect(w);
  const savedAttr = w.attr;
  itemDraw(it);
  w.attr = savedAttr;
  winSelect(old);
  markDirty();
}

// 0F96:07EB item_mark -- draw an item's marker in the two cells left of it.
export function itemMark(it) {
  const attr = current.attr;
  gotoxy(it.x - 2, it.y);
  if (it.flags & ITEM_TICK) winPutca(0xfb, attr);
  else if (it.flags & ITEM_DOT) winPutca(0xfa, attr);
  else if (it.flags & ITEM_ARROW) winPutca(0x09, attr);
  if (it.flags & 0x1a00) winPutca(0x20, attr);   // TICK|ARROW|DOT -> trailing space
}

// 0F96:0865 item_draw -- draw one item in the current window (page-1 colours).
export function itemDraw(it) {
  const w = current, saved = w.attr;
  if (it.flags & ITEM_BUTTON) {
    w.attr = (it.flags & ITEM_BRIGHT) ? 0x0f : 0x07;
  } else if (!(it.flags & ITEM_BRIGHT)) {
    w.attr = (0x07 & 0x0f) | (w.attr & 0xf0);     // dim (disabled) foreground
  }
  if (it.flags & ITEM_TEXT) {
    gotoxy(it.x - strLen(it.label) - 1, it.y); winPuts(it.label);
    gotoxy(it.x, it.y); winPuts(String(it.value));
  } else if (it.flags & ITEM_NUMBER) {
    if (!(it.flags & ITEM_NOLIMITS)) {
      gotoxy(it.x - strLen(it.label) - 12, it.y); winPuts(it.label);
      winPuts(' (' + pad3(it.min) + '-'); winPuts(pad3(it.max) + ')');
    }
    gotoxy(it.x, it.y); winPuts(pad3(it.value));
  } else {
    gotoxy(it.x, it.y); winPuts(it.label);
  }
  itemMark(it);
  w.attr = saved;
  markDirty();
}

// 0F96:0A15 win_drawitems -- draw all items of w.
export function winDrawItems(w) {
  const old = current; winSelect(w);
  for (const it of w.items) itemDraw(it);
  winSelect(old);
}

// 0F96:1308 item_hilite -- draw an item highlighted (on) or normal.
export function itemHilite(it, on) {
  if (!it) return;
  const w = current, old = w.attr;
  gotoxy(it.x, it.y);
  if (it.flags & (ITEM_TEXT | ITEM_NUMBER)) {
    if (on) it.flags &= ~ITEM_OFF; else it.flags |= ITEM_OFF;
  }
  if (it.flags & ITEM_BUTTON) w.attr = on ? 0x4f : 0x0f;
  else w.attr = on ? 0x9f : old;
  if (it.flags & ITEM_TEXT) {
    const s = String(it.value);
    if (on) { const n = it.flags & 0x7f; for (let i = 0; i < n; i++) winPutc(s.charCodeAt(i)); winPuts(s.slice(n)); }
    else winPuts(s);
  } else if (it.flags & ITEM_NUMBER) {
    winPuts(pad3(it.value));
  } else winPuts(it.label);
  w.attr = old;
  markDirty();
}

// 0F96:11AA item_clamp -- clamp the selected number up to its minimum.
export function itemClamp(w) {
  const p = w.cur;
  if (p && (p.flags & ITEM_NUMBER) && p.value < p.min) { p.value = p.min; buzz(); }
}

// 0F96:11E6 item_flash -- the C flashes a button twice then trills; the
// browser cannot block, so we just leave it highlighted (flash deferred).
export function itemFlash(it) { if (it && (it.flags & ITEM_BUTTON)) itemHilite(it, 1); }

function selectable(w, it) {
  return !!it && (it.flags & ITEM_BRIGHT) &&
         (((it.flags & ITEM_BUTTON) !== 0) === (w.btnmode !== 0));
}

// 0F96:124B item_next -- next (dir) or previous (!dir) selectable item,
// skipping items that are not BRIGHT or whose button-ness != btnmode; wraps.
export function itemNext(w, dir, from = w.cur) {
  const items = w.items;
  if (!items.length) return null;
  let i = from ? items.indexOf(from) : (dir ? -1 : 0);
  for (let step = 0; step <= items.length; step++) {
    i = dir ? (i + 1) % items.length : (i - 1 + items.length) % items.length;
    if (selectable(w, items[i])) return items[i];
    if (items[i] === from) break;
  }
  return from && selectable(w, from) ? from : null;
}

function indexOf(w, it) { return w.items.indexOf(it); }

/* ================================================================= *
 *  Compositing                                                      *
 * ================================================================= */

function drawFrame(scr, w) {
  const a = w.attr;
  const L = w.frame.left, T = w.frame.top, R = w.frame.right - 1, B = w.frame.bottom - 1;
  // Top edge + title (frame_top 0F96:1E7E): leftDashes = viewW/2, then title.
  scr.put(L, T, TL, a);
  const viewW = w.view.right - w.view.left;
  let x = L + 1;
  for (let i = 0; i < (viewW >> 1) && x < R; i++) scr.put(x++, T, HOR, a);
  for (let i = 0; i < w.title.length && x < R; i++) scr.put(x++, T, w.title.charCodeAt(i), a);
  while (x < R) scr.put(x++, T, HOR, a);
  scr.put(R, T, TR, a);
  for (let y = T + 1; y < B; y++) { scr.put(L, y, VERT, a); scr.put(R, y, VERT, a); }
  scr.put(L, B, BL, a);
  for (let x2 = L + 1; x2 < R; x2++) scr.put(x2, B, HOR, a);
  scr.put(R, B, BR, a);
}

function drawWindow(scr, w) {
  const b = w.border;
  if (b) drawFrame(scr, w);
  const ox = w.frame.left + b, oy = w.frame.top + b;
  for (let r = w.view.top; r < w.view.bottom; r++)
    for (let c = w.view.left; c < w.view.right; c++) {
      const i = r * w.cols + c;
      scr.put(ox + (c - w.view.left), oy + (r - w.view.top), w.ch[i], w.ca[i]);
    }
}

// Composite the whole stack bottom-to-top onto scr (does not clear the
// background: callers redraw what lies under a closed window).
export function composite(scr = manager.scr) {
  if (!scr) return;
  for (const w of manager.stack) if (w.shown) drawWindow(scr, w);
  manager.dirty = false;
}

// Convenience: composite onto the attached screen and render it.
export function refresh() { if (manager.scr) { composite(manager.scr); manager.scr.render(); } }

/* ================================================================= *
 *  Input / dialog (event model, replacing the blocking C loops)     *
 * ================================================================= */

export function buzz() { /* sfx hook (12A1:0366); sound handled elsewhere */ }
export function winNop() { }

// 0F96:0AFF win_dialog -- run a modal dialog over win. Returns a Promise that
// resolves with the item index of the button pressed to dismiss it (this is
// the all-items index the C callers compare against, e.g. opt_dialog's
// `button == 12`, vp_edit's `resw == 4`), or -1 if cancelled.
// cb(win, flags) is called when a field/tick changes: flags = (item.flags &
// 0x7e00) | item-index, matching opt_callback / vp_callback expectations.
export function winDialog(win, cb, n = 0) {
  cb = cb || winNop;
  return new Promise((resolve) => {
    win.btnmode = 0;
    let it = null;
    for (let k = 0; k <= n; k++) it = itemNext(win, 1, it);
    win.cur = it;
    if (!win.cur) { win.btnmode = 1; win.cur = itemNext(win, 1, null); }  // no fields -> buttons
    pushWindow(win);
    winSelect(win);
    winDrawItems(win);
    if (win.cur) itemHilite(win.cur, 1);
    win._dialog = { cb, resolve };
    markDirty();
  });
}

function finishDialog(w, code) {
  const d = w._dialog; w._dialog = null;
  if (w.cur) itemHilite(w.cur, 0);
  w.cur = null;
  winUnlink(w);
  if (d) d.resolve(code);
}

function moveTo(w, it) { itemHilite(w.cur, 0); itemHilite(it, 1); w.cur = it; }

// 0F96:0D16 win_input, navigation part: leave the current field (clamp +
// callback) and select the next/previous selectable item.
function navigate(w, dir) {
  if (!w.cur) return;
  itemClamp(w);
  w._dialog.cb(w, (w.cur.flags & 0x7e00) | indexOf(w, w.cur));
  moveTo(w, itemNext(w, dir));
  markDirty();
}

// 0F96:0D16 win_input, Enter (0x0d) / toggle part.
function activate(w, isEnter) {
  const it = w.cur; if (!it) return;
  const cb = w._dialog.cb;
  const type = it.flags & (ITEM_TEXT | ITEM_ARROW | ITEM_DOT | ITEM_NUMBER);
  const idx = indexOf(w, it);
  if (type === 0) {                              // button (or plain selectable)
    if (!isEnter) return;                        // buttons fire on Enter only
    itemFlash(it);
    finishDialog(w, idx);
    return;
  }
  if (type & ITEM_NUMBER) {
    if (!isEnter) { buzz(); return; }
    if (it.value < it.min) { it.value = it.min; buzz(); }
    cb(w, 0x7e00 | idx);
    moveTo(w, itemNext(w, 1));
  } else if (type & ITEM_ARROW) {                // radio: tick self, clear the group
    it.flags |= ITEM_TICK;
    for (const p of w.items) if (p !== it && p.flags === it.flags) { p.flags ^= ITEM_TICK; itemMark(p); }
    itemMark(it);
    cb(w, (it.flags & 0x7e00) | idx);
    moveTo(w, itemNext(w, 1));
  } else if (type & ITEM_DOT) {                  // checkbox: toggle TICK
    it.flags ^= ITEM_TICK; itemMark(it);
    cb(w, (it.flags & 0x7e00) | idx);
    moveTo(w, itemNext(w, 1));
  } else {                                       // ITEM_TEXT
    if (!isEnter) { editChar(w, ' '); return; }
    cb(w, (it.flags & 0x7e00) | idx);
    moveTo(w, itemNext(w, 1));
  }
  markDirty();
}

// 0F96:0D16 win_input, printable-key editing of TEXT / NUMBER fields.
function editChar(w, key) {
  const it = w.cur; if (!it) return;
  const code = key.charCodeAt(0);
  if ((it.flags & ITEM_TEXT) && code >= 0x20 && code < 0x7f) {
    const s = String(it.value).split('');
    if (it.flags & ITEM_OFF) {
      const pos = it.flags & 0x7f;
      if (s[pos] !== undefined) { s[pos] = key; it.flags++; }
    } else {
      it.flags = (it.flags & 0x7f80) + 1;        // start a fresh entry at column 1
      s[0] = key;
      for (let i = 1; i < s.length; i++) s[i] = ' ';
    }
    it.value = s.join('');
    itemHilite(it, 0);
  } else if ((it.flags & ITEM_NUMBER) && code >= 0x30 && code <= 0x39) {
    const d = code - 0x30;
    if (it.flags & ITEM_OFF) {
      if (it.value * 10 + d <= it.max) { it.value = it.value * 10 + d; itemHilite(it, 0); }
    } else if (d <= it.max) { it.value = d; itemHilite(it, 0); }
  } else buzz();
  markDirty();
}

// 0F96:0D16 win_input, Backspace (key 8): edit the field, else move previous.
function backspace(w) {
  const it = w.cur; if (!it) return;
  if ((it.flags & ITEM_TEXT) && (it.flags & ITEM_OFF)) {
    if ((it.flags & 0x7f) > 0) {
      it.flags--;
      const s = String(it.value).split(''); s[it.flags & 0x7f] = ' '; it.value = s.join('');
      itemHilite(it, 0); markDirty();
    }
  } else if ((it.flags & ITEM_NUMBER) && (it.flags & ITEM_OFF)) {
    it.value = Math.floor(it.value / 10); itemHilite(it, 0); markDirty();
  } else navigate(w, 0);               // fall through to "previous item"
}

// Esc: toggle between field navigation and button navigation (win_input key<0).
function toggleMode(w) {
  if (w.cur) itemHilite(w.cur, 0);
  w.btnmode = w.btnmode ? 0 : 1;
  w.cur = itemNext(w, 1, null);
  if (w.cur) itemHilite(w.cur, 1);
  markDirty();
}

// Route one key to the top window's active dialog. Keys are strings:
// 'ArrowUp'/'Down'/'Left'/'Right', 'Enter', 'Escape', ' ', 'Backspace',
// 'Tab', and single printable characters. Returns true if handled.
export function handleKey(key) {
  const w = manager.stack[manager.stack.length - 1];
  if (!w || !w._dialog) return false;
  switch (key) {
    case 'ArrowUp': case 'ArrowLeft': navigate(w, 0); return true;
    case 'ArrowDown': case 'ArrowRight': case 'Tab': navigate(w, 1); return true;
    case 'Escape': toggleMode(w); return true;
    case 'Enter': activate(w, true); return true;
    case ' ': activate(w, false); return true;
    case 'Backspace': backspace(w); return true;
    default:
      if (key.length === 1) { editChar(w, key); return true; }
      return false;
  }
}

/* ================================================================= *
 *  Exported API summary                                             *
 * -----------------------------------------------------------------
 *  Classes / constants
 *    WINDOW(top,left,rows,cols,title,attr,border)  - a window + cell buffer
 *    ITEM_*                                         - item flag bits (rfts.h)
 *
 *  Window lifecycle / current window
 *    winSelect(w) / winCurrent()                    - set / get current window
 *    winShow(w) / winHide(w) / winRedraw(w)         - visibility + dirty
 *    pushWindow(w) / popWindow()                     - manager stack push/pop
 *    winUnlink(w) / winClose(w)                      - remove from the stack
 *    attachScreen(scr)                               - give the manager a Screen
 *
 *  Drawing primitives (write into the current window's buffer)
 *    gotoxy(x,y), winPutc(c), winPutca(c,attr), winPuts(str)
 *    rectClear(r), rectAttr(r,attr), rectInvert(r), rectSet(r,l,t,r2,b)
 *    winPad(n), strLen(s), strLen2(s)
 *
 *  Items
 *    itemAdd(w,x,y,label,flags,value,min,max)        - append an item
 *    itemDraw(it), itemMark(it), itemHilite(it,on)   - render one item
 *    winDrawItems(w)                                 - render all items
 *    itemSetflags(w,n,flags), itemNext(w,dir[,from]) - edit flags / navigate
 *    itemClamp(w), itemFlash(it)
 *
 *  Compositing / input
 *    composite([scr]) / refresh()                    - draw stack onto Screen
 *    markDirty()                                      - mark for recomposite
 *    handleKey(key)                                   - route a key to the top window
 *    winDialog(win, cb[, n]) -> Promise<index>        - modal dialog
 *    buzz(), winNop()
 * ================================================================= */
