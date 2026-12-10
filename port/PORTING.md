# Porting contract — Reach for the Stars HTML/JS port

A faithful browser port of RFTS v3.01. Game logic is translated from the
reconstructed C in `../reconstruction/src/*.c`; assets are read from the
player's own game files like the viewer. This file is the shared contract every
ported module must follow so the modules integrate.

## Status
Feature-complete and playable end to end: galaxy map, star-system and the four
status reports, interactive production, fleets (orders, task forces, colonise/
invade), space & planet combat, the computer players, the full turn cycle,
save/load, sound, the optional rules (novas, disasters, xenophobes, …) and a
new-game options screen. All logic is translated from the reconstructed C and
verified headlessly against the real game assets.

## Layout
- `js/core.js` — state model, RNG, hex geometry, data tables, galaxy/game
  generation (`newgame.c`). **Committed, stable.**
- `js/screen.js` — `class Screen` (canvas text-mode cells + original fonts).
- `js/assets.js` — asset loading (fonts/PCX/EXE tables) from the game files.
- `js/win.js` — window / menu / item / dialog library (`win.c` + `asm.asm`).
- `js/mapview.js` — hex-map rendering (subset of `map.c`).
- `js/fleet.js` — fleet geometry + movement/management (`fleet.c`).
- `js/fleetui.js` — the fleet window + orders (`fleet.c` UI).
- `js/sysrep.js` — star-system report (`sysrep.c`).
- `js/report.js` — exploration / task / VP / full-map + status views (`report.c`).
- `js/prod.js` — production window + economic turn (`prod.c`).
- `js/combat.js` — space/planet combat, bombardment, invasion (`combat.c`).
- `js/colony.js` — colonise / invade dialog (`colony.c`).
- `js/ai.js` — the computer players (`ai.c`).
- `js/turn.js` — turn cycle, movement, novas, xenophobes, scoring (`main.c`).
- `js/save.js` — byte-exact `.RFS` save / load (`save.c`).
- `js/sound.js` — PC-speaker sound effects (`sfx.c`) via WebAudio.
- `js/shell.js` — integration layer: command bar, menus, overlays, turn driver.
- `js/boot.js` — loader page, new-game options, render loop, key routing.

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

## Cross-module calls: `S.hooks`
Modules stay decoupled by routing cross-cutting calls (map redraw/goto, sounds,
main.c helpers) through an optional dispatcher rather than importing each other:
```js
function hook(S, name, ...args) { const h = S.hooks && S.hooks[name]; return h ? h(S, ...args) : undefined; }
```
Call e.g. `hook(S, 'map_goto', star, 1)`. `shell.js` installs the real
implementations in `S.hooks` at startup; an unwired hook is a safe no-op, so a
module runs standalone in tests. When adding a module, list every hook name it
uses so the shell can wire it.

## Fidelity
Translate control flow and integer math faithfully (use `| 0` / `Math.trunc`
where the C truncates; keep exact comparison boundaries). Keep C function names
(camelCase is fine) and cite the C address/name in a comment on each. Preserve
documented bugs; note them.

## Verify
`node --input-type=module -e "await import('file://<abs>/js/<your>.js')"` must run
clean. Add a brief non-executed self-test comment where you can trace values by
hand.
