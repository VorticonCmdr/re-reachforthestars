// prod.js -- planet production and the Production Orders window.
//
// Faithful JS port of reconstruction/src/prod.c (RFTS.EXE code segment 1420):
// the economic engine (turn processing, growth, events, the RP budget and the
// 17 production-order limits) plus the "Prod Orders" window UI.
//
// Porting contract (see PORTING.md / core.js):
//   * Every function takes the state `S` first.
//   * C globals -> fields of S:
//       g_plans      -> S.plans      (array[108] of PLAN, lazily created here)
//       g_costs      -> S.costs      g_players  -> S.players
//       g_planets    -> S.planets    g_stars    -> S.stars
//       g_fleets     -> S.fleets     g_starfleet-> S.starfleet
//       g_xeno       -> S.xeno       (two MARK {y,x,on}; absent => no xeno)
//       g_advanced   -> S.options[10]  g_disasters -> S.options[2]
//       g_cur_player -> S.cur_player   g_cur_planet-> S.cur_planet
//       g_cur_star   -> S.cur_star     g_turn      -> S.turn
//       g_nav_up     -> S.nav_up       g_starnames -> S.starnames
//     The 17 Max limits (g_m*) and physical caps (g_c*) live on S.plim with the
//     C suffixes as keys: S.plim.mind, S.plim.cind, S.plim.msoc, ...  (so the
//     Max column reads S.plim.m<row> and the "draw this row?" test reads
//     S.plim.c<row>, exactly as prod.c reads g_m<row>/g_c<row>).
//     Window UI globals -> S fields: g_planwin/g_prodwin -> S.planwin/S.prodwin,
//       g_plan_shown/g_plan_active/g_plan_edit/g_plan_item/g_plan_old/
//       g_plan_val/g_plan_max/g_plan_rect/g_plan_xmax/g_plan_xunits/
//       g_plan_xrps/g_plan_xtech -> S.plan_* .  g_plan_col/g_blanks are module
//       constants below.
//   * Integer math is truncated toward zero with Math.trunc (helper `div`),
//     matching MSC's int division. Documented bugs are preserved; see notes.
//
// Cross-module calls (not-yet-ported map.c/sfx.c/ai.c/main.c/sysrep.c) go
// through S.hooks[name] (see hook() below and the final report for the list).

import {
  WINDOW, winSelect, winCurrent, gotoxy, winPuts, winPutc, winPutca, winPad,
  strLen, strLen2, rectSet, rectClear, rectInvert, itemAdd, itemSetflags,
  winDrawItems, pushWindow, winUnlink, markDirty, buzz,
} from './win.js';
import { fleet_add } from './fleet.js';

/* ---- helpers --------------------------------------------------------- */

// Optional dispatcher for calls into modules not ported yet.
function hook(S, name, ...args) {
  const h = S.hooks && S.hooks[name];
  return typeof h === 'function' ? h(S, ...args) : undefined;
}

// C int division (truncate toward zero).
const div = (a, b) => Math.trunc(a / b);

// sprintf("%<w>d", n): right-justified, space-padded to width w (never truncates).
function fmt(n, w) {
  let s = String(Math.trunc(n));
  while (s.length < w) s = ' ' + s;
  return s;
}

/* ---- static tables (prod.c top of file) ------------------------------ */

// g_blanks[] (1420 data): "   " (3 spaces) and "    " (4 spaces).
const g_blanks = ['   ', '    '];
// g_plan_col[2][17]: the window row (y) of each order field, by g_advanced.
// 0 marks a field that does not apply in that mode.
const g_plan_col = [
  [1, 2, 3, 4, 5, 6, 0, 0, 7, 8, 9, 10, 11, 12, 13, 0, 0],
  [1, 2, 3, 4, 0, 5, 6, 7, 8, 0, 9, 10, 11, 12, 13, 14, 15],
];

/* ---- lazy state ------------------------------------------------------ */

function newPlan() {
  return {
    rp_avail: 0, borrowed: 0, industry: 0, social: 0, envir: 0, service: 0,
    pdb_maint: 0, pdb_new: 0, army_maint: 0, army_new: 0,
    ships: [0, 0, 0, 0, 0, 0], ship_tech: 0, nav_tech: 0, ind_tech: 0,
    interdicted: 0, mult: 1,
  };
}

function newPlim() {
  return {
    mind: 0, msoc: 0, menv: 0, msvc: 0, mpdm: 0, mpdn: 0, marm: 0, marn: 0,
    mcol: 0, msct: 0, mmk1: 0, mmk2: 0, mmk3: 0, mmk4: 0, mstc: 0, mntc: 0, mitc: 0,
    cind: 0, csoc: 0, cenv: 0, cpdm: 0, cpdn: 0, carm: 0, carn: 0,
    ccol: 0, csct: 0, cmk1: 0, cmk2: 0, cmk3: 0, cmk4: 0, cstc: 0, cntc: 0, citc: 0,
  };
}

// Ensure the production-related fields exist on S (core.createState does not
// create them, and this module must not modify core.js). Idempotent.
function ensureState(S) {
  if (!S.plans) S.plans = Array.from({ length: 108 }, newPlan);
  if (!S.plim) S.plim = newPlim();
  if (!S.xeno) S.xeno = [{ y: 0, x: 0, on: 0 }, { y: 0, x: 0, on: 0 }];
  if (S.plan_shown === undefined) S.plan_shown = 0;
  if (S.plan_active === undefined) S.plan_active = 0;
  if (S.plan_edit === undefined) S.plan_edit = 0;
  if (S.plan_item === undefined) S.plan_item = 0;
  if (S.plan_old === undefined) S.plan_old = 0;
  if (S.plan_val === undefined) S.plan_val = 0;
  if (S.plan_max === undefined) S.plan_max = 0;
  if (!S.plan_rect) S.plan_rect = { top: 0, left: 0, bottom: 0, right: 0 };
  if (S.cur_planet === undefined) S.cur_planet = 1;
  if (S.nav_up === undefined) S.nav_up = 0;
  if (S.page === undefined) S.page = 0;
  if (S.scr_rows === undefined) S.scr_rows = 25;
  if (S.attr_emph === undefined) S.attr_emph = 0x0c;
}

// win_raise / win_raise2 / win_open equivalent: bring w to the top of the
// manager stack and make it current. (z-order op; see PORTING.md.)
function raiseWin(w) {
  if (!w) return;
  winUnlink(w);        // no-op if not on stack; clears current otherwise
  pushWindow(w);       // append on top and mark shown
  winSelect(w);
  markDirty();
}

/* ================================================================= *
 *  (1) TURN PROCESSING / ECONOMY  (pure logic)                      *
 * ================================================================= */

// 1420:0001 plan_produce -- carry out a planet's orders at the end of the turn.
export function plan_produce(S, pl) {
  ensureState(S);
  const adv = S.options[10];
  const P = S.planets[pl], O = S.plans[pl];
  let pop_loss = 0;

  P.industry += O.industry;
  P.soc_env += O.social;
  P.planet_env += O.envir;
  if (O.army_maint < P.armies) pop_loss -= P.armies - O.army_maint;
  P.armies = O.army_maint + O.army_new;
  pop_loss += O.army_new;
  if (adv) {
    P.pdbs += O.pdb_new;
    if (P.pdbs > P.armies * 2) P.pdbs = P.armies * 2;
  } else {
    P.pdbs = O.pdb_maint + O.pdb_new;
  }
  if (adv && P.pdbs > P.armies * 2) P.pdbs = P.armies * 2;

  S.players[P.owner].ship_rps += O.ship_tech;
  S.players[P.owner].nav_rps += O.nav_tech;
  S.players[P.owner].ind_rps += O.ind_tech;

  if (O.ships[1] + O.ships[0] + O.ships[2] + O.ships[3] + O.ships[4] + O.ships[5] > 0) {
    // PLAN.ships = [col, sct, mk1..mk4]; fleet_add wants (scouts, transp, mk1..mk4):
    // plan colonists travel as the fleet's transports, plan scouts as scouts.
    fleet_add(S, P.star, P.owner, O.ships[1], O.ships[0], O.ships[2], O.ships[3],
              O.ships[4], O.ships[5], S.players[P.owner].level === 3 ? 1 : 0);
  }
  if (O.ships[0] > 0) pop_loss += O.ships[0];
  P.pop_cur -= pop_loss;
  O.service -= pop_loss;                 // service population carried over (bug kept)

  // RP pool: add the planet's leftover, but NOT when the pool is already large.
  // The cap here keeps it near 30000; the uncapped end-of-turn interest
  // (turn_end, main.c) is what eventually overflows the signed-16-bit pool.
  const pr = S.players[P.owner];
  if (pr.rps < 28000 || (pr.rps < 30000 && O.rp_avail <= 2000)) pr.rps += O.rp_avail;
  else pr.rps = 30000;
  P.planned = 0;
}

// 1420:2207 plan_endturn -- end of a player's production: carry out every
// planet's orders, then raise tech levels whose RP thresholds are reached.
export function plan_endturn(S, player) {
  ensureState(S);
  const adv = S.options[10];
  for (S.cur_planet = 1; S.cur_planet < 108; S.cur_planet++) {
    const pl = S.cur_planet;
    if (S.planets[pl].pop_cur > 0 && S.planets[pl].owner === player) {
      if (!S.planets[pl].planned) plan_init(S, pl);
      plan_produce(S, pl);
    }
  }
  S.nav_up = 0;
  for (let tech = 0; tech < 4; tech++) {
    if (S.costs[tech + 2] <= S.players[player].ship_rps) S.players[player].tech_ship = tech;
    if (adv) {
      // Note: these read g_cur_player, not `player` (quirk preserved from the C).
      if (S.costs[tech + 6] <= S.players[S.cur_player].nav_rps && tech > S.players[S.cur_player].tech_r) {
        S.nav_up = 1;
        S.players[S.cur_player].tech_r = tech;
      }
      if (S.costs[tech + 10] <= S.players[S.cur_player].ind_rps) S.players[S.cur_player].tech_i = tech;
    }
  }
}

// 1420:233A planet_turn -- environment drift, growth/decline, riots,
// rebellions, quakes, pollution and plague (PLANET.event 1-5).
export function planet_turn(S, pl) {
  ensureState(S);
  const adv = S.options[10];
  const rnd = (n) => S.rng.rnd(n);
  const P = S.planets[pl], O = S.plans[pl];
  let change, growth, spread;

  if (P.pop_cur > P.pop_max) {
    if (adv) P.pop_cur = P.pop_max;
    else {
      P.planet_env -= 5;
      if (P.planet_env < 0) { P.planet_env = 0; planet_kill(S, pl); }
    }
  }
  if (P.soc_env < P.planet_env) P.soc_env += rnd(5);
  else if (P.soc_env > P.planet_env) P.soc_env -= rnd(5);
  if (P.soc_env > 100) P.soc_env = 100;
  else if (P.soc_env < 0) P.soc_env = 0;

  if (adv && P.soc_env >= 80 && P.planet_env >= 80) {
    if (rnd(7) - P.klass + 4 > 7) {
      P.pop_max += 5;
      if (P.pop_max > 100) P.pop_max = 100;
    }
    if (rnd(7) - P.klass + 4 > 7) {
      P.ind_max += 5;
      if (P.ind_max > 200) P.ind_max = 200;
    }
  }

  if (P.pop_cur > 0) {
    if (P.soc_env < 40) growth = -1;
    else if (P.soc_env > 80) growth = 2;
    else if (P.soc_env > 60) growth = 1;
    else growth = 0;
    if (P.owner === P.orig_owner) {
      change = div(P.soc_env * 4, 40) - 4;
      if (change < 0) { spread = -change; change += rnd(spread); }
      else if (change > 1) { spread = div(change, 2); change -= rnd(spread); }
      growth += change;
      if (O.service < P.pop_cur) growth -= div(P.pop_cur - O.service, 8) * 3 + 3;
    }
    P.pop_cur += growth;
    O.service += growth;
    if (O.service < 0) O.service = 0;
    if (O.service > P.pop_cur) O.service = P.pop_cur;
    if (P.pop_cur < 1) planet_kill(S, pl);
  }

  if (P.event === 1 || P.event === 2 || P.event === 3 || P.pop_cur < 1) P.event = 0;

  // Riots.
  if (P.pop_cur > 0 && O.service < P.pop_cur) {
    const lvl = S.players[P.owner].level;
    if (lvl === 2) change = 0;
    else if (lvl === 1) change = 25;
    else change = 50;
    if (rnd(100) <= change) {
      P.event = 1;
      change = div(P.pop_cur - O.service, 8) + 1;
      if (rnd(33) < change) P.industry = 0;
      else {
        P.industry -= div(change, 2) + 1;
        if (P.industry < 0) P.industry = 0;
      }
      if (P.pop_cur >= 6) P.soc_env = div(P.soc_env, 4);
    }
  }

  // Rebellion on a conquered world.
  if (P.owner !== P.orig_owner) {
    if (adv && P.armies * 4 < P.pop_cur) {
      P.event = 2;
      change = P.pop_cur - P.armies * 4;
      change = rnd(div(change, 4)) + div(change, 4) + 1;
      P.armies -= change;
      if (P.armies < 1) { P.armies = 0; P.owner = P.orig_owner; P.event = 0; }
      if (P.pdbs > P.armies * 2) P.pdbs = P.armies * 2;
    } else if (!adv && P.pdbs * 2 < P.pop_cur) {
      P.event = 2;
      change = P.pop_cur - P.pdbs * 2;
      change = rnd(div(change, 4)) + div(change, 4) + 1;
      P.pdbs -= change;
      if (P.pdbs < 1) { P.pdbs = 0; P.owner = P.orig_owner; P.event = 0; }
    }
  }

  // Natural disasters: quakes (3), pollution (4), plague (5).
  if (S.options[2] && P.pop_cur > 0) {
    if (P.event === 4) {
      if (adv) { if (rnd(150) + 50 > P.industry) P.event = 0; }
      else if (P.industry < rnd(90) + 10) P.event = 0;
    } else if (P.event === 5) {
      if (adv) { if (rnd(140) + 60 > P.pop_cur) P.event = 0; }
      else if (P.pop_cur < rnd(60) + 10) P.event = 0;
    } else if (rnd(100) < 3) {
      P.event = 3;
      if (adv) {
        if (P.pop_cur > rnd(100) + 50) P.event = 5;
        if (P.industry > rnd(140) + 70) P.event = 4;
      } else {
        if (P.pop_cur > rnd(60) + 10) P.event = 5;
        if (P.industry > rnd(90) + 10) P.event = 4;
      }
    }
    switch (P.event) {
      case 3:
        P.pop_cur -= rnd(10);
        if (P.pop_cur < 1) P.pop_cur = 1;
        P.industry -= rnd(3) - 1;
        if (P.industry < 0) P.industry = 0;
        if (adv) {
          P.armies -= rnd(3) - 1;
          if (P.armies < 0) { P.armies = 0; if (P.owner !== P.orig_owner) P.owner = P.orig_owner; }
        } else {
          P.pdbs -= rnd(3) - 1;
          if (P.pdbs < 0) { P.pdbs = 0; if (P.owner !== P.orig_owner) P.owner = P.orig_owner; }
        }
        break;
      case 4:
        P.pop_cur -= rnd(5);
        if (P.pop_cur < 1) P.pop_cur = 1;
        if (adv) {
          P.armies -= rnd(5);
          if (P.armies < 0) { P.armies = 0; if (P.owner !== P.orig_owner) P.owner = P.orig_owner; }
          if (P.pdbs > P.armies * 2) P.pdbs = P.armies * 2;
        }
        P.planet_env -= rnd(5);
        if (P.planet_env < 0) P.planet_env = 0;
        P.industry--;
        if (P.industry < 0) P.industry = 0;
        break;
      case 5:
        P.pop_cur -= rnd(10);
        if (P.pop_cur < 1) P.pop_cur = 1;
        if (adv) {
          P.armies -= rnd(5);
          if (P.armies < 0) { P.armies = 0; if (P.owner !== P.orig_owner) P.owner = P.orig_owner; }
          if (P.pdbs > P.armies * 2) P.pdbs = P.armies * 2;
        }
        P.soc_env -= rnd(10);
        if (P.soc_env < 0) P.soc_env = 0;
        break;
    }
  }
}

// 1420:387E planet_kill -- a colony dies out.
export function planet_kill(S, pl) {
  ensureState(S);
  const P = S.planets[pl];
  if (P.pop_max > 90) P.pop_max = 90;
  if (P.ind_max > 100) P.ind_max = 100;
  P.event = 0;
  P.owner = 0;
  P.orig_owner = 0;
  P.pop_cur = 0;
  P.industry = 0;
  P.soc_env = 0;
  P.pdbs = 0;
  P.armies = 0;
}

// 1420:38EF plan_svcost -- RPs per unit of service population.
export function plan_svcost(S, pl) {
  const P = S.planets[pl], O = S.plans[pl];
  let cost;
  if (S.options[10] && O.mult !== 2) {
    if (P.soc_env > 90) cost = 4;
    else if (P.soc_env > 75) cost = 3;
    else if (P.soc_env > 60) cost = 2;
    else cost = 1;
  } else cost = 1;
  if (S.players[P.owner].level < 3 && cost > 1) cost--;   // computer players pay one less
  return cost;
}

// 1420:39D3 plan_charge -- pay for an order from the planet's RPs first, then
// the player's global pool; a refund (cost < 0) goes back the other way.
export function plan_charge(S, pl, cost) {
  const O = S.plans[pl];
  if (cost > 0) {
    if (O.rp_avail < cost) {
      cost -= O.rp_avail;
      S.players[S.planets[pl].owner].rps -= cost;
      O.borrowed += cost;
      O.rp_avail = 0;
    } else O.rp_avail -= cost;
  } else if (cost < 0) {
    cost = -cost;
    if (O.borrowed < cost) {
      S.players[S.planets[pl].owner].rps += O.borrowed;
      cost -= O.borrowed;
      O.rp_avail += cost;
      O.borrowed = 0;
    } else {
      S.players[S.planets[pl].owner].rps += cost;
      O.borrowed -= cost;
    }
  }
  plan_calc(S, pl);
}

// 1420:024E plan_set -- an order of the current planet changed old->new: store
// it and charge the difference.
export function plan_set(S, item, old, nw) {
  const pl = S.cur_planet;
  const O = S.plans[pl], C = S.costs;
  const d = nw - old;
  let cost = 0, tech, per_unit;
  switch (item) {
    case 1: cost = O.mult * d * C[0]; O.industry = nw; break;
    case 2: cost = O.mult * d * C[29]; O.social = nw; break;
    case 3: cost = O.mult * d * C[30]; O.envir = nw; break;
    case 4: per_unit = plan_svcost(S, pl); cost = d * per_unit; O.service = nw; break;
    case 5: tech = S.players[S.planets[pl].owner].tech_ship; cost = C[tech + 14] * O.mult * d; O.pdb_maint = nw; break;
    case 6: tech = S.players[S.planets[pl].owner].tech_ship; cost = C[tech + 18] * O.mult * d; O.pdb_new = nw; break;
    case 7: cost = O.mult * d * C[22]; O.army_maint = nw; break;
    case 8: cost = d * C[23]; O.army_new = nw; break;
    case 9: cost = d * C[1]; O.ships[0] = nw; break;
    case 10: cost = O.mult * d * C[24]; O.ships[1] = nw; break;
    case 11: cost = O.mult * d * C[25]; O.ships[2] = nw; break;
    case 12: cost = O.mult * d * C[26]; O.ships[3] = nw; break;
    case 13: cost = O.mult * d * C[27]; O.ships[4] = nw; break;
    case 14: cost = O.mult * d * C[28]; O.ships[5] = nw; break;
    case 15: cost = d; O.ship_tech = nw; break;
    case 16: cost = d; O.nav_tech = nw; break;
    case 17: cost = d; O.ind_tech = nw; break;
  }
  plan_charge(S, pl, cost);
}

// 1420:1E32 plan_init -- a planet's orders at the start of its turn: nothing
// ordered, the RPs it produces, the upkeep already charged.
export function plan_init(S, pl) {
  ensureState(S);
  const adv = S.options[10];
  const P = S.planets[pl], O = S.plans[pl];
  let i, p, fl0, pop, tech_lv;

  O.industry = 0;
  O.ships[0] = 0; O.ships[1] = 0; O.ships[2] = 0; O.ships[3] = 0; O.ships[4] = 0; O.ships[5] = 0;
  O.service = 0;
  O.social = 0;
  O.envir = 0;
  O.ship_tech = 0;
  O.nav_tech = 0;
  O.ind_tech = 0;
  O.borrowed = 0;
  O.pdb_new = 0;
  O.pdb_maint = 0;
  O.army_maint = 0;
  O.army_new = 0;
  O.interdicted = 0;

  p = 1;
  do {
    if (O.interdicted) break;
    if (P.owner !== p && S.starfleet[P.star][p] > 0) {
      fl0 = S.starfleet[P.star][p];
      const F = S.fleets[fl0];
      if (F.ships[1] + F.ships[2] + F.ships[3] + F.ships[4] + F.ships[5] > 0) O.interdicted = 1;
    }
  } while (++p < 5);
  for (i = 0; i < 2; i++) {
    const X = S.xeno[i];
    if (X.on && S.stars[P.star].x === X.y && S.stars[P.star].y === X.x) O.interdicted = 1;
  }

  if (adv && P.owner !== P.orig_owner) O.mult = 2;
  else O.mult = 1;

  pop = P.pop_cur;
  if (!adv && P.pop_max < pop) pop = P.pop_max;
  O.rp_avail = div(P.industry * P.soc_env, 16) + pop * 2;
  if (adv) {
    tech_lv = S.players[P.owner].tech_i;
    if (tech_lv === 3) tech_lv++;
    O.rp_avail += div(tech_lv * O.rp_avail, 4);
  }
  plan_calc(S, pl);
  // Upkeep already charged (service pop to max, PDB and army maintenance).
  plan_set(S, 4, 0, S.plim.msvc);
  plan_set(S, 5, 0, S.plim.mpdm);
  plan_set(S, 7, 0, S.plim.marm);
  P.planned = 1;
}

// 1420:2E46 plan_calc -- how much of each order planet pl can afford
// (S.plim.m*) and which fields apply (S.plim.c*).
export function plan_calc(S, pl) {
  ensureState(S);
  const adv = S.options[10];
  const P = S.planets[pl], O = S.plans[pl], C = S.costs, L = S.plim;
  let ship_lv, budget, avail, built, max_rps, ship_rps, nav_rp, ind_rps, k;

  if (O.interdicted) budget = O.rp_avail;
  else {
    if (S.players[S.cur_player].rps > 25000) max_rps = 25000;
    else max_rps = S.players[S.cur_player].rps;
    budget = O.rp_avail + max_rps;
  }
  ship_lv = S.players[P.owner].tech_ship;
  if (adv) {
    built = O.ships[0] + O.ships[2] + O.ships[3] + O.ships[4] + O.ships[5];
    avail = div(P.industry, 8) - built;
  } else {
    built = O.ships[2] + O.ships[3] + O.ships[4] + O.ships[5];
    avail = P.industry - built;
  }

  L.mind = P.ind_max - P.industry;
  if (adv && L.mind > div(P.pop_cur, 2)) L.mind = div(P.pop_cur, 2);
  L.cind = L.mind;
  if (L.mind > div(budget, O.mult * C[0]) + O.industry) L.mind = div(budget, O.mult * C[0]) + O.industry;

  L.csoc = 100 - P.soc_env;
  L.msoc = div(budget, O.mult * C[29]) + O.social;
  if (L.msoc > L.csoc) L.msoc = L.csoc;
  if (L.msoc > div(100, O.mult * C[29])) L.msoc = div(100, O.mult * C[29]);

  L.cenv = 100 - P.planet_env;
  L.menv = div(budget, O.mult * C[30]) + O.envir;
  if (L.menv > L.cenv) L.menv = L.cenv;
  if (L.menv > div(100, O.mult * C[30])) L.menv = div(100, O.mult * C[30]);

  L.msvc = P.pop_cur;
  if (div(budget, plan_svcost(S, pl)) + O.service < L.msvc) L.msvc = div(budget, plan_svcost(S, pl)) + O.service;

  if (adv) { L.mpdm = 0; L.cpdm = 0; }
  else {
    L.mpdm = P.pdbs;
    L.cpdm = L.mpdm;
    if (L.mpdm > div(budget, C[ship_lv + 14]) + O.pdb_maint) L.mpdm = div(budget, C[ship_lv + 14]) + O.pdb_maint;
  }

  if (adv) {
    L.mpdn = div(P.industry, 8);
    if (L.mpdn > P.armies * 2 - P.pdbs) L.mpdn = P.armies * 2 - P.pdbs;
    if (L.mpdn < 0) L.mpdn = 0;
  } else if (P.owner === P.orig_owner) {
    L.mpdn = 50 - P.pdbs;
    if (L.mpdn > 5) L.mpdn = 5;
    else if (L.mpdn < 0) L.mpdn = 0;
  } else L.mpdn = 0;
  L.cpdn = L.mpdn;
  if (L.mpdn > div(budget, C[ship_lv + 18] * O.mult) + O.pdb_new) L.mpdn = div(budget, C[ship_lv + 18] * O.mult) + O.pdb_new;

  if (adv) {
    if (P.owner !== P.orig_owner) L.mcol = 0;
    else {
      L.mcol = div(P.pop_cur, 8) - O.army_new;
      if (L.mcol > O.ships[0] + avail) L.mcol = O.ships[0] + avail;
    }
  } else {
    L.mcol = div(P.pop_cur, 4);
    if (P.pop_cur > P.pop_max) L.mcol = div(P.pop_max, 4) + P.pop_cur - P.pop_max;
    if (P.owner !== P.orig_owner && L.mcol > 5) L.mcol = 5;
  }
  if (S.stars[P.star].nova === 1) L.mcol = P.pop_cur - 1;
  L.ccol = L.mcol;
  if (L.mcol > O.ships[0] + div(budget, C[1])) L.mcol = O.ships[0] + div(budget, C[1]);
  else if (L.mcol < 0) L.mcol = 0;

  L.marm = P.armies;
  L.carm = L.marm;
  if (L.marm > div(budget, O.mult * C[22]) + O.army_maint) L.marm = div(budget, O.mult * C[22]) + O.army_maint;

  L.carn = 0;
  if (adv) {
    if (P.owner !== P.orig_owner) L.marn = 0;
    else {
      L.marn = div(P.pop_cur, 8) - O.ships[0];
      L.carn = L.marn;
      if (L.marn > div(budget, C[23]) + O.army_new) L.marn = div(budget, C[23]) + O.army_new;
      if (L.marn < 0) L.marn = 0;
    }
  } else L.marn = 0;

  if (adv) { L.msct = 0; L.csct = 0; }
  else {
    L.msct = 5;
    L.csct = 5;
    if (O.ships[1] + div(budget, C[24]) < 5) L.msct = O.ships[1] + div(budget, C[24]);
  }
  if (L.msct < 0) L.msct = 0;

  L.mmk1 = div(budget, O.mult * C[25]) + O.ships[2];
  if (L.mmk1 > O.ships[2] + avail) L.mmk1 = O.ships[2] + avail;
  if (L.mmk1 < 0) L.mmk1 = 0;
  L.cmk1 = L.mmk1;

  if (ship_lv > 0) {
    L.mmk2 = div(budget, O.mult * C[26]) + O.ships[3];
    if (L.mmk2 > O.ships[3] + avail) L.mmk2 = O.ships[3] + avail;
    if (L.mmk2 < 0) L.mmk2 = 0;
  } else L.mmk2 = 0;
  L.cmk2 = L.mmk2;

  if (ship_lv > 1) {
    L.mmk3 = div(budget, O.mult * C[27]) + O.ships[4];
    if (L.mmk3 > O.ships[4] + avail) L.mmk3 = O.ships[4] + avail;
    if (L.mmk3 < 0) L.mmk3 = 0;
  } else L.mmk3 = 0;
  L.cmk3 = L.mmk3;

  if (ship_lv > 2) {
    L.mmk4 = div(budget, O.mult * C[28]) + O.ships[5];
    if (L.mmk4 > O.ships[5] + avail) L.mmk4 = O.ships[5] + avail;
    if (L.mmk4 < 0) L.mmk4 = 0;
  } else L.mmk4 = 0;
  L.cmk4 = L.mmk4;

  ship_rps = 0; nav_rp = 0; ind_rps = 0;
  for (k = 1; k < 108; k++) {
    if (P.owner === S.planets[k].owner && S.planets[k].planned) {
      ship_rps += S.plans[k].ship_tech;
      nav_rp += S.plans[k].nav_tech;
      ind_rps += S.plans[k].ind_tech;
    }
  }

  L.cstc = 0;
  if (S.players[S.cur_player].tech_ship > 2) L.mstc = 0;
  else {
    L.mstc = C[5] - S.players[P.owner].ship_rps + O.ship_tech - ship_rps;
    L.cstc = L.mstc;
    if (L.mstc > div(budget, O.mult) + O.ship_tech) L.mstc = div(budget, O.mult) + O.ship_tech;
    if (L.mstc > 100) L.mstc = 100;
  }

  L.cntc = 0;
  L.citc = 0;
  if (adv) {
    if (S.players[S.cur_player].tech_r > 2) L.mntc = 0;
    else {
      L.mntc = C[9] - S.players[P.owner].nav_rps + O.nav_tech - nav_rp;
      L.cntc = L.mntc;
      if (L.mntc > div(budget, O.mult) + O.nav_tech) L.mntc = div(budget, O.mult) + O.nav_tech;
      if (L.mntc > 100) L.mntc = 100;
    }
    if (S.players[S.cur_player].tech_i > 2) L.mitc = 0;
    else {
      L.mitc = C[13] - S.players[P.owner].ind_rps + O.ind_tech - ind_rps;
      L.citc = L.mitc;
      if (L.mitc > div(budget, O.mult) + O.ind_tech) L.mitc = div(budget, O.mult) + O.ind_tech;
      if (L.mitc > 100) L.mitc = 100;
      if (O.mult === 2) L.mitc = 0;
    }
  } else {
    L.mntc = 0;
    L.mitc = 0;
  }
}

/* ================================================================= *
 *  (2) PRODUCTION ORDERS WINDOW  (UI)                               *
 * ================================================================= */

// 1420:1B83 plan_open -- create the "Prod Orders" window.
export function plan_open(S) {
  ensureState(S);
  const old = winCurrent();
  const old_page = S.page;
  S.plan_xmax = strLen(' Service Pop ');                 // 13
  S.plan_xunits = strLen('(999) ') + S.plan_xmax;        // 19
  S.plan_xrps = strLen('999 ') + S.plan_xunits;          // 23
  S.plan_xtech = strLen('999 ') + S.plan_xrps;           // 27
  const width = 78, height = 20;
  const w = new WINDOW(0, 0, height, width, 'Prod Orders', 31, 1);
  S.prodwin = S.planwin = w;
  // Button items (0x2100 = ITEM_BUTTON | ITEM_BRIGHT): 0 Advice, 1 Next,
  // 2 Prev, 3 End Production.
  itemAdd(w, 2, height - 1, 'Advice', 0x2100);
  itemAdd(w, 9, height - 1, 'Next Planet', 0x2100);
  itemAdd(w, 0x15, height - 1, 'Prev Planet', 0x2100);
  itemAdd(w, 0x21, height - 1, 'End Production', 0x2100);
  S.page = 1;
  winDrawItems(w);
  S.page = old_page;
  plan_labels(S);
  winSelect(old);
  return w;
}

// 1420:1917 plan_labels -- the row labels and column headings.
export function plan_labels(S) {
  const adv = S.options[10];
  const old = winCurrent();
  winSelect(S.planwin);
  let y = 0;
  gotoxy(S.plan_xmax, y); winPuts('Max');
  gotoxy(S.plan_xunits, y++); winPuts('Units/RPs');
  gotoxy(1, y++); winPuts('Industry ');
  gotoxy(1, y++); winPuts('Social Env ');
  gotoxy(1, y++); winPuts('Planet Env ');
  gotoxy(1, y++); winPuts('Service Pop ');
  if (!adv) { gotoxy(1, y++); winPuts('PDB Maint '); }
  gotoxy(1, y++); winPuts('PDB New ');
  if (adv) {
    gotoxy(1, y++); winPuts('Army Maint ');
    gotoxy(1, y++); winPuts('Army New ');
  }
  gotoxy(1, y++); winPuts('Colonists ');
  if (!adv) { gotoxy(1, y++); winPuts('Scouts '); }
  gotoxy(1, y++); winPuts('Mark 1 ');
  gotoxy(1, y++); winPuts('Mark 2 ');
  gotoxy(1, y++); winPuts('Mark 3 ');
  gotoxy(1, y++); winPuts('Mark 4 ');
  gotoxy(1, y++); winPuts('Ship Tech ');
  if (adv) {
    gotoxy(1, y++); winPuts('Nav Tech ');
    gotoxy(1, y++); winPuts('Ind Tech ');
  }
  winSelect(old);
}

// 1420:15AD plan_limits -- draw the Max limit of each field.
export function plan_limits(S, pl) {
  if (!S.plan_shown) return;
  const adv = S.options[10], L = S.plim;
  const old = winCurrent();
  winSelect(S.planwin);
  let y = 1;
  const put = (v) => { gotoxy(S.plan_xmax, y++); winPuts('(' + fmt(v, 3) + ')'); };
  put(L.mind); put(L.msoc); put(L.menv); put(L.msvc);
  if (!adv) put(L.mpdm);
  put(L.mpdn);
  if (adv) { put(L.marm); put(L.marn); }
  put(L.mcol);
  if (!adv) put(L.msct);
  put(L.mmk1); put(L.mmk2); put(L.mmk3); put(L.mmk4); put(L.mstc);
  if (adv) {
    gotoxy(S.plan_xmax, y++); winPuts('(' + fmt(L.mntc, 3) + ')');
    gotoxy(S.plan_xmax, y); winPuts('(' + fmt(L.mitc, 3) + ')');  // last: no y++ (as C)
  }
  winSelect(old);
}

// 1420:0A5F plan_draw -- draw planet pl's orders: amount and cost of each
// field, blank where the field does not apply (c<row> <= 0).
export function plan_draw(S, pl) {
  if (!S.plan_shown) return;
  const adv = S.options[10];
  const P = S.planets[pl], O = S.plans[pl], C = S.costs, L = S.plim;
  const old = winCurrent();
  winSelect(S.planwin);
  const ship_lv = S.players[P.owner].tech_ship;
  let row = 1;

  // Draw a "units" cell (3 wide) and an "RPs" cell (4 wide) for one row,
  // blanking both when `on` is false. rpsVal is computed lazily.
  const cell = (on, units, rpsVal) => {
    gotoxy(S.plan_xunits, row);
    winPuts(on ? fmt(units, 3) : g_blanks[0]);
    gotoxy(S.plan_xrps, row++);
    winPuts(on ? fmt(rpsVal, 4) : g_blanks[1]);
  };

  cell(L.cind > 0, O.industry, O.industry * O.mult * C[0]);
  cell(L.csoc > 0, O.social, O.social * O.mult * C[29]);
  cell(L.cenv > 0, O.envir, O.envir * O.mult * C[30]);
  // Service Pop: always drawn.
  gotoxy(S.plan_xunits, row); winPuts(fmt(O.service, 3));
  const svc_cost = plan_svcost(S, pl);
  gotoxy(S.plan_xrps, row++); winPuts(fmt(O.service * svc_cost, 4));
  if (!adv) cell(L.cpdm > 0, O.pdb_maint, C[ship_lv + 14] * O.pdb_maint * O.mult);
  cell(L.cpdn > 0, O.pdb_new, C[ship_lv + 18] * O.pdb_new * O.mult);
  if (adv) {
    cell(L.carm > 0, O.army_maint, O.army_maint * O.mult * C[22]);
    cell(L.carn > 0, O.army_new, O.army_new * C[23]);
  }
  cell(L.ccol > 0, O.ships[0], O.ships[0] * C[1]);
  if (!adv) cell(L.csct > 0, O.ships[1], O.ships[1] * O.mult * C[24]);
  cell(L.cmk1 > 0, O.ships[2], O.ships[2] * O.mult * C[25]);
  cell(L.cmk2 > 0, O.ships[3], O.ships[3] * O.mult * C[26]);
  cell(L.cmk3 > 0, O.ships[4], O.ships[4] * O.mult * C[27]);
  cell(L.cmk4 > 0, O.ships[5], O.ships[5] * O.mult * C[28]);
  cell(L.cstc > 0, O.ship_tech, O.ship_tech);
  if (adv) {
    cell(L.cntc > 0, O.nav_tech, O.nav_tech);
    cell(L.citc > 0, O.ind_tech, O.ind_tech);
  }
  winSelect(old);
}

// 1420:0811 plan_field -- a field's current value, its limit and its place.
// Writes S.plan_old / S.plan_val / S.plan_max / S.plan_rect (the C's out-params
// &g_plan_old, &g_plan_val, &g_plan_max and the global g_plan_rect).
export function plan_field(S, item) {
  const adv = S.options[10], L = S.plim, O = S.plans[S.cur_planet];
  let old = 0, max = 0;
  switch (item) {
    case 1: old = O.industry; max = L.mind; break;
    case 2: old = O.social; max = L.msoc; break;
    case 3: old = O.envir; max = L.menv; break;
    case 4: old = O.service; max = L.msvc; break;
    case 5: old = O.pdb_maint; max = L.mpdm; break;
    case 6: old = O.pdb_new; max = L.mpdn; break;
    case 7: old = O.army_maint; max = L.marm; break;
    case 8: old = O.army_new; max = L.marn; break;
    case 9: old = O.ships[0]; max = L.mcol; break;
    case 10: old = O.ships[1]; max = L.msct; break;
    case 11: old = O.ships[2]; max = L.mmk1; break;
    case 12: old = O.ships[3]; max = L.mmk2; break;
    case 13: old = O.ships[4]; max = L.mmk3; break;
    case 14: old = O.ships[5]; max = L.mmk4; break;
    case 15: old = O.ship_tech; max = L.mstc; break;
    case 16: old = O.nav_tech; max = L.mntc; break;
    case 17: old = O.ind_tech; max = L.mitc; break;
  }
  S.plan_old = old;
  S.plan_val = old;
  S.plan_max = max;
  const i = item - 1;
  rectSet(S.plan_rect, S.plan_xunits, g_plan_col[adv][i], S.plan_xrps - 1, g_plan_col[adv][i] + 1);
}

// 1420:0510 plan_key -- keys in the production window: arrows/Tab move between
// the 17 order fields, digits type a number, Backspace deletes. Special keys
// used internally: -1 = enter the window (select first field), -2 = redraw.
//   Arrow/Backspace-key codes: 0x14b = Left, 0x148 = Up, 0x14d = Right,
//   0x150 = Down (BIOS extended), 13 = Enter, 9 = Tab, 8 = Backspace.
export function plan_key(S, key) {
  winSelect(S.planwin);
  const R = S.plan_rect;
  if (key === 0x14b || key === 0x148 || (key === 8 && !S.plan_edit)) {
    // move to the previous field
    if (S.plan_edit === 1) {
      plan_set(S, S.plan_item, S.plan_old, S.plan_val);
      S.plan_edit = 0;
      plan_limits(S, S.cur_planet);
      plan_draw(S, S.cur_planet);
      rectInvert(R);
      plan_rpshow(S);
    }
    rectInvert(R);
    S.plan_max = 0;
    while (!S.plan_max) {
      S.plan_item--;
      if (S.plan_item < 1) S.plan_item = 17;
      plan_field(S, S.plan_item);
    }
    rectInvert(R);
  } else if (key === 0x14d || key === 0x150 || key === 13 || key === 9) {
    // move to the next field
    if (S.plan_edit === 1) {
      plan_set(S, S.plan_item, S.plan_old, S.plan_val);
      S.plan_edit = 0;
      plan_limits(S, S.cur_planet);
      plan_draw(S, S.cur_planet);
      rectInvert(R);
      plan_rpshow(S);
    }
    rectInvert(R);
    S.plan_max = 0;
    while (!S.plan_max) {
      S.plan_item++;
      if (S.plan_item > 17) S.plan_item = 1;
      plan_field(S, S.plan_item);
    }
    rectInvert(R);
  } else if (key === 8) {
    S.plan_val = div(S.plan_val, 10);
    rectClear(R);
    gotoxy(R.left, R.top);
    winPuts(fmt(S.plan_val, 3));
  } else if (key > 0x2f && key < 0x3a) {
    const digit = key - 0x30;
    let value;
    if (!S.plan_edit) {
      value = digit;
      rectInvert(R);
      S.plan_edit = 1;
    } else value = S.plan_val * 10 + digit;
    if (value > S.plan_max) buzz(1);
    else {
      S.plan_val = value;
      rectClear(R);
      gotoxy(R.left, R.top);
      winPuts(fmt(S.plan_val, 3));
    }
  } else if (key === -1) {
    S.plan_max = 0;
    S.plan_item = 0;
    while (!S.plan_max) {
      S.plan_item++;
      if (S.plan_item > 17) S.plan_item = 1;
      plan_field(S, S.plan_item);
    }
    rectInvert(R);
    S.plan_edit = 0;
  } else if (key === -2) {
    rectClear(R);
    gotoxy(R.left, R.top);
    winPuts(fmt(S.plan_val, 3));
    if (!S.plan_edit) rectInvert(R);
  }
  markDirty();
}

// 1420:3ABA plan_rphead -- headings of the RP summary.
export function plan_rphead(S) {
  const old = winCurrent();
  winSelect(S.prodwin);
  hook(S, 'hook_bold', 1);
  const x = 0x43;
  let row = 13;
  gotoxy(x - 11, row++); winPuts('Global RPs:');
  gotoxy(x - 11, row++); winPuts('Planet RPs:');
  gotoxy(x - 4, row++); winPuts('GPP:');
  gotoxy(S.plan_xtech, 12); winPuts('  RPs Lev Next');
  winSelect(old);
}

// 1420:3B7B plan_rpshow -- the RP summary: planet name, global and planet RPs,
// GPP and, per tech, RPs spent / level / RPs for the next level.
export function plan_rpshow(S) {
  const adv = S.options[10], C = S.costs;
  const cp = S.cur_planet, P = S.planets[cp], O = S.plans[cp];
  let v = P.pop_cur;
  if (!adv && P.pop_max < v) v = P.pop_max;
  let gpp = div(P.industry * P.soc_env, 16) + v * 2;
  if (adv) {
    let lev = S.players[P.owner].tech_i;
    if (lev === 3) lev++;
    gpp += div(gpp * lev, 4);
  }
  let ship_rps = 0, nav_rps_sum = 0, ind_rps = 0;
  for (let i = 1; i < 108; i++) {
    if (P.owner === S.planets[i].owner && S.planets[i].planned) {
      ship_rps += S.plans[i].ship_tech;
      nav_rps_sum += S.plans[i].nav_tech;
      ind_rps += S.plans[i].ind_tech;
    }
  }
  const old = winCurrent();
  winSelect(S.prodwin);
  const name = (S.starnames && S.starnames[P.star]) || '';
  gotoxy(40, 0);
  winPad(div(32 - strLen2(name), 2) + 40);
  winPuts(name);
  winPad(72);

  let row = 13;
  const col_x = 0x43;
  gotoxy(0x43, row++);
  if (O.interdicted) {
    S.planwin.attr = S.attr_emph;
    winPuts('INTDCT');
    S.planwin.attr = 31;
  } else {
    winPuts(' ' + fmt(S.players[S.cur_player].rps, 5));
  }
  winPad(col_x + 6);
  gotoxy(col_x, row++); winPuts(' ' + fmt(O.rp_avail, 5));
  gotoxy(col_x, row++); winPuts(' ' + fmt(gpp, 5));

  row = 13;
  gotoxy(S.plan_xtech, row++);
  winPuts(' ' + fmt(S.players[S.cur_player].ship_rps + ship_rps, 4));
  let lev = S.players[S.cur_player].tech_ship;
  // goto t1: equivalent to while(lev<3){ if(total < costs[lev+3]) break; lev++; }
  while (lev < 3) { if (S.players[S.cur_player].ship_rps + ship_rps < C[lev + 3]) break; lev++; }
  winPuts(' (' + (lev + 1) + ')');
  winPuts(lev < 3 ? ' ' + fmt(C[lev + 3], 4) : '      ');

  if (adv) {
    gotoxy(S.plan_xtech, row++);
    winPuts(' ' + fmt(S.players[S.cur_player].nav_rps + nav_rps_sum, 4));
    lev = S.players[S.cur_player].tech_r;
    while (lev < 3) { if (S.players[S.cur_player].nav_rps + nav_rps_sum < C[lev + 7]) break; lev++; }
    winPuts(' (' + (lev + 1) + ')');
    winPuts(lev < 3 ? ' ' + fmt(C[lev + 7], 4) : '      ');

    gotoxy(S.plan_xtech, row++);
    winPuts(' ' + fmt(S.players[S.cur_player].ind_rps + ind_rps, 4));
    lev = S.players[S.cur_player].tech_i;
    while (lev < 3) { if (S.players[S.cur_player].ind_rps + ind_rps < C[lev + 11]) break; lev++; }
    winPuts(' (' + (lev + 1) + ')');
    winPuts(lev < 3 ? ' ' + fmt(C[lev + 11], 4) : '      ');
  }
  winSelect(old);
  markDirty();
}

// 1420:4040 plan_refresh.
export function plan_refresh(S) {
  plan_rphead(S);
  plan_rpshow(S);
  winDrawItems(S.prodwin);
}

// 1420:1B56 plan_redraw.
export function plan_redraw(S, pl) {
  plan_limits(S, pl);
  plan_draw(S, pl);
  raiseWin(S.planwin);
}

// 1420:37EA plan_buttons -- End Production only once every owned planet has
// been seen; Next/Prev Planet only with more than one planet.
export function plan_buttons(S) {
  let owned = 0, flags = 0x2100;
  for (let i = 0; i < 108; i++) {
    if (S.planets[i].owner === S.cur_player) {
      owned++;
      if (!S.planets[i].planned) flags = 0x2000;
    }
  }
  itemSetflags(S.prodwin, 3, flags);
  flags = owned > 1 ? 0x2100 : 0x2000;
  itemSetflags(S.prodwin, 2, flags);
  itemSetflags(S.prodwin, 1, flags);
}

// 1420:1CD6 plan_select -- open the production window on planet pl.
export function plan_select(S, pl) {
  ensureState(S);
  if (S.plan_shown) plan_key(S, 13);
  S.cur_planet = pl;
  if (!S.planets[pl].planned) plan_init(S, pl);
  if (!S.plan_shown) S.plan_shown = 1;
  hook(S, 'page_lists', 1);
  hook(S, 'page_set', 1);
  raiseWin(S.planwin);                 // win_open / win_raise2
  if (S.cmdbar) {                      // the bottom command bar (main.c), if wired
    winSelect(S.cmdbar);
    gotoxy(0x42, S.scr_rows - 1);
    const old_attr = S.cmdbar.attr;
    S.cmdbar.attr = 15;
    winPuts('Turn ' + fmt(S.turn, 3));
    S.cmdbar.attr = old_attr;
  }
  winSelect(S.planwin);
  plan_calc(S, pl);
  plan_buttons(S);
  plan_refresh(S);
  plan_redraw(S, pl);
  hook(S, 'sys_draw', S.planets[pl].star, 0x28, 1, 0x20, 11);
  hook(S, 'sys_mark', pl, 0x28, 1);
  plan_key(S, -1);
}

// 1420:20B8 plan_button -- act on a pressed window button. `choice` is the
// button's item index (0 Advice, 1 Next Planet, 2 Prev Planet, 3 End
// Production), as win_getkey returns. Returns 0 when production has ended, 1
// otherwise. (The caller supplies `choice`; the C read it from win_getkey.)
export function plan_button(S, choice) {
  if (choice < 0) return 1;
  let rc = 1;
  if (choice === 1 || choice === 2) {
    const step = choice === 1 ? -1 : 1;
    let planet = S.cur_planet, found = 0;
    for (let i = 0; i < 108 && !found; i++) {
      planet += step;
      if (planet < 0) planet = 107;
      else if (planet >= 108) planet = 0;
      if (S.planets[planet].owner === S.cur_player) {
        if (S.planets[S.cur_planet].star !== S.planets[planet].star) S.cur_star = S.planets[planet].star;
        plan_select(S, planet);
        plan_rpshow(S);
        found = 1;
      }
    }
  } else if (choice === 3) {
    hook(S, 'sfx_warble');
    plan_end(S);
    hook(S, 'hook_back');
    plan_endturn(S, S.cur_player);
    rc = 0;
    hook(S, 'ev_push', 3, 0, -1);
  } else {                         // Advice (choice 0): let the AI fill the orders
    plan_key(S, 13);
    hook(S, 'ai_produce', S.cur_planet);
    plan_limits(S, S.cur_planet);
    plan_draw(S, S.cur_planet);
    plan_key(S, -1);
    plan_rpshow(S);
  }
  return rc;
}

// 1420:0201 plan_hide.
export function plan_hide(S) {
  if (S.plan_shown) {
    plan_key(S, 13);
    S.plan_shown = 0;
    hook(S, 'wins_close');            // top window (the system report)
    hook(S, 'page_lists', 0);
    hook(S, 'page_set', 0);
    hook(S, 'wins_close');            // the production window
    if (S.planwin) winUnlink(S.planwin);
  }
}

// 1420:3982 plan_begin.
export function plan_begin(S, pl) {
  ensureState(S);
  if (!S.plan_active) S.plan_active = 1;
  else winSelect(S.prodwin);
  plan_select(S, pl);
}

// 1420:39B3 plan_end.
export function plan_end(S) {
  if (S.plan_active) {
    S.plan_active = 0;
    plan_hide(S);
  }
}

// 1420:4061 plan_unmark -- forget which planets have been looked at.
export function plan_unmark(S) {
  ensureState(S);
  for (let i = 1; i < 108; i++) S.planets[i].planned = 0;
}

// Convenience for the shell: the WINDOW to route keys into (or null).
export function planWindow(S) { return S.planwin || null; }

/* ================================================================= *
 *  NON-EXECUTED SELF-TEST (hand traces, Standard rules)             *
 * -----------------------------------------------------------------
 *  plan_svcost (Advanced, mult 1, human player level 0):
 *    soc_env 95 -> cost 4; level 0 < 3 so cost-- -> 3.
 *    (A Veteran, level 3, keeps 4: the `level < 3` test is false.)
 *
 *  planet_turn growth (Standard, owner == orig_owner, soc_env 70):
 *    base growth: 60 < 70 <= 80 -> growth = 1.
 *    change = 70*4/40 - 4 = 280/40(=7) - 4 = 3.  change > 1, spread = 3/2 = 1,
 *    change -= rnd(1)=1 -> change = 2.  growth = 1 + 2 = 3.
 *    If service (say 40) < pop (say 48): growth -= (48-40)/8*3 + 3 = 1*3+3 = 6,
 *    so growth = 3 - 6 = -3; pop_cur -= 3, service -= 3 (service carried over).
 *
 *  plan_set case 1 (industry +5, mult 1, g_costs[0] assumed 2):
 *    d = 5, cost = 1*5*2 = 10; plan_charge spends 10 from rp_avail (or borrows
 *    from the owner's global pool if rp_avail < 10), then plan_calc re-limits.
 *
 *  Preserved bugs:
 *    - plan_produce adds rp_avail to the pool uncapped while rps < 28000, so the
 *      pool can exceed 30000 (feeds the uncapped end-of-turn interest overflow).
 *    - plan_init enters service/PDB/army upkeep from unclamped limits; with a
 *      negative budget (overflowed pool) these go negative (rules.md).
 *    - PLAN.service persists across the turn (service population carried over).
 *    - plan_endturn's nav/ind tech tests read g_cur_player, not `player`.
 *    - plan_limits prints the Ind Tech row without the final y++ (matches C).
 * ================================================================= */
