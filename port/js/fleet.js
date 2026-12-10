// fleet.js -- fleets: creation, merging, movement and the hex-map geometry
// they move on. Ported from reconstruction/src/fleet.c (segment 043D).
//
// This file ports ONLY the geometry + fleet-management logic. The fleet-window
// UI (fleet_open/close/draw/row/list_draw/list_fit/buttons/title/command/key/
// ship_info/modal and view_refresh) is deferred until the window library lands.
//
// Porting contract (see core.js): every function takes the state `S` first;
// there are no C globals -- each global access is translated to a field of S:
//   g_fleets -> S.fleets      g_stars    -> S.stars
//   g_starfleet -> S.starfleet g_planets -> S.planets
//   g_players -> S.players    g_speed    -> S.speed      g_range -> S.range
//   g_advanced -> S.options[10]
//   g_cur_fleet -> S.cur_fleet  g_cur_star -> S.cur_star  g_cur_player -> S.cur_player
//
// FLEET.ships[6] index convention (AUTHORITATIVE, read straight from fleet.c):
//   [0] scouts, [1] transports, [2] Mark1, [3] Mark2, [4] Mark3, [5] Mark4.
//   fleet_new / fleet_add assign the (scouts,transp,mk1,mk2,mk3,mk4) args to
//   ships[0..5] in that order; fleet_ships maps UI type 6 -> ships[0] (Sct) and
//   type 1 -> ships[1] (Trn); fleet_list_draw passes ships[0] as "Sct" and
//   ships[1] as "Trn"; fleet_speed indexes g_speed[0..5] which core's SPEED
//   table documents as "scout, transport, Mk1..Mk4". NOTE: this disagrees with
//   the "0 colonists, 1 scouts" note in core.js -- see the report.
//
// Coordinate convention: fleet.c's hex geometry treats the Y axis as the
// staggered column coordinate (odd_col(y)) with extent 34, and X as the other
// axis with extent 23. core.js's hexDist/oddCol use exactly this (oddCol(a.y)),
// so the literal ports of hex_dir/hex_step/star_dir below are consistent with
// the imported primitives. (star_dist in core wraps the axes the other way than
// fleet.c's star_dir -- flagged in the report; star_dir is ported verbatim.)

import { hexDist, starDist, oddCol } from './core.js';

// Optional side-effect hooks (star_mark/map_goto/cursor_hide/sfx_zap live in
// map.c/sfx.c, not yet ported). Called only for their visual/audio effect.
function uiHook(S, name, ...args) {
  const h = S.hooks && S.hooks[name];
  if (typeof h === 'function') h(S, ...args);
}

// fleet_new (043D:0163) -- claim the first free fleet slot at `star` for
// `player`, stocked with the given ship counts. Returns the slot (1..107) or 0.
export function fleet_new(S, star, player, scouts, transp, mk1, mk2, mk3, mk4) {
  let found = 0;
  for (let fl = 1; fl < 108; fl++) {
    if (found) break;
    if (S.fleets[fl].owner === 0) {
      const f = S.fleets[fl];
      f.star = star;
      f.owner = player;
      f.dest = star;
      f.state = 0;
      f.y = S.stars[star].y;
      f.x = S.stars[star].x;
      f.ships[0] = scouts;
      f.ships[1] = transp;
      f.ships[2] = mk1;
      f.ships[3] = mk2;
      f.ships[4] = mk3;
      f.ships[5] = mk4;
      found = fl;
    }
  }
  return found;
}

// fleet_add (043D:006A) -- add ships to `player`'s idle fleet at `star`,
// creating it if needed. A star that has gone nova (nova >= 2) rejects the
// arrival with a zap.
export function fleet_add(S, star, player, scouts, transp, mk1, mk2, mk3, mk4, redraw) {
  if (S.stars[star].nova < 2) {
    if (S.starfleet[star][player] === 0) {
      S.starfleet[star][player] =
        fleet_new(S, star, player, scouts, transp, mk1, mk2, mk3, mk4);
    } else {
      const fl = S.starfleet[star][player];
      S.fleets[fl].ships[0] += scouts;
      S.fleets[fl].ships[1] += transp;
      S.fleets[fl].ships[2] += mk1;
      S.fleets[fl].ships[3] += mk2;
      S.fleets[fl].ships[4] += mk3;
      S.fleets[fl].ships[5] += mk4;
    }
    if (redraw) uiHook(S, 'star_mark', star, player);
  } else {
    uiHook(S, 'map_goto', star, 0);
    uiHook(S, 'star_mark', star, player);
    uiHook(S, 'cursor_hide', S.cursor_row, S.cursor_col);
    uiHook(S, 'sfx_zap');
  }
}

// fleet_speed (043D:06F7) -- a fleet moves at the speed of its slowest ship.
// Empty fleets return 999.
export function fleet_speed(S, f) {
  let speed = 999;
  const sh = S.fleets[f].ships;
  if (sh[0] > 0) speed = S.speed[0];
  if (sh[1] > 0 && speed > S.speed[1]) speed = S.speed[1];
  if (sh[2] > 0 && speed > S.speed[2]) speed = S.speed[2];
  if (sh[3] > 0 && speed > S.speed[3]) speed = S.speed[3];
  if (sh[4] > 0 && speed > S.speed[4]) speed = S.speed[4];
  if (sh[5] > 0 && speed > S.speed[5]) speed = S.speed[5];
  return speed;
}

// star_dir (043D:084D) -- the hex direction (1..6, 0 = same cell) from position
// `a` toward the nearest toroidal image of star `b`. Mirrors star_dist's wrap
// search (a/b are {x, y}; y wraps by 34, x by 23 in fleet.c's convention) but
// returns the direction of the closest image instead of its distance.
// Reuses core's hexDist (identical to fleet.c hex_dist).
export function star_dir(S, a, b) {
  const ilo = a.y < 17 ? -1 : 0;
  const jlo = a.x < 11 ? -1 : 0;
  let best = 9999;
  let dir = 0;
  for (let i = ilo; i < ilo + 2; i++)
    for (let j0 = jlo; j0 < jlo + 2; j0++) {
      const tile = { y: b.y + 34 * i, x: b.x + 23 * j0 };
      const dist = hexDist(a, tile);
      if (dist < best) {
        best = dist;
        dir = hex_dir(S, a, tile);
      }
    }
  return dir;
}

// hex_dir (043D:099D) -- direction 1..6 from `a` to `b` on the staggered grid
// (0 if they coincide). Odd columns (odd_col on the y coordinate) are offset.
export function hex_dir(S, a, b) {
  const odd = oddCol(a.y);
  const dyv = b.y - a.y;
  let adys = dyv;
  if (dyv < 0) adys = -dyv;
  const dxw = a.x - b.x;
  let adx = dxw;
  if (dxw < 0) adx = -dxw;
  let dir;
  if (dyv === 0 && dxw === 0) {
    dir = 0;
  } else if (odd) {
    if (dxw >= 0) {
      if (adys * 1.5 <= adx) dir = 1;
      else if (dyv >= 0) dir = 2;
      else dir = 6;
    } else {
      if (adys * 1.5 < adx) dir = 4;
      else if (dyv < 0) dir = 5;
      else dir = 3;
    }
  } else {
    if (dxw > 0) {
      if (adys * 1.5 < adx) dir = 1;
      else if (dyv < 0) dir = 6;
      else dir = 2;
    } else {
      if (adys * 1.5 <= adx) dir = 4;
      else if (dyv < 0) dir = 5;
      else dir = 3;
    }
  }
  return dir;
}

// hex_step (043D:0AAA) -- advance `pos` one hex in direction `dir` (1..6), then
// wrap on the torus. Mutates pos.{x,y} in place (the C takes HEXPOS *pos).
// y wraps 0..33 (extent 34), x wraps 0..22 (extent 23).
export function hex_step(S, pos, dir) {
  if (dir > 0 && dir < 7) {
    if (oddCol(pos.y) === false) {
      switch (dir) {
        case 1: pos.x--; break;
        case 2: pos.y++; pos.x--; break;
        case 3: pos.y++; break;
        case 4: pos.x++; break;
        case 5: pos.y--; break;
        case 6: pos.y--; pos.x--; break;
      }
    } else {
      switch (dir) {
        case 1: pos.x--; break;
        case 2: pos.y++; break;
        case 3: pos.y++; pos.x++; break;
        case 4: pos.x++; break;
        case 5: pos.y--; pos.x++; break;
        case 6: pos.y--; break;
      }
    }
  }
  if (pos.y < 0) pos.y = 33;
  else if (pos.y >= 34) pos.y = 0;
  if (pos.x < 0) pos.x = 22;
  else if (pos.x >= 23) pos.x = 0;
}

// player_at (main.c 0000:2347) -- reproduced locally (main.c not yet ported):
// at_pl = player `p` owns a planet at star `s`; at_fl = p has an idle fleet
// there. Only at_pl is used by in_range. Replace with the main.c port later.
function playerAt(S, p, s) {
  const at_fl = S.starfleet[s][p] > 0 ? 1 : 0;
  let at_pl = 0;
  const star = S.stars[s];
  for (let i = 0; i < star.nplanets; i++)
    if (S.planets[star.first_planet + i].owner === p) at_pl = 1;
  return { at_fl, at_pl };
}

// in_range (043D:0B8C) -- is `star` within `player`'s current navigation range
// of a planet they own? A planet at the star itself is always in range. Range
// limit comes from g_range[tech_r], +1 for mid nav-tech at low experience.
// Reuses core's starDist for the toroidal distance.
export function in_range(S, star, player) {
  const { at_pl } = playerAt(S, player, star);
  if (at_pl) return 1;
  let limit = S.range[S.players[player].tech_r];
  if (S.players[player].tech_r > 0 && S.players[player].tech_r < 3
      && S.players[player].level < 3)
    limit++;
  let last = -1;
  let found = 0;
  for (let i = 0; i < 108; i++) {
    if (found) break;
    if (S.planets[i].star !== last && S.planets[i].owner === player) {
      if (starDist(S.stars[star], S.stars[S.planets[i].star]) <= limit)
        found = 1;
      else
        last = S.planets[i].star;
    }
  }
  return found;
}

// fleet_find_here (043D:0E9F) -- point g_starfleet[cur_star][cur_player] at the
// first idle fleet of the current player at the current star, or clear it.
export function fleet_find_here(S) {
  let found = false;
  let i = 1;
  while (!found) {
    if (i >= 108) break;
    if (S.fleets[i].owner === S.cur_player && S.fleets[i].star === S.cur_star
        && S.fleets[i].state === 0) {
      found = true;
      S.starfleet[S.cur_star][S.cur_player] = i;
    }
    i++;
  }
  if (!found) S.starfleet[S.cur_star][S.cur_player] = 0;
}

// fleet_next (043D:0FD0) -- advance g_cur_fleet to the next fleet of the current
// player at the current star that is not already moving (state 2), wrapping
// round the 1..107 slot ring. Sets g_cur_fleet to 0 when there is none.
export function fleet_next(S) {
  const unset = S.cur_fleet < 1 || S.cur_fleet > 108;
  if (unset) S.cur_fleet = 0;
  const start = S.cur_fleet;
  S.cur_fleet++;
  let found = false;
  do {
    if (start === S.cur_fleet && (!unset || S.cur_fleet === 108)) break;
    if (S.cur_fleet >= 108) S.cur_fleet = 1;
    if (S.fleets[S.cur_fleet].star === S.cur_star
        && S.fleets[S.cur_fleet].owner === S.cur_player
        && S.fleets[S.cur_fleet].state !== 2)
      found = true;
    if (!found) S.cur_fleet++;
  } while (!found);
  if ((unset && !found) || start === S.cur_fleet) S.cur_fleet = 0;
}

// fleet_ships (043D:108A) -- ship count of UI column `type` in g_cur_fleet.
// Column order: 1 Trn, 2 Mk1, 3 Mk2, 4 Mk3, 5 Mk4, 6 Sct (-> ships[0]).
// (No default: the C relies on callers passing 1..6.)
export function fleet_ships(S, type) {
  switch (type) {
    case 1: return S.fleets[S.cur_fleet].ships[1];
    case 2: return S.fleets[S.cur_fleet].ships[2];
    case 3: return S.fleets[S.cur_fleet].ships[3];
    case 4: return S.fleets[S.cur_fleet].ships[4];
    case 5: return S.fleets[S.cur_fleet].ships[5];
    case 6: return S.fleets[S.cur_fleet].ships[0];
  }
}

// fleet_setships (043D:1113) -- set that ship count in g_cur_fleet to count+delta.
export function fleet_setships(S, type, count, delta) {
  switch (type) {
    case 1: S.fleets[S.cur_fleet].ships[1] = count + delta; break;
    case 2: S.fleets[S.cur_fleet].ships[2] = count + delta; break;
    case 3: S.fleets[S.cur_fleet].ships[3] = count + delta; break;
    case 4: S.fleets[S.cur_fleet].ships[4] = count + delta; break;
    case 5: S.fleets[S.cur_fleet].ships[5] = count + delta; break;
    case 6: S.fleets[S.cur_fleet].ships[0] = count + delta; break;
  }
}

// ---- fleet management / movement (fleet.c) --------------------------------

// fleets_init -- clear every fleet and the per-star index.
export function fleets_init(S) {
  for (let s = 1; s < 108; s++) S.fleets[s].owner = 0;
  for (let s = 0; s < 54; s++) for (let p = 1; p < 5; p++) S.starfleet[s][p] = 0;
}

// fleets_reindex -- rebuild g_starfleet from the idle (state 0) fleets.
export function fleets_reindex(S) {
  for (let s = 0; s < 54; s++) for (let p = 1; p < 5; p++) S.starfleet[s][p] = 0;
  for (let s = 1; s < 108; s++)
    if (S.fleets[s].owner > 0 && S.fleets[s].state === 0)
      S.starfleet[S.fleets[s].star][S.fleets[s].owner] = s;
}

// stars_update_seen -- any star with one of a player's fleets becomes "seen".
export function stars_update_seen(S) {
  for (let s = 0; s < 54; s++) for (let p = 1; p < 5; p++)
    if (S.starfleet[s][p] > 0) S.stars[s].seen[p] = 1;
}

// fleets_move -- advance every moving fleet toward its destination. dest >= 0
// is a star (travel fleet_speed hex steps, arriving == merge via fleet_add);
// dest < 0 is a transport landing on planet (-dest-1) of its current star.
export function fleets_move(S) {
  for (let player = 1; player < 5; player++) {
    for (let i = 1; i < 108; i++) {
      const F = S.fleets[i];
      if (F.owner !== player) continue;
      if (F.state === 1) F.state = 2;
      if (F.state !== 2) continue;
      if (F.dest >= 0) {
        let hit = 0;
        const steps = fleet_speed(S, i);
        for (let step = 0; step < steps && !hit; step++) {
          hex_step(S, F, star_dir(S, F, S.stars[F.dest]));
          if (S.grid[F.y][F.x] >= 55 && S.debris) hit = 1;
          else if (S.grid[F.y][F.x] === F.dest) {
            F.owner = 0;
            fleet_add(S, F.dest, player, F.ships[0], F.ships[1], F.ships[2], F.ships[3], F.ships[4], F.ships[5], 1);
            hit = 1;
          }
        }
      } else {
        let planet = -F.dest - 1 + S.stars[F.star].first_planet;
        const P = S.planets[planet];
        if (P.orig_owner === player) {
          P.pop_cur += F.ships[1];
          if (S.plans && S.plans[planet]) S.plans[planet].service += F.ships[1];
        } else if (P.pop_cur === 0) {
          P.pop_cur = F.ships[1];
          if (S.plans && S.plans[planet]) S.plans[planet].service = P.pop_cur;
          P.owner = player; P.orig_owner = player;
          S.players[player].home = P.star;
        } else {
          if (S.options[10]) P.armies += F.ships[1]; else P.pdbs += F.ships[1];
          P.owner = player;
          S.players[player].home = P.star;
        }
        F.owner = 0;
      }
    }
    uiHook(S, 'stars_redraw');   // the C delays 33ms and repaints per player
  }
}

/*
 * Hand-traced self-tests (not executed), with core.js's oddCol/hexDist:
 *
 *   oddCol(4) === false (even col), oddCol(5) === true (odd col).
 *
 *   hex_dir(S, {x:5,y:4}, {x:5,y:2}):   // straight up, even column
 *       dyv=-2, dxw=0 -> even branch, dxw>0 false -> else:
 *       adys*1.5 (3) <= adx (0)? no; dyv<0? yes -> dir 5.    => 5
 *   hex_dir(S, {x:5,y:4}, {x:8,y:4}):   // +x, even column
 *       dyv=0, dxw=-3 -> even branch, else: 0 <= 3 -> dir 4. => 4
 *
 *   star_dir(S, {x:5,y:4}, {x:5,y:2}):  // no wrap needed
 *       nearest image is b itself (hexDist 2 at i=0,j=0); hex_dir -> 5. => 5
 *
 *   hex_step(S, p={x:5,y:4}, 5): even col, dir 5 -> p.y-- -> {x:5,y:3}
 *       (consistent with hex_dir==5 pointing from y=4 toward y=2).
 *
 *   in_range(S, s, p) where player p owns a planet at star s:
 *       playerAt -> at_pl=1 -> returns 1 immediately.
 */
