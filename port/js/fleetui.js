// fleetui.js -- the fleet-window UI and order logic of fleet.c (segment 043D).
//
// This file ports the SECOND half of reconstruction/src/fleet.c: the fleet
// window (create/draw/list/key/command/buttons/title/open/close), the order
// logic (fleet_order), the gather/merge/cancel/transfer management that the
// window drives, fleet selection (fleet_prev; fleet_next lives in fleet.js),
// and the small helpers they need (fleet_ship_info, fleet_list_fit, fleet_row,
// view_refresh). The geometry + management half (fleet_new/fleet_add/
// fleet_speed/star_dir/hex_dir/hex_step/in_range/fleet_find_here/fleet_next/
// fleet_ships/fleet_setships) is already in fleet.js and is IMPORTED here, not
// redefined.
//
// Porting contract (see PORTING.md): every exported function takes `S` first.
// Globals map to S fields with the same names the siblings use:
//   g_fleets->S.fleets  g_stars->S.stars  g_planets->S.planets
//   g_players->S.players  g_starfleet->S.starfleet  g_starnames->S.starnames
//   g_cur_fleet->S.cur_fleet  g_cur_star->S.cur_star  g_cur_player->S.cur_player
//   g_cur_planet->S.cur_planet  g_phase->S.phase  g_advanced->S.options[10]
//   g_fleetwin->S.fleetwin  g_fleetwin_open->S.fleetwin_open  g_ftop->S.ftop
//   g_shiptype->S.shiptype  g_editing->S.editing  g_edit_val->S.edit_val
//   g_edit_orig->S.edit_orig  g_avail->S.avail  g_editrect->S.editrect
//   g_typed->S.typed  g_typed_len->S.typed_len  g_enemy_rows->S.enemy_rows
//   g_tasksel->S.tasksel  g_idle_*->S.idle_*  g_attr_emph->S.attr_emph
//   g_fleetbtn_std/atk/wd->S.fleetbtn_std/atk/wd  g_winlist->S.winlist
// Fields not present on core.createState are created lazily (and idempotently)
// by ensureFleetUiState(S); see its body for the full list + defaults.
//
// INPUT MODEL (the one place this is not a literal translation): the C's
// blocking win_getkey loop over the persistent fleet window is replaced by an
// event model. fleet_open(S) creates/shows a persistent window; the shell
// routes editing/navigation keys to fleet_key(S, key) and routes a fleet-window
// button activation to fleet_command(S, btn) with btn already resolved to the
// 0-based index into the active button list (what win_getkey returned).
//
// KEY CONTRACT for fleet_key(S, key) / fleet_command(S, btn): `key` is an int.
// Printable keys arrive as ASCII codes (digits 48-57, space 32, letters 65-90
// / 97-122, Backspace 8, Enter 13, Tab 9). Special keys arrive as BIOS extended
// scan codes, verbatim from the C: 0x14b Left, 0x14d Right, 0x148 Up, 0x150
// Down, 0x149 PgUp, 0x151 PgDn, 0x147 Home, 0x10f Back-Tab. key === -1 is the C
// fleet_key(-1) "reset selection to the first fleet" sentinel.

import {
  WINDOW, winSelect, winCurrent, pushWindow, winUnlink,
  gotoxy, winPutc, winPuts, winPad,
  rectSet, rectClear, rectInvert,
  itemAdd, itemSetflags, winDrawItems, markDirty,
} from './win.js';
import {
  fleet_new, fleet_add, fleet_speed,
  fleet_find_here, fleet_next, fleet_ships, fleet_setships, in_range,
} from './fleet.js';
import { starDist } from './core.js';

// Not-yet-ported cross-module calls (map.c, sfx.c, report.c, combat.c, main.c,
// colon.c): routed through optional no-op hooks per the S.hooks convention.
function hook(S, name, ...args) {
  const h = S.hooks && S.hooks[name];
  if (typeof h === 'function') return h(S, ...args);
  return undefined;
}

// g_blank4 (DGROUP:0768) -- "    ", printed in a blank ship column.
const BLANK4 = '    ';

// sprintf "%3d" / "%2d": right-justified, space-padded to the given width.
function f3(n) { let s = String(n | 0); while (s.length < 3) s = ' ' + s; return s; }
function f2(n) { let s = String(n | 0); while (s.length < 2) s = ' ' + s; return s; }

// ctype toupper, on a char code (NaN -> NaN, so a short star name never matches).
function toupper(c) { return (c >= 97 && c <= 122) ? c - 32 : c; }

// Lazily create the fleet-UI globals that core.createState does not define.
// Idempotent: runs its body at most once per S.
export function ensureFleetUiState(S) {
  if (S._fleetui) return;
  S._fleetui = true;
  if (S.shiptype === undefined) S.shiptype = -1;      // g_shiptype column: 0 dest, 1-6 ships
  if (S.ftop === undefined) S.ftop = 0;               // g_ftop first list row shown
  if (S.enemy_rows === undefined) S.enemy_rows = 0;   // g_enemy_rows
  if (S.avail === undefined) S.avail = 0;             // g_avail ships available for the column
  if (S.editing === undefined) S.editing = 0;         // g_editing
  if (S.edit_val === undefined) S.edit_val = 0;       // g_edit_val typed/current value
  if (S.edit_orig === undefined) S.edit_orig = 0;     // g_edit_orig value before editing
  if (S.typed_len === undefined) S.typed_len = 0;     // g_typed_len
  if (S.typed === undefined) S.typed = [63, 63, 63, 63, 63]; // g_typed "?????", char codes
  if (S.editrect === undefined) S.editrect = { top: 0, left: 0, bottom: 0, right: 0 }; // g_editrect
  if (S.fleetwin === undefined) S.fleetwin = null;    // g_fleetwin WINDOW, built by fleet_init
  if (S.fleetbtn_std === undefined) S.fleetbtn_std = null; // g_fleetbtn_std item list
  if (S.fleetbtn_atk === undefined) S.fleetbtn_atk = null; // g_fleetbtn_atk
  if (S.fleetbtn_wd === undefined) S.fleetbtn_wd = null;   // g_fleetbtn_wd
  if (S.winlist === undefined) S.winlist = null;      // g_winlist main.c window chain head
}

// fleet_order (043D:-, within fleet.c) -- order g_cur_fleet toward `star`. If
// the destination is out of range (advanced rules), the current star, or (in
// any phase>0) the fleet's own star, the order is refused: the fleet is parked
// at g_cur_star, idle. Returns 1 if the order took, else 0.
//
// PRESERVED QUIRK (planet-attack-phase range check): in phase 5, fleet_key
// calls fleet_order with a NEGATIVE pseudo-"star" (the attack-dest encoding
// first_planet - i - 1). With advanced rules that negative value is handed to
// in_range(star, player), which indexes g_stars[star] out of bounds. The C
// reads adjacent memory (undefined); this faithful port will instead throw on
// S.stars[negative]. Not guarded -- it is the documented bug. (See report.)
export function fleet_order(S, star) {
  ensureFleetUiState(S);
  let ok;
  if (S.options[10]) ok = in_range(S, star, S.cur_player);
  else ok = 1;
  // precedence: !ok || star==cur_star || (phase>0 && fleet.star==star)
  if (!ok || star === S.cur_star
      || (S.phase > 0 && S.fleets[S.cur_fleet].star === star)) {
    hook(S, 'sfx_double_buzz');
    S.fleets[S.cur_fleet].dest = S.cur_star;
    S.fleets[S.cur_fleet].state = 0;
    if (S.starfleet[S.cur_star][S.cur_player] === 0)
      S.starfleet[S.cur_star][S.cur_player] = S.cur_fleet;
    return 0;
  }
  S.fleets[S.cur_fleet].dest = star;
  S.fleets[S.cur_fleet].state = 1;
  if (S.starfleet[S.cur_star][S.cur_player] === S.cur_fleet)
    fleet_find_here(S);
  return 1;
}

// fleets_merge (043D:-) -- for player p, drop stale g_starfleet pointers (idle
// index now moving), delete empty fleets, and fold same-star arrivals that are
// not the idle index back into it via fleet_add.
export function fleets_merge(S, p) {
  let n, star;
  for (let s = 0; s < 54; s++)
    if ((n = S.starfleet[s][p]) !== 0 && S.fleets[n].state !== 0)
      S.starfleet[s][p] = 0;
  for (let s = 1; s < 108; s++) {
    if (S.fleets[s].owner === p) {
      star = S.fleets[s].star;
      n = S.starfleet[star][p];
      const sh = S.fleets[s].ships;
      if (sh[0] === 0 && sh[1] === 0 && sh[2] === 0
          && sh[3] === 0 && sh[4] === 0 && sh[5] === 0) {
        S.fleets[s].owner = 0;
        if (s === n) S.starfleet[star][p] = 0;
      } else if (S.fleets[s].dest === star && s !== n) {
        S.fleets[s].owner = 0;
        fleet_add(S, star, p, sh[0], sh[1], sh[2], sh[3], sh[4], sh[5], 0);
      }
    }
  }
}

// fleets_cancel (043D:-) -- cancel every ordered (state 1) fleet of the current
// player at the current star by folding it back into the idle fleet.
export function fleets_cancel(S) {
  for (let i = 1; i < 108; i++)
    if (S.fleets[i].owner === S.cur_player && S.fleets[i].star === S.cur_star
        && S.fleets[i].state === 1) {
      const sh = S.fleets[i].ships;
      S.fleets[i].owner = 0;
      fleet_add(S, S.cur_star, S.cur_player, sh[0], sh[1], sh[2], sh[3], sh[4], sh[5], 0);
    }
}

// fleets_gather (043D:-) -- merge all idle fleets of the current player at the
// current star into one, and set every ordered (state 1) fleet moving (state 2).
export function fleets_gather(S) {
  let n = S.starfleet[S.cur_star][S.cur_player];
  if (n === 0) {
    n = fleet_new(S, S.cur_star, S.cur_player, 0, 0, 0, 0, 0, 0);
    S.starfleet[S.cur_star][S.cur_player] = n;
  }
  for (let i = 1; i < 108; i++) {
    if (S.fleets[i].owner === S.cur_player && S.fleets[i].star === S.cur_star) {
      if (S.fleets[i].state === 0 && i !== n) {
        const sh = S.fleets[i].ships;
        S.fleets[i].owner = 0;
        fleet_add(S, S.cur_star, S.cur_player, sh[0], sh[1], sh[2], sh[3], sh[4], sh[5], 0);
      } else if (S.fleets[i].state === 1) S.fleets[i].state = 2;
    }
  }
}

// fleet_prev (043D:-) -- step g_cur_fleet BACK to the previous idle/ordered
// (state != 2) fleet of the current player at the current star, wrapping the
// 1..107 ring. The sibling of fleet.js's fleet_next, ported verbatim. NOTE the
// wrap uses 107 (not 108) and clears to 0 only when it started unset -- matches
// the C exactly (and differs subtly from fleet_next's final clear).
export function fleet_prev(S) {
  const unset = S.cur_fleet < 1 || S.cur_fleet > 108;
  if (unset) S.cur_fleet = 108;
  const start = S.cur_fleet;
  S.cur_fleet--;
  let found = false;
  do {
    if (start === S.cur_fleet && (!unset || S.cur_fleet === 108)) break;
    if (S.cur_fleet === 0) S.cur_fleet = 107;
    if (S.fleets[S.cur_fleet].star === S.cur_star
        && S.fleets[S.cur_fleet].owner === S.cur_player
        && S.fleets[S.cur_fleet].state !== 2)
      found = true;
    if (!found) S.cur_fleet--;
  } while (!found);
  if (unset && !found) S.cur_fleet = 0;
}

// fleet_transfer (043D:-) -- move `to - from` ships of UI column `type` into
// g_cur_fleet, taking them from (diff>0) or spilling them into (diff<0) other
// idle fleets of the current player at the current star, creating a new fleet
// when none can absorb the surplus. Ends by setting the column to g_edit_val.
// (The C declares several locals it never reads; only the used ones are kept.)
export function fleet_transfer(S, type, from, to) {
  ensureFleetUiState(S);
  if (type === 0) return;
  let diff = to - from;
  const orig_fl = S.cur_fleet;
  S.cur_fleet = 0;
  let found = 0;
  if (diff < 0) {
    let prev_fl = 0;
    for (; !found;) {
      if (prev_fl < S.cur_fleet || prev_fl === 0) {
        prev_fl = S.cur_fleet;
        fleet_next(S);
        if (S.fleets[S.cur_fleet].state === 0 && orig_fl !== S.cur_fleet && S.cur_fleet)
          found = 1;
      } else break;
    }
    if (!found) {
      S.cur_fleet = fleet_new(S, S.cur_star, S.cur_player, 0, 0, 0, 0, 0, 0);
      if (S.starfleet[S.cur_star][S.cur_player] === 0)
        S.starfleet[S.cur_star][S.cur_player] = S.cur_fleet;
    }
    fleet_setships(S, type, fleet_ships(S, type), -diff);
  } else if (diff > 0) {
    for (; !found;) {
      fleet_next(S);
      if (S.fleets[S.cur_fleet].state === 0 && orig_fl !== S.cur_fleet) {
        const amount = fleet_ships(S, type);
        if (amount >= diff) {
          found = 1;
          fleet_setships(S, type, amount, -diff);
        } else {
          fleet_setships(S, type, amount, -amount);
          diff -= amount;
        }
      }
    }
  }
  S.cur_fleet = orig_fl;
  fleet_setships(S, type, 0, S.edit_val);
}

// fleet_key (043D:1333) -- the fleet window's per-key handler. Arrows / Tab /
// Enter move the selected column or fleet; digits type a transfer count or (in
// phase 5) pick a planet to attack; letters type a destination star name; Space
// orders the selected fleet to the current star; Backspace edits; key -1 resets
// the selection to the first fleet. See the KEY CONTRACT note at the top.
export function fleet_key(S, key) {
  ensureFleetUiState(S);
  if (S.cur_fleet === 0 && key !== -1) return;
  winSelect(S.fleetwin);
  let redraw = 0;
  let mode = -1;
  let dir = 0;
  let passes = 0;
  // precedence note: `a || b || c && d` parses as `a || b || (c && d)`.
  if (key === 0x14b || key === 0x10f || (key === 8 && S.editing === 0)) { mode = 1; dir = -1; }
  else if (key === 0x14d || key === 13 || key === 13 || key === 9) { mode = 1; dir = 1; } // dup 13 is verbatim
  else if (key === 0x148) { mode = 2; dir = -1; passes = 1; }
  else if (key === 0x150) { mode = 2; dir = 1; passes = 1; }
  else if (key === 0x149) { mode = 3; dir = -1; passes = 8; }
  else if (key === 0x151) { mode = 3; dir = 1; passes = 8; }
  else if (key === 0x147) mode = 4;

  if (mode > 0) {
    if (S.editing === 1) {
      fleet_transfer(S, S.shiptype, S.edit_orig, S.edit_val);
      fleet_list_fit(S);
      redraw = 1;
      S.editing = 0;
    } else rectInvert(S.editrect);
    switch (mode) {
      case 1:
        S.avail = 0;
        while (S.avail === 0) {
          S.shiptype += dir;
          if (S.shiptype === -1) S.shiptype = 6;
          else if (S.shiptype > 6) S.shiptype = 0;
          fleet_ship_info(S, S.shiptype);
        }
        break;
      case 3:
        S.shiptype = 0;
        redraw = 1;
        // fall through -- the C has no break before case 2
      case 2: {
        let from_cur = S.cur_fleet;
        if (dir < 0) {
          for (; passes > 0; passes--) {
            fleet_prev(S);
            fleet_ship_info(S, S.shiptype);
            if (from_cur > S.cur_fleet && S.cur_fleet) {
              if (S.avail) {
                from_cur = S.cur_fleet;
                if (mode === 3) S.ftop--;
              } else passes++;
            } else {
              if (S.ftop) { S.ftop = 0; redraw = 1; }
              passes = 1;
            }
          }
          if (S.ftop < 0) S.ftop = 0;
          S.cur_fleet = from_cur;
        } else {
          let new_fl = S.cur_fleet;
          let i = S.ftop;
          for (; passes > 0; passes--) {
            fleet_next(S);
            fleet_ship_info(S, S.shiptype);
            if (from_cur < S.cur_fleet) {
              if (S.avail) { new_fl = S.cur_fleet; i++; }
              else passes++;
            } else { new_fl = from_cur; passes = 1; }
          }
          S.cur_fleet = new_fl;
          if (mode === 3 && from_cur !== S.cur_fleet) S.ftop = i;
        }
        redraw |= fleet_list_fit(S);
        break;
      }
      case 4:
        if (S.ftop) { S.ftop = 0; redraw = 1; }
        fleet_key(S, -1);
        break;
    }
    if (!redraw) rectInvert(S.editrect);
  } else if (key === 8) {
    // editing==1 fell through here (editing==0 was handled as mode 1 above).
    if (S.shiptype === 0) {
      if (S.typed_len && S.phase !== 5) {
        S.typed_len--;
        gotoxy(S.editrect.left + S.typed_len, S.editrect.top);
        winPutc(0x20);
      }
    } else {
      S.edit_val = Math.trunc(S.edit_val / 10);
      gotoxy(S.editrect.left, S.editrect.top);
      winPuts(f3(S.edit_val));
    }
  } else if (key > 47 && key < 58) {
    const keyval = key - 48;
    if (S.phase === 5 && S.shiptype === 0) {
      let count = 0;
      const fp = S.stars[S.cur_star].first_planet;
      const np = S.stars[S.cur_star].nplanets;
      for (let i = fp; i < fp + np; i++)
        if (S.planets[i].num === keyval && S.planets[i].owner
            && S.planets[i].owner !== S.cur_player) {
          fleet_order(S, S.stars[S.cur_star].first_planet - i - 1);
          gotoxy(S.editrect.left, S.editrect.top);
          winPuts('Planet ' + keyval + '  ATK');
          S.editing = 0;
          rectInvert(S.editrect);
          count++;
          hook(S, 'sys_hilite', S.cur_planet = i);
        }
      if (!count) hook(S, 'buzz', 1);
    } else if (S.shiptype) {
      let newval;
      if (S.editing === 0) {
        newval = keyval;
        rectInvert(S.editrect);
        S.editing = 1;
      } else newval = S.edit_val * 10 + keyval;
      if (newval > S.avail) {
        hook(S, 'buzz', 1);
        newval = fleet_ships(S, S.shiptype);
        S.editing = 0;
      }
      S.edit_val = newval;
      gotoxy(S.editrect.left, S.editrect.top);
      winPuts(f3(S.edit_val));
      if (!S.editing) rectInvert(S.editrect);
    }
  } else if (S.shiptype === 0 && key === 0x20) {
    fleet_order(S, S.cur_star);
    S.editing = 0;
    redraw = 1;
  } else if (S.shiptype === 0 && S.phase !== 5
             && ((key >= 97 && key <= 122) || (key >= 65 && key <= 90))) {
    if (S.editing === 0) {
      S.typed[0] = key;
      S.typed_len = 1;
      rectClear(S.editrect);
      gotoxy(S.editrect.left, S.editrect.top);
      winPutc(key);
      S.editing = 1;
    } else if (S.typed_len < 4) {
      S.typed[S.typed_len] = key;
      gotoxy(S.editrect.left + S.typed_len, S.editrect.top);
      winPutc(key);
      S.typed_len++;
    }
    let count = 0;
    let hit = 0;
    for (let s = 0; s < 54 && count <= 1; s++) {
      let prefix = 1;
      for (let k = 1; k <= S.typed_len && prefix; k++)
        if (toupper(S.typed[k - 1]) !== toupper(S.starnames[s].charCodeAt(k - 1)))
          prefix = 0;
      if (prefix) {
        count++;
        if (!S.options[10] || in_range(S, s, S.cur_player)) { hit = s; continue; }
        count--;
      }
    }
    if (count === 0) {
      S.editing = 0;
      hook(S, 'buzz', 1);
      redraw = 1;
    } else if (count === 1) {
      if (fleet_order(S, hit)) hook(S, 'sfx_blip');
      hook(S, 'kbd_flush');
      S.editing = 0;
      redraw = 1;
    }
  } else if (key === -1) {
    S.cur_fleet = 0;
    fleet_next(S);
    S.shiptype = 0;
    fleet_ship_info(S, 0);
    fleet_list_fit(S);
    S.editing = 0;
  }
  if (redraw) fleet_list_draw(S);
}

// fleet_list_fit (043D:1A67) -- scroll the list so the selected fleet's row is
// on screen, and set g_editrect's row (top/bottom) to it. Returns 1 if g_ftop
// changed (the list needs a full redraw).
export function fleet_list_fit(S) {
  ensureFleetUiState(S);
  let changed = 0;
  let row = 1;
  if (S.enemy_rows > 0) row++;
  const saved = S.cur_fleet;
  S.cur_fleet = 0;
  for (; (fleet_next(S), saved > S.cur_fleet); row++);  // count fleets up to the selected one
  S.cur_fleet = saved;
  if ((S.editrect.top = row - S.ftop) < 1) {
    changed = 1;
    S.ftop = row - 1;
    S.editrect.top = 1;
  } else if (S.editrect.top > 8) {
    changed = 1;
    S.ftop = row - 8;
    S.editrect.top = 8;
  }
  S.editrect.bottom = S.editrect.top + 1;
  return changed;
}

// fleet_ship_info (043D:1AF6) -- for UI column `type`, compute how many ships
// the selected fleet HAS (g_edit_orig, copied to g_edit_val) and how many are
// AVAILABLE across the player's idle fleets here (g_avail), and position the
// edit field (g_editrect left/right). The C passes &g_edit_orig/&g_edit_val/
// &g_avail as out-params at every call site, so they are written directly here.
// type 0 is the "destination" column (have 0, avail -1, field cols 0..9).
export function fleet_ship_info(S, type) {
  ensureFleetUiState(S);
  let last = 0;
  let saved = 0;
  if (type >= 1 && type <= 6) {
    saved = S.cur_fleet;
    last = 0;
    S.cur_fleet = 0;
    fleet_next(S);
  }
  S.avail = 0;
  // ship-slot for each UI type: 1->ships[1] 2->[2] 3->[3] 4->[4] 5->[5] 6->[0]
  const SLOT = { 1: 1, 2: 2, 3: 3, 4: 4, 5: 5, 6: 0 };
  if (type === 0) {
    S.edit_orig = 0;
    S.avail = -1;
    S.editrect.left = 0;
    S.editrect.right = 9;
  } else if (type >= 1 && type <= 6) {
    const slot = SLOT[type];
    for (; last < S.cur_fleet;) {
      last = S.cur_fleet;
      if (S.fleets[S.cur_fleet].state === 0 || saved === S.cur_fleet)
        S.avail += S.fleets[S.cur_fleet].ships[slot];
      fleet_next(S);
    }
    S.cur_fleet = saved;
    S.edit_orig = S.fleets[S.cur_fleet].ships[slot];
  }
  S.edit_val = S.edit_orig;
  const dest = S.fleets[S.cur_fleet].dest;
  if (type && dest >= -3 && dest <= -1 && S.phase !== 5) S.avail = 0;
  if (type) S.editrect.right = (S.editrect.left = type * 4 + 10) + 3;
}

// fleet_row (043D:1DB5) -- draw one fleet/summary row into the fleet window.
// Column order printed: Dest .. ETA, then Trn Mk1 Mk2 Mk3 Mk4 Sct. `wide` adds
// a 4-space gap + a distance column (unused by fleet_list_draw, always 0 there).
export function fleet_row(S, row, col, state, dest, fleet, trn, sct, mk1, mk2, mk3, mk4, enemy, wide) {
  ensureFleetUiState(S);
  let attr = 0;
  let skip0 = 0;
  if (enemy) {
    attr = S.fleetwin.attr;
    S.fleetwin.attr = S.attr_emph;
    gotoxy(col, row);
    winPuts('Enemy        ');
    if (wide) winPuts(BLANK4);
  } else if (state === 0) {
    gotoxy(col, row);
    winPuts('........  ---');
    if (wide) winPuts(BLANK4);
  } else if (dest <= -1 && dest >= -3) {
    if (S.phase === 5) {
      gotoxy(col, row);
      winPuts('Planet ' + S.planets[S.stars[S.fleets[fleet].star].first_planet - dest - 1].num + '  ATK');
      if (wide) winPuts(BLANK4);
    } else {
      skip0 = 1;
      gotoxy(col, row);
      winPuts('Colonise ');
      winPuts(' ---');
      if (wide) winPuts(BLANK4);
      gotoxy(col + (wide ? 4 : 0) + 18, row);
      winPuts('Planet #' + f2(S.planets[S.stars[S.fleets[fleet].star].first_planet - dest - 1].num));
      winPad(col + (wide ? 4 : 0) + 37);
    }
  } else {
    gotoxy(col, row);
    winPuts(S.starnames[dest]);
    winPad(col + 9);
    const dist = starDist(S.fleets[fleet], S.stars[dest]);     // &g_fleets[fleet].x == {x,y}
    const eta0 = Math.trunc((dist - 1) / fleet_speed(S, fleet)) + 1;
    if (trn || mk1 || mk2 || mk3 || mk4 || sct) winPuts(' ' + f3(eta0));
    else winPuts(' ---');
    if (wide) winPuts(' ' + f3(dist));
  }
  gotoxy(col + (wide ? 4 : 0) + 13, row);
  if (trn || (S.idle_trn && !enemy)) winPuts(' ' + f3(trn)); else winPuts(BLANK4);
  if (!skip0) {
    if (mk1 || (S.idle_mk1 && !enemy)) winPuts(' ' + f3(mk1)); else winPuts(BLANK4);
    if (mk2 || (S.idle_mk2 && !enemy)) winPuts(' ' + f3(mk2)); else winPuts(BLANK4);
    if (mk3 || (S.idle_mk3 && !enemy)) winPuts(' ' + f3(mk3)); else winPuts(BLANK4);
    if (mk4 || (S.idle_mk4 && !enemy)) winPuts(' ' + f3(mk4)); else winPuts(BLANK4);
    // precedence: (!advanced && sct) || (idle_sct && !enemy)
    if ((!S.options[10] && sct) || (S.idle_sct && !enemy)) winPuts(' ' + f3(sct)); else winPuts(BLANK4);
  }
  if (enemy) S.fleetwin.attr = attr;
}

// fleet_list_draw (043D:2193) -- redraw the whole fleet list: an optional enemy
// summary row, then the current player's non-moving fleets (scrolled by g_ftop,
// up to 8 rows), clearing the rest, and re-highlighting the edit field.
export function fleet_list_draw(S) {
  ensureFleetUiState(S);
  S.tasksel = -1;
  hook(S, 'task_draw');
  winSelect(S.fleetwin);
  let lines = 0;
  if (S.ftop === 0) {
    let t0 = 0, t1 = 0, t2 = 0, t3 = 0, t4 = 0, t52 = 0;
    S.enemy_rows = 0;
    for (let i = 1; i < 108; i++)
      if (S.fleets[i].star === S.cur_star && S.fleets[i].owner !== S.cur_player
          && S.fleets[i].owner !== 0 && S.fleets[i].state !== 2) {
        S.enemy_rows++;
        t0 += S.fleets[i].ships[0];
        t1 += S.fleets[i].ships[1];
        t2 += S.fleets[i].ships[2];
        t3 += S.fleets[i].ships[3];
        t4 += S.fleets[i].ships[4];
        t52 += S.fleets[i].ships[5];
      }
    if (S.enemy_rows) {
      fleet_row(S, lines + 1, 0, 0, 0, 0, t1, t0, t2, t3, t4, t52, 1, 0);
      lines++;
    }
  }
  S.idle_trn = 0; S.idle_mk1 = 0; S.idle_mk2 = 0; S.idle_mk3 = 0; S.idle_mk4 = 0; S.idle_sct = 0;
  for (let i = 1; i < 108; i++)
    if (S.fleets[i].star === S.cur_star && S.fleets[i].owner === S.cur_player
        && S.fleets[i].state === 0) {
      S.idle_trn += S.fleets[i].ships[1];
      S.idle_mk1 += S.fleets[i].ships[2];
      S.idle_mk2 += S.fleets[i].ships[3];
      S.idle_mk3 += S.fleets[i].ships[4];
      S.idle_mk4 += S.fleets[i].ships[5];
      S.idle_sct += S.fleets[i].ships[0];
    }
  let go_on = 1;
  let n_fleets = 0;
  for (let i = 1; go_on && i < 108; i++) {
    if (S.fleets[i].star === S.cur_star && S.fleets[i].owner === S.cur_player
        && S.fleets[i].state !== 2) {
      n_fleets++;
      if (lines >= S.ftop)
        fleet_row(S, lines - S.ftop + 1, 0, S.fleets[i].state, S.fleets[i].dest, i,
          S.fleets[i].ships[1], S.fleets[i].ships[0], S.fleets[i].ships[2],
          S.fleets[i].ships[3], S.fleets[i].ships[4], S.fleets[i].ships[5], 0, 0);
      lines++;
      if (lines === S.ftop + 8) go_on = 0;
    }
  }
  if (go_on) {
    const r_c = { top: 0, left: 0, bottom: 0, right: 0 };
    rectSet(r_c, 0, lines - S.ftop + 1, S.fleetwin.view.right, 9);
    rectClear(r_c);
  }
  if (n_fleets) {
    if (S.shiptype === -1) fleet_key(S, -1);
    if (S.cur_fleet && S.editing === 0) rectInvert(S.editrect);
  } else S.cur_fleet = 0;
  markDirty();
}

// fleet_command (043D:243C) -- act on a fleet-window button. In the C the body
// begins `if ((btn = win_getkey(g_fleetwin, arg)) < 0) return;`; here the shell
// resolves the button and passes its index as `btn` (<0 means aborted). Buttons
// differ by phase: phase 0 {New TF, Next Star, Prev Star, Reform, Col}; phase 1
// {New TF, Reform, Cancel, Done}; phase 5 {New TF, Reform, Next Plt, Cancel,
// Attack}.
export function fleet_command(S, btn) {
  ensureFleetUiState(S);
  if (btn < 0) return;
  let redraw = 1;
  if (S.editing === 1) {
    fleet_transfer(S, S.shiptype, S.edit_orig, S.edit_val);
    fleet_list_fit(S);
    S.editing = 0;
  }
  if (btn === 0) {                                  // New TF
    if (S.cur_fleet === 0) redraw = 0;
    else {
      S.cur_fleet = fleet_new(S, S.cur_star, S.cur_player, 0, 0, 0, 0, 0, 0);
      S.shiptype = 0;
    }
  } else if ((btn === 3 && S.phase === 0) || (btn === 1 && S.phase)) {  // Reform
    if (S.cur_fleet === 0) redraw = 0;
    else {
      S.fleets[S.cur_fleet].state = 0;
      S.cur_fleet = S.starfleet[S.cur_star][S.cur_player];
      for (let i = 1; i < 108; i++)
        if (S.fleets[i].owner === S.cur_player && S.fleets[i].star === S.cur_star
            && S.fleets[i].state === 0 && S.cur_fleet !== i) {
          const sh = S.fleets[i].ships;
          S.fleets[i].owner = 0;
          S.fleets[i].dest = S.cur_star;
          fleet_add(S, S.cur_star, S.cur_player, sh[0], sh[1], sh[2], sh[3], sh[4], sh[5], 0);
        }
      S.cur_fleet = S.starfleet[S.cur_star][S.cur_player];
      S.shiptype = 0;
    }
  } else if ((S.phase === 1 && btn === 2) || (S.phase === 5 && btn === 3)) {  // Cancel
    fleets_cancel(S);
    fleet_close(S);
  } else if (S.phase === 1 && btn === 3) {          // Done
    fleet_close(S);
  } else if (S.phase === 5 && btn === 4) {          // Attack
    fleet_close(S);
    const atk_fl = [0, 0, 0];
    for (let i = 1; i < 108; i++)
      if (S.fleets[i].owner === S.cur_player && S.fleets[i].star === S.cur_star
          && S.fleets[i].state === 1 && S.fleets[i].dest <= -1 && S.fleets[i].dest >= -3) {
        const pl_slot = -1 - S.fleets[i].dest;
        if (atk_fl[pl_slot] === 0) {
          atk_fl[pl_slot] = i;
          S.fleets[i].state = 0;
          S.fleets[i].dest = S.cur_star;
        } else {
          const a = S.fleets[atk_fl[pl_slot]].ships;
          const b = S.fleets[i].ships;
          a[1] += b[1]; a[0] += b[0]; a[2] += b[2]; a[3] += b[3]; a[4] += b[4]; a[5] += b[5];
          S.fleets[i].owner = 0;
        }
      }
    let i = 0;
    while (i < 3) {
      if (atk_fl[i]) {
        hook(S, 'sys_hilite', S.cur_planet = S.stars[S.cur_star].first_planet + i);
        if (S.planets[S.cur_planet].pdbs < 1) hook(S, 'bombard_ask', atk_fl[i], S.cur_planet);
        else hook(S, 'planet_attack', atk_fl[i], S.cur_planet);
      }
      i++;
    }
  } else if (S.phase === 5 && btn === 2) {          // Next Plt
    if (S.shiptype === 0) {
      do {
        S.cur_planet++;
        if (S.stars[S.cur_star].first_planet + S.stars[S.cur_star].nplanets < S.cur_planet)
          S.cur_planet = S.stars[S.cur_star].first_planet;
      } while (S.planets[S.cur_planet].owner === 0 || S.cur_player === S.planets[S.cur_planet].owner);
      fleet_key(S, S.planets[S.cur_planet].num + 48);
      redraw = 0;
    }
  } else if (S.phase === 0) {
    if (btn === 2 || btn === 1) {                   // Next Star / Prev Star
      let jump_to = S.cur_star;
      let best_d = 999;
      for (let i = 1; i < 108; i++) {
        let is_owned;
        if (S.fleets[i].state !== 2 && S.fleets[i].owner > 0) {
          if (!(is_owned = (S.fleets[i].owner === S.cur_player ? 1 : 0))) {
            const dstar = S.fleets[i].star;
            for (let idx = 0; idx < S.stars[dstar].nplanets; idx++)
              if (S.planets[S.stars[dstar].first_planet + idx].owner === S.cur_player)
                is_owned = 1;
          }
        } else is_owned = 0;
        if (is_owned) {
          let dist = S.fleets[i].star - S.cur_star;
          if (btn === 2) dist = -dist;
          if (dist < 0) dist += 54;
          if (dist && dist < best_d) {
            best_d = dist;
            jump_to = S.fleets[i].star;
          }
        }
      }
      S.shiptype = -1;
      S.cur_fleet = 0;
      S.ftop = 0;
      S.cur_star = jump_to;
      hook(S, 'map_goto', jump_to, 1);
      hook(S, 'star_select', 1);
      redraw = 0;
    } else if (btn === 4) {                         // Col (colonise)
      hook(S, 'colonise');
      view_refresh(S);
      redraw = 0;
    }
  }
  if (S.fleetwin_open && redraw) {
    fleet_ship_info(S, S.shiptype);
    fleet_list_fit(S);
    fleet_list_draw(S);
  }
}

// fleet_buttons (043D:2934) -- enable/disable the phase-dependent buttons: in
// phase 0 the Next/Prev-Star buttons (item 1,2) light when the player has a
// non-local fleet, and Col (item 4) lights when a transport is here and some
// planet here can take colonists; in phase 5 the Next-Plt button (item 2)
// lights when there is another attackable planet. 0x100=ITEM_BRIGHT, 0x2000=
// ITEM_BUTTON.
export function fleet_buttons(S) {
  ensureFleetUiState(S);
  let i, flag, any;
  if (S.phase === 0) {
    any = flag = 0;
    i = 1;
    while ((!flag || !any) && i < 108) {
      if (S.fleets[i].owner === S.cur_player && S.fleets[i].state !== 2) {
        if (S.fleets[i].star !== S.cur_star) flag = 0x100;
        else if (S.fleets[i].ships[1] > 0) any = 1;
      }
      i++;
    }
    itemSetflags(S.fleetwin, 1, flag + 0x2000);
    itemSetflags(S.fleetwin, 2, flag + 0x2000);
    flag = 0;
    if (any)
      for (i = S.stars[S.cur_star].first_planet;
           i < S.stars[S.cur_star].first_planet + S.stars[S.cur_star].nplanets; i++)
        if ((S.planets[i].owner === 0 || S.planets[i].owner === S.cur_player)
            && S.planets[i].pop_max)
          flag = 0x100;
    itemSetflags(S.fleetwin, 4, flag + 0x2000);
  } else if (S.phase === 5) {
    i = S.cur_planet;
    do {
      i++;
      if (S.stars[S.cur_star].first_planet + S.stars[S.cur_star].nplanets < i)
        i = S.stars[S.cur_star].first_planet;
    } while (S.planets[i].owner === 0 || S.cur_player === S.planets[i].owner);
    flag = S.cur_planet === i ? 0 : 0x100;
    itemSetflags(S.fleetwin, 2, flag + 0x2000);
  }
}

// fleet_title (043D:2A9E) -- set the window title to "TFC:" + current star name.
export function fleet_title(S) {
  ensureFleetUiState(S);
  S.fleetwin.title = 'TFC:' + (S.starnames[S.cur_star] || '');
  markDirty();
}

// fleet_open (043D:2ADE) -- open (or refresh, if already open) the persistent
// fleet window, choosing the phase's button set and drawing the list + buttons.
// The C's g_winlist linkage (main.c's window chain) is kept on S.winlist; the
// actual compositor stack is managed by win.js pushWindow (== win_show).
export function fleet_open(S) {
  ensureFleetUiState(S);
  S.cur_fleet = 0;
  S.shiptype = -1;
  if (S.fleetwin_open) {
    winSelect(S.fleetwin);
    fleet_title(S);
    fleet_list_draw(S);
    fleet_buttons(S);
  } else {
    S.ftop = 0;
    S.fleetwin_open = 1;
    S.fleetwin.next = S.winlist;     // g_fleetwin->next = g_winlist;
    S.winlist = S.fleetwin;          // g_winlist = g_fleetwin;
    fleet_title(S);
    fleet_list_draw(S);
    gotoxy(0, 9);
    winPad(S.fleetwin.view.right);
    if (S.phase === 1) S.fleetwin.items = S.fleetbtn_wd;
    else if (S.phase === 5) S.fleetwin.items = S.fleetbtn_atk;
    else S.fleetwin.items = S.fleetbtn_std;
    fleet_buttons(S);
    winDrawItems(S.fleetwin);
    pushWindow(S.fleetwin);          // win_show
  }
  hook(S, 'win_focus');
}

// fleet_close (043D:2BAD) -- hide the fleet window if open.
export function fleet_close(S) {
  ensureFleetUiState(S);
  if (S.fleetwin_open) {
    S.fleetwin_open = 0;
    winUnlink(S.fleetwin);
  }
}

// fleet_init (043D:2BD4) -- build the fleet window once at startup: a 10x38
// bordered window near the bottom of the screen (top = g_scr_rows - 13, attr
// 0x1f, border 1), its three phase button lists, and the column header. Leaves
// the window hidden (g_fleetwin_open = 0). The C win_create's extra geometry
// args are folded into win.js's WINDOW(top,left,rows,cols,title,attr,border).
export function fleet_init(S) {
  ensureFleetUiState(S);
  const w = new WINDOW(S.scr_rows - 13, 0, 10, 38, '', 31, 1);
  S.fleetwin = w;

  w.items = [];
  itemAdd(w, 1, 9, 'New TF', 0x2100);
  itemAdd(w, 8, 9, 'Next Star', 0x2100);
  itemAdd(w, 18, 9, 'Prev Star', 0x2100);
  itemAdd(w, 28, 9, 'Reform', 0x2100);
  itemAdd(w, 35, 9, 'Col', 0x2100);
  S.fleetbtn_std = w.items;

  w.items = [];
  itemAdd(w, 1, 9, 'New TF', 0x2100);
  itemAdd(w, 8, 9, 'Reform', 0x2100);
  itemAdd(w, 15, 9, 'Next Plt', 0x2100);
  itemAdd(w, 24, 9, 'Cancel', 0x2100);
  itemAdd(w, 31, 9, 'Attack', 0x2100);
  S.fleetbtn_atk = w.items;

  w.items = [];
  itemAdd(w, 1, 9, 'New TF', 0x2100);
  itemAdd(w, 8, 9, 'Reform', 0x2100);
  itemAdd(w, 15, 9, 'Cancel', 0x2100);
  itemAdd(w, 22, 9, 'Done', 0x2100);
  S.fleetbtn_wd = w.items;          // items stays = wd list, as in the C

  winSelect(w);
  gotoxy(0, 0);
  winPuts('Dest      ETA Trn Mk1 Mk2 Mk3 Mk4');
  if (!S.options[10]) winPuts(' Sct');
  winUnlink(w);
  S.fleetwin_open = 0;
}

// view_refresh (043D:0CF7) -- redraw either the fleet list (if the fleet window
// is open) or the task report, preserving the current window selection.
export function view_refresh(S) {
  ensureFleetUiState(S);
  const prev_win = winCurrent();
  if (S.fleetwin_open) {
    S.ftop = 0;
    S.shiptype = -1;
    fleet_list_draw(S);
  } else {
    S.tasksel = -1;
    hook(S, 'task_draw');
  }
  winSelect(prev_win);
}

/*
 * Hand-traced self-tests (not executed):
 *
 *  fleet_order(S, s) where s === S.cur_star (non-advanced, phase 0):
 *      options[10]=0 -> ok=1; but star===cur_star -> refuse path: double-buzz,
 *      fleet parked idle at cur_star, returns 0.
 *
 *  fleet_ship_info(S, 0): edit_orig=0, edit_val=0, avail=-1,
 *      editrect={left:0,right:9}; so the dest column is 10 cells wide.
 *
 *  fleet_ship_info(S, 1) with one idle fleet holding 3 transports (ships[1]=3):
 *      avail=3, edit_orig=3, edit_val=3; editrect.left=1*4+10=14, right=17.
 *
 *  f3(7) === "  7"; f2(3) === " 3".
 */
