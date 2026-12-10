// turn.js -- the turn cycle (main.c main loop, turn_begin, turn_end + helpers).
//
// Faithful port of the per-turn structure in reconstruction/src/main.c: each
// turn every player moves once (humans interactively, computer players inline
// via ai.js), then turn_end() runs movement, combat, growth, scoring and the
// end-of-game check. The DOS blocking event loop (human_turn) is replaced by
// the browser's own event model in shell.js; this module provides the
// non-interactive spine the shell drives.
//
// Player type: g_players[].level == 3 is the human (byte-18 bits 6-7 == 0xc0),
// 0..2 are the three computer tiers. (See PORTING.md.)

import { fleets_move, stars_update_seen, fleet_add, star_dir, hex_step } from './fleet.js';
import { starDist } from './core.js';
import { fleets_merge } from './fleetui.js';
import { planet_turn, plan_endturn, planet_kill } from './prod.js';
import { combat_space, combat_planets } from './combat.js';
import * as ai from './ai.js';

function hook(S, name, ...args) {
  const h = S.hooks && S.hooks[name];
  return typeof h === 'function' ? h(S, ...args) : undefined;
}
const T = Math.trunc;

// ---- turn_begin (main.c 0000:...) : pick the next player to move -----------
// Returns the chosen player (1..4), or 0 when all have moved this turn. The
// elaborate map-centering/scoring of the human branch is cosmetic and left to
// the shell; the load-bearing effect is the player order and may_produce.
export function turnBegin(S) {
  for (let i = 1; i < 5; i++) {
    if (!S.players[i].has_moved) {
      S.cur_player = i;
      if (S.resume_player > 0 && i === S.resume_player) S.resume_player = 0;
      else S.players[i].may_produce = S.prod_turn ? 1 : 0;
      return i;
    }
  }
  S.cur_player = 0;
  return 0;
}

// ---- a computer player's whole turn (main.c main-loop AI branch) -----------
export function runAiPlayer(S, p) {
  S.cur_player = p;
  if (S.prod_turn) { ai.ai_production(S, p); plan_endturn(S, p); }
  ai.ai_turn(S, p);
  ai.ai_scouts(S, p);
  fleets_merge(S, p);
  ai.ai_fleets(S, p);
  fleets_merge(S, p);
  hook(S, 'ai_done');
}

// ---- novas (main.c) : the nova lifecycle (Novas option) --------------------
export function novas(S) {
  const rnd = (n) => S.rng.rnd(n);
  if (S.nova_timer === undefined) S.nova_timer = 0;
  let cand = -1, nnovas = 0;
  for (let s = 0; s < 54; s++) {
    if (S.stars[s].nova === 1) cand = s;
    else if (S.stars[s].nova === 2) nnovas++;
  }
  if (cand > -1) {
    const chance = T(S.turn / 10) + (6 - S.nova_timer) * 5 + 8;
    if (rnd(100) < chance) {
      hook(S, 'map_goto', cand, 0);
      S.stars[cand].nova = 2;
      hook(S, 'map_draw', 0, 0);
      hook(S, 'sfx_growl');
      const st = S.stars[cand];
      for (let plx = st.first_planet; plx < st.first_planet + st.nplanets; plx++) {
        planet_kill(S, plx);
        S.planets[plx].ind_max = 0;
        S.planets[plx].pop_max = 0;
        S.planets[plx].planet_env = 0;
      }
      st.nplanets = 0; st.first_planet = 0;
      for (let pv = 1; pv < 5; pv++)
        if (S.starfleet[cand][pv] > 0) { S.fleets[S.starfleet[cand][pv]].owner = 0; S.starfleet[cand][pv] = 0; }
      S.nova_timer = 0;
    } else {
      if (rnd(100) < (6 - S.nova_timer) * 5 + 10) {
        // sic: `g_stars[cand].nova == 0;` in the C is a no-op comparison.
        S.nova_timer = 0;
      } else {
        S.nova_timer--;
      }
    }
  }
  let s;
  do { s = rnd(54) - 1; } while (S.stars[s].nova === 2);
  let chance = T(S.turn / 10);
  const st = S.stars[s];
  for (let plx = st.first_planet; plx > 0 && plx < st.first_planet + st.nplanets; plx++)
    if (S.players[S.planets[plx].owner].tech_ship > 1) chance += T(S.turn / 10) + 10;
  if (rnd(100) < chance) { S.stars[s].nova = 1; S.nova_timer = 5; }
}

// ---- vp_vary (main.c) : at game end, re-weight the human's VP to its best ---
export function vp_vary(S) {
  let best = 0, human = 0;
  for (let px = 1; px < 5; px++) {
    const P = S.players[px];
    const points = T(P.w_bat * P.battles / 2) + T(P.w_con * P.conquest / 2)
      + T(P.w_des * P.destruct / 2) + T(P.w_dev * P.develop / 2);
    if (points > best) { best = points; human = (P.level === 3) ? 1 : 0; }
  }
  if (!human) return;
  let found = 0;
  const CP = S.players[S.cur_player];
  for (let px = 1; px < 5; px++)
    for (let wdev = 1; wdev < 5; wdev++)
      for (let wbat = 1; wbat < 5; wbat++)
        for (let wdess = 1; wdess < 5; wdess++)
          for (let wconp = 1; wconp < 5; wconp++)
            if (wconp + wdess + wbat + wdev === 8 && (S.rng.rnd(4) > 3 || !found)) {
              const points = T(CP.develop * wdev / 2) + T(CP.battles * wbat / 2)
                + T(CP.conquest * wconp / 2) + T(CP.destruct * wdess / 2);
              if (points > best) { best = points; CP.w_dev = wdev; CP.w_bat = wbat; CP.w_con = wconp; CP.w_des = wdess; }
            }
}

// ---- xenophobes (main.c xeno_turn / xeno_move, Xenophobes option) ----------
// NOTE the deliberate axis swap: a xenophobe's .x is the 34-column axis and .y
// the 23-row axis (opposite of a STAR), and g_grid is [x][y] == [col][row].
// The original passes the xenophobe to star_dist/star_dir, which expect a
// star's {x=row, y=col}; that (quirk and all) is preserved verbatim.
function ensureXeno(S) {
  if (!S.xeno) S.xeno = [{ y: 0, x: 0, on: 0 }, { y: 0, x: 0, on: 0 }];
}
export function xeno_move(S, i) {
  const rnd = (n) => S.rng.rnd(n);
  const X = S.xeno[i];
  const here = S.grid[X.x][X.y];
  let hi_score = 0, dest = rnd(54) - 1;
  for (let sp = 0; sp < 54; sp++) {
    if (sp === here) continue;
    let score = rnd(5) - T(starDist(S, X, S.stars[sp]) / 3) + 2;
    const st = S.stars[sp];
    if (st.nplanets > 0)
      for (let plv = st.first_planet; plv < st.first_planet + st.nplanets; plv++)
        if (S.planets[plv].owner > 0) { score += 2; }
    for (let j = 0; j < 2; j++)
      if (st.x === S.xeno[j].y && st.y === S.xeno[j].x && X.on) score = 0;
    if (score > hi_score) { hi_score = score; dest = sp; }
  }
  for (let k = 0, moved = 0; k < 12 && !moved; k++) {
    hex_step(S, X, star_dir(S, X, S.stars[dest]));
    if (S.grid[X.x][X.y] > -1 && S.grid[X.x][X.y] < 54) moved = 1;
  }
  hook(S, 'map_draw', 0, 0);
}
export function xeno_turn(S) {
  ensureXeno(S);
  const rnd = (n) => S.rng.rnd(n);
  for (let i = 0; i < 2; i++) {
    const X = S.xeno[i];
    if (X.on) {
      if (rnd(100) < 15) X.on = 0;
      else if (S.grid[X.x][X.y] <= -1 || S.grid[X.x][X.y] >= 54 || rnd(10) > 6) xeno_move(S, i);
    } else if (rnd(100) < 15) {
      X.on = 1; X.y = rnd(23) - 1; X.x = rnd(34) - 1;
    }
  }
  hook(S, 'map_draw', 0, 0);
}

// ---- turn_end (main.c 0000:...) : resolve the whole turn --------------------
export async function turnEnd(S) {
  const opt = S.options;
  // tutorial: redirect player 2's early task force (star 34 -> 35)
  if (opt[0] && S.turn < 4)
    for (let j = 1; j < 108; j++)
      if (S.fleets[j].owner === 2 && S.fleets[j].dest === 34) S.fleets[j].dest = 35;

  fleets_move(S);
  for (let p = 1; p < 5; p++) fleets_merge(S, p);

  for (let i = 0; i < 108; i++)
    if (S.planets[i].pop_cur > 0) {
      planet_turn(S, i);
      if (opt[0] && S.planets[i].owner === 2) {
        if (S.turn === 6) S.planets[i].pdbs = 20;
        else if (S.turn === 7) S.fleets[S.starfleet[S.planets[i].star][2]].ships[2] = 4;
      }
    }
  if (opt[0]) {
    if (S.turn === 4) S.players[1].rps += 21;
    else if (S.turn === 5) { fleet_add(S, 4, 3, 1, 0, 0, 0, 0, 0, 1); fleet_add(S, 4, 4, 0, 0, 1, 0, 0, 0, 1); }
    else if (S.turn === 6) { S.players[1].rps += 14; if (S.starfleet[38][2] > 0) { S.fleets[S.starfleet[38][2]].owner = 0; S.starfleet[38][2] = 0; } }
    else if (S.turn === 8) { if (S.starfleet[34][2] > 0) { S.fleets[S.starfleet[34][2]].owner = 0; S.starfleet[34][2] = 0; } }
  }

  await combat_space(S);
  for (let p = 1; p < 5; p++) fleets_merge(S, p);
  stars_update_seen(S);
  await combat_planets(S);
  for (let p = 1; p < 5; p++) fleets_merge(S, p);
  S.show_fleets = 0;
  S.cur_player = 0;
  if (opt[1]) novas(S);
  if (opt[3]) xeno_turn(S);             // xenophobes (Xenophobes option)

  for (let i = 0; i < 108; i++) {
    const P = S.planets[i];
    if (P.owner > 0) {
      if (P.owner === P.orig_owner)
        S.players[P.owner].develop += T((P.pop_cur + P.industry) / 16);
      else
        S.players[P.owner].conquest += T(P.pop_cur / 4) + T(P.industry / 8) + T(P.pdbs / 16);
    }
  }

  let sum = 0;
  for (let p = 1; p < 5; p++) {
    const P = S.players[p];
    P.has_moved = 0;
    fleets_merge(S, p);
    sum += T(P.w_bat * P.battles / 2) + T(P.w_con * P.conquest / 2) + T(P.w_des * P.destruct / 2) + T(P.w_dev * P.develop / 2);
    if (opt[9] && P.level === 1) P.rps += 200;              // (flags&0xc0)==0x80
    if (opt[10] && (P.level === 2 || P.level === 1)) P.rps += 50; // ==0x40||==0x80
    if (!opt[10]) P.rps += T(P.rps / 16);                   // standard interest
  }

  let owp = 0;
  if (S.turn >= S.game_len) { S.game_over = 1; owp = 0; if (opt[11]) vp_vary(S); }
  let best_p = 0, best = 0;
  if (((S.turn > 15 && !opt[10]) || S.turn > 25))
    for (let p = 1; p < 5; p++) {
      const P = S.players[p];
      const vp = T(P.w_bat * P.battles / 2) + T(P.w_con * P.conquest / 2) + T(P.w_des * P.destruct / 2) + T(P.w_dev * P.develop / 2);
      if (vp > best) { best_p = p; best = vp; }
      if (sum - vp < vp && S.ovw_check) { S.game_over = 1; owp = 1; }
    }
  if (S.game_over) hook(S, 'game_over', owp, best_p);

  S.prod_turn = S.prod_turn ? 0 : 1;
  S.turn++;
}
