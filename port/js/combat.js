// combat.js -- space combat, planet attacks, bombardment and invasion.
//
// Faithful JS port of reconstruction/src/combat.c (RFTS.EXE segment 1828).
// The combat logic (round/apply/check/more/scouts/end) is a literal translation
// of the C integer math; the window UI is driven through win.js, and the one
// place the C blocks (combat_wait's win_getkey/poll_event loop between rounds)
// is re-expressed with the async model the porting contract prescribes:
// combat_wait(S) returns a Promise that resolves when the player presses
// Continue, and combat_key(S, key) feeds keys to the open combat window.
//
// Porting contract (PORTING.md): every function takes the state `S` first.
//   g_combat      -> S.combat        (COMBAT[5]; [0] unused)
//   g_combat_open -> S.combat_open
//   g_combatwin   -> module-local `g_combatwin` (mirrors the C global WINDOW*)
//   g_phase       -> S.phase         (1 space combat, 5 planet phase, 0 none)
//   g_cur_star/g_cur_player/g_cur_planet -> S.cur_star/S.cur_player/S.cur_planet
//   g_show_fleets -> S.show_fleets
//   g_xeno        -> S.xeno          (two MARK {on,x,y})
//   g_advanced    -> S.options[10]
//   g_starfleet/g_fleets/g_stars/g_planets/g_players -> S.*
//
// Not-yet-ported modules are reached through S.hooks (see hook() below): map.c
// (map_goto/star_redraw), sfx.c (sfx_*), main.c (ai_done/ai_hit), ai.c
// (ai_combat/ai_attack), prod.c (planet_kill), sysrep.c (sys_open/sys_refresh),
// and the fleet-window UI used only by combat_withdraw/combat_planets
// (fleet_open/fleet_modal/fleets_gather/fleets_cancel/map_draw).
//
// fleet geometry/management is imported from fleet.js (never redefined).

import { fleet_new, fleet_add } from './fleet.js';
import { colonise_check } from './colony.js';
import {
  WINDOW, winSelect, itemAdd, itemSetflags, itemNext, itemHilite, winDrawItems,
  gotoxy, winPuts, winPad, rectClear, strLen, pushWindow, winShow, winClose,
  winUnlink, winDialog, markDirty, winNop,
} from './win.js';

/* ---- cross-module dispatcher for not-yet-ported code (PORTING.md) ---- */
function hook(S, name, ...args) {
  const h = S.hooks && S.hooks[name];
  return h ? h(S, ...args) : undefined;
}
// Cosmetic timing pause: the C busy-waits 16 BIOS ticks with idle_hook(); in
// the browser this is a hook-driven await, or a no-op when unwired.
function waitTicks(S, n) {
  const h = S.hooks && S.hooks['wait_ticks'];
  return h ? Promise.resolve(h(S, n)) : Promise.resolve();
}

/* ---- lazy state fields the C keeps as DGROUP globals -------------------- */
function emptyCombat() {
  return { ships: [0, 0, 0, 0, 0], lost: [0, 0, 0, 0, 0], lost_vp: 0, active: 0, fleet: 0 };
}
export function ensureCombatState(S) {
  if (!S.combat) S.combat = [emptyCombat(), emptyCombat(), emptyCombat(), emptyCombat(), emptyCombat()];
  if (!S.xeno) S.xeno = [{ on: 0, x: 0, y: 0 }, { on: 0, x: 0, y: 0 }];
  if (S.phase === undefined) S.phase = 0;
  if (S.combat_open === undefined) S.combat_open = 0;
  if (S.cur_planet === undefined) S.cur_planet = 0;
  if (S.show_fleets === undefined) S.show_fleets = 0;
  if (S.attr_alert === undefined) S.attr_alert = 0x4f; // white on red (g_attr_alert)
  return S;
}

/* ---- module-local window handle (g_combatwin, DGROUP:5B46) ------------- */
let g_combatwin = null;
// Pending between-rounds wait (replaces combat_wait's blocking poll loop).
let _wait = null;

/* ===================================================================== *
 *  Battle detection and scouts                                          *
 * ===================================================================== */

// 1828:0454 combat_check -- is there a battle at `star`: two players with
// warships, or one player with warships and another fleet present.
export function combat_check(S, star) {
  let battle, n_armed = 0, nfl = 0;
  for (let px = 1; px < 5; px++) {
    const fl = S.starfleet[star][px];
    if (fl > 0) {
      nfl++;
      const sh = S.fleets[fl].ships;
      if (sh[2] > 0 || sh[3] > 0 || sh[4] > 0 || sh[5] > 0) n_armed++;
    }
  }
  if (n_armed > 1 || (n_armed === 1 && nfl > 1)) battle = 1; else battle = 0;
  return battle;
}

// 1828:04E8 combat_scouts -- scouts at a star with enemy warships are lost; an
// Experienced/Veteran computer player may still report the star explored
// (rnd(4)==1). A fleet left with nothing is removed.
export function combat_scouts(S, star) {
  for (let p = 1; p < 5; p++) {
    const fp = S.starfleet[star][p];
    if (fp > 0 && S.fleets[fp].ships[0] > 0) {
      let others = 0;
      for (let ep = 1; ep < 5; ep++) {
        const ef = S.starfleet[star][ep];
        if (ef > 0 && ep !== p) {
          const sh = S.fleets[ef].ships;
          if (sh[2] > 0 || sh[3] > 0 || sh[4] > 0 || sh[5] > 0) others = 1;
        }
      }
      if (others) {
        S.fleets[fp].ships[0] = 0;
        if (S.players[p].level < 3 && S.players[p].level > 0 && S.rng.rnd(4) === 1)
          S.stars[star].seen[p] = 1;
        const sh = S.fleets[fp].ships;
        if (!sh[1] && !sh[2] && !sh[3] && !sh[4] && !sh[5]) {
          S.fleets[fp].owner = 0;
          S.starfleet[star][p] = 0;
        }
      }
    }
  }
}

// 1828:1FA7 combat_more -- does the battle go on (two sides that can fight, or
// one that can fight while another is still present)?
export function combat_more(S) {
  let any = 0, n_armed = 0;
  for (let p = 1; p < 5; p++) {
    const c = S.combat[p];
    if (c.active > 0) {
      any++;
      const fl = c.fleet;
      if (c.active === 1) {
        const sh = S.fleets[fl].ships;
        if (sh[2] > 0 || sh[3] > 0 || sh[4] > 0 || sh[5] > 0) n_armed++;
      } else if (c.active === 2) {
        if (S.planets[fl].pdbs > 0) n_armed++;
      } else if (c.active === 3) n_armed++;
      else if (c.active === 4) n_armed++;
    }
  }
  if (n_armed > 1) return 1;
  if (n_armed === 1 && any > 1) return 1;
  return 0;
}

/* ===================================================================== *
 *  A combat round (1828:0855)                                           *
 * ===================================================================== */

// Work `shots` through one combat slot of side `c`. slotIdx: 0 transports (T),
// 1..4 Mark 1..4. Transports die on acc < rnd(100); warships on rnd(100) > thr.
// The pool shrinks by 10 (>100), 5 (>50) or 1, exactly as the C loops do.
const _KILL_THR = [0, 90, 92, 94, 96];          // slot -> d100 threshold
const _LOSS_VP = [10, 5, 8, 12, 20];            // slot -> battle VP per unit
function fireSlot(S, c, slotIdx, shots, acc) {
  const thr = _KILL_THR[slotIdx], vp = _LOSS_VP[slotIdx];
  while (shots > 0 && c.ships[slotIdx] > 0) {
    const hit = slotIdx === 0 ? (acc < S.rng.rnd(100)) : (S.rng.rnd(100) > thr);
    if (hit) { c.ships[slotIdx]--; c.lost[slotIdx]++; c.lost_vp += vp; }
    if (shots > 100) shots -= 10; else if (shots > 50) shots -= 5; else shots--;
  }
  return shots;
}

// 1828:0855 combat_round -- one simultaneous round. Each side's firepower is
// divided among its enemies; hits then cascade T->1->2->3->4->3->2->1->T, each
// unit surviving a hit by chance.
export function combat_round(S) {
  const accuracy = [0, 0, 0, 0, 0], power = [0, 0, 0, 0, 0], damage = [0, 0, 0, 0, 0];
  let n_sides = 0, at_xeno = 0, star = -1;
  for (let p = 1; p < 5; p++) if (S.combat[p].active === 1) star = S.fleets[S.combat[p].fleet].star;
  if (star > -1)
    for (let i = 0; i < 2; i++)
      if (S.xeno[i].on && S.stars[star].x === S.xeno[i].y && S.stars[star].y === S.xeno[i].x) at_xeno = 1;
  for (let p = 1; p < 5; p++) {
    const c = S.combat[p];
    if (c.active > 0) {
      n_sides++;
      power[p] = 0; damage[p] = 0; accuracy[p] = 60;
      c.lost[0] = 0; c.lost[1] = 0; c.lost[2] = 0; c.lost[3] = 0; c.lost[4] = 0;
      if (c.ships[1] > 0) { power[p] += c.ships[1] * 4; accuracy[p] = 90; }
      if (c.ships[2] > 0) { power[p] += c.ships[2] * 6; accuracy[p] = 92; }
      if (c.ships[3] > 0) { power[p] += c.ships[3] * 10; accuracy[p] = 94; }
      if (c.ships[4] > 0) { power[p] += c.ships[4] * 20; accuracy[p] = 96; }
      // Xenophobe "battle frenzy": float *1.5 then truncated to int (preserve exactly).
      if (at_xeno) power[p] = Math.trunc(power[p] * 1.5);
    }
  }
  for (let p = 1; p < 5; p++)
    if (S.combat[p].active > 0)
      for (let qx = 1; qx < 5; qx++)
        if (S.combat[qx].active > 0 && qx !== p)
          damage[qx] += Math.trunc(power[p] / (n_sides - 1));
  for (let p = 1; p < 5; p++) {
    const c = S.combat[p];
    if (c.active > 0) {
      let shots = Math.trunc(damage[p] / 5);
      if (shots < 1 && damage[p] > 0) shots = damage[p];
      const acc = accuracy[p];
      shots = fireSlot(S, c, 0, shots, acc);
      shots += Math.trunc(damage[p] / 5); shots = fireSlot(S, c, 1, shots, acc);
      shots += Math.trunc(damage[p] / 5); shots = fireSlot(S, c, 2, shots, acc);
      shots += Math.trunc(damage[p] / 5); shots = fireSlot(S, c, 3, shots, acc);
      shots += Math.trunc(damage[p] / 5); shots = fireSlot(S, c, 4, shots, acc);
      shots = fireSlot(S, c, 3, shots, acc);
      shots = fireSlot(S, c, 2, shots, acc);
      shots = fireSlot(S, c, 1, shots, acc);
      shots = fireSlot(S, c, 0, shots, acc);
    }
  }
}

// 1828:1107 combat_apply -- copy survivors back; a side with nothing left drops
// out (an undefended captured planet falls back to its original owner only in
// the standard rules).
export function combat_apply(S) {
  for (let p = 1; p < 5; p++) {
    const c = S.combat[p];
    const unit = c.fleet;
    if (c.active === 1) {
      const f = S.fleets[unit];
      f.ships[1] = c.ships[0]; f.ships[2] = c.ships[1]; f.ships[3] = c.ships[2];
      f.ships[4] = c.ships[3]; f.ships[5] = c.ships[4];
      if (f.ships[1] < 1 && f.ships[2] < 1 && f.ships[3] < 1 && f.ships[4] < 1 && f.ships[5] < 1) {
        if (S.phase === 1) S.starfleet[f.star][p] = 0;   // (C: label `cse:` under phase==1)
        f.owner = 0;
        c.active = 0;
      }
    } else if (c.active === 2) {
      const pl = S.planets[unit];
      pl.pdbs = c.ships[1] + c.ships[2] + c.ships[3];
      if (pl.pdbs < 1) {
        pl.pdbs = 0;
        if (!S.options[10]) pl.owner = pl.orig_owner;
        c.active = 0;
      }
    } else if (c.active === 4) {
      const pl = S.planets[unit];
      if (c.ships[2] < 1) { c.ships[2] = 0; c.active = 0; pl.owner = pl.orig_owner; }
      pl.armies = c.ships[2];
    } else if (c.active === 3) {
      if (c.ships[2] < 1) { c.ships[2] = 0; c.active = 0; }
      S.fleets[unit].ships[1] = c.ships[2];
    }
  }
}

// 1828:0E03 combat_end -- the last side standing scores every eliminated side's
// accumulated loss value as Battle victory points.
export function combat_end(S) {
  let winner = 0, total = 0;
  for (let pv = 1; pv < 5; pv++)
    if (!S.combat[pv].active) total += S.combat[pv].lost_vp;
    else winner = pv;
  if (winner > 0) S.players[winner].battles += total;
}

/* ===================================================================== *
 *  The combat window (open/close/draw/sides/buttons)                    *
 * ===================================================================== */

// 1828:064A combat_open -- open the battle window; kind 1 space combat,
// 2 planet attack, 3 invasion.
export function combat_open(S, kind) {
  ensureCombatState(S);
  hook(S, 'ai_done');
  const frame_rows = 19;
  hook(S, 'hook_bold', 1);
  const w10 = strLen('W ');
  const btn_len = strLen('  Withdraw 4  ');
  hook(S, 'hook_bold', 0);
  const field = strLen(' 999 999 ');
  let frame_width = (w10 + field) * 2;
  if (frame_width < btn_len * 2 + 2) frame_width = btn_len * 2 + 2;
  const scr_rows = S.scr_rows || 25, scr_cols = S.scr_cols || 80;
  const top = ((scr_rows - frame_rows) / 2 | 0) - 1;
  const left = (scr_cols - frame_width) / 2 | 0;
  let title = 'Space Combat';
  if (kind === 2) title = 'Planet Attack'; else if (kind === 3) title = 'Invasion';
  g_combatwin = new WINDOW(top, left, frame_rows, frame_width, title, 0x1f, 1);
  winSelect(g_combatwin);
  hook(S, 'hook_style', 9);
  hook(S, 'hook_bold', 1);
  // items: 0 Continue, 1..4 Withdraw 1..4 (0x2100 enabled button, 0x2000 off)
  itemAdd(g_combatwin, (frame_width / 2 | 0) - 6, 0x12, '  Continue  ', 0x2100);
  itemAdd(g_combatwin, 1, 8, 'Withdraw 1', 0x2000);
  itemAdd(g_combatwin, frame_width - 11, 8, 'Withdraw 2', 0x2000);
  itemAdd(g_combatwin, frame_width - 11, 16, 'Withdraw 3', 0x2000);
  itemAdd(g_combatwin, 1, 16, 'Withdraw 4', 0x2000);
  pushWindow(g_combatwin);                 // win_raise
  S.combat_open = 1;
}

// 1828:081C combat_close.
export function combat_close(S) {
  if (S.combat_open) {
    winClose(g_combatwin);
    S.combat_open = 0;
    g_combatwin = null;
  }
}

// 1828:1518 combat_num -- a right-justified count, or " ..." for zero.
function combat_num(S, x, y, n) {
  gotoxy(x, y);
  if (n) { let s = String(n); while (s.length < 3) s = ' ' + s; winPuts(' ' + s); }
  else winPuts(' ...');
}

// 1828:12D5 combat_side -- one side's ships/losses in rect r; the T,1,2,3,4
// legend at pt.
function combat_side(S, p, r, pt) {
  const c = S.combat[p];
  if (!c.active) {
    r.right = r.left + 12; r.bottom = r.top + 7;
    rectClear(r);
  } else {
    const x = r.left, lost_x = x + 6;
    let y = r.top + 1;
    gotoxy(x, y); winPuts('  OP');
    gotoxy(lost_x, y); winPuts(' KIA');
    y++; combat_num(S, x, y, c.ships[0]); combat_num(S, lost_x, y, c.lost[0]);
    y++; combat_num(S, x, y, c.ships[1]); combat_num(S, lost_x, y, c.lost[1]);
    y++; combat_num(S, x, y, c.ships[2]); combat_num(S, lost_x, y, c.lost[2]);
    y++; combat_num(S, x, y, c.ships[3]); combat_num(S, lost_x, y, c.lost[3]);
    y++; combat_num(S, x, y, c.ships[4]); combat_num(S, lost_x, y, c.lost[4]);
  }
  let y = pt.y + 1;
  gotoxy(pt.x, y); winPuts('T');
  y++; gotoxy(pt.x, y); winPuts('1');
  y++; gotoxy(pt.x, y); winPuts('2');
  y++; gotoxy(pt.x, y); winPuts('3');
  y++; gotoxy(pt.x, y); winPuts('4');
}

// 1828:0FA3 combat_draw -- the battle window: star name, the four sides in the
// corners with the ship-type legend between them.
export function combat_draw(S, star) {
  if (!g_combatwin) return;
  winSelect(g_combatwin);
  const width = g_combatwin.view.right - g_combatwin.view.left;
  const name = S.starnames[star] || '';
  const name_x = (width - strLen(name)) / 2 | 0;
  gotoxy(name_x, 0); winPuts(name);
  const r = {}, pt = {};
  pt.x = 1; pt.y = 2; r.left = strLen('W '); r.top = 1; combat_side(S, 1, r, pt);
  pt.x = g_combatwin.view.right - strLen('W '); pt.y = 2; r.left = (width / 2 | 0) + 2; r.top = 1; combat_side(S, 2, r, pt);
  pt.x = g_combatwin.view.right - strLen('W '); pt.y = 10; r.left = (width / 2 | 0) + 2; r.top = 9; combat_side(S, 3, r, pt);
  pt.x = 1; pt.y = 10; r.left = strLen('W '); r.top = 9; combat_side(S, 4, r, pt);
  winDrawItems(g_combatwin);
  markDirty();
}

// 1828:0E5F combat_buttons -- enable the Withdraw buttons of human sides still
// in the fight, while at least two sides remain.
export function combat_buttons(S) {
  const off = [0, 0, 0, 0, 0];
  let n = 0;
  for (let p = 1; p < 5; p++) {
    const c = S.combat[p];
    if (c.active > 0) {
      off[p] = 0; n++;
      if (!c.ships[0] && !c.ships[1] && !c.ships[2] && !c.ships[3] && !c.ships[4]) { off[p] = 1; n--; }
      else if (c.active === 2) off[p] = 1;
      else if (c.active === 4) off[p] = 1;
      else if (S.players[p].level < 3) off[p] = 1;
    } else off[p] = 1;
  }
  itemSetflags(g_combatwin, 1, off[1] || n < 2 ? 0x2000 : 0x2100);
  itemSetflags(g_combatwin, 2, off[2] || n < 2 ? 0x2000 : 0x2100);
  itemSetflags(g_combatwin, 3, off[3] || n < 2 ? 0x2000 : 0x2100);
  itemSetflags(g_combatwin, 4, off[4] || n < 2 ? 0x2000 : 0x2100);
}

/* ===================================================================== *
 *  Between-rounds wait (1828:155B) -- async replacement for the C's     *
 *  blocking win_getkey/poll_event loop.                                 *
 * ===================================================================== */

function selectBtn(w, it) {
  if (!w) return;
  winSelect(w);
  if (w.cur) itemHilite(w.cur, 0);
  if (it) itemHilite(it, 1);
  w.cur = it;
  markDirty();
}

// 1828:155B combat_wait -- resolves when the player presses Continue. Withdraw
// buttons act and re-arm the wait (handled in combat_key).
export function combat_wait(S) {
  return new Promise((resolve) => {
    const w = g_combatwin;
    w.btnmode = 1;
    selectBtn(w, itemNext(w, 1, null));
    _wait = { S, resolve };
  });
}

export function combat_waiting() { return !!_wait; }

// Drive the open combat window between rounds. Returns true if the key was
// consumed. The shell routes keys here while combat_waiting() is true.
export async function combat_key(S, key) {
  if (!_wait) return false;
  let w = g_combatwin;
  if (key === 'ArrowLeft' || key === 'ArrowUp') { selectBtn(w, itemNext(w, 0)); return true; }
  if (key === 'ArrowRight' || key === 'ArrowDown' || key === 'Tab') { selectBtn(w, itemNext(w, 1)); return true; }
  if (key === 'Enter' || key === ' ') {
    const idx = w.items.indexOf(w.cur);
    if (idx <= 0) {                               // Continue (btn 0) -> quit
      const r = _wait.resolve; _wait = null;
      if (w.cur) { winSelect(w); itemHilite(w.cur, 0); markDirty(); }
      r(0);
      return true;
    }
    const p = idx;                                // Withdraw p (1..4)
    if (S.phase === 1) {
      combat_close(S);
      hook(S, 'hook_back');
      await combat_withdraw(S, p);
      combat_open(S, 1);
    } else {
      combat_retreat(S, p);
    }
    w = g_combatwin;
    combat_draw(S, S.fleets[S.combat[p].fleet].star);
    combat_buttons(S);
    selectBtn(w, itemNext(w, 1, null));           // re-arm (win_getkey -1)
    return true;
  }
  return false;
}

// 1828:161E combat_withdraw -- a human withdraws ships in a space battle: run
// the fleet window on the battle star, then take the fleet left there back into
// the fight. The fleet-window UI (fleet_open/fleet_modal/fleets_gather/map_draw)
// is not yet ported -- routed through S.hooks; with no hooks wired this becomes
// a no-op that simply re-reads the (unchanged) fleet.
export async function combat_withdraw(S, p) {
  S.cur_player = p;
  S.cur_star = S.fleets[S.combat[p].fleet].star;
  hook(S, 'fleet_open');
  S.show_fleets = 1;
  hook(S, 'map_draw', S.cur_player, 1);
  await Promise.resolve(hook(S, 'fleet_modal'));
  S.cur_star = S.fleets[S.combat[p].fleet].star;
  hook(S, 'fleets_gather');
  S.combat[p].fleet = S.starfleet[S.cur_star][S.cur_player];
  const f = S.fleets[S.combat[p].fleet];
  S.combat[p].ships[0] = f.ships[1];
  S.combat[p].ships[1] = f.ships[2];
  S.combat[p].ships[2] = f.ships[3];
  S.combat[p].ships[3] = f.ships[4];
  S.combat[p].ships[4] = f.ships[5];
  combat_apply(S);
  S.show_fleets = 0;
  hook(S, 'map_draw', 0, 0);
}

// 1828:2071 combat_retreat -- Withdraw in a planet attack or invasion: side p's
// whole fleet leaves the battle as a new idle task force at the star.
export function combat_retreat(S, p) {
  const old_fl = S.combat[p].fleet;
  const of = S.fleets[old_fl];
  fleet_new(S, of.star, of.owner, 0, of.ships[1], of.ships[2], of.ships[3], of.ships[4], of.ships[5]);
  of.ships[1] = 0; of.ships[2] = 0; of.ships[3] = 0; of.ships[4] = 0; of.ships[5] = 0;
  of.owner = 0;
  const c = S.combat[p];
  c.ships[0] = 0; c.ships[1] = 0; c.ships[2] = 0; c.ships[3] = 0; c.ships[4] = 0;
  c.active = 0;
}

/* ===================================================================== *
 *  Space combat over the whole galaxy (1828:0007)                       *
 * ===================================================================== */

// 1828:0007 combat_space -- fight every space battle, star by star. The entry
// the shell calls to resolve space combat for the turn.
export async function combat_space(S) {
  ensureCombatState(S);
  for (let star = 0; star < 54; star++) {
    let drawn = 0;
    if (combat_check(S, star)) {
      hook(S, 'map_goto', star, 0);
      drawn = 1;
      hook(S, 'star_redraw', star, 0);
      hook(S, 'sfx_high_ping');
      combat_scouts(S, star);
      await waitTicks(S, 16);
      if (combat_check(S, star)) {
        S.phase = 1;
        let human_in = 0;
        for (let p = 1; p < 5; p++) {
          const tf = S.starfleet[star][p];
          const c = S.combat[p];
          if (tf > 0) {
            c.ships[0] = S.fleets[tf].ships[1];
            c.ships[1] = S.fleets[tf].ships[2];
            c.ships[2] = S.fleets[tf].ships[3];
            c.ships[3] = S.fleets[tf].ships[4];
            c.ships[4] = S.fleets[tf].ships[5];
            c.lost[0] = 0; c.lost[1] = 0; c.lost[2] = 0; c.lost[3] = 0; c.lost[4] = 0;
            c.lost_vp = 0; c.active = 1; c.fleet = tf;
            if (S.players[p].level === 3) human_in = 1;
          } else {
            c.active = 0; c.lost_vp = 0;
          }
        }
        if (human_in) {
          combat_open(S, 1);
          combat_draw(S, star);
          hook(S, 'hook_ready');
        }
        while (combat_check(S, star)) {
          combat_round(S);
          hook(S, 'sfx_zap');
          hook(S, 'ai_combat');
          if (S.combat_open) { combat_draw(S, star); combat_buttons(S); }
          combat_apply(S);
          if (S.combat_open) await combat_wait(S);
          if (human_in) {
            human_in = 0;
            for (let p = 1; p < 5; p++)
              if (S.players[p].level === 3 && S.combat[p].active > 0) human_in = 1;
            if (!human_in) { combat_close(S); hook(S, 'hook_back'); }
          }
        }
        combat_end(S);
        combat_close(S);
        hook(S, 'hook_back');
      }
    }
    if (drawn) hook(S, 'star_redraw', star, 1);
  }
  S.phase = 0;
}

/* ===================================================================== *
 *  Planet attacks / bombardment / invasion                              *
 * ===================================================================== */

// 1828:19D3 planet_attackable -- can a fleet at `star` attack an enemy planet:
// warships against any enemy planet, transports against an undefended one.
export function planet_attackable(S, star) {
  let found = 0;
  for (let p = 1; p < 5; p++) {
    const fp = S.starfleet[star][p];
    if (fp > 0) {
      const sh = S.fleets[fp].ships;
      const fp0 = S.stars[star].first_planet;
      if (sh[2] > 0 || sh[3] > 0 || sh[4] > 0 || sh[5] > 0) {
        for (let planet = fp0; planet < fp0 + S.stars[star].nplanets; planet++)
          if (S.planets[planet].owner > 0 && p !== S.planets[planet].owner) found = 1;
      } else if (sh[1] > 0) {
        for (let planet = fp0; planet < fp0 + S.stars[star].nplanets; planet++)
          if (S.planets[planet].owner > 0 && S.planets[planet].owner !== p && S.planets[planet].pdbs < 1) found = 1;
      }
    }
  }
  return found;
}

function clearCombatSlots(S) {
  for (let p = 1; p < 5; p++) {
    const c = S.combat[p];
    c.ships[0] = 0; c.ships[1] = 0; c.ships[2] = 0; c.ships[3] = 0; c.ships[4] = 0;
    c.lost[0] = 0; c.lost[1] = 0; c.lost[2] = 0; c.lost[3] = 0; c.lost[4] = 0;
    c.lost_vp = 0; c.active = 0; c.fleet = 0;
  }
}

// 1828:1AF5 planet_attack -- fleet `fl` attacks planet `pl`. An undefended
// planet is bombarded; a defended one fights a Planet Attack battle first.
// Returns 1 when a computer attacker may go on to bombard, 0 when it may not,
// else undefined (as the C: it returns nothing on the bombardment path and on
// the human path). Async: it may open the window and await the wait step.
export async function planet_attack(S, fl, pl) {
  ensureCombatState(S);
  const planet = S.planets[pl];
  if (planet.pdbs < 1) {
    // ---- Bombardment (no battle) ----
    const sh = S.fleets[fl].ships;
    let damage = sh[2] * 4 + sh[3] * 6 + sh[4] * 10 + sh[5] * 20;
    hook(S, 'sfx_zap');
    while (damage > 0) {
      if (damage > 100) damage -= 10; else if (damage > 50) damage -= 5; else damage--;
      if (S.rng.rnd(100) > 90) {
        // Bug (preserved): 4 destruction VP are scored per hit *before* the
        // target is chosen, and the loop has no exit once the colony is dead,
        // so bombarding an already-empty planet keeps scoring (rules.md).
        S.players[S.fleets[fl].owner].destruct += 4;
        let target;
        if (S.options[10]) { target = S.rng.rnd(10); target = ((target - 1) / 3 | 0) + 1; }
        else target = S.rng.rnd(3);
        switch (target) {
          case 1:
            planet.industry--;
            if (planet.industry >= 0) break;
            planet.industry = 0;
            // fallthrough to population (as the C switch falls through)
          case 2:
            planet.pop_cur--;
            if (planet.pop_cur < 1) {
              S.players[S.fleets[fl].owner].destruct += planet.industry * 4;
              hook(S, 'planet_kill', pl);
            }
            break;
          case 3:
            planet.planet_env--;
            if (planet.planet_env < 1) {
              planet.planet_env = 0;
              S.players[S.fleets[fl].owner].destruct += planet.pop_cur * 4 + planet.industry * 4;
              hook(S, 'planet_kill', pl);
            }
            break;
          case 4:
            planet.armies--;
            if (planet.armies < 0) { planet.armies = 0; planet.owner = planet.orig_owner; }
            break;
        }
      }
    }
    hook(S, 'sys_refresh', S.fleets[fl].star);
    return;                               // C returns nothing here
  }
  // ---- Defended planet: a Planet Attack battle ----
  clearCombatSlots(S);
  let p = S.fleets[fl].owner;
  const fsh = S.fleets[fl].ships;
  S.combat[p].ships[0] = fsh[1]; S.combat[p].ships[1] = fsh[2]; S.combat[p].ships[2] = fsh[3];
  S.combat[p].ships[3] = fsh[4]; S.combat[p].ships[4] = fsh[5];
  S.combat[p].active = 1; S.combat[p].fleet = fl;
  const attacker = p;
  p = planet.owner;
  if (!S.players[p].tech_ship) S.combat[p].ships[1] = planet.pdbs;
  else if (S.players[p].tech_ship === 1) S.combat[p].ships[2] = planet.pdbs;
  else S.combat[p].ships[3] = planet.pdbs;
  S.combat[p].active = 2; S.combat[p].fleet = pl;
  const human = S.players[attacker].level === 3 || S.players[p].level === 3;
  if (human) { combat_open(S, 2); combat_draw(S, planet.star); }
  while (combat_more(S)) {
    combat_round(S);
    hook(S, 'sfx_zap');
    if (S.combat_open) {
      combat_draw(S, planet.star);
      combat_buttons(S);
      combat_apply(S);
      if (human) await combat_wait(S);
    } else combat_apply(S);
  }
  if (S.combat_open) combat_close(S);
  if (planet.pdbs < 1 && S.fleets[fl].owner !== planet.owner
      && (S.fleets[fl].ships[2] > 0 || S.fleets[fl].ships[3] > 0
          || S.fleets[fl].ships[4] > 0 || S.fleets[fl].ships[5] > 0)) {
    if (S.players[S.fleets[fl].owner].level < 3) return 1;
    await bombard_ask(S, fl, pl);
  } else if (S.players[S.fleets[fl].owner].level < 3) return 0;
}

// 1828:23CD bombard_ask -- "Bombard Planet n": ask a human, then bombard.
export async function bombard_ask(S, fl, pl) {
  ensureCombatState(S);
  hook(S, 'sys_open', S.cur_star);
  const msg = 'Bombard Planet ' + (S.planets[pl].num);
  const w = new WINDOW(10, 10, 2, 19, msg, 0x1f, 1);
  itemAdd(w, 0, 0, 'Bombard', 0x2100);
  itemAdd(w, 0, 1, 'Cancel', 0x2100);
  const res = await winDialog(w, winNop, 0);   // 0 = Bombard, 1 = Cancel
  if (!res) {
    winUnlink(w);
    const a = new WINDOW(10, 10, 1, 19, '', S.attr_alert, 1);
    winSelect(a);
    gotoxy(1, 0); winPuts(msg);
    winShow(a);
    await planet_attack(S, fl, pl);
    await waitTicks(S, 16);
    winClose(a);
  } else {
    winUnlink(w);
  }
}

// 1828:211F invade -- transports land troops on planet `pl`: an Invasion battle
// against its armies, and the planet changes hands if any survive.
export async function invade(S, fl, pl) {
  ensureCombatState(S);
  const planet = S.planets[pl];
  if (planet.armies < 1) {
    hook(S, 'ai_hit', S.fleets[fl].owner, planet.owner, pl);
    planet.armies = S.fleets[fl].ships[1];
    planet.owner = S.fleets[fl].owner;
    hook(S, 'sys_refresh', planet.star);
    S.players[S.fleets[fl].owner].home = planet.star;
    S.fleets[fl].owner = 0;
    return;
  }
  clearCombatSlots(S);
  let p = S.fleets[fl].owner;
  S.combat[p].ships[2] = S.fleets[fl].ships[1];  // invading transports fight in the Mk2 slot
  S.combat[p].active = 3; S.combat[p].fleet = fl;
  const attacker = p;
  p = planet.owner;
  S.combat[p].ships[2] = planet.armies;          // defending armies also in the Mk2 slot
  S.combat[p].active = 4; S.combat[p].fleet = pl;
  hook(S, 'sfx_steps2');
  const human = S.players[attacker].level === 3 || S.players[p].level === 3;
  if (human) { combat_open(S, 3); combat_draw(S, planet.star); }
  while (combat_more(S)) {
    combat_round(S);
    hook(S, 'sfx_zap');
    if (S.combat_open) {
      combat_draw(S, planet.star);
      combat_buttons(S);
      combat_apply(S);
      if (human) await combat_wait(S);
    } else combat_apply(S);
  }
  if (S.combat_open) { await combat_wait(S); combat_close(S); hook(S, 'hook_back'); }
  if (S.fleets[fl].ships[1] > 0) {
    hook(S, 'ai_hit', S.fleets[fl].owner, planet.owner, pl);
    planet.armies = S.fleets[fl].ships[1];
    planet.owner = S.fleets[fl].owner;
    S.players[S.fleets[fl].owner].home = planet.star;
    S.fleets[fl].owner = 0;
  }
}

/* ===================================================================== *
 *  Planet-attack pass over the galaxy (1828:0277)                       *
 * ===================================================================== */

// 1828:0277 combat_planets -- at every star where a player's fleet faces an
// attackable enemy planet, a human picks planets to attack (fleet window),
// the computer attacks at once (ai_attack). The fleet-window flow is routed
// through S.hooks (not yet ported); colonise_check is imported from colony.js.
export async function combat_planets(S) {
  ensureCombatState(S);
  S.phase = 5;
  for (let star = 0; star < 54; star++) {
    if (planet_attackable(S, star)) {
      S.cur_star = star;
      hook(S, 'hook_ready');
      for (let p = 1; p < 5; p++) {
        const tf = S.starfleet[S.cur_star][p];
        if (tf > 0) {
          const sh = S.fleets[tf].ships;
          if (sh[1] + sh[2] + sh[3] + sh[4] + sh[5] > 0) S.cur_player = p;
        }
      }
      hook(S, 'map_goto', S.cur_star, 1);
      hook(S, 'star_redraw', S.cur_star, 0);
      hook(S, 'sfx_ping');
      if (S.players[S.cur_player].level === 3) {
        let chosen = 0;
        const st = S.stars[S.cur_star];
        const tf = S.starfleet[S.cur_star][S.cur_player];
        for (let plp = st.first_planet; !chosen && plp < st.first_planet + st.nplanets; plp++)
          if (S.planets[plp].owner && S.planets[plp].owner !== S.cur_player) {
            chosen = 1;
            S.fleets[tf].state = 1;
            S.fleets[tf].dest = st.first_planet - plp - 1;
            S.cur_planet = plp;
          }
        S.starfleet[S.cur_star][S.cur_player] = 0;
        hook(S, 'sys_open', S.cur_star);
        hook(S, 'fleet_open');
        await Promise.resolve(hook(S, 'fleet_modal'));
        hook(S, 'fleets_cancel');
        await colonise_check(S);
      } else {
        await Promise.resolve(hook(S, 'ai_attack', S.cur_star, S.cur_player));
      }
      hook(S, 'ai_done');
      hook(S, 'star_redraw', S.cur_star, 1);
    }
  }
  S.phase = 0;
}

/*
 * Hand-traced self-tests (NOT executed) -------------------------------------
 *
 * firepower / damage (combat_round), two sides, no xeno:
 *   Side A: combat[A].ships = [0 (T), 3 (Mk1), 0, 1 (Mk3), 0]
 *     power = 3*4 + 1*10 = 22; accuracy = 94 (highest warship present = Mk3).
 *   With a xeno marker on the hex: power = trunc(22 * 1.5) = trunc(33.0) = 33.
 *   n_sides = 2, so B receives damage += trunc(22/(2-1)) = 22.
 *   B's shot pool: shots = trunc(22/5) = 4 (initial, slot T). Then +4 before
 *   slot 1, +4 before 2, +4 before 3, +4 before 4 => at most 20 "shots" dealt
 *   (5*floor(22/5) = 20; the remainder 22 mod 5 = 2 is lost). Each shot shrinks
 *   the pool by 1 here (pool <= 50 throughout).
 *
 * loss VP: a destroyed Mk1 adds 5 to lost_vp (slot 1); a destroyed transport
 *   (slot 0/T) adds 10; Mk2/3/4 add 8/12/20. combat_end hands the sum of every
 *   eliminated side's lost_vp to the lone survivor as Battle VP.
 *
 * bombardment (planet_attack, undefended, standard rules): 2 Mk1 + 1 Mk2 =>
 *   damage = 2*4 + 1*6 = 14. Loop: 14>50? no, >100? no => damage-- each step,
 *   14 steps, each a d100>90 (10%) hit; a hit scores 4 destruct VP then rnd(3)
 *   picks industry/pop/env. Preserved bug: VP scored before target chosen, and
 *   the loop keeps rolling (still scoring 4/hit) after planet_kill.
 */
