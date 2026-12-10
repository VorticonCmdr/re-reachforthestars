// colony.js -- the colonise / invade dialog (RFTS.EXE segment 03C5).
//
// Faithful JS port of reconstruction/src/colony.c. The dialog lists the planets
// of the current star with one number field per planet: how many transports to
// land there. Transports at the star are pooled and then handed out (colonise,
// g_phase == 0) or sent as invasion fleets / direct captures (invade,
// g_phase != 0).
//
// Porting contract (PORTING.md): every function takes `S` first.
//   g_colwin   -> module-local `g_colwin` (mirrors the C global WINDOW*)
//   g_col_ships-> S.col_ships   g_phase -> S.phase
//   g_cur_star/g_cur_player -> S.cur_star/S.cur_player
//   g_advanced -> S.options[10]
//   g_fleets/g_stars/g_planets/g_players -> S.*
//
// fleet management is imported from fleet.js; `invade` from combat.js (the two
// modules reference each other -- ES modules resolve the cycle lazily, as
// neither symbol is used at module-evaluation time). ai_hit / sys_refresh /
// win-raise side effects go through S.hooks.

import { fleet_new, fleet_add } from './fleet.js';
import { invade } from './combat.js';
import {
  WINDOW, winSelect, itemAdd, winDialog, winUnlink, gotoxy, winPuts, winPad,
  handleKey,
} from './win.js';

function hook(S, name, ...args) {
  const h = S.hooks && S.hooks[name];
  return h ? h(S, ...args) : undefined;
}

/* ---- module-local window handle (g_colwin, DGROUP:5078) ---------------- */
let g_colwin = null;

function ensureColonyState(S) {
  if (S.phase === undefined) S.phase = 0;
  if (S.col_ships === undefined) S.col_ships = 0;
  if (S.cur_planet === undefined) S.cur_planet = 0;
  return S;
}

// The per-planet number fields begin at item index 2 (after Done and Cancel),
// mirroring the C's `g_colwin->items->next->next`.
function field(i) { return g_colwin.items[2 + i]; }

// 03C5:0001 colon_header -- dialog header: planet numbers and row labels.
export function colon_header(S) {
  winSelect(g_colwin);
  const star = S.cur_star;
  const st = S.stars[star];
  gotoxy(4, 0); winPuts(' Planet ID ');
  for (let i = 0; i < st.nplanets; i++) {
    gotoxy(i * 5 + 17, 0);
    winPuts('# ' + (S.planets[st.first_planet + i].num));
  }
  gotoxy(4, 1); winPuts(' Maximum ');
  gotoxy(6, 2); winPuts(S.phase === 0 ? ' Landing ' : ' Invading ');
}

// 03C5:00DD colon_update -- recompute each planet's maximum from the transports
// not yet assigned elsewhere, and redraw the "(nn)" cells. Used as the dialog's
// field-change callback.
export function colon_update(S) {
  winSelect(g_colwin);
  const st = S.stars[S.cur_star];
  let total = 0;
  for (let i = 0; i < st.nplanets; i++) total += field(i).value;
  for (let i = 0; i < st.nplanets; i++) {
    const it = field(i);
    const planet = st.first_planet + i;
    const P = S.planets[planet];
    let avail = it.value - total + S.col_ships;
    if (S.phase === 0) {
      if (S.cur_player === P.owner || P.owner === 0) {
        if (P.owner === P.orig_owner && avail > P.pop_max - P.pop_cur) {
          avail = P.pop_max - P.pop_cur;
          if (avail < 0) avail = 0;
        }
      } else avail = 0;
    } else if (P.owner === S.cur_player || P.owner === 0 || P.pdbs > 0) {
      avail = 0;
    }
    if (avail > 50 && !S.options[10]) avail = 50;
    it.max = avail;
    gotoxy(i * 5 + 17, 1);
    let s = String(avail); while (s.length < 2) s = ' ' + s;
    winPuts('(' + s + ')');
    winPad(i * 5 + 22);
  }
}

// 03C5:0261 colonise -- the colonise / invade dialog.
export async function colonise(S) {
  ensureColonyState(S);
  // (C raises the system window on CGA/Tandy text mode; cosmetic, via hook.)
  hook(S, 'col_raise_sys');
  const title0 = S.phase === 0 ? 'Colonise Planets' : 'Invade Planets';
  const st = S.stars[S.cur_star];
  let n = st.nplanets * 5 + 17;
  if (n < 19) n = 19;
  g_colwin = new WINDOW(3, 0, 4, n, title0, 0x1f, 1);  // win_create(top 3,left 0, n x 4)
  winSelect(g_colwin);
  // item 0 Done, item 1 Cancel, then one number field per planet.
  itemAdd(g_colwin, 1, 3, 'Done', 0x2100);
  itemAdd(g_colwin, 6, 3, 'Cancel', 0x2100);
  S.col_ships = 0;
  const ordered = [0, 0, 0];
  for (let f = 1; f < 108; f++) {
    const fl = S.fleets[f];
    if (fl.owner === S.cur_player && fl.star === S.cur_star) {
      if (fl.state === 0) S.col_ships += fl.ships[1];
      else if (fl.dest === -1) ordered[0] += fl.ships[1];
      else if (fl.dest === -2) ordered[1] += fl.ships[1];
      else if (fl.dest === -3) ordered[2] += fl.ships[1];
    }
  }
  S.col_ships += ordered[0] + ordered[1] + ordered[2];
  for (let i = 0; i < st.nplanets; i++)
    itemAdd(g_colwin, i * 5 + 17, 2, '', 0x4180, ordered[i], 0, 0); // NUMBER|NOLIMITS|BRIGHT
  colon_header(S);
  colon_update(S);
  const result = await winDialog(g_colwin, (w, flags) => colon_update(S), 0);
  if (!result) {                               // Done (index 0)
    // Pool every transport already ordered to a planet back into idle fleets.
    for (let f = 1; f < 108; f++) {
      const fl = S.fleets[f];
      if (fl.owner === S.cur_player && fl.star === S.cur_star
          && fl.state === 1 && fl.dest <= -1 && fl.dest >= -3) {
        fl.owner = 0;
        fleet_add(S, S.cur_star, S.cur_player, fl.ships[0], fl.ships[1], fl.ships[2],
          fl.ships[3], fl.ships[4], fl.ships[5], 0);
      }
    }
    let landed = 0;
    for (let i = 0; i < st.nplanets; i++) {
      const it = field(i);
      if (it.value > 0) {
        if (S.phase) {
          const pl = st.first_planet + i;
          if (S.options[10]) {
            const fl = fleet_new(S, S.cur_star, S.cur_player, 0, it.value, 0, 0, 0, 0);
            await invade(S, fl, pl);
          } else {
            hook(S, 'ai_hit', S.cur_player, S.planets[pl].owner, pl);
            S.planets[pl].pdbs = it.value;
            S.planets[pl].owner = S.cur_player;
            hook(S, 'sys_refresh', S.cur_star);
            S.players[S.cur_player].home = S.cur_star;
          }
        } else {
          const fl = fleet_new(S, S.cur_star, S.cur_player, 0, it.value, 0, 0, 0, 0);
          S.fleets[fl].dest = -i - 1;
          S.fleets[fl].state = 1;
        }
      }
      landed += it.value;
    }
    // Take the landed transports out of the idle fleets, in slot order.
    for (let f = 1; f < 108 && landed; f++) {
      const fl = S.fleets[f];
      if (fl.owner === S.cur_player && fl.star === S.cur_star && fl.state === 0) {
        if (fl.ships[1] <= landed) {
          landed -= fl.ships[1];
          fl.ships[1] = 0;
          if (fl.ships[0] === 0 && fl.ships[2] === 0 && fl.ships[3] === 0
              && fl.ships[4] === 0 && fl.ships[5] === 0) {
            fl.owner = 0;
            if (S.starfleet[S.cur_star][S.cur_player] === f) S.starfleet[S.cur_star][S.cur_player] = 0;
          }
        } else {
          fl.ships[1] -= landed;
          landed = 0;
        }
      }
    }
  }
  winUnlink(g_colwin);                          // win_free
  g_colwin = null;
  hook(S, 'col_raise_fleet');                   // cosmetic raise (CGA/Tandy)
}

// 03C5:06E9 colonise_check -- open the Invade dialog when the star has an enemy
// planet without PDBs and the current player has an idle fleet with transports
// there.
export async function colonise_check(S) {
  ensureColonyState(S);
  const st = S.stars[S.cur_star];
  let flag = 0;
  for (let i = st.first_planet; i < st.first_planet + st.nplanets; i++)
    if (S.planets[i].owner > 0 && S.planets[i].owner !== S.cur_player && S.planets[i].pdbs < 1) flag = 1;
  if (flag) {
    for (let i = 1; i < 108; i++)
      if (S.fleets[i].owner === S.cur_player && S.fleets[i].star === S.cur_star
          && S.fleets[i].state === 0 && S.fleets[i].ships[1] > 0) flag = 0;
    if (!flag) await colonise(S);
  }
}

// Key handling: the colonise/invade dialog is a standard win.js modal dialog,
// so keys are routed through win.js's handleKey. Exported here as the module's
// clean key entry point for the shell.
export function colony_key(S, key) { return handleKey(key); }
