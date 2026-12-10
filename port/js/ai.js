// ai.js -- computer players: scouting, fleet orders, production.
// Ported function-for-function from reconstruction/src/ai.c (segment 0A4C),
// reconstructed from RFTS.EXE v3.01 (image 0x0A4CD-0x0F95F).
//
// Porting contract (see PORTING.md and core.js): every exported function takes
// the mutable state `S` first. C globals map to fields of S with the SAME names
// the sibling modules use:
//   g_fleets      -> S.fleets          g_stars       -> S.stars
//   g_planets     -> S.planets         g_players     -> S.players
//   g_ai          -> S.ai              g_starfleet   -> S.starfleet
//   g_starclass   -> S.starclass       g_combat      -> S.combat (combat.js)
//   g_plans       -> S.plans (prod.js) g_m*/g_c*     -> S.plim.*  (prod.js)
//   g_advanced    -> S.options[10]     g_options[0]  -> S.options[0] (tutorial)
//   g_tf_setup    -> S.options[6]      g_turn        -> S.turn
//   g_prod_turn   -> S.prod_turn       g_cur_planet  -> S.cur_planet
//
// Globals not present on the shared state are created lazily by ensureAiState():
//   g_speed_transports -> S.speed_transports   (see note (B) below)
//   g_early_attacker   -> S.early_attacker      (DGROUP:1FA0)
//   g_ai_col_ordered   -> S.ai_col_ordered[5]   (DGROUP:5880)
//
// Integration contract (matches the C's reliance on g_cur_player): the caller
// must set S.cur_player = p before ai_production/ai_turn, because prod.js's
// plan_calc computes the RP budget from S.players[S.cur_player].rps -- exactly
// as prod.c reads g_players[g_cur_player].rps. ai.c itself never sets it.
//
// Logic that IS ported in sibling modules is imported and called directly.
// Rendering / sound / fleet-window / main.c helpers that are NOT ported are
// reached through S.hooks (optional no-ops). Hooks used (all no-ops if absent):
//   'view_refresh'  (fleet.c 043D:0CF7) -- repaint the map after AI moves.
//   'idle_hook'     (map.c   12DD:05C1) -- per-iteration idle/twinkle poll.
//   'sfx_call'      (sfx.c   12A1:0070) -- "attack launched" sound.
//   'sfx_steps'     (sfx.c   12A1:0079) -- "troops landed" sound (non-advanced).
// player_at (main.c 0000:2347) is pure logic essential to AI decisions, so it
// is reproduced locally (playerAt) rather than routed through a no-op hook --
// the same choice fleet.js made for in_range's player_at.

import { starDist } from './core.js';
import { fleet_new, in_range } from './fleet.js';
import { plan_init, plan_calc, plan_set } from './prod.js';
import { planet_attack, invade, ensureCombatState } from './combat.js';

// --------------------------------------------------------------------------
// Lazily-created globals and small helpers.
// --------------------------------------------------------------------------
export function ensureAiState(S) {
  // (B) g_speed_transports (DGROUP:2D6A) is declared in main.c but never
  // assigned anywhere in the reconstruction. The real game sets it to the
  // transport speed; ai.c divides by it, so a 0 default would divide by zero.
  // We default it to S.speed[1] (the transport speed, 5) -- documented in the
  // report as the one value we supply that the C leaves to the real binary.
  if (S.speed_transports === undefined)
    S.speed_transports = (S.speed && S.speed[1]) || 5;
  if (S.early_attacker === undefined) S.early_attacker = 0;      // g_early_attacker
  if (!S.ai_col_ordered) S.ai_col_ordered = [0, 0, 0, 0, 0];     // g_ai_col_ordered[5]
  return S;
}

function hook(S, name, ...args) {
  const h = S.hooks && S.hooks[name];
  if (h) return h(S, ...args);
  return undefined;
}

// SIT (ai_assess / ai_home_score scratch). The C leaves this on the stack
// uninitialised; we zero every field so reads of atk_pl/col_pl/home_pl that
// the C only guards behind their *_v scores are deterministic (value 0).
function newSit() {
  return {
    weak: 0, growing: 0, grown: 0, conquered: 0,
    atk_pl: 0, atk_v: 0, atk_def: 0, col_pl: 0, col_v: 0,
    home_v: 0, home_pl: 0,
  };
}

// player_at (main.c 0000:2347) -- out[0]=fleet_at (p has an idle fleet at star
// s), out[1]=world_at (p owns a planet at s). Reproduced locally (see header).
// Callers below map the C's &first/&second argument order to .fleet_at/.world_at.
function playerAt(S, p, s) {
  const fleet_at = S.starfleet[s][p] > 0 ? 1 : 0;
  let world_at = 0;
  const star = S.stars[s];
  for (let i = 0; i < star.nplanets; i++)
    if (S.planets[star.first_planet + i].owner === p) world_at = 1;
  return { fleet_at, world_at };
}

const T = Math.trunc; // C `int` division truncates toward zero.

// --------------------------------------------------------------------------
// 0A4C:000D ai_scouts -- send each idle scout of player p, one ship at a time,
// to the most promising unexplored star.
// --------------------------------------------------------------------------
export function ai_scouts(S, p) {
  ensureAiState(S);
  const rnd = (n) => S.rng.rnd(n);
  if (S.options[10]) {
    ai_scouts10(S, p);
  } else {
    for (let fl = 1; fl < 108; fl++) {
      const F = S.fleets[fl];
      if (F.owner === p && F.ships[0] > 0 && F.state === 0) {
        for (let k = 0; k < F.ships[0]; k++) {
          const scout = fleet_new(S, F.star, p, 1, 0, 0, 0, 0, 0);
          let goal = rnd(54) - 1;
          let best_val = 1;
          let cur_s = 0;
          do {
            let score = 0;
            const star = S.stars[cur_s];
            if (star.nova === 0 && F.star !== cur_s && !star.seen[p]) {
              hook(S, 'idle_hook');
              score = 30 - starDist(F, star);           // star_dist(&g_fleets[fl].x, &g_stars[cur_s])
              if (S.starclass[cur_s] === 2) score += 2;
              if (score > best_val) {
                let found = 0;
                let js = 1;
                do {
                  if (found) break;
                  if (S.fleets[js].owner === p && S.fleets[js].dest === cur_s && S.fleets[js].state > 0) {
                    found = 1;
                    score = 0;
                  }
                } while (++js < 108);
                if (!found && (!S.options[6] || S.turn >= 6)) {  // !g_tf_setup || g_turn>=6
                  let min_dist = 50;
                  let j2 = 0;
                  do {
                    if (S.planets[j2].owner === p) {
                      const dist = starDist(S.stars[cur_s], S.stars[S.planets[j2].star]);
                      if (dist < min_dist) min_dist = dist;
                    }
                  } while (++j2 < 108);
                  score -= T(min_dist * 2 / S.speed_transports);
                }
              }
            }
            if (score > best_val) {
              best_val = score;
              goal = cur_s;
            }
          } while (++cur_s < 54);
          S.fleets[scout].dest = goal;
          S.fleets[scout].state = 1;
        }
        F.ships[0] = 0;
      }
    }
  }
  hook(S, 'view_refresh');
}

// --------------------------------------------------------------------------
// 0A4C:025E ai_scouts10 -- option 10: pick up to four unexplored stars in
// range, ranked by a random score (+1 for class 2), and send the nearest idle
// ship of type 2 (Mark 1) to each.
// --------------------------------------------------------------------------
export function ai_scouts10(S, p) {
  ensureAiState(S);
  const rnd = (n) => S.rng.rnd(n);
  const goals = [-1, -1, -1, -1];
  const vals = [0, 0, 0, 0];
  let s = 0;
  do {
    const star = S.stars[s];
    if (!star.seen[p] && star.nova < 2) {
      hook(S, 'idle_hook');
      if (in_range(S, s, p)) {
        let interest = rnd(3);
        if (S.starclass[s] === 2) interest++;
        for (let i = 0; i < 4; i++) {
          if (vals[i] < interest) {
            for (let idx = 3; idx > i; idx--) {
              goals[idx] = goals[idx - 1];
              vals[idx] = vals[idx - 1];
            }
            goals[i] = s;
            vals[i] = interest;
            i = 4; // break out (C sets i=4; the for-increment then exits)
          }
        }
      }
    }
  } while (++s < 54);
  let i = 0;
  do {
    if (goals[i] <= -1) break;
    s = goals[i];
    let nearest_f = 0;
    let min_dist = 999;
    let fs = 1;
    do {
      hook(S, 'idle_hook');
      const F = S.fleets[fs];
      if (F.owner === p && F.ships[2] > 0 && F.state === 0) {
        const dist = starDist(S.stars[s], S.stars[F.star]);
        if (dist < min_dist) {
          nearest_f = fs;
          min_dist = dist;
        }
      }
    } while (++fs < 108);
    if (!nearest_f) {
      i = 4;
    } else {
      S.fleets[nearest_f].ships[2]--;
      const newf = fleet_new(S, S.fleets[nearest_f].star, p, 0, 0, 1, 0, 0, 0);
      S.fleets[newf].dest = s;
      S.fleets[newf].state = 1;
    }
  } while (++i < 4);
  hook(S, 'view_refresh');
}

// --------------------------------------------------------------------------
// 0A4C:0449 ai_turn -- one turn of computer player p: count its ships, decide
// between attack, build-up and waiting, and set the tech levels it aims for.
// --------------------------------------------------------------------------
export function ai_turn(S, p) {
  ensureAiState(S);
  const rnd = (n) => S.rng.rnd(n);
  const adv = S.options[10];
  const A = S.ai[p];
  const sit = newSit();

  ai_grudge(S, p);
  A.ships = 0;
  let i = 1;
  do {
    if (S.fleets[i].owner === p) {
      if (adv) A.ships += S.fleets[i].ships[2];
      else A.ships += S.fleets[i].ships[0];
    }
  } while (++i < 108);

  if (S.stars[A.target].nova) {
    A.wait = 0;
    A.wait2 = 0;
    A.mode = 0;
  }

  if (A.wait > 0) {
    A.wait--;
    ai_home_score(S, sit, p);
    if (!S.options[0]) {
      let enemy_str = 0;
      let other_p = 1;
      do {
        const ii = S.starfleet[A.base][other_p];
        if (other_p !== p && ii > 0)
          enemy_str += S.fleets[ii].ships[2] * 4 + S.fleets[ii].ships[3] * 6
            + S.fleets[ii].ships[4] * 10 + S.fleets[ii].ships[5] * 20;
      } while (++other_p < 5);
      if (enemy_str > 12 || S.stars[A.base].nova) ai_pick_base(S, p);
    }
  } else if (A.wait2 > 0) {
    A.wait2--;
    ai_home_score(S, sit, p);
  } else {
    if (p === S.early_attacker) S.early_attacker = 0;
    ai_assess(S, sit, p);
    if (sit.col_v < 2 && S.turn < 10) A.tech_focus = 2;
    if (sit.weak + T(sit.growing / 2) >= sit.grown && !S.options[0]) A.thrift = 1;
    else A.thrift = 0;
    if (sit.col_v > 1) {
      if (S.turn < 10) {
        if (S.options[6] && sit.grown < 1) sit.col_v += 10;   // g_tf_setup
        else sit.col_v -= 10;
      } else if (S.turn > 20) {
        if (sit.grown + sit.weak + sit.growing < 5) sit.col_v += rnd(5) + 5;
      } else sit.col_v += 5;
      if (sit.weak + sit.growing === 0) sit.col_v += rnd(5) + 5;
      else if (sit.weak + sit.growing >= sit.grown) sit.col_v -= rnd(5) + sit.weak + sit.growing;
      if (adv && S.players[p].rps < 100) sit.col_v -= 5;
    } else if (adv) A.tech_focus = 2;
    if (sit.atk_v > 1) {
      if (S.turn > 20) sit.atk_v += 5;
      if (sit.weak + sit.growing >= sit.grown) sit.atk_v -= rnd(5) + 2;
      if (sit.weak + sit.growing + sit.grown <= sit.conquered) {
        sit.atk_v -= rnd(5);
        if (adv) sit.atk_v -= 5;
      }
      if (S.players[p].rps > 5000) sit.atk_v += 15;
    }
    if ((S.turn > 9 || !S.early_attacker) && rnd(30) <= sit.atk_v) {
      A.wait = rnd(3) + 4;
      A.wait2 = 0;
      A.mode = 2;
      A.target = S.planets[sit.atk_pl].star;
      A.atk_need = sit.atk_def;
      ai_pick_base(S, p);
      if (S.turn < 10) S.early_attacker = p;
    } else if (rnd(30) <= sit.col_v) {
      A.mode = 1;
      A.target = S.planets[sit.col_pl].star;
      A.wait2 = rnd(3) + 2;
      A.wait = 0;
    } else {
      A.mode = 0;
      A.wait2 = 0;
      A.wait = 0;
    }
  }

  if (rnd(10) < sit.home_v) {
    if (S.planets[sit.home_pl].star < 0 || S.planets[sit.home_pl].star >= 54)
      A.homebase = S.players[p].home;
    else A.homebase = S.planets[sit.home_pl].star;
  } else {
    // C: `else if (player_at(&fleet_at,&world_at,p,homebase), !fleet_at)`
    const r = playerAt(S, p, A.homebase);
    if (!r.fleet_at) {
      if (S.planets[sit.home_pl].star < 0 || S.planets[sit.home_pl].star >= 54)
        A.homebase = S.players[p].home;
      else A.homebase = S.planets[sit.home_pl].star;
    }
  }

  A.lv_ship = S.players[p].tech_ship;
  if (S.turn > 80) A.lv_ship = 3;
  else if (S.turn > 40 && A.lv_ship < 2) A.lv_ship = 2;
  else if (S.turn > 15 && A.lv_ship < 1) A.lv_ship = 1;
  A.lv_r = S.players[p].tech_r;
  A.lv_i = S.players[p].tech_i;
  if (adv) {
    if (S.turn > 80) {
      A.lv_r = 3;
      A.lv_i = 3;
    } else if (S.turn > 40) {
      if (A.lv_r < 2) A.lv_r = 2;
      if (A.lv_i < 2) A.lv_i = 2;
    } else if (S.turn > 15) {
      if (A.lv_r < 1) A.lv_r = 1;
      if (A.lv_i < 2) A.lv_i = 2;
    } else if (A.lv_i < 1) A.lv_i = 1;
    if (rnd(3) > 2) {
      // PRESERVED-BUG: lv_ship/lv_r/lv_i are 2-bit unsigned bitfields in C, so a
      // decrement of 0 wraps to 3. We mask `& 3` to reproduce that wrap.
      switch (A.tech_focus) {
        case 1:
          A.lv_ship = 3;
          A.lv_r = (A.lv_r - 1) & 3;
          A.lv_i = (A.lv_i - 1) & 3;
          break;
        case 2:
          A.lv_r = 3;
          A.lv_ship = (A.lv_ship - 1) & 3;
          A.lv_i = (A.lv_i - 1) & 3;
          break;
        case 3:
          A.lv_i = 3;
          A.lv_ship = (A.lv_ship - 1) & 3;
          A.lv_r = (A.lv_r - 1) & 3;
          break;
      }
    }
  }
}

// --------------------------------------------------------------------------
// 0A4C:0BF1 ai_home_score -- while waiting: pick the own planet best suited as
// a base (sit.home_pl, sit.home_v).
// --------------------------------------------------------------------------
export function ai_home_score(S, sit, p) {
  ensureAiState(S);
  const rnd = (n) => S.rng.rnd(n);
  const adv = S.options[10];
  let last = 0;
  sit.home_v = 0;
  let i = 0;
  do {
    const P = S.planets[i];
    if (P.owner === p) {
      let worth = T(P.ind_max / 10) + rnd(3);
      if (adv) worth += (3 - P.klass) * 2;
      let rival = 1;
      do {
        if (rival !== p) {
          const r = playerAt(S, rival, P.star);   // &fleet_at, &world_at
          if (r.world_at) worth += rnd(5) + 5;
          if (r.fleet_at) worth += rnd(10) + 5;
        }
      } while (++rival < 5);
      if (P.orig_owner !== p) {
        if (adv) {
          if (P.armies * 2 < P.pop_cur) worth += P.armies + rnd(5) + 10;
        } else if (P.pdbs * 2 < P.pop_cur) worth += P.pdbs + rnd(5) + 10;
        if (P.star === S.ai[p].target) worth += rnd(5) + 2;
      } else if ((P.industry < 10 || P.soc_env < 40) && P.pop_cur > 5 && P.pop_cur < 20) {
        worth += T(P.ind_max / 2) + rnd(5);
      }
      if (S.stars[P.star].nova) worth = 0;
      // sic: C has `if (P.star == g_ai[p].homebase) last = last;` -- the store
      // is dropped (a no-op), the load kept; reproduced as this comment.
      last = worth;
      if (sit.home_v < last) {
        sit.home_v = last;
        sit.home_pl = i;
      }
    }
  } while (++i < 108);
  sit.home_v -= last;
  if (last < 1 && sit.home_v < 1) {
    sit.home_v = 999;
    sit.home_pl = S.stars[S.players[p].home].first_planet;
    let f = 1;
    do {
      // NOTE (C quirk): home_pl is set to a *star* index here though elsewhere
      // it is a *planet* index; ai_turn then does g_planets[home_pl].star.
      if (S.fleets[f].owner === p && S.fleets[f].state !== 2) sit.home_pl = S.fleets[f].star;
    } while (++f < 108);
  }
}

// --------------------------------------------------------------------------
// 0A4C:0E71 ai_assess -- size up the galaxy for player p: count own planets by
// state and score every planet as a base, a target or a colony.
// --------------------------------------------------------------------------
export function ai_assess(S, sit, p) {
  ensureAiState(S);
  const rnd = (n) => S.rng.rnd(n);
  const adv = S.options[10];
  const opt0 = S.options[0];
  sit.weak = 0;
  sit.growing = 0;
  sit.grown = 0;
  sit.conquered = 0;
  sit.atk_v = 0;
  sit.atk_def = 0;
  sit.col_v = 0;
  sit.home_v = 0;
  let last = 0;
  let i = 0;
  do {
    const P = S.planets[i];
    if (P.owner === p) {
      let val = T(P.ind_max / 10) + rnd(3);
      if (adv) val += (3 - P.klass) * 2;
      let other_p = 1;
      do {
        if (other_p !== p) {
          const r = playerAt(S, other_p, P.star);   // &as(fleet), &bs(world)
          if (r.world_at) val += rnd(5) + 5;         // if (bs)
          if (r.fleet_at) val += rnd(10) + 5;        // if (as)
        }
      } while (++other_p < 5);
      if (P.orig_owner !== p) {
        sit.conquered++;
        if (P.pdbs * 2 < P.pop_cur) val += P.pdbs + rnd(5) + 10;
        if (P.star === S.ai[p].target) val += rnd(5) + 2;
      } else if (P.industry < 10 || P.soc_env < 40) {
        sit.weak++;
        if (P.pop_cur > 5 && P.pop_cur < 20) val += T(P.ind_max / 2) + rnd(5);
      } else if (P.ind_max - P.industry > 5 && P.industry < 50) {
        sit.growing++;
      } else {
        sit.grown++;
      }
      if (S.stars[P.star].nova) {
        val = 0;
        if (S.ai[p].homebase === P.star) last = 0;
      }
      // sic: `if (P.star == g_ai[p].homebase) last = last;` -- no-op (store dropped)
      last = val;
      if (sit.home_v < last) {
        sit.home_v = last;
        sit.home_pl = i;
      }
    } else if (S.stars[P.star].seen[p]) {
      if (adv && !in_range(S, P.star, p)) continue;
      if (P.owner > 0) {
        let grudge_v = S.ai[p].grudge[P.owner];
        if (grudge_v > 10 && !opt0) grudge_v = 10;
        else if (grudge_v > 8 && opt0) grudge_v = 8;
        let val = T((P.industry - P.pdbs) / 10) + rnd(5) + grudge_v;
        if (adv) val += (3 - P.klass) * 2;
        if (P.orig_owner === p) {
          val += grudge_v + 2;
          if (S.players[P.owner].level === 3) val += 2;
        } else if (S.players[P.orig_owner].level !== 3 && S.players[P.owner].level === 3) {
          val += 4;
        } else if (S.players[P.orig_owner].level === 3 && S.players[P.owner].level !== 3
            && S.players[p].level === 2) {
          val = 0;
        } else if (S.players[P.owner].level === 3 && !opt0) {
          val += 4;
        }
        const r = playerAt(S, p, P.star);            // &bs(fleet), &as(world)
        if (r.world_at) val += 2;                     // if (as)
        let other_p = 1;
        do {
          if (other_p !== p && S.ai[other_p].wait > 1 && P.star === S.ai[other_p].target && !opt0)
            val -= 10;
        } while (++other_p < 5);
        if (S.stars[P.star].nova) val = 0;
        if (sit.atk_v < val) {
          if (adv && !in_range(S, P.star, p)) continue;
          sit.atk_v = val;
          sit.atk_pl = i;
          if (S.players[P.owner].tech_ship === 0) sit.atk_def = P.pdbs * 4;
          else if (S.players[P.owner].tech_ship === 1) sit.atk_def = P.pdbs * 6;
          else sit.atk_def = P.pdbs * 10;
        }
      } else {
        let val;
        if (adv) {
          val = T(P.ind_max / 20) + T(P.planet_env / 20) + rnd(5);
          if (P.planet_env < 20) val -= 5;
          if (adv) val += (3 - P.klass) * 2;
          if (P.pop_max > 50) val += 3;
          else if (P.pop_max > 10) val += 6;
          else val--;
          if (P.planet_env < 35) val -= 6;
        } else {
          val = T(P.ind_max / 10) + T(P.pop_max / 16) + T(P.planet_env / 20) + rnd(5);
          if (P.planet_env < 30) val -= 5;
        }
        const r = playerAt(S, p, P.star);            // &bs(fleet), &as(world)
        if (r.world_at) val += 2;                     // if (as)
        if (S.turn < 40 && P.ind_max < 35 && S.players[p].level > 0) val = 0;
        if (P.star === S.ai[p].target) val -= 5;
        if (S.stars[P.star].nova) val = 0;
        let other_p = 1;
        do {
          if (val <= 0) break;
          if (other_p !== p) {
            const r2 = playerAt(S, other_p, P.star);  // &bs(fleet), &as(world)
            if (r2.world_at && !opt0) val = 0;         // if (as && !g_options[0])
          }
        } while (++other_p < 5);
        if (sit.col_v < val) {
          if (adv) val -= T(ai_near_human(S, i) / 5) + T(ai_near_own(S, i, p) / 8) + 2;
          else val -= T(ai_near_own(S, i, p) / 5);
        }
        if (sit.col_v < val) {
          if (adv && !in_range(S, P.star, p)) continue;
          sit.col_v = val;
          sit.col_pl = i;
        }
      }
    }
  } while (++i < 108);
  sit.home_v -= last;
}

// --------------------------------------------------------------------------
// 0A4C:166A ai_hit -- player `attacker` took planet `pl` from `victim`: victim
// holds a grudge worth the planet and goes on the attack.
// --------------------------------------------------------------------------
export function ai_hit(S, attacker, victim, pl) {
  ensureAiState(S);
  const P = S.planets[pl];
  S.ai[victim].grudge[attacker] += T(P.industry / 10) + T(P.ind_max / 25);
  if (S.players[attacker].level === 3) S.ai[victim].grudge[attacker] += 2;
  S.ai[victim].wait = 0;
  S.ai[victim].wait2 = 0;
  S.ai[victim].mode = 2;
}

// --------------------------------------------------------------------------
// 0A4C:16E6 ai_production -- production orders for all planets of player p:
// first the ones still building up industry (k==0), then the rest (k==1).
// --------------------------------------------------------------------------
export function ai_production(S, p) {
  ensureAiState(S);
  let k = 0;
  do {
    let i = 0;
    do {
      const P = S.planets[i];
      if (P.owner === p) {
        hook(S, 'idle_hook');
        if ((k === 0 && P.ind_max - 5 > P.industry) || (k === 1 && P.ind_max - 5 <= P.industry))
          ai_produce(S, i);
      }
    } while (++i < 108);
  } while (++k < 2);
  S.players[p].may_produce = 0;
}

// --------------------------------------------------------------------------
// 0A4C:1777 ai_produce -- raise planet pl's production orders step by step
// toward what ai_want asks for, as far as the limits allow.
// --------------------------------------------------------------------------
export function ai_produce(S, pl) {
  ensureAiState(S);
  const adv = S.options[10];
  S.cur_planet = pl;
  if (!S.planets[pl].planned) plan_init(S, pl);
  const w = {};
  ai_want(S, pl, w);        // calls plan_calc -> fills S.plim
  const O = S.plans[pl];
  const L = S.plim;
  const owner = S.planets[pl].owner;
  let grew = 1;
  do {
    grew = 0;
    if (O.service !== w.service) {
      if (w.service > L.msvc) w.service = L.msvc;
      plan_set(S, 4, O.service, w.service);
      grew = 1;
    }
    if (adv) {
      if (w.explorers > O.ships[2] && L.mmk1 > O.ships[2]) {
        plan_set(S, 11, O.ships[2], O.ships[2] + 1);
        S.ai[owner].ships++;
        grew = 1;
      }
    } else {
      while (w.explorers > O.ships[1] && L.msct > O.ships[1]) {
        plan_set(S, 10, O.ships[1], O.ships[1] + 1);
        S.ai[owner].ships++;
        grew = 1;
      }
    }
    if (w.industry > O.industry && L.mind > O.industry) {
      let newlev = O.industry + 10;
      if (newlev > L.mind) newlev = L.mind;
      plan_set(S, 1, O.industry, newlev);
      grew = 1;
    }
    if (w.colonists > O.ships[0] && L.mcol > O.ships[0]) {
      let newlev = O.ships[0] + 10;
      if (newlev > L.mcol) newlev = L.mcol;
      plan_set(S, 9, O.ships[0], newlev);
      S.ai_col_ordered[owner] += newlev;
      grew = 1;
    }
    if (w.pdb > O.pdb_new && L.mpdn > O.pdb_new) {
      let newlev;
      if (adv && S.turn > 20) {
        newlev = O.pdb_new + 2;
        if (newlev > L.mpdn) newlev = L.mpdn;
      } else newlev = O.pdb_new + 1;
      plan_set(S, 6, O.pdb_new, newlev);
      grew = 1;
    }
    if (w.army > O.army_new && L.marn > O.army_new) {
      const newlev = O.army_new + 1;
      plan_set(S, 8, O.army_new, newlev);
      grew = 1;
    }
    if (w.social > O.social && L.msoc > O.social) {
      let newlev = O.social + 2;
      if (newlev > L.msoc) newlev = L.msoc;
      plan_set(S, 2, O.social, newlev);
      grew = 1;
    }
    if (w.envir > O.envir && L.menv > O.envir) {
      const newlev = O.envir + 1;
      plan_set(S, 3, O.envir, newlev);
      grew = 1;
    }
    if (w.ship_tech > O.ship_tech && L.mstc > O.ship_tech) {
      let newlev = O.ship_tech + 10;
      if (newlev > L.mstc) newlev = L.mstc;
      plan_set(S, 15, O.ship_tech, newlev);
      grew = 1;
    }
    if (w.nav_tech > O.nav_tech && L.mntc > O.nav_tech) {
      let newlev = O.nav_tech + 10;
      if (newlev > L.mntc) newlev = L.mntc;
      plan_set(S, 16, O.nav_tech, newlev);
      grew = 1;
    }
    if (w.ind_tech > O.ind_tech && L.mitc > O.ind_tech) {
      let newlev = O.ind_tech + 10;
      if (newlev > L.mitc) newlev = L.mitc;
      plan_set(S, 17, O.ind_tech, newlev);
      grew = 1;
    }
    let more = 1;
    let k = 0;
    do {
      if (!more) break;
      more = 0;
      if (w.warships > 0) {
        w.warships--;
        if (L.mmk4 > O.ships[5]) { plan_set(S, 14, O.ships[5], O.ships[5] + 1); grew = 1; more = 1; }
        else if (L.mmk3 > O.ships[4]) { plan_set(S, 13, O.ships[4], O.ships[4] + 1); grew = 1; more = 1; }
        else if (L.mmk2 > O.ships[3]) { plan_set(S, 12, O.ships[3], O.ships[3] + 1); grew = 1; more = 1; }
        else if (L.mmk1 > O.ships[2]) { plan_set(S, 11, O.ships[2], O.ships[2] + 1); grew = 1; more = 1; }
      }
    } while (++k < 10);
  } while (grew);
}

// --------------------------------------------------------------------------
// 0A4C:1BCE ai_pick_base -- choose the star an attack on g_ai[p].target is
// launched from: an explored star in range, near the target, with few planets
// and few enemy ships, that no other player uses as a base.
// --------------------------------------------------------------------------
export function ai_pick_base(S, p) {
  ensureAiState(S);
  const rnd = (n) => S.rng.rnd(n);
  const sp = S.speed_transports;
  S.ai[p].base = -1;
  let best_score = 0;
  let s = 0;
  do {
    if (!S.stars[s].seen[p] || S.ai[p].target === s || S.stars[s].nova) continue;
    let base_v = 0;
    let danger = 0;
    let jp = 1;
    do {
      if (jp === p) continue;
      if (S.ai[jp].base === s) { base_v = 1; continue; }
      if (S.starfleet[s][jp] > 0) {
        const fj = S.starfleet[s][jp];
        danger += T((S.fleets[fj].ships[2] * 4 + S.fleets[fj].ships[3] * 6
          + S.fleets[fj].ships[4] * 10 + S.fleets[fj].ships[5] * 20) / 16);
      }
    } while (++jp < 5);
    if (base_v && danger <= 8) continue;
    base_v = 10 - danger - (T(starDist(S.stars[s], S.stars[S.ai[p].target]) / sp) * 2
      + S.stars[s].nplanets * 2 - rnd(2));
    if (base_v > best_score && in_range(S, s, p)) {
      S.ai[p].base = s;
      best_score = base_v;
    }
  } while (++s < 54);
  if (S.ai[p].base < 0) S.ai[p].base = S.ai[p].target;
}

// --------------------------------------------------------------------------
// 0A4C:1D86 ai_want -- what planet pl should produce, by its state and the
// owner's AI mode. Fills the WANT record `w` (plain object).
// --------------------------------------------------------------------------
export function ai_want(S, pl, w) {
  ensureAiState(S);
  const rnd = (n) => S.rng.rnd(n);
  const adv = S.options[10];
  const opt0 = S.options[0];
  const P = S.planets[pl];
  const owner = P.owner;
  const AIp = S.ai[owner];
  const PL = S.players[owner];
  let scouts_max;
  if (!adv || (scouts_max = T(S.turn / 6) + 1) > 4) scouts_max = 4;
  plan_calc(S, pl);
  const O = S.plans[pl];
  const L = S.plim;
  w.industry = 0;
  w.colonists = 0;
  w.explorers = 0;
  w.pdb = 0;
  w.army = 0;
  w.warships = 0;
  w.social = 0;
  w.envir = 0;
  w.ship_tech = 0;
  w.nav_tech = 0;
  w.ind_tech = 0;
  w.service = 0;
  w.industry = L.mind;
  if (P.soc_env < 85) w.social = L.msoc;
  if ((P.industry >= 10 && P.planet_env < 85) || P.planet_env < 35) w.envir = L.menv;
  if (P.pdbs < 30) w.pdb = L.mpdn;
  if (P.armies < 15) w.army = L.marn;
  if (adv && P.armies < 5) w.pdb = 0;
  w.service = L.msvc;
  if (AIp.lv_ship > PL.tech_ship && (!PL.level || P.industry > 10)) w.ship_tech = L.mstc;
  if (AIp.lv_r > PL.tech_r && (!PL.level || P.industry > 10)) w.nav_tech = L.mntc;
  if (AIp.lv_i > PL.tech_i && (!PL.level || P.industry > 10)) w.ind_tech = L.mitc;
  if (AIp.ships < scouts_max && (P.ind_max - 5 < P.industry || S.turn < 5))
    w.explorers = scouts_max - AIp.ships;
  if (O.interdicted && P.industry > 0) {
    w.warships = rnd(6) * 5;
    if (adv) {
      w.colonists = 0;
      w.pdb = 1;
      if (L.mpdn < 1) w.pdb = 0;
    }
  }
  if (P.soc_env < 35 && PL.level > 0) {
    w.industry = 0;
    w.envir = 0;
    if (AIp.mode === 2 || opt0) {
      if (P.armies > 2) w.army = 0;
      if (P.pdbs > 4) w.pdb = 0;
    } else {
      w.army = 0;
      w.pdb = 0;
    }
  }
  if (P.pop_max - 6 < P.pop_cur) {
    w.social = 0;
    w.envir = 0;
    if (AIp.mode === 2 && S.ai_col_ordered[owner] < 100) {
      w.colonists = L.mcol;
      if (PL.level < 3 && !adv) w.service = T(w.service / 2);
    } else if (AIp.mode === 1 && S.ai_col_ordered[owner] < 20) {
      w.colonists = L.mcol;
      w.warships += T(L.mcol / 10);
      if (PL.level < 3 && !adv) w.service = T(w.service / 2);
    } else if (PL.level === 3) {
      w.colonists = P.pop_cur - P.pop_max;
    } else if (!adv) w.service = T(w.service / 2);
  }
  if (AIp.mode === 2) {
    if (P.planet_env > 40) w.envir = T(w.envir / 2);
    if (P.soc_env > 34) { w.social = 0; w.warships += 40; }
    if (S.turn < 20) { w.ship_tech = 0; w.nav_tech = 0; w.ind_tech = 0; }
    else if (rnd(10) === 1) w.ship_tech = L.mstc;
    if (((adv && P.pop_cur > 50) || P.pop_max - 5 < P.pop_cur) && S.ai_col_ordered[owner] < 100)
      w.colonists = L.mcol;
  } else if (AIp.mode === 1) {
    if (P.pop_cur > 40 && P.pop_max - P.pop_cur < 15 && S.ai_col_ordered[owner] < 20) {
      w.colonists = L.mcol;
      w.warships += T(L.mcol / 10);
      if (w.warships < 1) w.warships = 1;
    }
    if (adv && PL.level > 0) {
      if (P.soc_env > 35) { w.envir = T(w.envir / 2); w.social = 0; }
      if (P.armies > 5) w.army = 0;
      if (P.pdbs > 10) w.pdb = 0;
      if (S.turn < 15 && rnd(5) > 2) { w.ind_tech = 0; w.ship_tech = 0; w.nav_tech = 0; }
    }
  } else if (!PL.level && rnd(200) < 5) {
    w.warships++;
    w.colonists++;
  }
  if (P.owner !== P.orig_owner) {
    if (adv) {
      if (P.armies * 4 < P.pop_cur) {
        w.warships++;
        w.service = 0;
        if (PL.level > 0) { w.social = 0; w.envir = 0; w.industry = 0; w.pdb = 0; }
      } else {
        if (!O.interdicted) w.warships = 0;
        w.ship_tech = 0;
        w.nav_tech = 0;
        w.industry = T(w.industry / 2);
        if (P.soc_env > 35) w.social = 0;
        if (P.planet_env > 45) w.envir = 0;
      }
    } else if (P.pop_cur > P.pdbs * 2) {
      w.colonists += P.pop_cur - P.pdbs * 2;
      w.warships += 10;
      if (w.colonists > L.mcol) { w.colonists = L.mcol; w.social = 0; }
      if (P.pop_cur > 40 && PL.level > 0) w.service = 0;
    }
  }
  if (adv && S.turn < 20 && P.soc_env > 35) w.social = 0;
  if (PL.rps < 100 && AIp.thrift && PL.level > 0 && !O.interdicted && P.owner === P.orig_owner) {
    w.explorers = 0;
    w.nav_tech = 0;
    w.ind_tech = 0;
    if (P.soc_env > 34) w.social = 0;
    if (P.planet_env > 39) w.envir = 0;
    if (adv) w.colonists = 0;
    if (AIp.mode === 2) {
      if (P.pdbs >= 8) w.pdb = 0;
      if (P.armies >= 4) w.army = 0;
      if (P.industry < 10) w.warships = 0;
    } else {
      w.ship_tech = 0;
      w.pdb = 0;
      w.army = 0;
      w.warships = 0;
    }
  }
}

// --------------------------------------------------------------------------
// 0A4C:267B ai_fleets -- orders for player p's idle fleets.
// --------------------------------------------------------------------------
export function ai_fleets(S, p) {
  ensureAiState(S);
  let f = 1;
  do {
    if (S.fleets[f].owner === p && S.fleets[f].state === 0) {
      ai_fleet_local(S, f);
      if (S.fleets[f].owner === p) {
        if (S.ai[p].wait > 0) ai_fleet_attack(S, f);
        else if (S.ai[p].wait2 > 0) ai_colonize(S, f);
        else ai_settle(S, f);
      }
    }
  } while (++f < 108);
}

// --------------------------------------------------------------------------
// 0A4C:2717 ai_grudge -- grudges: player p forgives the others a little each
// turn and holds more against the leader in victory points.
// --------------------------------------------------------------------------
export function ai_grudge(S, p) {
  ensureAiState(S);
  let winner = 0;
  let top = 0;
  let second = 0;
  let jp = 1;
  do {
    const points = S.players[jp].develop + S.players[jp].battles
      + S.players[jp].conquest + S.players[jp].destruct;
    if (points > top) { second = top; top = points; winner = jp; }
    else if (points > second) second = points;
  } while (++jp < 5);
  if (top) top = 14 - T(second / top) * 10;
  else top = 4;
  if (S.players[winner].level < 3) top -= 2;
  if (!S.players[p].level) {
    for (jp = 1; jp < 5; jp++) {
      if (jp !== winner) {
        if (S.ai[p].grudge[jp] > 0) S.ai[p].grudge[jp]--;
      } else if (top > S.ai[p].grudge[jp]) S.ai[p].grudge[jp] += 2;
    }
  } else if (S.players[p].level === 1) {
    for (jp = 1; jp < 5; jp++) {
      if (S.ai[p].grudge[jp] > 0) {
        if (S.players[jp].level === 0 || S.players[jp].level === 3) S.ai[p].grudge[jp]--;
        else S.ai[p].grudge[jp] -= 2;
      }
      if (jp === winner && top > S.ai[p].grudge[jp]) S.ai[p].grudge[jp] += 2;
    }
  } else if (S.players[p].level === 2) {
    for (jp = 1; jp < 5; jp++) {
      if (jp !== p && S.ai[p].grudge[jp] > 0) {
        if (S.players[jp].level === 3) S.ai[p].grudge[jp]--;
        else if (S.players[jp].level === 0 || S.players[jp].level === 1) S.ai[p].grudge[jp] -= 2;
        else S.ai[p].grudge[jp] -= 4;
      }
      if (jp === winner && top > S.ai[p].grudge[jp]) S.ai[p].grudge[jp] += 4;
    }
  }
}

// --------------------------------------------------------------------------
// 0A4C:2981 ai_combat -- after a combat round: a computer side that is clearly
// outgunned retreats, or at least sends its scouts away. Reads S.combat (the
// COMBAT[5] record; ships[0]=transports, ships[1..4]=Mark 1..4).
// --------------------------------------------------------------------------
export function ai_combat(S) {
  ensureAiState(S);
  ensureCombatState(S);
  const rnd = (n) => S.rng.rnd(n);
  let total = 0;
  let p = 1;
  do {
    const c = S.combat[p];
    if (c.active > 0) total += c.ships[1] * 4 + c.ships[2] * 6 + c.ships[3] * 10 + c.ships[4] * 20;
  } while (++p < 5);
  p = 1;
  do {
    const c = S.combat[p];
    if (c.active > 0 && S.players[p].level < 3) {
      const mine = c.ships[1] * 4 + c.ships[2] * 6 + c.ships[3] * 10 + c.ships[4] * 20;
      const diff = total - mine;
      if (diff > mine && c.active === 1) {
        if (mine <= 8) ai_retreat(S, p);
        else if (T(diff / mine) * 5 > rnd(20)) ai_retreat(S, p);
        else if (c.ships[0] > rnd(10) && diff > mine) ai_transports_out(S, p);
        S.stars[S.fleets[c.fleet].star].seen[p] = 1;
      }
    }
  } while (++p < 5);
}

// --------------------------------------------------------------------------
// 0A4C:2AF2 ai_retreat -- side p withdraws all its ships from the battle: to
// its attack base, its home base or the nearest safe star.
// --------------------------------------------------------------------------
export function ai_retreat(S, p) {
  ensureAiState(S);
  ensureCombatState(S);
  const adv = S.options[10];
  const c = S.combat[p];
  if (c.ships[0] + c.ships[1] + c.ships[2] + c.ships[3] + c.ships[4] > 0) {
    const src_fleet = c.fleet;
    // combat ships[0..4] -> fleet transports,Mk1..Mk4 (scouts arg = 0).
    const new_fleet = fleet_new(S, S.fleets[src_fleet].star, p, 0,
      c.ships[0], c.ships[1], c.ships[2], c.ships[3], c.ships[4]);
    if (new_fleet > 0) {
      if (S.fleets[new_fleet].star !== S.ai[p].base && !S.stars[S.ai[p].base].nova
          && S.ai[p].mode === 2 && (!adv || in_range(S, S.ai[p].base, p)))
        S.fleets[new_fleet].dest = S.ai[p].base;
      else if (S.fleets[new_fleet].star !== S.ai[p].homebase && !S.stars[S.ai[p].homebase].nova
          && (!adv || in_range(S, S.ai[p].base, p)))
        S.fleets[new_fleet].dest = S.ai[p].homebase;
      else
        S.fleets[new_fleet].dest = ai_refuge(S, S.fleets[new_fleet].star, p);
    } else {
      S.fleets[new_fleet].owner = 0;  // PRESERVED-BUG: writes fleets[0] when full
      return;
    }
    if (new_fleet > 0) {
      if ((!adv || in_range(S, S.ai[p].base, p)) && S.fleets[new_fleet].dest > -1) {
        S.fleets[new_fleet].state = 2;
        c.ships[0] = 0;
        c.ships[1] = 0;
        c.ships[2] = 0;
        c.ships[3] = 0;
        c.ships[4] = 0;
      } else S.fleets[new_fleet].owner = 0;
    }
  }
}

// --------------------------------------------------------------------------
// 0A4C:2CC2 ai_transports_out -- side p sends its transports away from battle.
// --------------------------------------------------------------------------
export function ai_transports_out(S, p) {
  ensureAiState(S);
  ensureCombatState(S);
  const adv = S.options[10];
  const c = S.combat[p];
  if (c.ships[0] > 0) {
    const src_fleet = c.fleet;
    const new_fleet = fleet_new(S, S.fleets[src_fleet].star, p, 0, c.ships[0], 0, 0, 0, 0);
    // PRESERVED-BUG: the C sets dest/state before checking new_fleet > 0, so a
    // full fleet table (new_fleet == 0) writes into fleets[0].
    if (S.fleets[new_fleet].star !== S.ai[p].base && !S.stars[S.ai[p].base].nova
        && S.ai[p].mode === 2 && (!adv || in_range(S, S.ai[p].base, p)))
      S.fleets[new_fleet].dest = S.ai[p].base;
    else if (S.fleets[new_fleet].star !== S.ai[p].homebase && !S.stars[S.ai[p].homebase].nova
        && (!adv || in_range(S, S.ai[p].base, p)))
      S.fleets[new_fleet].dest = S.ai[p].homebase;
    else
      S.fleets[new_fleet].dest = ai_refuge(S, S.fleets[new_fleet].star, p);
    S.fleets[new_fleet].state = 2;
    if (new_fleet > 0 && (!adv || in_range(S, S.fleets[new_fleet].dest, p)) && S.fleets[new_fleet].dest > -1)
      c.ships[0] = 0;
    else S.fleets[new_fleet].owner = 0;
  }
}

// --------------------------------------------------------------------------
// 0A4C:2E54 ai_attack -- player p's fleet at star s attacks: the planet with
// the best mix of industry and weak defence first, then lands troops on the
// undefended ones. Async: awaits combat.js planet_attack / invade.
// --------------------------------------------------------------------------
export async function ai_attack(S, s, p) {
  ensureAiState(S);
  const rnd = (n) => S.rng.rnd(n);
  const adv = S.options[10];
  const star = S.stars[s];
  let tgt_planet = 0;
  let max_v = 0;
  let tgt_def = 0;
  for (let i = star.first_planet; i < star.first_planet + star.nplanets; i++) {
    const Pi = S.planets[i];
    if (p !== Pi.owner) {
      const o = Pi.owner;
      // The original masks the raw PLAYER word ((unsigned*)&players[o])[9] &
      // 0xc000, which is the tech_ship 2-bit field shifted to bits 14-15:
      //   < 0x4000 -> tech_ship 0, == 0x4000 -> 1, else -> 2/3.
      const ts = S.players[o].tech_ship;
      let def;
      if (ts < 1) def = Pi.pdbs * 4;
      else if (ts === 1) def = Pi.pdbs * 6;
      else def = Pi.pdbs * 10;
      const score = Pi.industry - T(def / 8) + rnd(10);
      if (score > max_v) {
        tgt_planet = i;
        max_v = score;
        tgt_def = def;
      }
    }
  }
  const my_fl = S.starfleet[s][p];
  const M = S.fleets[my_fl];
  const ours = M.ships[2] * 4 + M.ships[3] * 6 + M.ships[4] * 10 + M.ships[5] * 20;
  let warfleet;
  let result;
  if (S.planets[tgt_planet].pdbs > 0) {
    if (T(tgt_def / 2) < ours) {
      let garrison = 0;
      if (M.ships[2] > 5) {
        const detach = rnd(T(M.ships[2] / 10) + 1);
        garrison = fleet_new(S, s, p, 0, 0, detach, 0, 0, 0);
        M.ships[2] -= detach;
      } else if (M.ships[3] > 5) {
        const detach = rnd(T(M.ships[3] / 10) + 1);
        garrison = fleet_new(S, s, p, 0, 0, 0, detach, 0, 0);
        M.ships[3] -= detach;
      } else if (M.ships[4] > 5) {
        const detach = rnd(T(M.ships[4] / 10) + 1);
        garrison = fleet_new(S, s, p, 0, 0, 0, 0, detach, 0);
        M.ships[4] -= detach;
      } else if (M.ships[5] > 5) {
        const detach = rnd(T(M.ships[5] / 10) + 1);
        garrison = fleet_new(S, s, p, 0, 0, 0, 0, 0, detach);
        M.ships[5] -= detach;
      }
      if (garrison > 0) {
        S.fleets[garrison].dest = M.star;
        S.fleets[garrison].state = 1;
      }
      warfleet = fleet_new(S, s, p, 0, 0, M.ships[2], M.ships[3], M.ships[4], M.ships[5]);
      M.ships[2] = 0;
      M.ships[3] = 0;
      M.ships[4] = 0;
      M.ships[5] = 0;
      result = await planet_attack(S, warfleet, tgt_planet);
    } else result = 0;
  } else {
    warfleet = fleet_new(S, s, p, 0, 0, M.ships[2], M.ships[3], M.ships[4], M.ships[5]);
    M.ships[2] = 0;
    M.ships[3] = 0;
    M.ships[4] = 0;
    M.ships[5] = 0;
    result = 1;
  }
  if (result && S.planets[tgt_planet].owner !== p) {
    if (adv) {
      if (M.ships[1] * 4 < S.planets[tgt_planet].pop_cur
          || rnd(20) + 40 < S.planets[tgt_planet].pop_cur
          || S.planets[tgt_planet].pop_cur < 6 || S.planets[tgt_planet].armies > 0)
        await planet_attack(S, warfleet, tgt_planet);
    } else if (M.ships[1] * 2 < S.planets[tgt_planet].pop_cur
        || S.planets[tgt_planet].pop_cur < 6
        || rnd(20) + 40 < S.planets[tgt_planet].pop_cur)
      await planet_attack(S, warfleet, tgt_planet);
  }
  tgt_planet = star.first_planet;
  while (tgt_planet < star.first_planet + star.nplanets) {
    const Tp = S.planets[tgt_planet];
    if (Tp.owner !== p && Tp.pdbs < 1) {
      // byte[18] & 0xc0 == 0x40 is the 2-bit `level` field == 1.
      let tolerance;
      if (!S.players[p].level) tolerance = rnd(5) - 1;
      else if (S.players[p].level === 1) tolerance = rnd(5) + 5;
      else if (Tp.soc_env < 40) tolerance = rnd(5) + 6;
      else tolerance = rnd(6);
      if (tolerance < Tp.pop_cur && (M.ships[1] > 15 || M.ships[1] * 2 > Tp.pop_cur)) {
        let score;
        if (adv) {
          score = T(Tp.pop_cur / 4) + Tp.armies + rnd(10);
        } else {
          score = T(Tp.pop_cur / 2) + rnd(10);
          if (score > 50) score = 50;
        }
        if (score < 10) score = 10;
        if (score > M.ships[1]) score = M.ships[1];
        if (score > 0) {
          if (adv) {
            M.ships[1] -= score;
            const invaders = fleet_new(S, M.star, M.owner, 0, score, 0, 0, 0, 0);
            await invade(S, invaders, tgt_planet);
          } else {
            ai_hit(S, p, Tp.owner, tgt_planet);
            Tp.owner = p;
            Tp.pdbs = score;
            M.ships[1] -= score;
            hook(S, 'sfx_steps');
          }
        }
      }
    }
    tgt_planet++;
  }
}

// --------------------------------------------------------------------------
// 0A4C:34BC ai_fleet_attack -- moves computer fleet f: away from the attack
// base it sends each ship type there (or to the home base); at the base it
// launches the attack once it is strong enough.
// --------------------------------------------------------------------------
export function ai_fleet_attack(S, f) {
  ensureAiState(S);
  const rnd = (n) => S.rng.rnd(n);
  const F = S.fleets[f];
  const o = F.owner;
  if (S.ai[o].base < 0 || S.ai[o].base >= 54 || S.ai[o].target < 0 || S.ai[o].target >= 54) return;
  if (F.star !== S.ai[o].base) {
    const chance = (F.star === S.ai[o].homebase) ? 5 : 2;
    let last = 0;
    let nf;
    if (F.ships[1] > 0) {
      nf = fleet_new(S, F.star, o, 0, F.ships[1], 0, 0, 0, 0);
      if (nf > 0) {
        S.fleets[nf].dest = S.ai[o].base;
        S.fleets[nf].state = 1;
        F.ships[1] = 0;
        ai_escort(S, f, nf);
        last = nf;
      } else S.fleets[nf].owner = 0;
    }
    if (F.ships[2] > 0) {
      nf = fleet_new(S, F.star, o, 0, 0, F.ships[2], 0, 0, 0);
      if (nf > 0) {
        S.fleets[nf].state = 1;
        F.ships[2] = 0;
        S.fleets[nf].dest = rnd(20) > chance ? S.ai[o].base : S.ai[o].homebase;
        last = nf;
      } else {
        if (last > 0) { S.fleets[last].ships[2] += F.ships[2]; F.ships[2] = 0; }
        S.fleets[nf].owner = 0;
      }
    }
    if (F.ships[3] > 0) {
      nf = fleet_new(S, F.star, o, 0, 0, 0, F.ships[3], 0, 0);
      if (nf > 0) {
        S.fleets[nf].state = 1;
        F.ships[3] = 0;
        S.fleets[nf].dest = rnd(20) > chance ? S.ai[o].base : S.ai[o].homebase;
        last = nf;
      } else {
        if (last > 0) { S.fleets[last].ships[3] += F.ships[3]; F.ships[3] = 0; }
        S.fleets[nf].owner = 0;
      }
    }
    if (F.ships[4] > 0) {
      nf = fleet_new(S, F.star, o, 0, 0, 0, 0, F.ships[4], 0);
      if (nf > 0) {
        S.fleets[nf].state = 1;
        F.ships[4] = 0;
        S.fleets[nf].dest = rnd(20) > chance ? S.ai[o].base : S.ai[o].homebase;
        last = nf;
      } else {
        if (last > 0) { S.fleets[last].ships[4] += F.ships[4]; F.ships[4] = 0; }
        S.fleets[nf].owner = 0;
      }
    }
    if (F.ships[5] > 0) {
      nf = fleet_new(S, F.star, o, 0, 0, 0, 0, 0, F.ships[5]);
      if (nf > 0) {
        S.fleets[nf].state = 1;
        F.ships[5] = 0;
        S.fleets[nf].dest = rnd(20) > chance ? S.ai[o].base : S.ai[o].homebase;
        last = nf;
      } else {
        if (last > 0) { S.fleets[last].ships[5] += F.ships[5]; F.ships[5] = 0; }
        S.fleets[nf].owner = 0;
      }
    }
  } else {
    const fleet_str = F.ships[2] * 4 + F.ships[3] * 6 + F.ships[4] * 10 + F.ships[5] * 20;
    // PRESERVED-BUG: the C never initialises enemy_str in this branch (stack
    // garbage); 0 is our deterministic stand-in -- see the report.
    let enemy_str = 0;
    let enemy_p = 1;
    let nf;
    do {
      if (enemy_p !== o && (nf = S.starfleet[S.ai[o].target][enemy_p]) > 0)
        enemy_str += T((S.fleets[nf].ships[2] * 4 + S.fleets[nf].ships[3] * 6
          + S.fleets[nf].ships[4] * 10 + S.fleets[nf].ships[5] * 20) / 2);
    } while (++enemy_p < 5);
    if (S.ai[o].atk_need <= fleet_str && fleet_str >= enemy_str
        && (F.ships[1] >= 20 || S.ai[o].wait < 2)) {
      nf = fleet_new(S, F.star, o, 0, F.ships[1], F.ships[2], F.ships[3], F.ships[4], F.ships[5]);
      if (nf > 0) {
        hook(S, 'sfx_call');
        S.ai[o].wait = 0;
        S.fleets[nf].dest = S.ai[o].target;
        S.fleets[nf].state = 1;
        F.ships[1] = 0;
        F.ships[2] = 0;
        F.ships[3] = 0;
        F.ships[4] = 0;
        F.ships[5] = 0;
      } else S.fleets[nf].owner = 0;
    }
  }
  if (F.ships[0] < 1 && F.ships[1] < 1 && F.ships[2] < 1 && F.ships[3] < 1 && F.ships[4] < 1 && F.ships[5] < 1) {
    if (f === S.starfleet[F.star][F.owner]) S.starfleet[F.star][F.owner] = 0;
    F.owner = 0;
  }
}

// --------------------------------------------------------------------------
// 0A4C:3AF8 ai_colonize -- moves computer fleet f toward its colony target; at
// the target it lands colonists on the best free planet.
// --------------------------------------------------------------------------
export function ai_colonize(S, f) {
  ensureAiState(S);
  const rnd = (n) => S.rng.rnd(n);
  const adv = S.options[10];
  const F = S.fleets[f];
  const o = F.owner;
  if (S.ai[o].target < 0 || S.ai[o].target >= 54) return;
  let last = 0;
  if (F.star !== S.ai[o].target) {
    let convoy;
    if (F.ships[1] > 0) {
      convoy = fleet_new(S, F.star, o, 0, F.ships[1], 0, 0, 0, 0);
      if (convoy > 0) {
        S.fleets[convoy].dest = S.ai[o].target;
        S.fleets[convoy].state = 2;
        F.ships[1] = 0;
        ai_escort(S, f, convoy);
      } else S.fleets[convoy].owner = 0;
    }
    if (F.ships[2] > 0 && F.star !== S.ai[o].homebase) {
      convoy = fleet_new(S, F.star, o, 0, 0, F.ships[2], 0, 0, 0);
      if (convoy > 0) {
        S.fleets[convoy].dest = S.ai[o].homebase;
        S.fleets[convoy].state = 2;
        F.ships[2] = 0;
        last = convoy;
      } else S.fleets[convoy].owner = 0;
    }
    if (F.ships[3] > 0 && F.star !== S.ai[o].homebase) {
      convoy = fleet_new(S, F.star, o, 0, 0, 0, F.ships[3], 0, 0);
      if (convoy > 0) {
        S.fleets[convoy].dest = S.ai[o].homebase;
        S.fleets[convoy].state = 2;
        F.ships[3] = 0;
        last = convoy;
      } else {
        if (last > 0) { S.fleets[last].ships[3] += F.ships[3]; F.ships[3] = 0; }
        S.fleets[convoy].owner = 0;
      }
    }
    if (F.ships[4] > 0 && F.star !== S.ai[o].homebase) {
      convoy = fleet_new(S, F.star, o, 0, 0, 0, 0, F.ships[4], 0);
      if (convoy > 0) {
        S.fleets[convoy].dest = S.ai[o].homebase;
        S.fleets[convoy].state = 2;
        F.ships[4] = 0;
        last = convoy;
      } else {
        if (last > 0) { S.fleets[last].ships[4] += F.ships[4]; F.ships[4] = 0; }
        S.fleets[convoy].owner = 0;
      }
    }
    if (F.ships[5] > 0 && F.star !== S.ai[o].homebase) {
      convoy = fleet_new(S, F.star, o, 0, 0, 0, 0, 0, F.ships[5]);
      if (convoy > 0) {
        S.fleets[convoy].dest = S.ai[o].homebase;
        S.fleets[convoy].state = 2;
        F.ships[5] = 0;
      } else {
        if (last > 0) { S.fleets[last].ships[5] += F.ships[5]; F.ships[5] = 0; }
        S.fleets[convoy].owner = 0;
      }
    }
  } else {
    let min_col = 10;
    if (adv) min_col = 15;
    if (F.ships[1] >= min_col) {
      let dest_n = 0;
      let best_score = 0;
      let best_cap = 0;
      let k = 0;
      for (let i_j = S.stars[F.star].first_planet;
          i_j < S.stars[F.star].first_planet + S.stars[F.star].nplanets; i_j++) {
        k++;
        const Pi = S.planets[i_j];
        if (Pi.owner === 0) {
          let score = T(Pi.ind_max / 10) + T(Pi.planet_env / 20) + rnd(3);
          if (adv) {
            score += (3 - Pi.klass) * 2;
            if (Pi.pop_max > 50) score += 3;
            else if (Pi.pop_max > 10) score += 6;
            else score--;
            if (Pi.planet_env < 35) score -= 6;
          } else score += T(Pi.pop_max / 16);
          if (score > best_score) {
            best_score = score;
            dest_n = k;
            best_cap = Pi.pop_max;
          }
        }
      }
      if (dest_n > 0) {
        k = F.ships[1];
        if (k > 25) k = 25;
        if (k > best_cap) k = best_cap;
        const convoy = fleet_new(S, F.star, o, 0, k, 0, 0, 0, 0);
        if (convoy > 0) {
          S.fleets[convoy].dest = -dest_n;
          S.fleets[convoy].state = 2;
          F.ships[1] -= k;
          S.ai[o].wait2 = 0;
        } else S.fleets[convoy].owner = 0;
      } else S.ai[o].wait2 = 0;
    }
  }
  if (F.ships[0] < 1 && F.ships[1] < 1 && F.ships[2] < 1 && F.ships[3] < 1 && F.ships[4] < 1 && F.ships[5] < 1) {
    if (f === S.starfleet[F.star][F.owner]) S.starfleet[F.star][F.owner] = 0;
    F.owner = 0;
  }
}

// --------------------------------------------------------------------------
// 0A4C:40D9 ai_settle -- computer fleet f drops 15 colonists on each good free
// planet of the star it is at, then takes the rest home.
// --------------------------------------------------------------------------
export function ai_settle(S, f) {
  ensureAiState(S);
  const rnd = (n) => S.rng.rnd(n);
  const adv = S.options[10];
  const F = S.fleets[f];
  let last_fleet = 0;
  const o = F.owner;
  let kv = 0;
  if (F.ships[1] > 15) {
    for (let i = S.stars[F.star].first_planet;
        i < S.stars[F.star].first_planet + S.stars[F.star].nplanets; i++) {
      kv++;
      const Pi = S.planets[i];
      // `score` is computed exactly as in the C but never used (dead there too).
      let score = T(Pi.ind_max / 10);
      if (adv) {
        score += (3 - Pi.klass) * 2;
        if (Pi.pop_max > 50) score += 3;
        else if (Pi.pop_max > 10) score += 6;
        else score--;
        if (Pi.planet_env < 35) score -= 6;
      } else score += T(Pi.pop_max / 16);
      void score;
      if (Pi.owner === 0 && T(Pi.ind_max / 10) + T(Pi.pop_max / 16) > rnd(10) + 10) {
        const new_fleet = fleet_new(S, F.star, o, 0, 15, 0, 0, 0, 0);
        if (new_fleet > 0) {
          S.fleets[new_fleet].dest = -kv;
          S.fleets[new_fleet].state = 2;
          F.ships[1] -= 15;
        } else S.fleets[new_fleet].owner = 0;
      }
    }
  }
  if (F.star !== S.ai[o].homebase) {
    let nf;
    if (F.ships[1] > 0) {
      nf = fleet_new(S, F.star, o, 0, F.ships[1], 0, 0, 0, 0);
      if (nf > 0) {
        S.fleets[nf].dest = S.ai[o].homebase;
        S.fleets[nf].state = 2;
        F.ships[1] = 0;
        ai_escort(S, f, nf);
        last_fleet = nf;
      } else S.fleets[nf].owner = 0;
    }
    if (F.ships[2] > 0) {
      nf = fleet_new(S, F.star, o, 0, 0, F.ships[2], 0, 0, 0);
      if (nf > 0) {
        S.fleets[nf].dest = S.ai[o].homebase;
        S.fleets[nf].state = 2;
        F.ships[2] = 0;
        last_fleet = nf;
      } else {
        if (last_fleet > 0) { S.fleets[last_fleet].ships[2] += F.ships[2]; F.ships[2] = 0; }
        S.fleets[nf].owner = 0;
      }
    }
    if (F.ships[3] > 0) {
      nf = fleet_new(S, F.star, o, 0, 0, 0, F.ships[3], 0, 0);
      if (nf > 0) {
        S.fleets[nf].dest = S.ai[o].homebase;
        S.fleets[nf].state = 2;
        F.ships[3] = 0;
        last_fleet = nf;
      } else {
        if (last_fleet > 0) { S.fleets[last_fleet].ships[3] += F.ships[3]; F.ships[3] = 0; }
        S.fleets[nf].owner = 0;
      }
    }
    if (F.ships[4] > 0) {
      nf = fleet_new(S, F.star, o, 0, 0, 0, 0, F.ships[4], 0);
      if (nf > 0) {
        S.fleets[nf].dest = S.ai[o].homebase;
        S.fleets[nf].state = 2;
        F.ships[4] = 0;
        last_fleet = nf;
      } else {
        if (last_fleet > 0) { S.fleets[last_fleet].ships[4] += F.ships[4]; F.ships[4] = 0; }
        S.fleets[nf].owner = 0;
      }
    }
    if (F.ships[5] > 0) {
      nf = fleet_new(S, F.star, o, 0, 0, 0, 0, 0, F.ships[5]);
      if (nf > 0) {
        S.fleets[nf].dest = S.ai[o].homebase;
        S.fleets[nf].state = 2;
        F.ships[5] = 0;
      } else {
        if (last_fleet > 0) { S.fleets[last_fleet].ships[5] += F.ships[5]; F.ships[5] = 0; }
        S.fleets[nf].owner = 0;
      }
    }
  }
  if (F.ships[0] < 1 && F.ships[1] < 1 && F.ships[2] < 1 && F.ships[3] < 1 && F.ships[4] < 1 && F.ships[5] < 1) {
    if (f === S.starfleet[F.star][F.owner]) S.starfleet[F.star][F.owner] = 0;
    F.owner = 0;
  }
}

// --------------------------------------------------------------------------
// 0A4C:4616 ai_fleet_local -- turn of computer fleet f at its star: keep
// warships there when enemies are present, send colonists to its own weak
// planets and warships to guard them, and either stay to fight or send a
// single ship out as a feint.
// --------------------------------------------------------------------------
export function ai_fleet_local(S, f) {
  ensureAiState(S);
  const rnd = (n) => S.rng.rnd(n);
  const adv = S.options[10];
  const F = S.fleets[f];
  const o = F.owner;
  // PRESERVED-BUG: guard_here is left uninitialised when no enemy is present at
  // the top of the C function (stack garbage); 0 is our deterministic stand-in.
  let guard_here = 0;
  let found = 0;
  let asw, has_col_here;
  for (let js = 1; js < 5 && !found; js++) {
    if (js !== o && S.starfleet[F.star][js] > 0) {
      found = 1;
      const r = playerAt(S, o, F.star);  // &asw(fleet), &has_col_here(world)
      asw = r.fleet_at;
      has_col_here = r.world_at;
    }
  }
  if (found > 0 && (has_col_here || rnd(5) < 4)) {
    const nfw = fleet_new(S, F.star, o, 0, 0, F.ships[2], F.ships[3], F.ships[4], F.ships[5]);
    if (nfw > 0) {
      S.fleets[nfw].dest = F.star;
      S.fleets[nfw].state = 1;
      F.ships[2] = 0;
      F.ships[3] = 0;
      F.ships[4] = 0;
      F.ships[5] = 0;
      guard_here = nfw;
    } else S.fleets[nfw].owner = 0;
  }
  if (adv && F.ships[1] > 0) {
    let best_dist = 100;
    let best_star = -1;
    for (let i2 = 0; i2 < 108; i2++) {
      const Pi = S.planets[i2];
      if (Pi.owner === o && Pi.orig_owner !== o && Pi.armies * 4 < Pi.pop_cur) {
        const dst = starDist(F, S.stars[Pi.star]);
        if (dst < best_dist) {
          best_star = Pi.star;
          best_dist = dst;
        }
      }
    }
    if (best_star > -1) {
      asw = T(F.ships[1] / 2);
      const nfw = fleet_new(S, F.star, o, 0, asw, 0, 0, 0, 0);
      if (nfw > 0) {
        S.fleets[nfw].dest = best_star;
        S.fleets[nfw].state = 1;
        F.ships[1] -= asw;
        ai_escort(S, f, nfw);
      } else S.fleets[nfw].owner = 0;
    }
  }
  let want_here = 0;
  if (S.stars[F.star].nplanets > 0) {
    found = 0;
    let js = 0;
    for (let i2 = S.stars[F.star].first_planet;
        i2 < S.stars[F.star].first_planet + S.stars[F.star].nplanets; i2++) {
      js++;
      const Pi = S.planets[i2];
      if (Pi.owner > 0) {
        if (o !== Pi.owner) {
          found = 1;
        } else {
          if (S.turn < 20) {
            want_here++;
            if (Pi.pdbs < 15) want_here += 5;
          } else if (Pi.pdbs < 5) want_here++;
          if (Pi.orig_owner !== o) {
            asw = 20 - Pi.pdbs;
            if (asw < 1) asw = 1;
            want_here += asw;
            if (Pi.pdbs * 2 < Pi.pop_cur) {
              let landings;
              if (adv) {
                landings = F.ships[1];
                if (landings > Pi.pop_cur - Pi.armies * 4) landings = Pi.pop_cur - Pi.armies * 4;
              } else {
                landings = F.ships[1];
                if (landings > Pi.pop_cur - Pi.pdbs * 2) landings = Pi.pop_cur - Pi.pdbs * 2;
              }
              if (landings > 0) {
                const nfw = fleet_new(S, F.star, o, 0, landings, 0, 0, 0, 0);
                if (nfw > 0) {
                  S.fleets[nfw].dest = -js;
                  S.fleets[nfw].state = 2;
                  F.ships[1] -= landings;
                } else S.fleets[nfw].owner = 0;
              }
              want_here++;
            }
          } else if (Pi.pop_cur < 15) {
            let landings = F.ships[1];
            if (landings > 10) landings = 10;
            if (landings > 0) {
              const nfw = fleet_new(S, F.star, o, 0, landings, 0, 0, 0, 0);
              if (nfw > 0) {
                S.fleets[nfw].dest = -js;
                S.fleets[nfw].state = 2;
                F.ships[1] -= landings;
              } else S.fleets[nfw].owner = 0;
            }
            want_here++;
          }
        }
      }
    }
    if (want_here > 0) {
      let nfw = fleet_new(S, F.star, o, 0, 0, 0, 0, 0, 0);
      if (nfw < 1 && guard_here > 0) {
        S.fleets[nfw].owner = 0;    // PRESERVED-BUG: writes fleets[0] when full
        nfw = guard_here;
      }
      if (nfw > 0) {
        guard_here = nfw;
        S.fleets[nfw].dest = F.star;
        S.fleets[nfw].state = 1;
        let gave = 0;
        if (F.ships[2] > 0) {
          asw = want_here;
          if (asw > F.ships[2]) asw = F.ships[2];
          S.fleets[nfw].ships[2] += asw;
          F.ships[2] -= asw;
          want_here -= asw;
          gave = 1;
        }
        if (want_here > 0 && F.ships[3] > 0) {
          asw = want_here;
          if (asw > F.ships[3]) asw = F.ships[3];
          S.fleets[nfw].ships[3] += asw;
          F.ships[3] -= asw;
          want_here -= asw;
          gave = 1;
        }
        if (want_here > 0 && F.ships[4] > 0) {
          asw = want_here;
          if (asw > F.ships[4]) asw = F.ships[4];
          S.fleets[nfw].ships[4] += asw;
          F.ships[4] -= asw;
          want_here -= asw;
          gave = 1;
        }
        if (want_here > 0 && F.ships[5] > 0) {
          asw = want_here;
          if (asw > F.ships[5]) asw = F.ships[5];
          S.fleets[nfw].ships[5] = asw;   // sic: assignment, not += (as in C)
          F.ships[5] -= asw;
          want_here -= asw;
          gave = 1;
        }
        if (gave === 0) S.fleets[nfw].owner = 0;
      } else S.fleets[0].owner = 0;      // PRESERVED-BUG: writes fleets[0]
    }
    if (found) {
      if (S.players[F.owner].level > 0 && (!S.prod_turn || rnd(5) < 4)) {
        if (S.ai[F.owner].target !== F.star || rnd(5) < 3) {
          let nfw = -1;
          if (F.ships[2] > 0) { nfw = fleet_new(S, F.star, o, 0, 0, 1, 0, 0, 0); F.ships[2]--; }
          else if (F.ships[3] > 0) { nfw = fleet_new(S, F.star, o, 0, 0, 0, 1, 0, 0); F.ships[3]--; }
          else if (F.ships[4] > 0) { nfw = fleet_new(S, F.star, o, 0, 0, 0, 0, 1, 0); F.ships[4]--; }
          else if (F.ships[5] > 0) { nfw = fleet_new(S, F.star, o, 0, 0, 0, 0, 0, 1); F.ships[5]--; }
          if (nfw > 0) {
            S.fleets[nfw].dest = F.star;
            S.fleets[nfw].state = 1;
          } else if (nfw === 0) S.fleets[nfw].owner = 0;
        } else {
          if (guard_here > 0) {
            const nfw = guard_here;
            S.fleets[nfw].ships[1] += F.ships[1];
            S.fleets[nfw].ships[2] += F.ships[2];
            S.fleets[nfw].ships[3] += F.ships[3];
            S.fleets[nfw].ships[4] += F.ships[4];
            S.fleets[nfw].ships[5] += F.ships[5];
            F.ships[1] = 0;
            F.ships[2] = 0;
            F.ships[3] = 0;
            F.ships[4] = 0;
            F.ships[5] = 0;
          } else {
            const nfw = fleet_new(S, F.star, o, 0, F.ships[1], F.ships[2], F.ships[3], F.ships[4], F.ships[5]);
            if (nfw > 0) {
              S.fleets[nfw].dest = F.star;
              S.fleets[nfw].state = 1;
              F.ships[1] = 0;
              F.ships[2] = 0;
              F.ships[3] = 0;
              F.ships[4] = 0;
              F.ships[5] = 0;
            } else S.fleets[nfw].owner = 0;
          }
        }
      }
    }
  }
  if (F.ships[0] < 1 && F.ships[1] < 1 && F.ships[2] < 1 && F.ships[3] < 1 && F.ships[4] < 1 && F.ships[5] < 1) {
    if (f === S.starfleet[F.star][F.owner]) S.starfleet[F.star][F.owner] = 0;
    F.owner = 0;
  }
}

// --------------------------------------------------------------------------
// 0A4C:511B ai_init -- resets the computer players' state for a new game.
// --------------------------------------------------------------------------
export function ai_init(S) {
  ensureAiState(S);
  const rnd = (n) => S.rng.rnd(n);
  let p2 = 1;
  do {
    const A = S.ai[p2];
    A.mode = 0;
    A.wait = 0;
    A.lv_ship = 0;
    A.lv_r = 0;
    A.lv_i = 0;
    A.wait2 = 0;
    A.atk_need = 0;
    A.target = 0;
    A.base = 0;
    A.homebase = 0;
    let j = 1;
    do { A.grudge[j] = 0; } while (++j < 5);
    A.ships = 0;
    A.tech_focus = rnd(3);
  } while (++p2 < 5);
  S.early_attacker = 0;
}

// --------------------------------------------------------------------------
// 0A4C:51C0 ai_near_own -- distance from planet pl to the nearest other planet
// of player p (at most 50).
// --------------------------------------------------------------------------
export function ai_near_own(S, pl, p) {
  let best = 50;
  let i0 = 1;
  do {
    if (S.planets[i0].owner === p && i0 !== pl) {
      const x = starDist(S.stars[S.planets[pl].star], S.stars[S.planets[i0].star]);
      if (x < best) best = x;
    }
  } while (++i0 < 108);
  return best;
}

// --------------------------------------------------------------------------
// 0A4C:5237 ai_near_human -- distance from planet pl to the nearest planet of a
// player at level 3 (at most 50). (Callers pass a second argument the C
// ignores; we accept only pl.)
// --------------------------------------------------------------------------
export function ai_near_human(S, pl) {
  let best = 50;
  let i0 = 1;
  do {
    if (S.players[S.planets[i0].owner].level === 3) {
      const x = starDist(S.stars[S.planets[pl].star], S.stars[S.planets[i0].star]);
      if (x < best) best = x;
    }
  } while (++i0 < 108);
  return best;
}

// --------------------------------------------------------------------------
// 0A4C:52B0 ai_escort -- fleet f gives the new colony fleet nf an escort of one
// warship per ten colonists, heaviest types first.
// --------------------------------------------------------------------------
export function ai_escort(S, f, nf) {
  const F = S.fleets[f];
  const NF = S.fleets[nf];
  if (NF.ships[1] < 1) return;
  let need = T(NF.ships[1] / 10) + 1;
  if (F.ships[5] > 0 && need > 0) {
    let n = need;
    if (n > F.ships[5]) n = F.ships[5];
    NF.ships[5] = n;
    need -= n;
    F.ships[5] -= n;
  }
  if (F.ships[4] > 0 && need > 0) {
    let n = need;
    if (n > F.ships[4]) n = F.ships[4];
    NF.ships[4] = n;
    need -= n;
    F.ships[4] -= n;
  }
  if (F.ships[3] > 0 && need > 0) {
    let n = need;
    if (n > F.ships[3]) n = F.ships[3];
    NF.ships[3] = n;
    need -= n;
    F.ships[3] -= n;
  }
  if (F.ships[2] > 0 && need > 0) {
    let n = need;
    if (n > F.ships[2]) n = F.ships[2];
    NF.ships[2] = n;
    F.ships[2] -= n;     // sic: the C does not decrement `need` in this last block
  }
}

// --------------------------------------------------------------------------
// 0A4C:53FF ai_refuge -- the nearest safe star in range of player p to star s,
// with some randomness; -1 if none within 50.
// --------------------------------------------------------------------------
export function ai_refuge(S, s, p) {
  ensureAiState(S);
  const rnd = (n) => S.rng.rnd(n);
  const adv = S.options[10];
  let best = 50;
  let shelter = -1;
  let js = 0;
  do {
    if (js !== s && !S.stars[js].nova && (!adv || in_range(S, js, p))) {
      const cost = starDist(S.stars[s], S.stars[js]) + rnd(5);
      if (cost < best) {
        best = cost;
        shelter = js;
      }
    }
  } while (++js < 54);
  return shelter;
}

/*
 * Hand-traced self-test (not executed):
 *   ai_near_own(S, pl, p) with no other planet of p: loops i0=1..107, never
 *   finds owner===p && i0!==pl, returns best=50. Matches C's default.
 *
 *   ai_want integer-div: turn=30 -> scouts_max = trunc(30/6)+1 = 6 > 4 -> 4.
 *
 *   ai_grudge: top=0 (fresh game) -> top=4; winner=0 -> players[0].level 0 < 3
 *   -> top=2; a level-0 player raises grudge[winner] toward 2.
 */
