// sysrep.js -- star-system report window (RFTS.EXE code segment 030E).
//
// Faithful JS port of reconstruction/src/sysrep.c. One column per planet:
// number, class, owner (and original owner for conquered planets), population
// cur/max, industry cur/max, environment social/planetary, defences (PDBs, plus
// armies under Advanced Rules) and the current event. A star where the player
// has no presence (no owned planet and no fleet there) shows only rounded
// figures; owner and defence are masked with "......".
//
// Porting contract (see PORTING.md): every function takes the state `S` first;
// each C global is translated to a field of `S`:
//   g_syswin      -> S.syswin        (the WINDOW, created here)
//   g_syswin_open -> S.syswin_open
//   g_syscol[]    -> S.syscol        (x of each planet column)
//   g_stars       -> S.stars         g_planets  -> S.planets
//   g_starnames   -> S.starnames     g_specnames-> core SPEC_NAMES
//   g_starclass   -> S.starclass     g_advanced -> S.options[10]
//   g_cur_player  -> S.cur_player    g_cur_star -> S.cur_star
//   g_cur_planet  -> S.cur_planet    g_phase    -> S.phase
//   g_attr_mark   -> S.attr_mark     g_attr_emph-> S.attr_emph
//   g_scr_rows    -> S.scr_rows      g_card -> S.card  g_hires -> S.hires
//   g_fullmap_1page -> S.fullmap_1page
//   g_fleetwin_open -> S.fleetwin_open   g_fleetwin -> S.fleetwin
//   g_winlist     -> S.winlist       (base window, restored on close)
//
// Calls into not-yet-ported modules are routed through S.hooks[name]:
//   player_at2(S, player, star) -> { fleet_in, own_planet }   (main.c 0000:23C9)
// A local fallback is used when the hook is absent so the module stays testable.
//
// This report window is passive: the C has NO key handler for it (keys are
// routed by the main.c shell). sys_open returns the WINDOW so the shell can
// manage focus/z-order; there is nothing to feed to win.handleKey here.

import {
  WINDOW, winSelect, winCurrent, gotoxy, winPuts, winPad,
  rectSet, rectClear, rectAttr, strLen, pushWindow, winClose,
} from './win.js';
import { SPEC_NAMES, PLANET_CLASS } from './core.js';

// g_planet_class (DGROUP:058A; defined in sysrep.c as
//   char *g_planet_class[] = { "Primary", "Sec", "Tert'ry", "Hostile" }).
// core.js owns the canonical table (PLANET_CLASS); alias it rather than
// redefine the data.
export const g_planet_class = PLANET_CLASS;

// Route a call into a module that is not ported yet (see PORTING.md).
function hook(S, name, ...args) {
  const h = S.hooks && S.hooks[name];
  return h ? h(S, ...args) : undefined;
}

// printf "%3d": right-justify in a field of at least 3 spaces.
function f3(n) {
  let s = String(n | 0);
  while (s.length < 3) s = ' ' + s;
  return s;
}

// player_at2 (main.c 0000:23C9) -- does g_cur_player have a presence at `star`?
// Routed through S.hooks.player_at2 when available; otherwise reproduced
// locally (a fleet of the player is at the star, and/or the player owns a
// planet there). Returns { fleet_in, own_planet }.
function playerAt2(S, player, star) {
  const r = hook(S, 'player_at2', player, star);
  if (r) return r;
  const st = S.stars[star];
  let own_planet = 0;
  for (let i = 0; i < st.nplanets; i++)
    if (S.planets[st.first_planet + i].owner === player) own_planet = 1;
  const fleet_in = (S.starfleet && S.starfleet[star] && S.starfleet[star][player] > 0) ? 1 : 0;
  return { fleet_in, own_planet };
}

/* 030E:000C -- open (or refresh) the report for star */
export function sys_open(S, star) {
  const saved = winCurrent();               // win_current(&saved)
  if (!S.syswin_open) {
    S.syscol = S.syscol || [0, 0, 0, 0];
    S.syscol[0] = strLen(' Planet ');                   // 8
    S.syscol[1] = strLen(' 999/999') + S.syscol[0];     // 16
    S.syscol[2] = strLen(' 999/999') + S.syscol[1];     // 24
    const total_w = (S.syscol[3] = strLen(' 999/999') + S.syscol[2]); // 32
    const h = 10;
    // afterv (z-order relative to the fleet window) is handled by pushWindow /
    // win_raise below: the JS window manager stacks this window on top.
    // if (S.fleetwin_open) afterv = S.fleetwin; else afterv = -1;
    let px, py;
    const scrRows = (S.scr_rows != null) ? S.scr_rows : 25;
    // C precedence: ((card==1||card==3) && !hires) || fullmap_1page
    if (((S.card === 1 || S.card === 3) && !S.hires) || S.fullmap_1page) {
      px = 0;
      py = 11;
    } else {
      px = 40;
      py = scrRows - 13;
    }
    // win_create(&g_syswin_s, px, py, 0,0, total_w,h, total_w,h, 0, 31, 1, title, 0, afterv)
    //   -> new WINDOW(top=py, left=px, rows=h, cols=total_w, title, attr=31, border=1)
    S.syswin = new WINDOW(py, px, h, total_w, S.starnames[star], 31, 1);
    S.syswin_open = 1;
    pushWindow(S.syswin);                    // show it
    sys_refresh(S, star);
    pushWindow(S.syswin);                    // win_raise(g_syswin): keep on top
  } else {
    sys_refresh(S, star);
  }
  winSelect(saved);                          // win_select(saved)
}

/* 030E:0137 -- redraw the report window, if open */
export function sys_refresh(S, star) {
  if (S.syswin_open) {
    const saved_w = winCurrent();
    winSelect(S.syswin);
    const w = S.syswin;
    const height = w.view.bottom - w.view.top;   // 10
    const wd = w.view.right - w.view.left;        // total_w
    sys_draw(S, star, 0, 0, wd, height);
    winSelect(saved_w);
  }
}

/* 030E:0199 -- draw the report for star into the area x, y, w, h */
export function sys_draw(S, star, x, y, w, h) {
  const r = { top: 0, left: 0, bottom: 0, right: 0 };
  const right = x + w;
  const bottom = y + h;
  let rowi = y;
  let col_end, centre_x, pl_no, k, colxx, row2;

  gotoxy(x, (rowi = y));
  if (S.stars[star].nova === 1) {
    col_end = ((w - strLen('WARNING:    Unstable Star')) / 2) | 0;
    winPad(col_end + x);
    winPuts('WARNING:    Unstable Star');
  } else if (S.stars[star].nova === 2) {
    col_end = ((w - strLen('Nova Remnant')) / 2) | 0;
    winPad(col_end + x);
    winPuts('Nova Remnant');
  } else {
    winPuts('Spectral Class : ' + SPEC_NAMES[S.starclass[star]]);
  }
  winPad(right);

  rectSet(r, x, y + 2, right, bottom);
  if (S.stars[star].seen[S.cur_player] === 0) {
    rectClear(r);
    rowi = (h / 2) | 0;
    centre_x = ((w - strLen('UNEXPLORED')) / 2) | 0;
    gotoxy(centre_x + x, rowi + y);
    winPuts('UNEXPLORED');
  } else if (S.stars[star].nplanets === 0) {
    rectClear(r);
    rowi = (h / 2) | 0;
    centre_x = ((w - strLen('NO USEFUL PLANETS')) / 2) | 0;
    gotoxy(centre_x + x, rowi + y);
    winPuts('NO USEFUL PLANETS');
  } else {
    rowi += 2;                               // rowi == y + 2
    gotoxy(x + 1, rowi++); winPuts('Planet');
    gotoxy(x + 1, rowi++); winPuts('Class');
    gotoxy(x + 1, rowi++); winPuts('Owner');
    gotoxy(x + 1, rowi++); winPuts('  Pop   ');
    gotoxy(x + 1, rowi++); winPuts('  Ind');
    gotoxy(x + 1, rowi++); winPuts('  Env');
    gotoxy(x + 1, rowi++); winPuts('  Def');

    const { fleet_in, own_planet } = playerAt2(S, S.cur_player, star);
    if (fleet_in || own_planet) {
      /* the player has a presence here: full figures */
      pl_no = S.stars[star].first_planet;
      k = 0;
      while (k < S.stars[star].nplanets) {
        const p = S.planets[pl_no];
        row2 = y + 2;
        colxx = S.syscol[k] + x;
        col_end = S.syscol[k + 1] + x;
        // (C computes an unused `colw = syscol[k+1]-syscol[k]` here)
        // (C has a no-op `if (p.event) ;` here)

        gotoxy(colxx, row2++);
        winPuts('# ' + (p.num & 0xff));      // "# %1d"
        winPad(col_end);

        gotoxy(colxx, row2++);
        winPuts(g_planet_class[p.klass]);    // "%s"
        winPad(col_end);

        gotoxy(colxx, row2++);
        if (p.owner === 0) {
          winPuts('  */  *');
        } else {
          winPuts('  ' + p.owner + '/');     // "  %1d/"
          if (p.orig_owner === p.owner) winPuts('  *');
          else winPuts(' (' + p.orig_owner + ')'); // " (%1d)"
        }
        winPad(col_end);

        gotoxy(colxx, row2++);
        winPuts(f3(p.pop_cur) + '/' + f3(p.pop_max));   // "%3d/%3d"
        winPad(col_end);

        gotoxy(colxx, row2++);
        winPuts(f3(p.industry) + '/' + f3(p.ind_max));  // "%3d/%3d"
        winPad(col_end);

        gotoxy(colxx, row2++);
        winPuts(f3(p.soc_env) + '/' + f3(p.planet_env)); // "%3d/%3d"
        winPad(col_end);

        gotoxy(colxx, row2++);
        if (S.options[10])                               // g_advanced
          winPuts(f3(p.pdbs) + '/' + f3(p.armies));      // "%3d/%3d"
        else
          winPuts(f3(p.pdbs));                           // "%3d"
        winPad(col_end);

        gotoxy(colxx, row2++);
        if (p.event > 0) {
          switch (p.event) {
            case 1: winPuts('Riots'); break;
            case 2: winPuts('Rebels'); break;
            case 3: winPuts('Quakes'); break;
            case 4: winPuts("Pollut'n"); break;
            case 5: winPuts('Plague'); break;
          }
        }
        winPad(col_end);

        pl_no++;
        k++;
      }
    } else {
      /* only scouted: rounded figures */
      pl_no = S.stars[star].first_planet;
      for (k = 0; k < S.stars[star].nplanets; pl_no++, k++) {
        const p = S.planets[pl_no];
        colxx = S.syscol[k] + x;
        col_end = S.syscol[k + 1] + x;
        rowi = y + 2;

        gotoxy(colxx, rowi++);
        winPuts('# ' + (p.num & 0xff));      // "# %1d"
        winPad(col_end);

        gotoxy(colxx, rowi++);
        winPuts(g_planet_class[p.klass]);    // "%s"
        winPad(col_end);

        gotoxy(colxx, rowi++);
        winPuts('......');                   // owner hidden
        winPad(col_end);

        gotoxy(colxx, rowi++);
        winPuts(f3(Math.trunc(p.pop_max / 5) * 5));   // "%3d" rounded
        winPad(col_end);

        gotoxy(colxx, rowi++);
        winPuts(f3(Math.trunc(p.ind_max / 5) * 5));   // "%3d" rounded
        winPad(col_end);

        gotoxy(colxx, rowi++);
        winPuts(f3(Math.trunc(p.planet_env / 5) * 5)); // "%3d" rounded
        winPad(col_end);

        gotoxy(colxx, rowi++);
        winPuts('......');                   // defence hidden
        winPad(col_end);
      }
    }
    /* clear the area right of the last planet */
    rectSet(r, S.syscol[k] + x, y + 2, right, bottom);
    rectClear(r);
  }
  if (S.phase === 5) sys_hilite(S, S.cur_planet);
}

/* 030E:0A1A -- close the report window */
export function sys_close(S) {
  if (S.syswin_open) {
    winClose(S.syswin);
    S.syswin_open = 0;
    if (S.winlist) winSelect(S.winlist);  // win_select(g_winlist): base window
  }
}

/* 030E:0A4D -- mark planet's column in a report drawn at x, y */
export function sys_mark(S, planet, x, y) {
  const r = { top: 0, left: 0, bottom: 0, right: 0 };
  for (let k = 0; k < S.stars[S.cur_star].nplanets; k++) {
    if (S.stars[S.cur_star].first_planet + k === planet) {
      r.left = S.syscol[k] + x;
      r.top = y + 2;
      r.right = S.syscol[k + 1] + x;
      r.bottom = r.top + 8;
      rectAttr(r, (S.attr_mark != null) ? S.attr_mark : 0x70);
    }
  }
}

/* 030E:0ACA -- highlight planet's column in the report window */
export function sys_hilite(S, planet) {
  const r = { top: 0, left: 0, bottom: 0, right: 0 };
  if (S.syswin_open) {
    const prev = winCurrent();
    winSelect(S.syswin);
    const emph = (S.attr_emph != null) ? S.attr_emph : 0x1e;
    for (let k = 0; k < S.stars[S.cur_star].nplanets; k++) {
      r.left = S.syscol[k];
      r.top = 2;
      r.right = S.syscol[k + 1];
      r.bottom = r.top + 8;
      rectAttr(r, S.stars[S.cur_star].first_planet + k === planet ? emph : 31);
    }
    winSelect(prev);
  }
}

/*
 * Non-executed self-test (hand-traceable):
 *
 *   sys_open column layout: syscol = [8, 16, 24, 32], total_w = 32, h = 10.
 *   Labels go in the left 0..7 block (written at x+1); planet 0 fills cols
 *   8..15, planet 1 16..23, planet 2 24..31. Max nplanets is 3 (planetsMake),
 *   so syscol[k+1] never exceeds syscol[3] = 32.
 *
 *   Presence (fleet_in || own_planet) true, planet with
 *     num=2 klass=0 owner=2 orig_owner=2 pop_cur=37 pop_max=90
 *     industry=15 ind_max=40 soc_env=52 planet_env=65 pdbs=12 armies=6:
 *   rows written at col 8 ->
 *     "# 2", "Primary", "  2/  *", " 37/ 90", " 15/ 40", " 52/ 65",
 *     advanced ? " 12/  6" : " 12", then event row (blank if event==0).
 *   Conquered (orig_owner=1, owner=2) owner row -> "  2/ (1)".
 *   Unowned (owner=0) owner row -> star+slash+star (the "  *" + "/" + "  *"
 *   literal; written verbatim, not a comment terminator).
 *
 *   No presence, same planet: rows ->
 *     "# 2", "Primary", "......", " 90" (pop_max/5*5),
 *     " 40" (ind_max/5*5), " 65" (planet_env/5*5), "......".
 *     (planet_env 63 -> trunc(63/5)*5 = 60 -> " 60".)
 *
 *   seen[cur_player]==0 -> "UNEXPLORED" centred at col (32-10)/2 = 11, row 5.
 *   nplanets==0        -> "NO USEFUL PLANETS" centred, row 5.
 *   nova==1 header "WARNING:    Unstable Star"; nova==2 "Nova Remnant";
 *   else "Spectral Class : <SPEC_NAMES[starclass]>".
 */
