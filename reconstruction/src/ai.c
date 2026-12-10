/*
 * ai.c -- computer players: scouting, fleet orders, production
 * (code segment 0A4C)
 *
 * Reconstructed from RFTS.EXE v3.01, image 0x0A4CD-0x0F95F.
 */

#include "rfts.h"

/* what ai_assess / ai_home_score found out about the galaxy */
typedef struct sit {
    int weak;                   /* +00 own planets with little industry */
    int growing;                /* +02 own planets that can still grow */
    int grown;                  /* +04 own planets fully built */
    int conquered;              /* +06 planets taken from other players */
    int atk_pl;                 /* +08 best planet to attack */
    int atk_v;                  /* +0A its score */
    int atk_def;                /* +0C its defence strength */
    int col_pl;                 /* +0E best planet to colonise */
    int col_v;                  /* +10 its score */
    int home_v;                 /* +12 best own planet: score */
    int home_pl;                /* +14 and index */
} SIT;

/* what ai_want wants a planet to produce */
typedef struct want {
    int industry;               /* -20 */
    int colonists;              /* -1E */
    int explorers;              /* -1C scouts, or Mark 1s with option 10 */
    int pdb;                    /* -1A */
    int army;                   /* -18 */
    int warships;               /* -16 warships to add, best type first */
    int social;                 /* -14 */
    int envir;                  /* -12 */
    int ship_tech;              /* -10 */
    int nav_tech;               /* -0E */
    int ind_tech;               /* -0C */
    int service;                /* -0A */
} WANT;

/* 0A4C:000D -- send each idle scout of player p, one ship at a time, to
 * the most promising unexplored star */
void ai_scouts(p)
int p;
{
    int scout, min_dist, k, dist, u80, fl, score, goal, best_val, js, cur_s, found;

    if (g_advanced)
        ai_scouts10(p);
    else
        for (fl = 1; fl < 108; fl++) {
            if (g_fleets[fl].owner == p && g_fleets[fl].ships[0] > 0 && g_fleets[fl].state == 0) {
                for (k = 0; k < g_fleets[fl].ships[0]; k++) {
                    scout = fleet_new(g_fleets[fl].star, p, 1, 0, 0, 0, 0, 0);
                    goal = rnd(54) - 1;
                    best_val = 1;
                    cur_s = 0;
                    do {
                        score = 0;
                        if (g_stars[cur_s].nova == 0 && g_fleets[fl].star != cur_s && !g_stars[cur_s].seen[p]) {
                            idle_hook();
                            score = 30 - star_dist(&g_fleets[fl].x, &g_stars[cur_s]);
                            if (g_starclass[cur_s] == 2)
                                score += 2;
                            if (score > best_val) {
                                found = 0;
                                js = 1;
                                do {
                                    if (found)
                                        break;
                                    if (g_fleets[js].owner == p && g_fleets[js].dest == cur_s && g_fleets[js].state > 0) {
                                        found = 1;
                                        score = 0;
                                    }
                                } while (++js < 108);
                                if (!found && (!g_tf_setup || g_turn >= 6)) {
                                    min_dist = 50;
                                    js = 0;
                                    do {
                                        if (g_planets[js].owner == p) {
                                            dist = star_dist(&g_stars[cur_s], &g_stars[g_planets[js].star]);
                                            if (dist < min_dist)
                                                min_dist = dist;
                                        }
                                    } while (++js < 108);
                                    score -= min_dist * 2 / g_speed_transports;
                                }
                            }
                        }
                        if (score > best_val) {
                            best_val = score;
                            goal = cur_s;
                        }
                    } while (++cur_s < 54);
                    g_fleets[scout].dest = goal;
                    g_fleets[scout].state = 1;
                }
                g_fleets[fl].ships[0] = 0;
            }
        }
    view_refresh();
}

/* 0A4C:025E -- option 10: pick up to four unexplored stars in range,
 * ranked by a random score (one better for class 2), and send the
 * nearest idle ship of type 2 to each */
void ai_scouts10(p)
int p;
{
    int vals[4], interest, fs, min_dist, dist, i, idx, goals[4], s, nearest_f, newf;

    i = 0;
    do {
        goals[i] = -1;
        vals[i] = 0;
    } while (++i < 4);
    s = 0;
    do {
        if (!g_stars[s].seen[p] && g_stars[s].nova < 2) {
            idle_hook();
            if (in_range(s, p)) {
                interest = rnd(3);
                if (g_starclass[s] == 2)
                    interest++;
                for (i = 0; i < 4; i++)
                    if (vals[i] < interest) {
                        for (idx = 3; idx > i; idx--) {
                            goals[idx] = goals[idx - 1];
                            vals[idx] = vals[idx - 1];
                        }
                        goals[i] = s;
                        vals[i] = interest;
                        i = 4;
                    }
            }
        }
    } while (++s < 54);
    i = 0;
    do {
        if (goals[i] <= -1)
            break;
        s = goals[i];
        nearest_f = 0;
        min_dist = 999;
        fs = 1;
        do {
            idle_hook();
            if (g_fleets[fs].owner == p && g_fleets[fs].ships[2] > 0 && g_fleets[fs].state == 0) {
                dist = star_dist(&g_stars[s], &g_stars[g_fleets[fs].star]);
                if (dist < min_dist) {
                    nearest_f = fs;
                    min_dist = dist;
                }
            }
        } while (++fs < 108);
        if (!nearest_f)
            i = 4;
        else {
            g_fleets[nearest_f].ships[2]--;
            newf = fleet_new(g_fleets[nearest_f].star, p, 0, 0, 1, 0, 0, 0);
            g_fleets[newf].dest = s;
            g_fleets[newf].state = 1;
        }
    } while (++i < 4);
    view_refresh();
}

/* 0A4C:0449 -- one turn of computer player p: count its ships, decide
 * between attack, build-up and waiting, and set the tech levels it
 * aims for */
void ai_turn(p)
int p;
{
    int i;
    SIT sit;
    int other_p, enemy_str, world_at, fleet_at;

    ai_grudge(p);
    g_ai[p].ships = 0;
    i = 1;
    do {
        if (g_fleets[i].owner == p)
            if (g_advanced)
                g_ai[p].ships += g_fleets[i].ships[2];
            else
                g_ai[p].ships += g_fleets[i].ships[0];
    } while (++i < 108);
    if (g_stars[g_ai[p].target].nova) {
        g_ai[p].wait = 0;
        g_ai[p].wait2 = 0;
        g_ai[p].mode = 0;
    }
    if (g_ai[p].wait > 0) {
        g_ai[p].wait--;
        ai_home_score(&sit, p);
        if (!g_options[0]) {
            enemy_str = 0;
            other_p = 1;
            do {
                i = g_starfleet[g_ai[p].base][other_p];
                if (other_p != p && i > 0)
                    enemy_str += g_fleets[i].ships[2] * 4 + g_fleets[i].ships[3] * 6
                        + g_fleets[i].ships[4] * 10 + g_fleets[i].ships[5] * 20;
            } while (++other_p < 5);
            if (enemy_str > 12 || g_stars[g_ai[p].base].nova)
                ai_pick_base(p);
        }
    } else if (g_ai[p].wait2 > 0) {
        g_ai[p].wait2--;
        ai_home_score(&sit, p);
    } else {
        if (p == g_early_attacker)
            g_early_attacker = 0;
        ai_assess(&sit, p);
        if (sit.col_v < 2 && g_turn < 10)
            g_ai[p].tech_focus = 2;
        if (sit.weak + sit.growing / 2 >= sit.grown && !g_options[0])
            g_ai[p].thrift = 1;
        else
            g_ai[p].thrift = 0;
        if (sit.col_v > 1) {
            if (g_turn < 10) {
                if (g_tf_setup && sit.grown < 1)
                    sit.col_v += 10;
                else
                    sit.col_v -= 10;
            } else if (g_turn > 20) {
                if (sit.grown + sit.weak + sit.growing < 5)
                    sit.col_v += rnd(5) + 5;
            } else
                sit.col_v += 5;
            if (sit.weak + sit.growing == 0)
                sit.col_v += rnd(5) + 5;
            else if (sit.weak + sit.growing >= sit.grown)
                sit.col_v -= rnd(5) + sit.weak + sit.growing;
            if (g_advanced && g_players[p].rps < 100)
                sit.col_v -= 5;
        } else if (g_advanced)
            g_ai[p].tech_focus = 2;
        if (sit.atk_v > 1) {
            if (g_turn > 20)
                sit.atk_v += 5;
            if (sit.weak + sit.growing >= sit.grown)
                sit.atk_v -= rnd(5) + 2;
            if (sit.weak + sit.growing + sit.grown <= sit.conquered) {
                sit.atk_v -= rnd(5);
                if (g_advanced)
                    sit.atk_v -= 5;
            }
            if (g_players[p].rps > 5000)
                sit.atk_v += 15;
        }
        if ((g_turn > 9 || !g_early_attacker) && rnd(30) <= sit.atk_v) {
            g_ai[p].wait = rnd(3) + 4;
            g_ai[p].wait2 = 0;
            g_ai[p].mode = 2;
            g_ai[p].target = g_planets[sit.atk_pl].star;
            g_ai[p].atk_need = sit.atk_def;
            ai_pick_base(p);
            if (g_turn < 10)
                g_early_attacker = p;
        } else if (rnd(30) <= sit.col_v) {
            g_ai[p].mode = 1;
            g_ai[p].target = g_planets[sit.col_pl].star;
            g_ai[p].wait2 = rnd(3) + 2;
            g_ai[p].wait = 0;
        } else {
            g_ai[p].mode = 0;
            g_ai[p].wait2 = 0;
            g_ai[p].wait = 0;
        }
    }
    if (rnd(10) < sit.home_v) {
        if (g_planets[sit.home_pl].star < 0 || g_planets[sit.home_pl].star >= 54)
            g_ai[p].homebase = g_players[p].home;
        else
            g_ai[p].homebase = g_planets[sit.home_pl].star;
    } else if (player_at(&fleet_at, &world_at, p, g_ai[p].homebase), !fleet_at) {
        if (g_planets[sit.home_pl].star < 0 || g_planets[sit.home_pl].star >= 54)
            g_ai[p].homebase = g_players[p].home;
        else
            g_ai[p].homebase = g_planets[sit.home_pl].star;
    }
    g_ai[p].lv_ship = g_players[p].tech_ship;
    if (g_turn > 80)
        g_ai[p].lv_ship = 3;
    else if (g_turn > 40 && g_ai[p].lv_ship < 2)
        g_ai[p].lv_ship = 2;
    else if (g_turn > 15 && g_ai[p].lv_ship < 1)
        g_ai[p].lv_ship = 1;
    g_ai[p].lv_r = g_players[p].tech_r;
    g_ai[p].lv_i = g_players[p].tech_i;
    if (g_advanced) {
        if (g_turn > 80) {
            g_ai[p].lv_r = 3;
            g_ai[p].lv_i = 3;
        } else if (g_turn > 40) {
            if (g_ai[p].lv_r < 2)
                g_ai[p].lv_r = 2;
            if (g_ai[p].lv_i < 2)
                g_ai[p].lv_i = 2;
        } else if (g_turn > 15) {
            if (g_ai[p].lv_r < 1)
                g_ai[p].lv_r = 1;
            if (g_ai[p].lv_i < 2)
                g_ai[p].lv_i = 2;
        } else if (g_ai[p].lv_i < 1)
            g_ai[p].lv_i = 1;
        if (rnd(3) > 2)
            switch (g_ai[p].tech_focus) {
            case 1:
                g_ai[p].lv_ship = 3;
                g_ai[p].lv_r--;
                g_ai[p].lv_i--;
                break;
            case 2:
                g_ai[p].lv_r = 3;
                g_ai[p].lv_ship--;
                g_ai[p].lv_i--;
                break;
            case 3:
                g_ai[p].lv_i = 3;
                g_ai[p].lv_ship--;
                g_ai[p].lv_r--;
                break;
            }
    }
}

/* 0A4C:0BF1 -- while waiting: pick the own planet best suited as a base
 * (sit->home_pl, sit->home_v) */
void ai_home_score(sit, p)
SIT *sit;
int p;
{
    int last, u, i, f, rival, worth, world_at, fleet_at;

    last = 0;
    sit->home_v = 0;
    i = 0;
    do {
        if (g_planets[i].owner == p) {
            worth = g_planets[i].ind_max / 10 + rnd(3);
            if (g_advanced)
                worth += (3 - g_planets[i].klass) * 2;
            rival = 1;
            do {
                if (rival != p) {
                    player_at(&fleet_at, &world_at, rival, g_planets[i].star);
                    if (world_at)
                        worth += rnd(5) + 5;
                    if (fleet_at)
                        worth += rnd(10) + 5;
                }
            } while (++rival < 5);
            if (g_planets[i].orig_owner != p) {
                if (g_advanced) {
                    if (g_planets[i].armies * 2 < g_planets[i].pop_cur)
                        worth += g_planets[i].armies + rnd(5) + 10;
                } else if (g_planets[i].pdbs * 2 < g_planets[i].pop_cur)
                    worth += g_planets[i].pdbs + rnd(5) + 10;
                if (g_planets[i].star == g_ai[p].target)
                    worth += rnd(5) + 2;
            } else if ((g_planets[i].industry < 10 || g_planets[i].soc_env < 40)
                    && g_planets[i].pop_cur > 5 && g_planets[i].pop_cur < 20)
                worth += g_planets[i].ind_max / 2 + rnd(5);
            if (g_stars[g_planets[i].star].nova)
                worth = 0;
            if (g_planets[i].star == g_ai[p].homebase)
                last = last;    /* sic: the store is dropped, the load kept */
            last = worth;
            if (sit->home_v < last) {
                sit->home_v = last;
                sit->home_pl = i;
            }
        }
    } while (++i < 108);
    sit->home_v -= last;
    if (last < 1 && sit->home_v < 1) {
        sit->home_v = 999;
        sit->home_pl = g_stars[g_players[p].home].first_planet;
        f = 1;
        do {
            if (g_fleets[f].owner == p && g_fleets[f].state != 2)
                sit->home_pl = g_fleets[f].star;
        } while (++f < 108);
    }
}

/* 0A4C:0E71 -- size up the galaxy for player p: count own planets by
 * state and score every planet as a base, a target or a colony */
void ai_assess(sit, p)
SIT *sit;
int p;
{
    int last, i, other_p, grudge_v, val, bs, as;

    sit->weak = 0;
    sit->growing = 0;
    sit->grown = 0;
    sit->conquered = 0;
    sit->atk_v = 0;
    sit->atk_def = 0;
    sit->col_v = 0;
    sit->home_v = 0;
    last = 0;
    i = 0;
    do {
        if (g_planets[i].owner == p) {
            val = g_planets[i].ind_max / 10 + rnd(3);
            if (g_advanced)
                val += (3 - g_planets[i].klass) * 2;
            other_p = 1;
            do {
                if (other_p != p) {
                    player_at(&as, &bs, other_p, g_planets[i].star);
                    if (bs)
                        val += rnd(5) + 5;
                    if (as)
                        val += rnd(10) + 5;
                }
            } while (++other_p < 5);
            if (g_planets[i].orig_owner != p) {
                sit->conquered++;
                if (g_planets[i].pdbs * 2 < g_planets[i].pop_cur)
                    val += g_planets[i].pdbs + rnd(5) + 10;
                if (g_planets[i].star == g_ai[p].target)
                    val += rnd(5) + 2;
            } else if (g_planets[i].industry < 10 || g_planets[i].soc_env < 40) {
                sit->weak++;
                if (g_planets[i].pop_cur > 5 && g_planets[i].pop_cur < 20)
                    val += g_planets[i].ind_max / 2 + rnd(5);
            } else if (g_planets[i].ind_max - g_planets[i].industry > 5 && g_planets[i].industry < 50)
                sit->growing++;
            else
                sit->grown++;
            if (g_stars[g_planets[i].star].nova) {
                val = 0;
                if (g_ai[p].homebase == g_planets[i].star)
                    last = 0;
            }
            if (g_planets[i].star == g_ai[p].homebase)
                last = last;    /* sic */
            last = val;
            if (sit->home_v < last) {
                sit->home_v = last;
                sit->home_pl = i;
            }
        } else if (g_stars[g_planets[i].star].seen[p]) {
            if (g_advanced && !in_range(g_planets[i].star, p))
                continue;
            if (g_planets[i].owner > 0) {
                grudge_v = g_ai[p].grudge[g_planets[i].owner];
                if (grudge_v > 10 && !g_options[0])
                    grudge_v = 10;
                else if (grudge_v > 8 && g_options[0])
                    grudge_v = 8;
                val = (g_planets[i].industry - g_planets[i].pdbs) / 10 + rnd(5) + grudge_v;
                if (g_advanced)
                    val += (3 - g_planets[i].klass) * 2;
                if (g_planets[i].orig_owner == p) {
                    val += grudge_v + 2;
                    if (g_players[g_planets[i].owner].level == 3)
                        val += 2;
                } else if (g_players[g_planets[i].orig_owner].level != 3
                        && g_players[g_planets[i].owner].level == 3)
                    val += 4;
                else if (g_players[g_planets[i].orig_owner].level == 3
                        && g_players[g_planets[i].owner].level != 3
                        && g_players[p].level == 2)
                    val = 0;
                else if (g_players[g_planets[i].owner].level == 3 && !g_options[0])
                    val += 4;
                player_at(&bs, &as, p, g_planets[i].star);
                if (as)
                    val += 2;
                other_p = 1;
                do {
                    if (other_p != p && g_ai[other_p].wait > 1 && g_planets[i].star == g_ai[other_p].target
                            && !g_options[0])
                        val -= 10;
                } while (++other_p < 5);
                if (g_stars[g_planets[i].star].nova)
                    val = 0;
                if (sit->atk_v < val) {
                    if (g_advanced && !in_range(g_planets[i].star, p))
                        continue;
                    sit->atk_v = val;
                    sit->atk_pl = i;
                    if (g_players[g_planets[i].owner].tech_ship == 0)
                        sit->atk_def = g_planets[i].pdbs * 4;
                    else if (g_players[g_planets[i].owner].tech_ship == 1)
                        sit->atk_def = g_planets[i].pdbs * 6;
                    else
                        sit->atk_def = g_planets[i].pdbs * 10;
                }
            } else {
                if (g_advanced) {
                    val = g_planets[i].ind_max / 20 + g_planets[i].planet_env / 20 + rnd(5);
                    if (g_planets[i].planet_env < 20)
                        val -= 5;
                    if (g_advanced)
                        val += (3 - g_planets[i].klass) * 2;
                    if (g_planets[i].pop_max > 50)
                        val += 3;
                    else if (g_planets[i].pop_max > 10)
                        val += 6;
                    else
                        val--;
                    if (g_planets[i].planet_env < 35)
                        val -= 6;
                } else {
                    val = g_planets[i].ind_max / 10 + g_planets[i].pop_max / 16 + g_planets[i].planet_env / 20 + rnd(5);
                    if (g_planets[i].planet_env < 30)
                        val -= 5;
                }
                player_at(&bs, &as, p, g_planets[i].star);
                if (as)
                    val += 2;
                if (g_turn < 40 && g_planets[i].ind_max < 35 && g_players[p].level > 0)
                    val = 0;
                if (g_planets[i].star == g_ai[p].target)
                    val -= 5;
                if (g_stars[g_planets[i].star].nova)
                    val = 0;
                other_p = 1;
                do {
                    if (val <= 0)
                        break;
                    if (other_p != p) {
                        player_at(&bs, &as, other_p, g_planets[i].star);
                        if (as && !g_options[0])
                            val = 0;
                    }
                } while (++other_p < 5);
                if (sit->col_v < val)
                    if (g_advanced)
                        val -= ai_near_human(i, p) / 5 + ai_near_own(i, p) / 8 + 2;
                    else
                        val -= ai_near_own(i, p) / 5;
                if (sit->col_v < val) {
                    if (g_advanced && !in_range(g_planets[i].star, p))
                        continue;
                    sit->col_v = val;
                    sit->col_pl = i;
                }
            }
        }
    } while (++i < 108);
    sit->home_v -= last;
}

/* 0A4C:166A -- player pp took planet pl from owner ow: ow holds a grudge
 * worth the planet and goes on the attack */
void ai_hit(attacker, victim, pl)
int attacker, victim, pl;
{
    g_ai[victim].grudge[attacker] += g_planets[pl].industry / 10 + g_planets[pl].ind_max / 25;
    if (g_players[attacker].level == 3)
        g_ai[victim].grudge[attacker] += 2;
    g_ai[victim].wait = 0;
    g_ai[victim].wait2 = 0;
    g_ai[victim].mode = 2;
}

/* 0A4C:16E6 -- production orders for all planets of player p: first the
 * ones still building up industry, then the rest */
void ai_production(p)
int p;
{
    int k, i;

    k = 0;
    do {
        i = 0;
        do {
            if (g_planets[i].owner == p) {
                idle_hook();
                if (k == 0 && g_planets[i].ind_max - 5 > g_planets[i].industry
                        || k == 1 && g_planets[i].ind_max - 5 <= g_planets[i].industry)
                    ai_produce(i);
            }
        } while (++i < 108);
    } while (++k < 2);
    g_players[p].may_produce = 0;
}

/* 0A4C:1777 -- raise planet pl's production orders step by step towards
 * what ai_want asks for, as far as the limits allow */
void ai_produce(pl)
int pl;
{
    WANT w;
    int grew, k, newlev, more;

    g_cur_planet = pl;
    if (!g_planets[pl].planned)
        plan_init(pl);
    ai_want(pl, &w);
    grew = 1;
    do {
        grew = 0;
        if (g_plans[pl].service != w.service) {
            if (w.service > g_msvc)
                w.service = g_msvc;
            plan_set(4, g_plans[pl].service, w.service);
            grew = 1;
        }
        if (g_advanced) {
            if (w.explorers > g_plans[pl].ships[2] && g_mmk1 > g_plans[pl].ships[2]) {
                plan_set(11, g_plans[pl].ships[2], g_plans[pl].ships[2] + 1);
                g_ai[g_planets[pl].owner].ships++;
                grew = 1;
            }
        } else
            while (w.explorers > g_plans[pl].ships[1] && g_msct > g_plans[pl].ships[1]) {
                plan_set(10, g_plans[pl].ships[1], g_plans[pl].ships[1] + 1);
                g_ai[g_planets[pl].owner].ships++;
                grew = 1;
            }
        if (w.industry > g_plans[pl].industry && g_mind > g_plans[pl].industry) {
            newlev = g_plans[pl].industry + 10;
            if (newlev > g_mind)
                newlev = g_mind;
            plan_set(1, g_plans[pl].industry, newlev);
            grew = 1;
        }
        if (w.colonists > g_plans[pl].ships[0] && g_mcol > g_plans[pl].ships[0]) {
            newlev = g_plans[pl].ships[0] + 10;
            if (newlev > g_mcol)
                newlev = g_mcol;
            plan_set(9, g_plans[pl].ships[0], newlev);
            g_ai_col_ordered[g_planets[pl].owner] += newlev;
            grew = 1;
        }
        if (w.pdb > g_plans[pl].pdb_new && g_mpdn > g_plans[pl].pdb_new) {
            if (g_advanced && g_turn > 20) {
                newlev = g_plans[pl].pdb_new + 2;
                if (newlev > g_mpdn)
                    newlev = g_mpdn;
            } else
                newlev = g_plans[pl].pdb_new + 1;
            plan_set(6, g_plans[pl].pdb_new, newlev);
            grew = 1;
        }
        if (w.army > g_plans[pl].army_new && g_marn > g_plans[pl].army_new) {
            newlev = g_plans[pl].army_new + 1;
            plan_set(8, g_plans[pl].army_new, newlev);
            grew = 1;
        }
        if (w.social > g_plans[pl].social && g_msoc > g_plans[pl].social) {
            newlev = g_plans[pl].social + 2;
            if (newlev > g_msoc)
                newlev = g_msoc;
            plan_set(2, g_plans[pl].social, newlev);
            grew = 1;
        }
        if (w.envir > g_plans[pl].envir && g_menv > g_plans[pl].envir) {
            newlev = g_plans[pl].envir + 1;
            plan_set(3, g_plans[pl].envir, newlev);
            grew = 1;
        }
        if (w.ship_tech > g_plans[pl].ship_tech && g_mstc > g_plans[pl].ship_tech) {
            newlev = g_plans[pl].ship_tech + 10;
            if (newlev > g_mstc)
                newlev = g_mstc;
            plan_set(15, g_plans[pl].ship_tech, newlev);
            grew = 1;
        }
        if (w.nav_tech > g_plans[pl].nav_tech && g_mntc > g_plans[pl].nav_tech) {
            newlev = g_plans[pl].nav_tech + 10;
            if (newlev > g_mntc)
                newlev = g_mntc;
            plan_set(16, g_plans[pl].nav_tech, newlev);
            grew = 1;
        }
        if (w.ind_tech > g_plans[pl].ind_tech && g_mitc > g_plans[pl].ind_tech) {
            newlev = g_plans[pl].ind_tech + 10;
            if (newlev > g_mitc)
                newlev = g_mitc;
            plan_set(17, g_plans[pl].ind_tech, newlev);
            grew = 1;
        }
        more = 1;
        k = 0;
        do {
            if (!more)
                break;
            more = 0;
            if (w.warships > 0) {
                w.warships--;
                if (g_mmk4 > g_plans[pl].ships[5]) {
                    plan_set(14, g_plans[pl].ships[5], g_plans[pl].ships[5] + 1);
                    grew = 1;
                    more = 1;
                } else if (g_mmk3 > g_plans[pl].ships[4]) {
                    plan_set(13, g_plans[pl].ships[4], g_plans[pl].ships[4] + 1);
                    grew = 1;
                    more = 1;
                } else if (g_mmk2 > g_plans[pl].ships[3]) {
                    plan_set(12, g_plans[pl].ships[3], g_plans[pl].ships[3] + 1);
                    grew = 1;
                    more = 1;
                } else if (g_mmk1 > g_plans[pl].ships[2]) {
                    plan_set(11, g_plans[pl].ships[2], g_plans[pl].ships[2] + 1);
                    grew = 1;
                    more = 1;
                }
            }
        } while (++k < 10);
    } while (grew);
}

/* 0A4C:1BCE -- choose the star an attack on g_ai[p].target is launched
 * from: an explored star in range, near the target, with few planets
 * and few enemy ships, that no other player uses as a base */
void ai_pick_base(p)
int p;
{
    int best_score, danger, jp, base_v, s;

    g_ai[p].base = -1;
    best_score = 0;
    s = 0;
    do {
        if (!g_stars[s].seen[p] || g_ai[p].target == s || g_stars[s].nova)
            continue;
        base_v = 0;
        danger = 0;
        jp = 1;
        do {
            if (jp == p)
                continue;
            if (g_ai[jp].base == s) {
                base_v = 1;
                continue;
            }
            if (g_starfleet[s][jp] > 0)
                danger += (g_fleets[g_starfleet[s][jp]].ships[2] * 4
                    + g_fleets[g_starfleet[s][jp]].ships[3] * 6
                    + g_fleets[g_starfleet[s][jp]].ships[4] * 10
                    + g_fleets[g_starfleet[s][jp]].ships[5] * 20) / 16;
        } while (++jp < 5);
        if (base_v && danger <= 8)
            continue;
        base_v = 10 - danger - (star_dist(&g_stars[s], &g_stars[g_ai[p].target]) / g_speed_transports * 2
            + g_stars[s].nplanets * 2 - rnd(2));
        if (base_v > best_score && in_range(s, p)) {
            g_ai[p].base = s;
            best_score = base_v;
        }
    } while (++s < 54);
    if (g_ai[p].base < 0)
        g_ai[p].base = g_ai[p].target;
}

/* 0A4C:1D86 -- what planet pl should produce, by its state and the
 * owner's AI mode */
void ai_want(pl, w)
int pl;
WANT *w;
{
    int scouts_max;

    if (!g_advanced || (scouts_max = g_turn / 6 + 1) > 4)
        scouts_max = 4;
    plan_calc(pl);
    w->industry = 0;
    w->colonists = 0;
    w->explorers = 0;
    w->pdb = 0;
    w->army = 0;
    w->warships = 0;
    w->social = 0;
    w->envir = 0;
    w->ship_tech = 0;
    w->nav_tech = 0;
    w->ind_tech = 0;
    w->service = 0;
    w->industry = g_mind;
    if (g_planets[pl].soc_env < 85)
        w->social = g_msoc;
    if (g_planets[pl].industry >= 10 && g_planets[pl].planet_env < 85 || g_planets[pl].planet_env < 35)
        w->envir = g_menv;
    if (g_planets[pl].pdbs < 30)
        w->pdb = g_mpdn;
    if (g_planets[pl].armies < 15)
        w->army = g_marn;
    if (g_advanced && g_planets[pl].armies < 5)
        w->pdb = 0;
    w->service = g_msvc;
    if (g_ai[g_planets[pl].owner].lv_ship > g_players[g_planets[pl].owner].tech_ship
            && (!g_players[g_planets[pl].owner].level || g_planets[pl].industry > 10))
        w->ship_tech = g_mstc;
    if (g_ai[g_planets[pl].owner].lv_r > g_players[g_planets[pl].owner].tech_r
            && (!g_players[g_planets[pl].owner].level || g_planets[pl].industry > 10))
        w->nav_tech = g_mntc;
    if (g_ai[g_planets[pl].owner].lv_i > g_players[g_planets[pl].owner].tech_i
            && (!g_players[g_planets[pl].owner].level || g_planets[pl].industry > 10))
        w->ind_tech = g_mitc;
    if (g_ai[g_planets[pl].owner].ships < scouts_max
            && (g_planets[pl].ind_max - 5 < g_planets[pl].industry || g_turn < 5))
        w->explorers = scouts_max - g_ai[g_planets[pl].owner].ships;
    if (g_plans[pl].interdicted && g_planets[pl].industry > 0) {
        w->warships = rnd(6) * 5;
        if (g_advanced) {
            w->colonists = 0;
            w->pdb = 1;
            if (g_mpdn < 1)
                w->pdb = 0;
        }
    }
    if (g_planets[pl].soc_env < 35 && g_players[g_planets[pl].owner].level > 0) {
        w->industry = 0;
        w->envir = 0;
        if (g_ai[g_planets[pl].owner].mode == 2 || g_options[0]) {
            if (g_planets[pl].armies > 2)
                w->army = 0;
            if (g_planets[pl].pdbs > 4)
                w->pdb = 0;
        } else {
            w->army = 0;
            w->pdb = 0;
        }
    }
    if (g_planets[pl].pop_max - 6 < g_planets[pl].pop_cur) {
        w->social = 0;
        w->envir = 0;
        if (g_ai[g_planets[pl].owner].mode == 2 && g_ai_col_ordered[g_planets[pl].owner] < 100) {
            w->colonists = g_mcol;
            if (g_players[g_planets[pl].owner].level < 3 && !g_advanced)
                w->service /= 2;
        } else if (g_ai[g_planets[pl].owner].mode == 1 && g_ai_col_ordered[g_planets[pl].owner] < 20) {
            w->colonists = g_mcol;
            w->warships += g_mcol / 10;
            if (g_players[g_planets[pl].owner].level < 3 && !g_advanced)
                w->service /= 2;
        } else if (g_players[g_planets[pl].owner].level == 3)
            w->colonists = g_planets[pl].pop_cur - g_planets[pl].pop_max;
        else if (!g_advanced)
            w->service /= 2;
    }
    if (g_ai[g_planets[pl].owner].mode == 2) {
        if (g_planets[pl].planet_env > 40)
            w->envir /= 2;
        if (g_planets[pl].soc_env > 34) {
            w->social = 0;
            w->warships += 40;
        }
        if (g_turn < 20) {
            w->ship_tech = 0;
            w->nav_tech = 0;
            w->ind_tech = 0;
        } else if (rnd(10) == 1)
            w->ship_tech = g_mstc;
        if ((g_advanced && g_planets[pl].pop_cur > 50 || g_planets[pl].pop_max - 5 < g_planets[pl].pop_cur)
                && g_ai_col_ordered[g_planets[pl].owner] < 100)
            w->colonists = g_mcol;
    } else if (g_ai[g_planets[pl].owner].mode == 1) {
        if (g_planets[pl].pop_cur > 40 && g_planets[pl].pop_max - g_planets[pl].pop_cur < 15
                && g_ai_col_ordered[g_planets[pl].owner] < 20) {
            w->colonists = g_mcol;
            w->warships += g_mcol / 10;
            if (w->warships < 1)
                w->warships = 1;
        }
        if (g_advanced && g_players[g_planets[pl].owner].level > 0) {
            if (g_planets[pl].soc_env > 35) {
                w->envir /= 2;
                w->social = 0;
            }
            if (g_planets[pl].armies > 5)
                w->army = 0;
            if (g_planets[pl].pdbs > 10)
                w->pdb = 0;
            if (g_turn < 15 && rnd(5) > 2) {
                w->ind_tech = 0;
                w->ship_tech = 0;
                w->nav_tech = 0;
            }
        }
    } else if (!g_players[g_planets[pl].owner].level && rnd(200) < 5) {
        w->warships++;
        w->colonists++;
    }
    if (g_planets[pl].owner != g_planets[pl].orig_owner)
        if (g_advanced) {
            if (g_planets[pl].armies * 4 < g_planets[pl].pop_cur) {
                w->warships++;
                w->service = 0;
                if (g_players[g_planets[pl].owner].level > 0) {
                    w->social = 0;
                    w->envir = 0;
                    w->industry = 0;
                    w->pdb = 0;
                }
            } else {
                if (!g_plans[pl].interdicted)
                    w->warships = 0;
                w->ship_tech = 0;
                w->nav_tech = 0;
                w->industry /= 2;
                if (g_planets[pl].soc_env > 35)
                    w->social = 0;
                if (g_planets[pl].planet_env > 45)
                    w->envir = 0;
            }
        } else if (g_planets[pl].pop_cur > g_planets[pl].pdbs * 2) {
            w->colonists += g_planets[pl].pop_cur - g_planets[pl].pdbs * 2;
            w->warships += 10;
            if (w->colonists > g_mcol) {
                w->colonists = g_mcol;
                w->social = 0;
            }
            if (g_planets[pl].pop_cur > 40 && g_players[g_planets[pl].owner].level > 0)
                w->service = 0;
        }
    if (g_advanced && g_turn < 20 && g_planets[pl].soc_env > 35)
        w->social = 0;
    if (g_players[g_planets[pl].owner].rps < 100 && g_ai[g_planets[pl].owner].thrift
            && g_players[g_planets[pl].owner].level > 0 && !g_plans[pl].interdicted
            && g_planets[pl].owner == g_planets[pl].orig_owner) {
        w->explorers = 0;
        w->nav_tech = 0;
        w->ind_tech = 0;
        if (g_planets[pl].soc_env > 34)
            w->social = 0;
        if (g_planets[pl].planet_env > 39)
            w->envir = 0;
        if (g_advanced)
            w->colonists = 0;
        if (g_ai[g_planets[pl].owner].mode == 2) {
            if (g_planets[pl].pdbs >= 8)
                w->pdb = 0;
            if (g_planets[pl].armies >= 4)
                w->army = 0;
            if (g_planets[pl].industry < 10)
                w->warships = 0;
        } else {
            w->ship_tech = 0;
            w->pdb = 0;
            w->army = 0;
            w->warships = 0;
        }
    }
}

/* 0A4C:267B -- orders for player p's idle fleets */
void ai_fleets(p)
int p;
{
    int f;

    f = 1;
    do {
        if (g_fleets[f].owner == p && g_fleets[f].state == 0) {
            ai_fleet_local(f);
            if (g_fleets[f].owner == p)
                if (g_ai[p].wait > 0)
                    ai_fleet_attack(f);
                else if (g_ai[p].wait2 > 0)
                    ai_colonize(f);
                else
                    ai_settle(f);
        }
    } while (++f < 108);
}

/* 0A4C:2717 -- grudges: player p forgives the others a little each turn
 * and holds more against the leader in victory points, the more so the
 * further ahead the leader is */
void ai_grudge(p)
int p;
{
    int winner, top, jp, points, second;

    winner = 0;
    top = 0;
    second = 0;
    jp = 1;
    do {
        points = g_players[jp].develop + g_players[jp].battles + g_players[jp].conquest
            + g_players[jp].destruct;
        if (points > top) {
            second = top;
            top = points;
            winner = jp;
        } else if (points > second)
            second = points;
    } while (++jp < 5);
    if (top)
        top = 14 - second / top * 10;
    else
        top = 4;
    if (g_players[winner].level < 3)
        top -= 2;
    if (!g_players[p].level) {
        for (jp = 1; jp < 5; jp++)
            if (jp != winner) {
                if (g_ai[p].grudge[jp] > 0)
                    g_ai[p].grudge[jp]--;
            } else if (top > g_ai[p].grudge[jp])
                g_ai[p].grudge[jp] += 2;
    } else if (g_players[p].level == 1) {
        for (jp = 1; jp < 5; jp++) {
            if (g_ai[p].grudge[jp] > 0)
                if (g_players[jp].level == 0 || g_players[jp].level == 3)
                    g_ai[p].grudge[jp]--;
                else
                    g_ai[p].grudge[jp] -= 2;
            if (jp == winner && top > g_ai[p].grudge[jp])
                g_ai[p].grudge[jp] += 2;
        }
    } else if (g_players[p].level == 2)
        for (jp = 1; jp < 5; jp++) {
            if (jp != p && g_ai[p].grudge[jp] > 0)
                if (g_players[jp].level == 3)
                    g_ai[p].grudge[jp]--;
                else if (g_players[jp].level == 0 || g_players[jp].level == 1)
                    g_ai[p].grudge[jp] -= 2;
                else
                    g_ai[p].grudge[jp] -= 4;
            if (jp == winner && top > g_ai[p].grudge[jp])
                g_ai[p].grudge[jp] += 4;
        }
}

/* 0A4C:2981 -- after a combat round: a computer side that is clearly
 * outgunned retreats, or at least sends its scouts away */
void ai_combat()
{
    int total, mine, p, diff;

    total = 0;
    p = 1;
    do {
        if (g_combat[p].active > 0)
            total += g_combat[p].ships[1] * 4 + g_combat[p].ships[2] * 6
                + g_combat[p].ships[3] * 10 + g_combat[p].ships[4] * 20;
    } while (++p < 5);
    p = 1;
    do {
        if (g_combat[p].active > 0 && g_players[p].level < 3) {
            diff = total - (mine = g_combat[p].ships[1] * 4 + g_combat[p].ships[2] * 6 + g_combat[p].ships[3] * 10 + g_combat[p].ships[4] * 20);
            if (diff > mine && g_combat[p].active == 1) {
                if (mine <= 8)
                    ai_retreat(p);
                else if (diff / mine * 5 > rnd(20))
                    ai_retreat(p);
                else if (g_combat[p].ships[0] > rnd(10) && diff > mine)
                    ai_transports_out(p);
                g_stars[g_fleets[g_combat[p].fleet].star].seen[p] = 1;
            }
        }
    } while (++p < 5);
}

/* 0A4C:2AF2 -- side p withdraws all its ships from the battle: to its
 * attack base, its home base or the nearest safe star */
void ai_retreat(p)
int p;
{
    int new_fleet, src_fleet;

    if (g_combat[p].ships[0] + g_combat[p].ships[1] + g_combat[p].ships[2]
            + g_combat[p].ships[3] + g_combat[p].ships[4] > 0) {
        src_fleet = g_combat[p].fleet;
        new_fleet = fleet_new(g_fleets[src_fleet].star, p, 0, g_combat[p].ships[0], g_combat[p].ships[1],
            g_combat[p].ships[2], g_combat[p].ships[3], g_combat[p].ships[4]);
        if (new_fleet > 0) {
            if (g_fleets[new_fleet].star != g_ai[p].base && !g_stars[g_ai[p].base].nova
                    && g_ai[p].mode == 2 && (!g_advanced || in_range(g_ai[p].base, p)))
                g_fleets[new_fleet].dest = g_ai[p].base;
            else if (g_fleets[new_fleet].star != g_ai[p].homebase && !g_stars[g_ai[p].homebase].nova
                    && (!g_advanced || in_range(g_ai[p].base, p)))
                g_fleets[new_fleet].dest = g_ai[p].homebase;
            else
                g_fleets[new_fleet].dest = ai_refuge(g_fleets[new_fleet].star, p);
        } else {
            g_fleets[new_fleet].owner = 0;
            return;
        }
        if (new_fleet > 0)
            if ((!g_advanced || in_range(g_ai[p].base, p)) && g_fleets[new_fleet].dest > -1) {
                g_fleets[new_fleet].state = 2;
                g_combat[p].ships[0] = 0;
                g_combat[p].ships[1] = 0;
                g_combat[p].ships[2] = 0;
                g_combat[p].ships[3] = 0;
                g_combat[p].ships[4] = 0;
            } else
                g_fleets[new_fleet].owner = 0;
    }
}

/* 0A4C:2CC2 -- side p sends its transports away from the battle */
void ai_transports_out(p)
int p;
{
    int new_fleet, src_fleet;

    if (g_combat[p].ships[0] > 0) {
        src_fleet = g_combat[p].fleet;
        new_fleet = fleet_new(g_fleets[src_fleet].star, p, 0, g_combat[p].ships[0], 0, 0, 0, 0);
        if (g_fleets[new_fleet].star != g_ai[p].base && !g_stars[g_ai[p].base].nova
                && g_ai[p].mode == 2 && (!g_advanced || in_range(g_ai[p].base, p)))
            g_fleets[new_fleet].dest = g_ai[p].base;
        else if (g_fleets[new_fleet].star != g_ai[p].homebase && !g_stars[g_ai[p].homebase].nova
                && (!g_advanced || in_range(g_ai[p].base, p)))
            g_fleets[new_fleet].dest = g_ai[p].homebase;
        else
            g_fleets[new_fleet].dest = ai_refuge(g_fleets[new_fleet].star, p);
        g_fleets[new_fleet].state = 2;
        if (new_fleet > 0 && (!g_advanced || in_range(g_fleets[new_fleet].dest, p)) && g_fleets[new_fleet].dest > -1)
            g_combat[p].ships[0] = 0;
        else
            g_fleets[new_fleet].owner = 0;
    }
}

/* 0A4C:2E54 -- player p's fleet at star s attacks: the planet with the
 * best mix of industry and weak defence first, then lands troops on
 * the undefended ones */
void ai_attack(s, p)
int s, p;
{
    int tgt_def, my_fl, tgt_planet, i, ours, def, invaders, o, score, detach, warfleet, result, max_v, garrison, tolerance;

    tgt_planet = 0;
    max_v = 0;
    tgt_def = 0;
    for (i = g_stars[s].first_planet; i < g_stars[s].first_planet + g_stars[s].nplanets; i++) {
        if (p != g_planets[i].owner) {
            o = g_planets[i].owner;
            /* the original masks the raw word here: a tech_ship bitfield
             * compare would compile to shr/and instead */
            if ((((unsigned *)&g_players[o])[9] & 0xc000) < 0x4000)
                def = g_planets[i].pdbs * 4;
            else if ((((unsigned *)&g_players[o])[9] & 0xc000) == 0x4000)
                def = g_planets[i].pdbs * 6;
            else
                def = g_planets[i].pdbs * 10;
            score = g_planets[i].industry - def / 8 + rnd(10);
            if (score > max_v) {
                tgt_planet = i;
                max_v = score;
                tgt_def = def;
            }
        }
    }
    my_fl = g_starfleet[s][p];
    ours = g_fleets[my_fl].ships[2] * 4 + g_fleets[my_fl].ships[3] * 6 + g_fleets[my_fl].ships[4] * 10
        + g_fleets[my_fl].ships[5] * 20;
    if (g_planets[tgt_planet].pdbs > 0)
        if (tgt_def / 2 < ours) {
            garrison = 0;
            if (g_fleets[my_fl].ships[2] > 5) {
                detach = rnd(g_fleets[my_fl].ships[2] / 10 + 1);
                garrison = fleet_new(s, p, 0, 0, detach, 0, 0, 0);
                g_fleets[my_fl].ships[2] -= detach;
            } else if (g_fleets[my_fl].ships[3] > 5) {
                detach = rnd(g_fleets[my_fl].ships[3] / 10 + 1);
                garrison = fleet_new(s, p, 0, 0, 0, detach, 0, 0);
                g_fleets[my_fl].ships[3] -= detach;
            } else if (g_fleets[my_fl].ships[4] > 5) {
                detach = rnd(g_fleets[my_fl].ships[4] / 10 + 1);
                garrison = fleet_new(s, p, 0, 0, 0, 0, detach, 0);
                g_fleets[my_fl].ships[4] -= detach;
            } else if (g_fleets[my_fl].ships[5] > 5) {
                detach = rnd(g_fleets[my_fl].ships[5] / 10 + 1);
                garrison = fleet_new(s, p, 0, 0, 0, 0, 0, detach);
                g_fleets[my_fl].ships[5] -= detach;
            }
            if (garrison > 0) {
                g_fleets[garrison].dest = g_fleets[my_fl].star;
                g_fleets[garrison].state = 1;
            }
            warfleet = fleet_new(s, p, 0, 0, g_fleets[my_fl].ships[2], g_fleets[my_fl].ships[3],
                g_fleets[my_fl].ships[4], g_fleets[my_fl].ships[5]);
            g_fleets[my_fl].ships[2] = 0;
            g_fleets[my_fl].ships[3] = 0;
            g_fleets[my_fl].ships[4] = 0;
            g_fleets[my_fl].ships[5] = 0;
            result = planet_attack(warfleet, tgt_planet);
        } else
            result = 0;
    else {
        warfleet = fleet_new(s, p, 0, 0, g_fleets[my_fl].ships[2], g_fleets[my_fl].ships[3],
            g_fleets[my_fl].ships[4], g_fleets[my_fl].ships[5]);
        g_fleets[my_fl].ships[2] = 0;
        g_fleets[my_fl].ships[3] = 0;
        g_fleets[my_fl].ships[4] = 0;
        g_fleets[my_fl].ships[5] = 0;
        result = 1;
    }
    if (result && g_planets[tgt_planet].owner != p)
        if (g_advanced) {
            if (g_fleets[my_fl].ships[1] * 4 < g_planets[tgt_planet].pop_cur
                    || rnd(20) + 40 < g_planets[tgt_planet].pop_cur
                    || g_planets[tgt_planet].pop_cur < 6 || g_planets[tgt_planet].armies > 0)
                planet_attack(warfleet, tgt_planet);
        } else if (g_fleets[my_fl].ships[1] * 2 < g_planets[tgt_planet].pop_cur
                || g_planets[tgt_planet].pop_cur < 6
                || rnd(20) + 40 < g_planets[tgt_planet].pop_cur)
            planet_attack(warfleet, tgt_planet);
    tgt_planet = g_stars[s].first_planet;
    while (tgt_planet < g_stars[s].first_planet + g_stars[s].nplanets) {
        if (g_planets[tgt_planet].owner != p && g_planets[tgt_planet].pdbs < 1) {
            tolerance = !g_players[p].level ? rnd(5) - 1
                : (((unsigned char *)&g_players[p])[18] & 0xc0) == 0x40 ? rnd(5) + 5
                : g_planets[tgt_planet].soc_env < 40 ? rnd(5) + 6 : rnd(6);
            if (tolerance < g_planets[tgt_planet].pop_cur
                    && (g_fleets[my_fl].ships[1] > 15 || g_fleets[my_fl].ships[1] * 2 > g_planets[tgt_planet].pop_cur)) {
                if (g_advanced)
                    score = g_planets[tgt_planet].pop_cur / 4 + g_planets[tgt_planet].armies + rnd(10);
                else {
                    score = g_planets[tgt_planet].pop_cur / 2 + rnd(10);
                    if (score > 50)
                        score = 50;
                }
                if (score < 10)
                    score = 10;
                if (score > g_fleets[my_fl].ships[1])
                    score = g_fleets[my_fl].ships[1];
                if (score > 0)
                    if (g_advanced) {
                        g_fleets[my_fl].ships[1] -= score;
                        invaders = fleet_new(g_fleets[my_fl].star, g_fleets[my_fl].owner, 0, score, 0, 0, 0, 0);
                        invade(invaders, tgt_planet);
                    } else {
                        ai_hit(p, g_planets[tgt_planet].owner, tgt_planet);
                        g_planets[tgt_planet].owner = p;
                        g_planets[tgt_planet].pdbs = score;
                        g_fleets[my_fl].ships[1] -= score;
                        sfx_steps();
                    }
            }
        }
        tgt_planet++;
    }
}

/* 0A4C:34BC -- moves computer fleet f: away from the attack base it
 * sends each ship type there (or to the home base); at the base it
 * launches the attack once it is strong enough */
void ai_fleet_attack(f)
int f;
{
    int new_fleet, last, chance, enemy_str, o, enemy_p, fleet_str;

    o = g_fleets[f].owner;
    if (g_ai[o].base < 0 || g_ai[o].base >= 54 || g_ai[o].target < 0 || g_ai[o].target >= 54)
        return;
    if (g_fleets[f].star != g_ai[o].base) {
        if (g_fleets[f].star == g_ai[o].homebase)
            chance = 5;
        else
            chance = 2;
        last = 0;
        if (g_fleets[f].ships[1] > 0) {
            new_fleet = fleet_new(g_fleets[f].star, o, 0, g_fleets[f].ships[1], 0, 0, 0, 0);
            if (new_fleet > 0) {
                g_fleets[new_fleet].dest = g_ai[o].base;
                g_fleets[new_fleet].state = 1;
                g_fleets[f].ships[1] = 0;
                ai_escort(f, new_fleet);
                last = new_fleet;
            } else
                g_fleets[new_fleet].owner = 0;
        }
    if (g_fleets[f].ships[2] > 0) {
        new_fleet = fleet_new(g_fleets[f].star, o, 0, 0, g_fleets[f].ships[2], 0, 0, 0);
        if (new_fleet > 0) {
            g_fleets[new_fleet].state = 1;
            g_fleets[f].ships[2] = 0;
            g_fleets[new_fleet].dest = rnd(20) > chance ? g_ai[o].base : g_ai[o].homebase;
            last = new_fleet;
        } else {
            if (last > 0) {
                g_fleets[last].ships[2] += g_fleets[f].ships[2];
                g_fleets[f].ships[2] = 0;
            }
            g_fleets[new_fleet].owner = 0;
        }
    }
    if (g_fleets[f].ships[3] > 0) {
        new_fleet = fleet_new(g_fleets[f].star, o, 0, 0, 0, g_fleets[f].ships[3], 0, 0);
        if (new_fleet > 0) {
            g_fleets[new_fleet].state = 1;
            g_fleets[f].ships[3] = 0;
            g_fleets[new_fleet].dest = rnd(20) > chance ? g_ai[o].base : g_ai[o].homebase;
            last = new_fleet;
        } else {
            if (last > 0) {
                g_fleets[last].ships[3] += g_fleets[f].ships[3];
                g_fleets[f].ships[3] = 0;
            }
            g_fleets[new_fleet].owner = 0;
        }
    }
    if (g_fleets[f].ships[4] > 0) {
        new_fleet = fleet_new(g_fleets[f].star, o, 0, 0, 0, 0, g_fleets[f].ships[4], 0);
        if (new_fleet > 0) {
            g_fleets[new_fleet].state = 1;
            g_fleets[f].ships[4] = 0;
            g_fleets[new_fleet].dest = rnd(20) > chance ? g_ai[o].base : g_ai[o].homebase;
            last = new_fleet;
        } else {
            if (last > 0) {
                g_fleets[last].ships[4] += g_fleets[f].ships[4];
                g_fleets[f].ships[4] = 0;
            }
            g_fleets[new_fleet].owner = 0;
        }
    }
    if (g_fleets[f].ships[5] > 0) {
        new_fleet = fleet_new(g_fleets[f].star, o, 0, 0, 0, 0, 0, g_fleets[f].ships[5]);
        if (new_fleet > 0) {
            g_fleets[new_fleet].state = 1;
            g_fleets[f].ships[5] = 0;
            g_fleets[new_fleet].dest = rnd(20) > chance ? g_ai[o].base : g_ai[o].homebase;
            last = new_fleet;
        } else {
            if (last > 0) {
                g_fleets[last].ships[5] += g_fleets[f].ships[5];
                g_fleets[f].ships[5] = 0;
            }
            g_fleets[new_fleet].owner = 0;
        }
    }
    } else {
        fleet_str = g_fleets[f].ships[2] * 4 + g_fleets[f].ships[3] * 6 + g_fleets[f].ships[4] * 10
            + g_fleets[f].ships[5] * 20;
        enemy_p = 1;
        do {
            if (enemy_p != o && (new_fleet = g_starfleet[g_ai[o].target][enemy_p]) > 0)
                enemy_str += (g_fleets[new_fleet].ships[2] * 4 + g_fleets[new_fleet].ships[3] * 6
                    + g_fleets[new_fleet].ships[4] * 10 + g_fleets[new_fleet].ships[5] * 20) / 2;
        } while (++enemy_p < 5);
        if (g_ai[o].atk_need <= fleet_str && fleet_str >= enemy_str
                && (g_fleets[f].ships[1] >= 20 || g_ai[o].wait < 2)) {
            new_fleet = fleet_new(g_fleets[f].star, o, 0, g_fleets[f].ships[1], g_fleets[f].ships[2],
                g_fleets[f].ships[3], g_fleets[f].ships[4], g_fleets[f].ships[5]);
            if (new_fleet > 0) {
                sfx_call();
                g_ai[o].wait = 0;
                g_fleets[new_fleet].dest = g_ai[o].target;
                g_fleets[new_fleet].state = 1;
                g_fleets[f].ships[1] = 0;
                g_fleets[f].ships[2] = 0;
                g_fleets[f].ships[3] = 0;
                g_fleets[f].ships[4] = 0;
                g_fleets[f].ships[5] = 0;
            } else
                g_fleets[new_fleet].owner = 0;
        }
    }
    if (g_fleets[f].ships[0] < 1 && g_fleets[f].ships[1] < 1 && g_fleets[f].ships[2] < 1
            && g_fleets[f].ships[3] < 1 && g_fleets[f].ships[4] < 1 && g_fleets[f].ships[5] < 1) {
        if (f == g_starfleet[g_fleets[f].star][g_fleets[f].owner])
            g_starfleet[g_fleets[f].star][g_fleets[f].owner] = 0;
        g_fleets[f].owner = 0;
    }
}

/* 0A4C:3AF8 -- moves computer fleet f toward its colony target; at the
 * target it lands colonists on the best free planet */
void ai_colonize(f)
int f;
{
    int dest_n, convoy, i_j, best_score, k, best_cap, last, o, score, min_col;

    o = g_fleets[f].owner;
    if (g_ai[o].target < 0 || g_ai[o].target >= 54)
        return;
    last = 0;
    if (g_fleets[f].star != g_ai[o].target) {
        if (g_fleets[f].ships[1] > 0) {
            convoy = fleet_new(g_fleets[f].star, o, 0, g_fleets[f].ships[1], 0, 0, 0, 0);
            if (convoy > 0) {
                g_fleets[convoy].dest = g_ai[o].target;
                g_fleets[convoy].state = 2;
                g_fleets[f].ships[1] = 0;
                ai_escort(f, convoy);
            } else
                g_fleets[convoy].owner = 0;
        }
        if (g_fleets[f].ships[2] > 0 && g_fleets[f].star != g_ai[o].homebase) {
            convoy = fleet_new(g_fleets[f].star, o, 0, 0, g_fleets[f].ships[2], 0, 0, 0);
            if (convoy > 0) {
                g_fleets[convoy].dest = g_ai[o].homebase;
                g_fleets[convoy].state = 2;
                g_fleets[f].ships[2] = 0;
                last = convoy;
            } else {
                g_fleets[convoy].owner = 0;
            }
        }
        if (g_fleets[f].ships[3] > 0 && g_fleets[f].star != g_ai[o].homebase) {
            convoy = fleet_new(g_fleets[f].star, o, 0, 0, 0, g_fleets[f].ships[3], 0, 0);
            if (convoy > 0) {
                g_fleets[convoy].dest = g_ai[o].homebase;
                g_fleets[convoy].state = 2;
                g_fleets[f].ships[3] = 0;
                last = convoy;
            } else {
                if (last > 0) {
                    g_fleets[last].ships[3] += g_fleets[f].ships[3];
                    g_fleets[f].ships[3] = 0;
                }
                g_fleets[convoy].owner = 0;
            }
        }
        if (g_fleets[f].ships[4] > 0 && g_fleets[f].star != g_ai[o].homebase) {
            convoy = fleet_new(g_fleets[f].star, o, 0, 0, 0, 0, g_fleets[f].ships[4], 0);
            if (convoy > 0) {
                g_fleets[convoy].dest = g_ai[o].homebase;
                g_fleets[convoy].state = 2;
                g_fleets[f].ships[4] = 0;
                last = convoy;
            } else {
                if (last > 0) {
                    g_fleets[last].ships[4] += g_fleets[f].ships[4];
                    g_fleets[f].ships[4] = 0;
                }
                g_fleets[convoy].owner = 0;
            }
        }
        if (g_fleets[f].ships[5] > 0 && g_fleets[f].star != g_ai[o].homebase) {
            convoy = fleet_new(g_fleets[f].star, o, 0, 0, 0, 0, 0, g_fleets[f].ships[5]);
            if (convoy > 0) {
                g_fleets[convoy].dest = g_ai[o].homebase;
                g_fleets[convoy].state = 2;
                g_fleets[f].ships[5] = 0;
            } else {
                if (last > 0) {
                    g_fleets[last].ships[5] += g_fleets[f].ships[5];
                    g_fleets[f].ships[5] = 0;
                }
                g_fleets[convoy].owner = 0;
            }
        }
    } else {
        min_col = 10;
        if (g_advanced)
            min_col = 15;
        if (g_fleets[f].ships[1] >= min_col) {
            dest_n = 0;
            best_score = 0;
            k = 0;
            for (i_j = g_stars[g_fleets[f].star].first_planet;
                    i_j < g_stars[g_fleets[f].star].first_planet + g_stars[g_fleets[f].star].nplanets; i_j++) {
                k++;
                if (g_planets[i_j].owner == 0) {
                    score = g_planets[i_j].ind_max / 10 + g_planets[i_j].planet_env / 20 + rnd(3);
                    if (g_advanced) {
                        score += (3 - g_planets[i_j].klass) * 2;
                        if (g_planets[i_j].pop_max > 50)
                            score += 3;
                        else if (g_planets[i_j].pop_max > 10)
                            score += 6;
                        else
                            score--;
                        if (g_planets[i_j].planet_env < 35)
                            score -= 6;
                    } else
                        score += g_planets[i_j].pop_max / 16;
                    if (score > best_score) {
                        best_score = score;
                        dest_n = k;
                        best_cap = g_planets[i_j].pop_max;
                    }
                }
            }
            if (dest_n > 0) {
                k = g_fleets[f].ships[1];
                if (k > 25)
                    k = 25;
                if (k > best_cap)
                    k = best_cap;
                convoy = fleet_new(g_fleets[f].star, o, 0, k, 0, 0, 0, 0);
                if (convoy > 0) {
                    g_fleets[convoy].dest = -dest_n;
                    g_fleets[convoy].state = 2;
                    g_fleets[f].ships[1] -= k;
                    g_ai[o].wait2 = 0;
                } else
                    g_fleets[convoy].owner = 0;
            } else
                g_ai[o].wait2 = 0;
        }
    }
    if (g_fleets[f].ships[0] < 1 && g_fleets[f].ships[1] < 1 && g_fleets[f].ships[2] < 1
            && g_fleets[f].ships[3] < 1 && g_fleets[f].ships[4] < 1 && g_fleets[f].ships[5] < 1) {
        if (f == g_starfleet[g_fleets[f].star][g_fleets[f].owner])
            g_starfleet[g_fleets[f].star][g_fleets[f].owner] = 0;
        g_fleets[f].owner = 0;
    }
}

/* 0A4C:40D9 -- computer fleet f drops 15 colonists on each good free
 * planet of the star it is at, then takes the rest home */
void ai_settle(f)
int f;
{
    int x30, new_fleet, i, x2, kv, xs, last_fleet, o, score;

    last_fleet = 0;
    o = g_fleets[f].owner;
    kv = 0;
    if (g_fleets[f].ships[1] > 15)
        for (i = g_stars[g_fleets[f].star].first_planet;
                i < g_stars[g_fleets[f].star].first_planet + g_stars[g_fleets[f].star].nplanets; i++) {
            kv++;
            score = g_planets[i].ind_max / 10;
            if (g_advanced) {
                score += (3 - g_planets[i].klass) * 2;
                if (g_planets[i].pop_max > 50)
                    score += 3;
                else if (g_planets[i].pop_max > 10)
                    score += 6;
                else
                    score--;
                if (g_planets[i].planet_env < 35)
                    score -= 6;
            } else
                score += g_planets[i].pop_max / 16;
            if (g_planets[i].owner == 0
                    && g_planets[i].ind_max / 10 + g_planets[i].pop_max / 16 > rnd(10) + 10) {
                new_fleet = fleet_new(g_fleets[f].star, o, 0, 15, 0, 0, 0, 0);
                if (new_fleet > 0) {
                    g_fleets[new_fleet].dest = -kv;
                    g_fleets[new_fleet].state = 2;
                    g_fleets[f].ships[1] -= 15;
                } else
                    g_fleets[new_fleet].owner = 0;
            }
        }
    if (g_fleets[f].star != g_ai[o].homebase) {
        if (g_fleets[f].ships[1] > 0) {
            new_fleet = fleet_new(g_fleets[f].star, o, 0, g_fleets[f].ships[1], 0, 0, 0, 0);
            if (new_fleet > 0) {
                g_fleets[new_fleet].dest = g_ai[o].homebase;
                g_fleets[new_fleet].state = 2;
                g_fleets[f].ships[1] = 0;
                ai_escort(f, new_fleet);
                last_fleet = new_fleet;
            } else {
                g_fleets[new_fleet].owner = 0;
            }
        }
        if (g_fleets[f].ships[2] > 0) {
            new_fleet = fleet_new(g_fleets[f].star, o, 0, 0, g_fleets[f].ships[2], 0, 0, 0);
            if (new_fleet > 0) {
                g_fleets[new_fleet].dest = g_ai[o].homebase;
                g_fleets[new_fleet].state = 2;
                g_fleets[f].ships[2] = 0;
                last_fleet = new_fleet;
            } else {
                if (last_fleet > 0) {
                    g_fleets[last_fleet].ships[2] += g_fleets[f].ships[2];
                    g_fleets[f].ships[2] = 0;
                }
                g_fleets[new_fleet].owner = 0;
            }
        }
        if (g_fleets[f].ships[3] > 0) {
            new_fleet = fleet_new(g_fleets[f].star, o, 0, 0, 0, g_fleets[f].ships[3], 0, 0);
            if (new_fleet > 0) {
                g_fleets[new_fleet].dest = g_ai[o].homebase;
                g_fleets[new_fleet].state = 2;
                g_fleets[f].ships[3] = 0;
                last_fleet = new_fleet;
            } else {
                if (last_fleet > 0) {
                    g_fleets[last_fleet].ships[3] += g_fleets[f].ships[3];
                    g_fleets[f].ships[3] = 0;
                }
                g_fleets[new_fleet].owner = 0;
            }
        }
        if (g_fleets[f].ships[4] > 0) {
            new_fleet = fleet_new(g_fleets[f].star, o, 0, 0, 0, 0, g_fleets[f].ships[4], 0);
            if (new_fleet > 0) {
                g_fleets[new_fleet].dest = g_ai[o].homebase;
                g_fleets[new_fleet].state = 2;
                g_fleets[f].ships[4] = 0;
                last_fleet = new_fleet;
            } else {
                if (last_fleet > 0) {
                    g_fleets[last_fleet].ships[4] += g_fleets[f].ships[4];
                    g_fleets[f].ships[4] = 0;
                }
                g_fleets[new_fleet].owner = 0;
            }
        }
        if (g_fleets[f].ships[5] > 0) {
            new_fleet = fleet_new(g_fleets[f].star, o, 0, 0, 0, 0, 0, g_fleets[f].ships[5]);
            if (new_fleet > 0) {
                g_fleets[new_fleet].dest = g_ai[o].homebase;
                g_fleets[new_fleet].state = 2;
                g_fleets[f].ships[5] = 0;
            } else {
                if (last_fleet > 0) {
                    g_fleets[last_fleet].ships[5] += g_fleets[f].ships[5];
                    g_fleets[f].ships[5] = 0;
                }
                g_fleets[new_fleet].owner = 0;
            }
        }
    }
    if (g_fleets[f].ships[0] < 1 && g_fleets[f].ships[1] < 1 && g_fleets[f].ships[2] < 1
            && g_fleets[f].ships[3] < 1 && g_fleets[f].ships[4] < 1 && g_fleets[f].ships[5] < 1) {
        if (f == g_starfleet[g_fleets[f].star][g_fleets[f].owner])
            g_starfleet[g_fleets[f].star][g_fleets[f].owner] = 0;
        g_fleets[f].owner = 0;
    }
}

/* 0A4C:4616 -- turn of computer fleet f at its star: keeps warships
 * there when enemies are present, sends colonists to its own weak
 * planets and warships to guard them, and either stays to fight or
 * sends a single ship out as a feint */
void ai_fleet_local(f)
int f;
{
    int best_star, best_dist, dst, nfw, i2, js, landings, guard_here, gave, o, found, asw, has_col_here, want_here;

    o = g_fleets[f].owner;
    found = 0;
    for (js = 1; js < 5 && !found; js++)
        if (js != o && g_starfleet[g_fleets[f].star][js] > 0) {
            found = 1;
            player_at(&asw, &has_col_here, o, g_fleets[f].star);
        }
    if (found > 0 && (has_col_here || rnd(5) < 4)) {
        nfw = fleet_new(g_fleets[f].star, o, 0, 0, g_fleets[f].ships[2], g_fleets[f].ships[3],
            g_fleets[f].ships[4], g_fleets[f].ships[5]);
        if (nfw > 0) {
            g_fleets[nfw].dest = g_fleets[f].star;
            g_fleets[nfw].state = 1;
            g_fleets[f].ships[2] = 0;
            g_fleets[f].ships[3] = 0;
            g_fleets[f].ships[4] = 0;
            g_fleets[f].ships[5] = 0;
            guard_here = nfw;
        } else
            g_fleets[nfw].owner = 0;
    }
    if (g_advanced && g_fleets[f].ships[1] > 0) {
        dst = 0;
        best_dist = 100;
        best_star = -1;
        for (i2 = 0; i2 < 108; i2++)
            if (g_planets[i2].owner == o && g_planets[i2].orig_owner != o
                    && g_planets[i2].armies * 4 < g_planets[i2].pop_cur) {
                dst = star_dist(&g_fleets[f].x, &g_stars[g_planets[i2].star]);
                if (dst < best_dist) {
                    best_star = g_planets[i2].star;
                    best_dist = dst;
                }
            }
        if (best_star > -1) {
            asw = g_fleets[f].ships[1] / 2;
            nfw = fleet_new(g_fleets[f].star, o, 0, asw, 0, 0, 0, 0);
            if (nfw > 0) {
                g_fleets[nfw].dest = best_star;
                g_fleets[nfw].state = 1;
                g_fleets[f].ships[1] -= asw;
                ai_escort(f, nfw);
            } else
                g_fleets[nfw].owner = 0;
        }
    }
    want_here = 0;
    if (g_stars[g_fleets[f].star].nplanets > 0) {
        found = 0;
        js = 0;
        for (i2 = g_stars[g_fleets[f].star].first_planet;
                i2 < g_stars[g_fleets[f].star].first_planet + g_stars[g_fleets[f].star].nplanets; i2++) {
            js++;
            if (g_planets[i2].owner > 0)
                if (o != g_planets[i2].owner)
                    found = 1;
                else {
                    if (g_turn < 20) {
                        want_here++;
                        if (g_planets[i2].pdbs < 15)
                            want_here += 5;
                    } else if (g_planets[i2].pdbs < 5)
                        want_here++;
                    if (g_planets[i2].orig_owner != o) {
                        asw = 20 - g_planets[i2].pdbs;
                        if (asw < 1)
                            asw = 1;
                        want_here += asw;
                        if (g_planets[i2].pdbs * 2 < g_planets[i2].pop_cur) {
                            if (g_advanced) {
                                landings = g_fleets[f].ships[1];
                                if (landings > g_planets[i2].pop_cur - g_planets[i2].armies * 4)
                                    landings = g_planets[i2].pop_cur - g_planets[i2].armies * 4;
                            } else {
                                landings = g_fleets[f].ships[1];
                                if (landings > g_planets[i2].pop_cur - g_planets[i2].pdbs * 2)
                                    landings = g_planets[i2].pop_cur - g_planets[i2].pdbs * 2;
                            }
                            if (landings > 0) {
                                nfw = fleet_new(g_fleets[f].star, o, 0, landings, 0, 0, 0, 0);
                                if (nfw > 0) {
                                    g_fleets[nfw].dest = -js;
                                    g_fleets[nfw].state = 2;
                                    g_fleets[f].ships[1] -= landings;
                                } else
                                    g_fleets[nfw].owner = 0;
                            }
                            want_here++;
                        }
                    } else if (g_planets[i2].pop_cur < 15) {
                        landings = g_fleets[f].ships[1];
                        if (landings > 10)
                            landings = 10;
                        if (landings > 0) {
                            nfw = fleet_new(g_fleets[f].star, o, 0, landings, 0, 0, 0, 0);
                            if (nfw > 0) {
                                g_fleets[nfw].dest = -js;
                                g_fleets[nfw].state = 2;
                                g_fleets[f].ships[1] -= landings;
                            } else
                                g_fleets[nfw].owner = 0;
                        }
                        want_here++;
                    }
                }
        }
        if (want_here > 0) {
            nfw = fleet_new(g_fleets[f].star, o, 0, 0, 0, 0, 0, 0);
            if (nfw < 1 && guard_here > 0) {
                g_fleets[nfw].owner = 0;
                nfw = guard_here;
            }
            if (nfw > 0) {
                guard_here = nfw;
                g_fleets[nfw].dest = g_fleets[f].star;
                g_fleets[nfw].state = 1;
                gave = 0;
            if (g_fleets[f].ships[2] > 0) {
                asw = want_here;
                if (asw > g_fleets[f].ships[2])
                    asw = g_fleets[f].ships[2];
                g_fleets[nfw].ships[2] += asw;
                g_fleets[f].ships[2] -= asw;
                want_here -= asw;
                gave = 1;
            }
            if (want_here > 0 && g_fleets[f].ships[3] > 0) {
                asw = want_here;
                if (asw > g_fleets[f].ships[3])
                    asw = g_fleets[f].ships[3];
                g_fleets[nfw].ships[3] += asw;
                g_fleets[f].ships[3] -= asw;
                want_here -= asw;
                gave = 1;
            }
            if (want_here > 0 && g_fleets[f].ships[4] > 0) {
                asw = want_here;
                if (asw > g_fleets[f].ships[4])
                    asw = g_fleets[f].ships[4];
                g_fleets[nfw].ships[4] += asw;
                g_fleets[f].ships[4] -= asw;
                want_here -= asw;
                gave = 1;
            }
            if (want_here > 0 && g_fleets[f].ships[5] > 0) {
                asw = want_here;
                if (asw > g_fleets[f].ships[5])
                    asw = g_fleets[f].ships[5];
                g_fleets[nfw].ships[5] = asw;
                g_fleets[f].ships[5] -= asw;
                want_here -= asw;
                gave = 1;
            }
                if (gave == 0)
                    g_fleets[nfw].owner = 0;
            } else
                g_fleets[0].owner = 0;
        }
        if (found)
            if (g_players[g_fleets[f].owner].level > 0 && (!g_prod_turn || rnd(5) < 4))
                if (g_ai[g_fleets[f].owner].target != g_fleets[f].star || rnd(5) < 3) {
                    nfw = -1;
                if (g_fleets[f].ships[2] > 0) {
                    nfw = fleet_new(g_fleets[f].star, o, 0, 0, 1, 0, 0, 0);
                    g_fleets[f].ships[2]--;
                }
                else if (g_fleets[f].ships[3] > 0) {
                    nfw = fleet_new(g_fleets[f].star, o, 0, 0, 0, 1, 0, 0);
                    g_fleets[f].ships[3]--;
                }
                else if (g_fleets[f].ships[4] > 0) {
                    nfw = fleet_new(g_fleets[f].star, o, 0, 0, 0, 0, 1, 0);
                    g_fleets[f].ships[4]--;
                }
                else if (g_fleets[f].ships[5] > 0) {
                    nfw = fleet_new(g_fleets[f].star, o, 0, 0, 0, 0, 0, 1);
                    g_fleets[f].ships[5]--;
                }
                    if (nfw > 0) {
                        g_fleets[nfw].dest = g_fleets[f].star;
                        g_fleets[nfw].state = 1;
                    } else if (nfw == 0)
                        g_fleets[nfw].owner = 0;
                } else {
                    if (guard_here > 0) {
                        nfw = guard_here;
                        g_fleets[nfw].ships[1] += g_fleets[f].ships[1];
                        g_fleets[nfw].ships[2] += g_fleets[f].ships[2];
                        g_fleets[nfw].ships[3] += g_fleets[f].ships[3];
                        g_fleets[nfw].ships[4] += g_fleets[f].ships[4];
                        g_fleets[nfw].ships[5] += g_fleets[f].ships[5];
                        g_fleets[f].ships[1] = 0;
                        g_fleets[f].ships[2] = 0;
                        g_fleets[f].ships[3] = 0;
                        g_fleets[f].ships[4] = 0;
                        g_fleets[f].ships[5] = 0;
                    } else {
                        nfw = fleet_new(g_fleets[f].star, o, 0, g_fleets[f].ships[1], g_fleets[f].ships[2],
                            g_fleets[f].ships[3], g_fleets[f].ships[4], g_fleets[f].ships[5]);
                        if (nfw > 0) {
                            g_fleets[nfw].dest = g_fleets[f].star;
                            g_fleets[nfw].state = 1;
                            g_fleets[f].ships[1] = 0;
                            g_fleets[f].ships[2] = 0;
                            g_fleets[f].ships[3] = 0;
                            g_fleets[f].ships[4] = 0;
                            g_fleets[f].ships[5] = 0;
                        } else
                            g_fleets[nfw].owner = 0;
                    }
                }
    }
    if (g_fleets[f].ships[0] < 1 && g_fleets[f].ships[1] < 1 && g_fleets[f].ships[2] < 1
            && g_fleets[f].ships[3] < 1 && g_fleets[f].ships[4] < 1 && g_fleets[f].ships[5] < 1) {
        if (f == g_starfleet[g_fleets[f].star][g_fleets[f].owner])
            g_starfleet[g_fleets[f].star][g_fleets[f].owner] = 0;
        g_fleets[f].owner = 0;
    }
}

/* 0A4C:511B -- resets the computer players' state for a new game */
void ai_init()
{
    int p2, j;

    p2 = 1;
    do {
        g_ai[p2].mode = 0;
        g_ai[p2].wait = 0;
        g_ai[p2].lv_ship = 0;
        g_ai[p2].lv_r = 0;
        g_ai[p2].lv_i = 0;
        g_ai[p2].wait2 = 0;
        g_ai[p2].atk_need = 0;
        g_ai[p2].target = 0;
        g_ai[p2].base = 0;
        g_ai[p2].homebase = 0;
        j = 1;
        do
            g_ai[p2].grudge[j] = 0;
        while (++j < 5);
        g_ai[p2].ships = 0;
        g_ai[p2].tech_focus = rnd(3);
    } while (++p2 < 5);
    g_early_attacker = 0;
}

/* 0A4C:51C0 -- distance from planet pl to the nearest other planet of
 * player p (at most 50) */
int ai_near_own(pl, p)
int pl, p;
{
    int i0, x, best;

    best = 50;
    i0 = 1;
    do
        if (g_planets[i0].owner == p && i0 != pl) {
            x = star_dist(&g_stars[g_planets[pl].star], &g_stars[g_planets[i0].star]);
            if (x < best)
                best = x;
        }
    while (++i0 < 108);
    return best;
}

/* 0A4C:5237 -- distance from planet pl to the nearest planet of a
 * player with the best tech_b (at most 50) */
int ai_near_human(pl)
int pl;
{
    int i0, x, best;

    best = 50;
    i0 = 1;
    do
        if (g_players[g_planets[i0].owner].level == 3) {
            x = star_dist(&g_stars[g_planets[pl].star], &g_stars[g_planets[i0].star]);
            if (x < best)
                best = x;
        }
    while (++i0 < 108);
    return best;
}

/* 0A4C:52B0 -- fleet f gives the new colony fleet nf an escort of one
 * warship per ten colonists, heaviest types first */
void ai_escort(f, nf)
int f, nf;
{
    int need, n;

    if (g_fleets[nf].ships[1] < 1)
        return;
    need = g_fleets[nf].ships[1] / 10 + 1;
    if (g_fleets[f].ships[5] > 0 && need > 0) {
        n = need;
        if (n > g_fleets[f].ships[5])
            n = g_fleets[f].ships[5];
        g_fleets[nf].ships[5] = n;
        need -= n;
        g_fleets[f].ships[5] -= n;
    }
    if (g_fleets[f].ships[4] > 0 && need > 0) {
        n = need;
        if (n > g_fleets[f].ships[4])
            n = g_fleets[f].ships[4];
        g_fleets[nf].ships[4] = n;
        need -= n;
        g_fleets[f].ships[4] -= n;
    }
    if (g_fleets[f].ships[3] > 0 && need > 0) {
        n = need;
        if (n > g_fleets[f].ships[3])
            n = g_fleets[f].ships[3];
        g_fleets[nf].ships[3] = n;
        need -= n;
        g_fleets[f].ships[3] -= n;
    }
    if (g_fleets[f].ships[2] > 0 && need > 0) {
        n = need;
        if (n > g_fleets[f].ships[2])
            n = g_fleets[f].ships[2];
        g_fleets[nf].ships[2] = n;
        g_fleets[f].ships[2] -= n;
    }
}

/* 0A4C:53FF -- the nearest safe star in range of player p to star s,
 * with some randomness; -1 if none within 50 */
int ai_refuge(s, p)
int s, p;
{
    int best, cost, js, shelter;

    best = 50;
    shelter = -1;
    js = 0;
    do
        if (js != s && !g_stars[js].nova && (!g_advanced || in_range(js, p))) {
            cost = star_dist(&g_stars[s], &g_stars[js]) + rnd(5);
            if (cost < best) {
                best = cost;
                shelter = js;
            }
        }
    while (++js < 54);
    return shelter;
}
