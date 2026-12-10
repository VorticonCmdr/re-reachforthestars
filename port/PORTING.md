# Porting contract — Reach for the Stars HTML/JS port

A faithful browser port of RFTS v3.01. Game logic is translated from the
reconstructed C in `../reconstruction/src/*.c`; assets are read from the
player's own game files like the viewer. This file is the shared contract every
ported module must follow so the modules integrate.

## Layout
- `js/core.js` — state model, RNG, hex geometry, data tables, galaxy/game
  generation. **Committed, stable.**
- `js/screen.js` — `class Screen` (canvas text-mode cells + original fonts).
- `js/win.js` — window / menu / item / dialog library (from `win.c` + `asm.asm`).
- `js/fleet.js` — fleet geometry + management (from `fleet.c`).
- `js/mapview.js` — hex-map rendering (subset of `map.c`).
- `js/boot.js` — loader + main shell wiring.

## State
One mutable `S` object (`core.createState`). Plain objects mirror the C structs
field-for-field (see `include/rfts.h`). Index arrays exactly as the C globals:
players/ai `[0..4]` (0 unused, 1..4 real), stars `[0..53]`, planets/fleets/plans
`[0..107]` (fleets[0] unused). Globals become fields of `S` (e.g. `g_turn` →
`S.turn`, `g_advanced` → `S.options[10]`, `g_cur_player` → `S.cur_player`).
**Every ported function takes `S` as its first argument.** RNG is `S.rng.rnd(n)`
(returns 1..n) and `S.rng.rand()`.

## Map axes (verified — do not get this wrong)
`STAR.x` is the 23-tall row axis (0..22). `STAR.y` is the 34-wide *staggered*
column axis (0..32); `odd_col` acts on `y`. A star is drawn at screen
column = `star.y`, row = `star.x`. `starDist` wraps `y` by 34 and `x` by 23.
Use `core.hexDist`, `core.starDist`, `core.oddCol` — never re-derive them.

## Ship-slot layouts (different between the two structs!)
- `FLEET.ships[6]`: 0 scouts, 1 transports, 2 Mk1, 3 Mk2, 4 Mk3, 5 Mk4.
- `PLAN.ships[6]`: 0 colonists, 1 scouts, 2 Mk1, 3 Mk2, 4 Mk3, 5 Mk4.

## Drawing / windows (win.js)
See the exported-API summary block at the end of `js/win.js`. Essentials:
`new WINDOW(top,left,rows,cols,title,attr,border)`; `winSelect(w)` then
`gotoxy(x,y)`, `winPutc`, `winPutca`, `winPuts` write into the current window's
buffer; `itemAdd(w,x,y,label,flags,value,min,max)` with `ITEM_*` flags;
`winDrawItems(w)`; `composite(scr)` draws the window stack onto the Screen
(bottom-to-top; it does NOT clear the background — the caller redraws what's
under a closed window, e.g. the map). Attribute byte: low nibble fg, high nibble
bg (EGA 16 colours).

### Modal dialogs are async
The C's blocking `win_dialog` becomes `winDialog(win, cb, n) -> Promise<index>`
that resolves with the **all-items index** of the button pressed (matching the C
callers, e.g. `opt_dialog` checks `== 12`). Keys reach it via `handleKey(key)`
(string keys: 'ArrowUp/Down/Left/Right','Enter','Escape',' ','Backspace','Tab',
single chars). `await winDialog(...)` instead of looping.

## Cross-module calls not yet ported: `S.hooks`
When your module calls into a module that isn't ported yet (map.c rendering,
sfx.c sounds, main.c helpers, ai.c, save.c), route the call through an optional
dispatcher so the module stays decoupled and testable:
```js
function hook(S, name, ...args) { const h = S.hooks && S.hooks[name]; return h ? h(S, ...args) : undefined; }
```
Call e.g. `hook(S, 'map_goto', star, 1)`. Do **not** import not-yet-ported
modules. In your final report, list every hook name you used and its intended
behaviour, so the integrator can wire real implementations.

## Fidelity
Translate control flow and integer math faithfully (use `| 0` / `Math.trunc`
where the C truncates; keep exact comparison boundaries). Keep C function names
(camelCase is fine) and cite the C address/name in a comment on each. Preserve
documented bugs; note them.

## Verify
`node --input-type=module -e "await import('file://<abs>/js/<your>.js')"` must run
clean. Add a brief non-executed self-test comment where you can trace values by
hand.
