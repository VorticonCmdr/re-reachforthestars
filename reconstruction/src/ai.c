/*
 * ai.c -- computer players: scouting, fleet orders, production
 * (code segment 0A4C)
 *
 * Reconstructed from RFTS.EXE v3.01, image 0x0A4CD-0x0F95F.
 */

#include "rfts.h"

/* what ai_assess / ai_home_score found lost_vp about the galaxy */
typedef struct sit {
    int weak;                   /* +00 own planets with little industry */
    int growing;                /* +02 own planets that can still grow */
    int grown;                  /* +04 own planets fully built */
    int conquered;                  /* +06 planets taken from other players */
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
    int explorers;                  /* -1C transports (option 10) or scouts */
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
    int nf2, mindp, k, d, u80, fl, score, bests2, best, js, s_c, found;

    if (g_advanced)
        ai_scouts10(p);
    else
        for (fl = 1; fl < 108; fl++) {
            if (g_fleets[fl].owner == p && g_fleets[fl].ships[0] > 0 && g_fleets[fl].state == 0) {
                for (k = 0; k < g_fleets[fl].ships[0]; k++) {
                    nf2 = fleet_new(g_fleets[fl].star, p, 1, 0, 0, 0, 0, 0);
                    bests2 = rnd(54) - 1;
                    best = 1;
                    s_c = 0;
                    do {
                        score = 0;
                        if (g_stars[s_c].nova == 0 && g_fleets[fl].star != s_c && !g_stars[s_c].seen[p]) {
                            idle_hook();
                            score = 30 - star_dist(&g_fleets[fl].x, &g_stars[s_c]);
                            if (g_starclass[s_c] == 2)
                                score += 2;
                            if (score > best) {
                                found = 0;
                                js = 1;
                                do {
                                    if (found)
                                        break;
                                    if (g_fleets[js].owner == p && g_fleets[js].dest == s_c && g_fleets[js].state > 0) {
                                        found = 1;
                                        score = 0;
                                    }
                                } while (++js < 108);
                                if (!found && (!g_tf_setup || g_turn >= 6)) {
                                    mindp = 50;
                                    js = 0;
                                    do {
                                        if (g_planets[js].owner == p) {
                                            d = star_dist(&g_stars[s_c], &g_stars[g_planets[js].star]);
                                            if (d < mindp)
                                                mindp = d;
                                        }
                                    } while (++js < 108);
                                    score -= mindp * 2 / g_speed_transports;
                                }
                            }
                        }
                        if (score > best) {
                            best = score;
                            bests2 = s_c;
                        }
                    } while (++s_c < 54);
                    g_fleets[nf2].dest = bests2;
                    g_fleets[nf2].state = 1;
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
    int val0[4], v, fs, mind, ds, i, m2, tgt[4], s, bestf, nf;

    i = 0;
    do {
        tgt[i] = -1;
        val0[i] = 0;
    } while (++i < 4);
    s = 0;
    do {
        if (!g_stars[s].seen[p] && g_stars[s].nova < 2) {
            idle_hook();
            if (in_range(s, p)) {
                v = rnd(3);
                if (g_starclass[s] == 2)
                    v++;
                for (i = 0; i < 4; i++)
                    if (val0[i] < v) {
                        for (m2 = 3; m2 > i; m2--) {
                            tgt[m2] = tgt[m2 - 1];
                            val0[m2] = val0[m2 - 1];
                        }
                        tgt[i] = s;
                        val0[i] = v;
                        i = 4;
                    }
            }
        }
    } while (++s < 54);
    i = 0;
    do {
        if (tgt[i] <= -1)
            break;
        s = tgt[i];
        bestf = 0;
        mind = 999;
        fs = 1;
        do {
            idle_hook();
            if (g_fleets[fs].owner == p && g_fleets[fs].ships[2] > 0 && g_fleets[fs].state == 0) {
                ds = star_dist(&g_stars[s], &g_stars[g_fleets[fs].star]);
                if (ds < mind) {
                    bestf = fs;
                    mind = ds;
                }
            }
        } while (++fs < 108);
        if (!bestf)
            i = 4;
        else {
            g_fleets[bestf].ships[2]--;
            nf = fleet_new(g_fleets[bestf].star, p, 0, 0, 1, 0, 0, 0);
            g_fleets[nf].dest = s;
            g_fleets[nf].state = 1;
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
    int jx, sums, bs, as;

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
            sums = 0;
            jx = 1;
            do {
                i = g_starfleet[g_ai[p].base][jx];
                if (jx != p && i > 0)
                    sums += g_fleets[i].ships[2] * 4 + g_fleets[i].ships[3] * 6
                        + g_fleets[i].ships[4] * 10 + g_fleets[i].ships[5] * 20;
            } while (++jx < 5);
            if (sums > 12 || g_stars[g_ai[p].base].nova)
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
    } else if (player_at(&as, &bs, p, g_ai[p].homebase), !as) {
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
    int last, u, i, f, j2, vs, bp, ap;

    last = 0;
    sit->home_v = 0;
    i = 0;
    do {
        if (g_planets[i].owner == p) {
            vs = g_planets[i].ind_max / 10 + rnd(3);
            if (g_advanced)
                vs += (3 - g_planets[i].klass) * 2;
            j2 = 1;
            do {
                if (j2 != p) {
                    player_at(&ap, &bp, j2, g_planets[i].star);
                    if (bp)
                        vs += rnd(5) + 5;
                    if (ap)
                        vs += rnd(10) + 5;
                }
            } while (++j2 < 5);
            if (g_planets[i].orig_owner != p) {
                if (g_advanced) {
                    if (g_planets[i].armies * 2 < g_planets[i].pop_cur)
                        vs += g_planets[i].armies + rnd(5) + 10;
                } else if (g_planets[i].pdbs * 2 < g_planets[i].pop_cur)
                    vs += g_planets[i].pdbs + rnd(5) + 10;
                if (g_planets[i].star == g_ai[p].target)
                    vs += rnd(5) + 2;
            } else if ((g_planets[i].industry < 10 || g_planets[i].soc_env < 40)
                    && g_planets[i].pop_cur > 5 && g_planets[i].pop_cur < 20)
                vs += g_planets[i].ind_max / 2 + rnd(5);
            if (g_stars[g_planets[i].star].nova)
                vs = 0;
            if (g_planets[i].star == g_ai[p].homebase)
                last = last;    /* sic: the store is dropped, the load kept */
            last = vs;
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
    int last, i, jx, ux, vv, bs, as;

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
            vv = g_planets[i].ind_max / 10 + rnd(3);
            if (g_advanced)
                vv += (3 - g_planets[i].klass) * 2;
            jx = 1;
            do {
                if (jx != p) {
                    player_at(&as, &bs, jx, g_planets[i].star);
                    if (bs)
                        vv += rnd(5) + 5;
                    if (as)
                        vv += rnd(10) + 5;
                }
            } while (++jx < 5);
            if (g_planets[i].orig_owner != p) {
                sit->conquered++;
                if (g_planets[i].pdbs * 2 < g_planets[i].pop_cur)
                    vv += g_planets[i].pdbs + rnd(5) + 10;
                if (g_planets[i].star == g_ai[p].target)
                    vv += rnd(5) + 2;
            } else if (g_planets[i].industry < 10 || g_planets[i].soc_env < 40) {
                sit->weak++;
                if (g_planets[i].pop_cur > 5 && g_planets[i].pop_cur < 20)
                    vv += g_planets[i].ind_max / 2 + rnd(5);
            } else if (g_planets[i].ind_max - g_planets[i].industry > 5 && g_planets[i].industry < 50)
                sit->growing++;
            else
                sit->grown++;
            if (g_stars[g_planets[i].star].nova) {
                vv = 0;
                if (g_ai[p].homebase == g_planets[i].star)
                    last = 0;
            }
            if (g_planets[i].star == g_ai[p].homebase)
                last = last;    /* sic */
            last = vv;
            if (sit->home_v < last) {
                sit->home_v = last;
                sit->home_pl = i;
            }
        } else if (g_stars[g_planets[i].star].seen[p]) {
            if (g_advanced && !in_range(g_planets[i].star, p))
                continue;
            if (g_planets[i].owner > 0) {
                ux = g_ai[p].grudge[g_planets[i].owner];
                if (ux > 10 && !g_options[0])
                    ux = 10;
                else if (ux > 8 && g_options[0])
                    ux = 8;
                vv = (g_planets[i].industry - g_planets[i].pdbs) / 10 + rnd(5) + ux;
                if (g_advanced)
                    vv += (3 - g_planets[i].klass) * 2;
                if (g_planets[i].orig_owner == p) {
                    vv += ux + 2;
                    if (g_players[g_planets[i].owner].level == 3)
                        vv += 2;
                } else if (g_players[g_planets[i].orig_owner].level != 3
                        && g_players[g_planets[i].owner].level == 3)
                    vv += 4;
                else if (g_players[g_planets[i].orig_owner].level == 3
                        && g_players[g_planets[i].owner].level != 3
                        && g_players[p].level == 2)
                    vv = 0;
                else if (g_players[g_planets[i].owner].level == 3 && !g_options[0])
                    vv += 4;
                player_at(&bs, &as, p, g_planets[i].star);
                if (as)
                    vv += 2;
                jx = 1;
                do {
                    if (jx != p && g_ai[jx].wait > 1 && g_planets[i].star == g_ai[jx].target
                            && !g_options[0])
                        vv -= 10;
                } while (++jx < 5);
                if (g_stars[g_planets[i].star].nova)
                    vv = 0;
                if (sit->atk_v < vv) {
                    if (g_advanced && !in_range(g_planets[i].star, p))
                        continue;
                    sit->atk_v = vv;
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
                    vv = g_planets[i].ind_max / 20 + g_planets[i].planet_env / 20 + rnd(5);
                    if (g_planets[i].planet_env < 20)
                        vv -= 5;
                    if (g_advanced)
                        vv += (3 - g_planets[i].klass) * 2;
                    if (g_planets[i].pop_max > 50)
                        vv += 3;
                    else if (g_planets[i].pop_max > 10)
                        vv += 6;
                    else
                        vv--;
                    if (g_planets[i].planet_env < 35)
                        vv -= 6;
                } else {
                    vv = g_planets[i].ind_max / 10 + g_planets[i].pop_max / 16 + g_planets[i].planet_env / 20 + rnd(5);
                    if (g_planets[i].planet_env < 30)
                        vv -= 5;
                }
                player_at(&bs, &as, p, g_planets[i].star);
                if (as)
                    vv += 2;
                if (g_turn < 40 && g_planets[i].ind_max < 35 && g_players[p].level > 0)
                    vv = 0;
                if (g_planets[i].star == g_ai[p].target)
                    vv -= 5;
                if (g_stars[g_planets[i].star].nova)
                    vv = 0;
                jx = 1;
                do {
                    if (vv <= 0)
                        break;
                    if (jx != p) {
                        player_at(&bs, &as, jx, g_planets[i].star);
                        if (as && !g_options[0])
                            vv = 0;
                    }
                } while (++jx < 5);
                if (sit->col_v < vv)
                    if (g_advanced)
                        vv -= ai_near_human(i, p) / 5 + ai_near_own(i, p) / 8 + 2;
                    else
                        vv -= ai_near_own(i, p) / 5;
                if (sit->col_v < vv) {
                    if (g_advanced && !in_range(g_planets[i].star, p))
                        continue;
                    sit->col_v = vv;
                    sit->col_pl = i;
                }
            }
        }
    } while (++i < 108);
    sit->home_v -= last;
}

/* 0A4C:166A -- player pp took planet pl from owner ow: ow holds a grudge
 * worth the planet and goes on the attack */
void ai_hit(pp, ow, pl)
int pp, ow, pl;
{
    g_ai[ow].grudge[pp] += g_planets[pl].industry / 10 + g_planets[pl].ind_max / 25;
    if (g_players[pp].level == 3)
        g_ai[ow].grudge[pp] += 2;
    g_ai[ow].wait = 0;
    g_ai[ow].wait2 = 0;
    g_ai[ow].mode = 2;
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
    int changedx, k, n2, more;

    g_cur_planet = pl;
    if (!g_planets[pl].planned)
        plan_init(pl);
    ai_want(pl, &w);
    changedx = 1;
    do {
        changedx = 0;
        if (g_plans[pl].service != w.service) {
            if (w.service > g_pm04)
                w.service = g_pm04;
            plan_set(4, g_plans[pl].service, w.service);
            changedx = 1;
        }
        if (g_advanced) {
            if (w.explorers > g_plans[pl].ships[2] && g_pm11 > g_plans[pl].ships[2]) {
                plan_set(11, g_plans[pl].ships[2], g_plans[pl].ships[2] + 1);
                g_ai[g_planets[pl].owner].ships++;
                changedx = 1;
            }
        } else
            while (w.explorers > g_plans[pl].ships[1] && g_pm10 > g_plans[pl].ships[1]) {
                plan_set(10, g_plans[pl].ships[1], g_plans[pl].ships[1] + 1);
                g_ai[g_planets[pl].owner].ships++;
                changedx = 1;
            }
        if (w.industry > g_plans[pl].industry && g_pm01 > g_plans[pl].industry) {
            n2 = g_plans[pl].industry + 10;
            if (n2 > g_pm01)
                n2 = g_pm01;
            plan_set(1, g_plans[pl].industry, n2);
            changedx = 1;
        }
        if (w.colonists > g_plans[pl].ships[0] && g_pm09 > g_plans[pl].ships[0]) {
            n2 = g_plans[pl].ships[0] + 10;
            if (n2 > g_pm09)
                n2 = g_pm09;
            plan_set(9, g_plans[pl].ships[0], n2);
            g_ai_col_ordered[g_planets[pl].owner] += n2;
            changedx = 1;
        }
        if (w.pdb > g_plans[pl].pdb_new && g_pm06 > g_plans[pl].pdb_new) {
            if (g_advanced && g_turn > 20) {
                n2 = g_plans[pl].pdb_new + 2;
                if (n2 > g_pm06)
                    n2 = g_pm06;
            } else
                n2 = g_plans[pl].pdb_new + 1;
            plan_set(6, g_plans[pl].pdb_new, n2);
            changedx = 1;
        }
        if (w.army > g_plans[pl].army_new && g_pm08 > g_plans[pl].army_new) {
            n2 = g_plans[pl].army_new + 1;
            plan_set(8, g_plans[pl].army_new, n2);
            changedx = 1;
        }
        if (w.social > g_plans[pl].social && g_pm02 > g_plans[pl].social) {
            n2 = g_plans[pl].social + 2;
            if (n2 > g_pm02)
                n2 = g_pm02;
            plan_set(2, g_plans[pl].social, n2);
            changedx = 1;
        }
        if (w.envir > g_plans[pl].envir && g_pm03 > g_plans[pl].envir) {
            n2 = g_plans[pl].envir + 1;
            plan_set(3, g_plans[pl].envir, n2);
            changedx = 1;
        }
        if (w.ship_tech > g_plans[pl].ship_tech && g_pm15 > g_plans[pl].ship_tech) {
            n2 = g_plans[pl].ship_tech + 10;
            if (n2 > g_pm15)
                n2 = g_pm15;
            plan_set(15, g_plans[pl].ship_tech, n2);
            changedx = 1;
        }
        if (w.nav_tech > g_plans[pl].nav_tech && g_pm16 > g_plans[pl].nav_tech) {
            n2 = g_plans[pl].nav_tech + 10;
            if (n2 > g_pm16)
                n2 = g_pm16;
            plan_set(16, g_plans[pl].nav_tech, n2);
            changedx = 1;
        }
        if (w.ind_tech > g_plans[pl].ind_tech && g_pm17 > g_plans[pl].ind_tech) {
            n2 = g_plans[pl].ind_tech + 10;
            if (n2 > g_pm17)
                n2 = g_pm17;
            plan_set(17, g_plans[pl].ind_tech, n2);
            changedx = 1;
        }
        more = 1;
        k = 0;
        do {
            if (!more)
                break;
            more = 0;
            if (w.warships > 0) {
                w.warships--;
                if (g_pm14 > g_plans[pl].ships[5]) {
                    plan_set(14, g_plans[pl].ships[5], g_plans[pl].ships[5] + 1);
                    changedx = 1;
                    more = 1;
                } else if (g_pm13 > g_plans[pl].ships[4]) {
                    plan_set(13, g_plans[pl].ships[4], g_plans[pl].ships[4] + 1);
                    changedx = 1;
                    more = 1;
                } else if (g_pm12 > g_plans[pl].ships[3]) {
                    plan_set(12, g_plans[pl].ships[3], g_plans[pl].ships[3] + 1);
                    changedx = 1;
                    more = 1;
                } else if (g_pm11 > g_plans[pl].ships[2]) {
                    plan_set(11, g_plans[pl].ships[2], g_plans[pl].ships[2] + 1);
                    changedx = 1;
                    more = 1;
                }
            }
        } while (++k < 10);
    } while (changedx);
}

/* 0A4C:1BCE -- choose the star an attack on g_ai[p].target is launched
 * from: an explored star in range, near the target, with few planets
 * and few enemy ships, that no other player uses as a base */
void ai_pick_base(p)
int p;
{
    int bestv, strs, jp, v, s;

    g_ai[p].base = -1;
    bestv = 0;
    s = 0;
    do {
        if (!g_stars[s].seen[p] || g_ai[p].target == s || g_stars[s].nova)
            continue;
        v = 0;
        strs = 0;
        jp = 1;
        do {
            if (jp == p)
                continue;
            if (g_ai[jp].base == s) {
                v = 1;
                continue;
            }
            if (g_starfleet[s][jp] > 0)
                strs += (g_fleets[g_starfleet[s][jp]].ships[2] * 4
                    + g_fleets[g_starfleet[s][jp]].ships[3] * 6
                    + g_fleets[g_starfleet[s][jp]].ships[4] * 10
                    + g_fleets[g_starfleet[s][jp]].ships[5] * 20) / 16;
        } while (++jp < 5);
        if (v && strs <= 8)
            continue;
        v = 10 - strs - (star_dist(&g_stars[s], &g_stars[g_ai[p].target]) / g_speed_transports * 2
            + g_stars[s].nplanets * 2 - rnd(2));
        if (v > bestv && in_range(s, p)) {
            g_ai[p].base = s;
            bestv = v;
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
    int q;

    if (!g_advanced || (q = g_turn / 6 + 1) > 4)
        q = 4;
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
    w->industry = g_pm01;
    if (g_planets[pl].soc_env < 85)
        w->social = g_pm02;
    if (g_planets[pl].industry >= 10 && g_planets[pl].planet_env < 85 || g_planets[pl].planet_env < 35)
        w->envir = g_pm03;
    if (g_planets[pl].pdbs < 30)
        w->pdb = g_pm06;
    if (g_planets[pl].armies < 15)
        w->army = g_pm08;
    if (g_advanced && g_planets[pl].armies < 5)
        w->pdb = 0;
    w->service = g_pm04;
    if (g_ai[g_planets[pl].owner].lv_ship > g_players[g_planets[pl].owner].tech_ship
            && (!g_players[g_planets[pl].owner].level || g_planets[pl].industry > 10))
        w->ship_tech = g_pm15;
    if (g_ai[g_planets[pl].owner].lv_r > g_players[g_planets[pl].owner].tech_r
            && (!g_players[g_planets[pl].owner].level || g_planets[pl].industry > 10))
        w->nav_tech = g_pm16;
    if (g_ai[g_planets[pl].owner].lv_i > g_players[g_planets[pl].owner].tech_i
            && (!g_players[g_planets[pl].owner].level || g_planets[pl].industry > 10))
        w->ind_tech = g_pm17;
    if (g_ai[g_planets[pl].owner].ships < q
            && (g_planets[pl].ind_max - 5 < g_planets[pl].industry || g_turn < 5))
        w->explorers = q - g_ai[g_planets[pl].owner].ships;
    if (g_plans[pl].interdicted && g_planets[pl].industry > 0) {
        w->warships = rnd(6) * 5;
        if (g_advanced) {
            w->colonists = 0;
            w->pdb = 1;
            if (g_pm06 < 1)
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
            w->colonists = g_pm09;
            if (g_players[g_planets[pl].owner].level < 3 && !g_advanced)
                w->service /= 2;
        } else if (g_ai[g_planets[pl].owner].mode == 1 && g_ai_col_ordered[g_planets[pl].owner] < 20) {
            w->colonists = g_pm09;
            w->warships += g_pm09 / 10;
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
            w->ship_tech = g_pm15;
        if ((g_advanced && g_planets[pl].pop_cur > 50 || g_planets[pl].pop_max - 5 < g_planets[pl].pop_cur)
                && g_ai_col_ordered[g_planets[pl].owner] < 100)
            w->colonists = g_pm09;
    } else if (g_ai[g_planets[pl].owner].mode == 1) {
        if (g_planets[pl].pop_cur > 40 && g_planets[pl].pop_max - g_planets[pl].pop_cur < 15
                && g_ai_col_ordered[g_planets[pl].owner] < 20) {
            w->colonists = g_pm09;
            w->warships += g_pm09 / 10;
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
            if (w->colonists > g_pm09) {
                w->colonists = g_pm09;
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
    int leader0, top, jp, vpx, second;

    leader0 = 0;
    top = 0;
    second = 0;
    jp = 1;
    do {
        vpx = g_players[jp].develop + g_players[jp].battles + g_players[jp].conquest
            + g_players[jp].destruct;
        if (vpx > top) {
            second = top;
            top = vpx;
            leader0 = jp;
        } else if (vpx > second)
            second = vpx;
    } while (++jp < 5);
    if (top)
        top = 14 - second / top * 10;
    else
        top = 4;
    if (g_players[leader0].level < 3)
        top -= 2;
    if (!g_players[p].level) {
        for (jp = 1; jp < 5; jp++)
            if (jp != leader0) {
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
            if (jp == leader0 && top > g_ai[p].grudge[jp])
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
            if (jp == leader0 && top > g_ai[p].grudge[jp])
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
    int nf0, f0;

    if (g_combat[p].ships[0] + g_combat[p].ships[1] + g_combat[p].ships[2]
            + g_combat[p].ships[3] + g_combat[p].ships[4] > 0) {
        f0 = g_combat[p].fleet;
        nf0 = fleet_new(g_fleets[f0].star, p, 0, g_combat[p].ships[0], g_combat[p].ships[1],
            g_combat[p].ships[2], g_combat[p].ships[3], g_combat[p].ships[4]);
        if (nf0 > 0) {
            if (g_fleets[nf0].star != g_ai[p].base && !g_stars[g_ai[p].base].nova
                    && g_ai[p].mode == 2 && (!g_advanced || in_range(g_ai[p].base, p)))
                g_fleets[nf0].dest = g_ai[p].base;
            else if (g_fleets[nf0].star != g_ai[p].homebase && !g_stars[g_ai[p].homebase].nova
                    && (!g_advanced || in_range(g_ai[p].base, p)))
                g_fleets[nf0].dest = g_ai[p].homebase;
            else
                g_fleets[nf0].dest = ai_refuge(g_fleets[nf0].star, p);
        } else {
            g_fleets[nf0].owner = 0;
            return;
        }
        if (nf0 > 0)
            if ((!g_advanced || in_range(g_ai[p].base, p)) && g_fleets[nf0].dest > -1) {
                g_fleets[nf0].state = 2;
                g_combat[p].ships[0] = 0;
                g_combat[p].ships[1] = 0;
                g_combat[p].ships[2] = 0;
                g_combat[p].ships[3] = 0;
                g_combat[p].ships[4] = 0;
            } else
                g_fleets[nf0].owner = 0;
    }
}

/* 0A4C:2CC2 -- side p sends its scouts away from the battle */
void ai_transports_out(p)
int p;
{
    int nf0, f0;

    if (g_combat[p].ships[0] > 0) {
        f0 = g_combat[p].fleet;
        nf0 = fleet_new(g_fleets[f0].star, p, 0, g_combat[p].ships[0], 0, 0, 0, 0);
        if (g_fleets[nf0].star != g_ai[p].base && !g_stars[g_ai[p].base].nova
                && g_ai[p].mode == 2 && (!g_advanced || in_range(g_ai[p].base, p)))
            g_fleets[nf0].dest = g_ai[p].base;
        else if (g_fleets[nf0].star != g_ai[p].homebase && !g_stars[g_ai[p].homebase].nova
                && (!g_advanced || in_range(g_ai[p].base, p)))
            g_fleets[nf0].dest = g_ai[p].homebase;
        else
            g_fleets[nf0].dest = ai_refuge(g_fleets[nf0].star, p);
        g_fleets[nf0].state = 2;
        if (nf0 > 0 && (!g_advanced || in_range(g_fleets[nf0].dest, p)) && g_fleets[nf0].dest > -1)
            g_combat[p].ships[0] = 0;
        else
            g_fleets[nf0].owner = 0;
    }
}

/* 0A4C:2E54 -- player p's fleet at star s attacks: the planet with the
 * best mix of industry and weak defence first, then lands troops on
 * the undefended ones */
void ai_attack(s, p)
int s, p;
{
    int bestdef, f0, bestpl2, i, strp, def, nf32, o, score, n, nf2p, result, bestx, nfv, n2s;

    bestpl2 = 0;
    bestx = 0;
    bestdef = 0;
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
            if (score > bestx) {
                bestpl2 = i;
                bestx = score;
                bestdef = def;
            }
        }
    }
    f0 = g_starfleet[s][p];
    strp = g_fleets[f0].ships[2] * 4 + g_fleets[f0].ships[3] * 6 + g_fleets[f0].ships[4] * 10
        + g_fleets[f0].ships[5] * 20;
    if (g_planets[bestpl2].pdbs > 0)
        if (bestdef / 2 < strp) {
            nfv = 0;
            if (g_fleets[f0].ships[2] > 5) {
                n = rnd(g_fleets[f0].ships[2] / 10 + 1);
                nfv = fleet_new(s, p, 0, 0, n, 0, 0, 0);
                g_fleets[f0].ships[2] -= n;
            } else if (g_fleets[f0].ships[3] > 5) {
                n = rnd(g_fleets[f0].ships[3] / 10 + 1);
                nfv = fleet_new(s, p, 0, 0, 0, n, 0, 0);
                g_fleets[f0].ships[3] -= n;
            } else if (g_fleets[f0].ships[4] > 5) {
                n = rnd(g_fleets[f0].ships[4] / 10 + 1);
                nfv = fleet_new(s, p, 0, 0, 0, 0, n, 0);
                g_fleets[f0].ships[4] -= n;
            } else if (g_fleets[f0].ships[5] > 5) {
                n = rnd(g_fleets[f0].ships[5] / 10 + 1);
                nfv = fleet_new(s, p, 0, 0, 0, 0, 0, n);
                g_fleets[f0].ships[5] -= n;
            }
            if (nfv > 0) {
                g_fleets[nfv].dest = g_fleets[f0].star;
                g_fleets[nfv].state = 1;
            }
            nf2p = fleet_new(s, p, 0, 0, g_fleets[f0].ships[2], g_fleets[f0].ships[3],
                g_fleets[f0].ships[4], g_fleets[f0].ships[5]);
            g_fleets[f0].ships[2] = 0;
            g_fleets[f0].ships[3] = 0;
            g_fleets[f0].ships[4] = 0;
            g_fleets[f0].ships[5] = 0;
            result = planet_attack(nf2p, bestpl2);
        } else
            result = 0;
    else {
        nf2p = fleet_new(s, p, 0, 0, g_fleets[f0].ships[2], g_fleets[f0].ships[3],
            g_fleets[f0].ships[4], g_fleets[f0].ships[5]);
        g_fleets[f0].ships[2] = 0;
        g_fleets[f0].ships[3] = 0;
        g_fleets[f0].ships[4] = 0;
        g_fleets[f0].ships[5] = 0;
        result = 1;
    }
    if (result && g_planets[bestpl2].owner != p)
        if (g_advanced) {
            if (g_fleets[f0].ships[1] * 4 < g_planets[bestpl2].pop_cur
                    || rnd(20) + 40 < g_planets[bestpl2].pop_cur
                    || g_planets[bestpl2].pop_cur < 6 || g_planets[bestpl2].armies > 0)
                planet_attack(nf2p, bestpl2);
        } else if (g_fleets[f0].ships[1] * 2 < g_planets[bestpl2].pop_cur
                || g_planets[bestpl2].pop_cur < 6
                || rnd(20) + 40 < g_planets[bestpl2].pop_cur)
            planet_attack(nf2p, bestpl2);
    bestpl2 = g_stars[s].first_planet;
    while (bestpl2 < g_stars[s].first_planet + g_stars[s].nplanets) {
        if (g_planets[bestpl2].owner != p && g_planets[bestpl2].pdbs < 1) {
            n2s = !g_players[p].level ? rnd(5) - 1
                : (((unsigned char *)&g_players[p])[18] & 0xc0) == 0x40 ? rnd(5) + 5
                : g_planets[bestpl2].soc_env < 40 ? rnd(5) + 6 : rnd(6);
            if (n2s < g_planets[bestpl2].pop_cur
                    && (g_fleets[f0].ships[1] > 15 || g_fleets[f0].ships[1] * 2 > g_planets[bestpl2].pop_cur)) {
                if (g_advanced)
                    score = g_planets[bestpl2].pop_cur / 4 + g_planets[bestpl2].armies + rnd(10);
                else {
                    score = g_planets[bestpl2].pop_cur / 2 + rnd(10);
                    if (score > 50)
                        score = 50;
                }
                if (score < 10)
                    score = 10;
                if (score > g_fleets[f0].ships[1])
                    score = g_fleets[f0].ships[1];
                if (score > 0)
                    if (g_advanced) {
                        g_fleets[f0].ships[1] -= score;
                        nf32 = fleet_new(g_fleets[f0].star, g_fleets[f0].owner, 0, score, 0, 0, 0, 0);
                        invade(nf32, bestpl2);
                    } else {
                        ai_hit(p, g_planets[bestpl2].owner, bestpl2);
                        g_planets[bestpl2].owner = p;
                        g_planets[bestpl2].pdbs = score;
                        g_fleets[f0].ships[1] -= score;
                        sfx_steps();
                    }
            }
        }
        bestpl2++;
    }
}

/* 0A4C:34BC -- moves computer fleet f: away from the attack base it
 * sends each ship type there (or to the home base); at the base it
 * launches the attack once it is strong enough */
void ai_fleet_attack(f)
int f;
{
    int nf0, last, chance, others, o, js, mystrv;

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
            nf0 = fleet_new(g_fleets[f].star, o, 0, g_fleets[f].ships[1], 0, 0, 0, 0);
            if (nf0 > 0) {
                g_fleets[nf0].dest = g_ai[o].base;
                g_fleets[nf0].state = 1;
                g_fleets[f].ships[1] = 0;
                ai_escort(f, nf0);
                last = nf0;
            } else
                g_fleets[nf0].owner = 0;
        }
    if (g_fleets[f].ships[2] > 0) {
        nf0 = fleet_new(g_fleets[f].star, o, 0, 0, g_fleets[f].ships[2], 0, 0, 0);
        if (nf0 > 0) {
            g_fleets[nf0].state = 1;
            g_fleets[f].ships[2] = 0;
            g_fleets[nf0].dest = rnd(20) > chance ? g_ai[o].base : g_ai[o].homebase;
            last = nf0;
        } else {
            if (last > 0) {
                g_fleets[last].ships[2] += g_fleets[f].ships[2];
                g_fleets[f].ships[2] = 0;
            }
            g_fleets[nf0].owner = 0;
        }
    }
    if (g_fleets[f].ships[3] > 0) {
        nf0 = fleet_new(g_fleets[f].star, o, 0, 0, 0, g_fleets[f].ships[3], 0, 0);
        if (nf0 > 0) {
            g_fleets[nf0].state = 1;
            g_fleets[f].ships[3] = 0;
            g_fleets[nf0].dest = rnd(20) > chance ? g_ai[o].base : g_ai[o].homebase;
            last = nf0;
        } else {
            if (last > 0) {
                g_fleets[last].ships[3] += g_fleets[f].ships[3];
                g_fleets[f].ships[3] = 0;
            }
            g_fleets[nf0].owner = 0;
        }
    }
    if (g_fleets[f].ships[4] > 0) {
        nf0 = fleet_new(g_fleets[f].star, o, 0, 0, 0, 0, g_fleets[f].ships[4], 0);
        if (nf0 > 0) {
            g_fleets[nf0].state = 1;
            g_fleets[f].ships[4] = 0;
            g_fleets[nf0].dest = rnd(20) > chance ? g_ai[o].base : g_ai[o].homebase;
            last = nf0;
        } else {
            if (last > 0) {
                g_fleets[last].ships[4] += g_fleets[f].ships[4];
                g_fleets[f].ships[4] = 0;
            }
            g_fleets[nf0].owner = 0;
        }
    }
    if (g_fleets[f].ships[5] > 0) {
        nf0 = fleet_new(g_fleets[f].star, o, 0, 0, 0, 0, 0, g_fleets[f].ships[5]);
        if (nf0 > 0) {
            g_fleets[nf0].state = 1;
            g_fleets[f].ships[5] = 0;
            g_fleets[nf0].dest = rnd(20) > chance ? g_ai[o].base : g_ai[o].homebase;
            last = nf0;
        } else {
            if (last > 0) {
                g_fleets[last].ships[5] += g_fleets[f].ships[5];
                g_fleets[f].ships[5] = 0;
            }
            g_fleets[nf0].owner = 0;
        }
    }
    } else {
        mystrv = g_fleets[f].ships[2] * 4 + g_fleets[f].ships[3] * 6 + g_fleets[f].ships[4] * 10
            + g_fleets[f].ships[5] * 20;
        js = 1;
        do {
            if (js != o && (nf0 = g_starfleet[g_ai[o].target][js]) > 0)
                others += (g_fleets[nf0].ships[2] * 4 + g_fleets[nf0].ships[3] * 6
                    + g_fleets[nf0].ships[4] * 10 + g_fleets[nf0].ships[5] * 20) / 2;
        } while (++js < 5);
        if (g_ai[o].atk_need <= mystrv && mystrv >= others
                && (g_fleets[f].ships[1] >= 20 || g_ai[o].wait < 2)) {
            nf0 = fleet_new(g_fleets[f].star, o, 0, g_fleets[f].ships[1], g_fleets[f].ships[2],
                g_fleets[f].ships[3], g_fleets[f].ships[4], g_fleets[f].ships[5]);
            if (nf0 > 0) {
                sfx_call();
                g_ai[o].wait = 0;
                g_fleets[nf0].dest = g_ai[o].target;
                g_fleets[nf0].state = 1;
                g_fleets[f].ships[1] = 0;
                g_fleets[f].ships[2] = 0;
                g_fleets[f].ships[3] = 0;
                g_fleets[f].ships[4] = 0;
                g_fleets[f].ships[5] = 0;
            } else
                g_fleets[nf0].owner = 0;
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
    int bestk, nf2, i_j, bestv, k, capv, last, o, score, need2;

    o = g_fleets[f].owner;
    if (g_ai[o].target < 0 || g_ai[o].target >= 54)
        return;
    last = 0;
    if (g_fleets[f].star != g_ai[o].target) {
        if (g_fleets[f].ships[1] > 0) {
            nf2 = fleet_new(g_fleets[f].star, o, 0, g_fleets[f].ships[1], 0, 0, 0, 0);
            if (nf2 > 0) {
                g_fleets[nf2].dest = g_ai[o].target;
                g_fleets[nf2].state = 2;
                g_fleets[f].ships[1] = 0;
                ai_escort(f, nf2);
            } else
                g_fleets[nf2].owner = 0;
        }
        if (g_fleets[f].ships[2] > 0 && g_fleets[f].star != g_ai[o].homebase) {
            nf2 = fleet_new(g_fleets[f].star, o, 0, 0, g_fleets[f].ships[2], 0, 0, 0);
            if (nf2 > 0) {
                g_fleets[nf2].dest = g_ai[o].homebase;
                g_fleets[nf2].state = 2;
                g_fleets[f].ships[2] = 0;
                last = nf2;
            } else {
                g_fleets[nf2].owner = 0;
            }
        }
        if (g_fleets[f].ships[3] > 0 && g_fleets[f].star != g_ai[o].homebase) {
            nf2 = fleet_new(g_fleets[f].star, o, 0, 0, 0, g_fleets[f].ships[3], 0, 0);
            if (nf2 > 0) {
                g_fleets[nf2].dest = g_ai[o].homebase;
                g_fleets[nf2].state = 2;
                g_fleets[f].ships[3] = 0;
                last = nf2;
            } else {
                if (last > 0) {
                    g_fleets[last].ships[3] += g_fleets[f].ships[3];
                    g_fleets[f].ships[3] = 0;
                }
                g_fleets[nf2].owner = 0;
            }
        }
        if (g_fleets[f].ships[4] > 0 && g_fleets[f].star != g_ai[o].homebase) {
            nf2 = fleet_new(g_fleets[f].star, o, 0, 0, 0, 0, g_fleets[f].ships[4], 0);
            if (nf2 > 0) {
                g_fleets[nf2].dest = g_ai[o].homebase;
                g_fleets[nf2].state = 2;
                g_fleets[f].ships[4] = 0;
                last = nf2;
            } else {
                if (last > 0) {
                    g_fleets[last].ships[4] += g_fleets[f].ships[4];
                    g_fleets[f].ships[4] = 0;
                }
                g_fleets[nf2].owner = 0;
            }
        }
        if (g_fleets[f].ships[5] > 0 && g_fleets[f].star != g_ai[o].homebase) {
            nf2 = fleet_new(g_fleets[f].star, o, 0, 0, 0, 0, 0, g_fleets[f].ships[5]);
            if (nf2 > 0) {
                g_fleets[nf2].dest = g_ai[o].homebase;
                g_fleets[nf2].state = 2;
                g_fleets[f].ships[5] = 0;
            } else {
                if (last > 0) {
                    g_fleets[last].ships[5] += g_fleets[f].ships[5];
                    g_fleets[f].ships[5] = 0;
                }
                g_fleets[nf2].owner = 0;
            }
        }
    } else {
        need2 = 10;
        if (g_advanced)
            need2 = 15;
        if (g_fleets[f].ships[1] >= need2) {
            bestk = 0;
            bestv = 0;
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
                    if (score > bestv) {
                        bestv = score;
                        bestk = k;
                        capv = g_planets[i_j].pop_max;
                    }
                }
            }
            if (bestk > 0) {
                k = g_fleets[f].ships[1];
                if (k > 25)
                    k = 25;
                if (k > capv)
                    k = capv;
                nf2 = fleet_new(g_fleets[f].star, o, 0, k, 0, 0, 0, 0);
                if (nf2 > 0) {
                    g_fleets[nf2].dest = -bestk;
                    g_fleets[nf2].state = 2;
                    g_fleets[f].ships[1] -= k;
                    g_ai[o].wait2 = 0;
                } else
                    g_fleets[nf2].owner = 0;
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
    int x30, nf2, i, x2, kv, xs, lasts, o, score;

    lasts = 0;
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
                nf2 = fleet_new(g_fleets[f].star, o, 0, 15, 0, 0, 0, 0);
                if (nf2 > 0) {
                    g_fleets[nf2].dest = -kv;
                    g_fleets[nf2].state = 2;
                    g_fleets[f].ships[1] -= 15;
                } else
                    g_fleets[nf2].owner = 0;
            }
        }
    if (g_fleets[f].star != g_ai[o].homebase) {
        if (g_fleets[f].ships[1] > 0) {
            nf2 = fleet_new(g_fleets[f].star, o, 0, g_fleets[f].ships[1], 0, 0, 0, 0);
            if (nf2 > 0) {
                g_fleets[nf2].dest = g_ai[o].homebase;
                g_fleets[nf2].state = 2;
                g_fleets[f].ships[1] = 0;
                ai_escort(f, nf2);
                lasts = nf2;
            } else {
                g_fleets[nf2].owner = 0;
            }
        }
        if (g_fleets[f].ships[2] > 0) {
            nf2 = fleet_new(g_fleets[f].star, o, 0, 0, g_fleets[f].ships[2], 0, 0, 0);
            if (nf2 > 0) {
                g_fleets[nf2].dest = g_ai[o].homebase;
                g_fleets[nf2].state = 2;
                g_fleets[f].ships[2] = 0;
                lasts = nf2;
            } else {
                if (lasts > 0) {
                    g_fleets[lasts].ships[2] += g_fleets[f].ships[2];
                    g_fleets[f].ships[2] = 0;
                }
                g_fleets[nf2].owner = 0;
            }
        }
        if (g_fleets[f].ships[3] > 0) {
            nf2 = fleet_new(g_fleets[f].star, o, 0, 0, 0, g_fleets[f].ships[3], 0, 0);
            if (nf2 > 0) {
                g_fleets[nf2].dest = g_ai[o].homebase;
                g_fleets[nf2].state = 2;
                g_fleets[f].ships[3] = 0;
                lasts = nf2;
            } else {
                if (lasts > 0) {
                    g_fleets[lasts].ships[3] += g_fleets[f].ships[3];
                    g_fleets[f].ships[3] = 0;
                }
                g_fleets[nf2].owner = 0;
            }
        }
        if (g_fleets[f].ships[4] > 0) {
            nf2 = fleet_new(g_fleets[f].star, o, 0, 0, 0, 0, g_fleets[f].ships[4], 0);
            if (nf2 > 0) {
                g_fleets[nf2].dest = g_ai[o].homebase;
                g_fleets[nf2].state = 2;
                g_fleets[f].ships[4] = 0;
                lasts = nf2;
            } else {
                if (lasts > 0) {
                    g_fleets[lasts].ships[4] += g_fleets[f].ships[4];
                    g_fleets[f].ships[4] = 0;
                }
                g_fleets[nf2].owner = 0;
            }
        }
        if (g_fleets[f].ships[5] > 0) {
            nf2 = fleet_new(g_fleets[f].star, o, 0, 0, 0, 0, 0, g_fleets[f].ships[5]);
            if (nf2 > 0) {
                g_fleets[nf2].dest = g_ai[o].homebase;
                g_fleets[nf2].state = 2;
                g_fleets[f].ships[5] = 0;
            } else {
                if (lasts > 0) {
                    g_fleets[lasts].ships[5] += g_fleets[f].ships[5];
                    g_fleets[f].ships[5] = 0;
                }
                g_fleets[nf2].owner = 0;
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
 * sends a single ship lost_vp as a feint */
void ai_fleet_local(f)
int f;
{
    int beststar, bestd, d, nfw, i2, js, n22, lastfp, moved_h, o, found, asw, bsv, need2;

    o = g_fleets[f].owner;
    found = 0;
    for (js = 1; js < 5 && !found; js++)
        if (js != o && g_starfleet[g_fleets[f].star][js] > 0) {
            found = 1;
            player_at(&asw, &bsv, o, g_fleets[f].star);
        }
    if (found > 0 && (bsv || rnd(5) < 4)) {
        nfw = fleet_new(g_fleets[f].star, o, 0, 0, g_fleets[f].ships[2], g_fleets[f].ships[3],
            g_fleets[f].ships[4], g_fleets[f].ships[5]);
        if (nfw > 0) {
            g_fleets[nfw].dest = g_fleets[f].star;
            g_fleets[nfw].state = 1;
            g_fleets[f].ships[2] = 0;
            g_fleets[f].ships[3] = 0;
            g_fleets[f].ships[4] = 0;
            g_fleets[f].ships[5] = 0;
            lastfp = nfw;
        } else
            g_fleets[nfw].owner = 0;
    }
    if (g_advanced && g_fleets[f].ships[1] > 0) {
        d = 0;
        bestd = 100;
        beststar = -1;
        for (i2 = 0; i2 < 108; i2++)
            if (g_planets[i2].owner == o && g_planets[i2].orig_owner != o
                    && g_planets[i2].armies * 4 < g_planets[i2].pop_cur) {
                d = star_dist(&g_fleets[f].x, &g_stars[g_planets[i2].star]);
                if (d < bestd) {
                    beststar = g_planets[i2].star;
                    bestd = d;
                }
            }
        if (beststar > -1) {
            asw = g_fleets[f].ships[1] / 2;
            nfw = fleet_new(g_fleets[f].star, o, 0, asw, 0, 0, 0, 0);
            if (nfw > 0) {
                g_fleets[nfw].dest = beststar;
                g_fleets[nfw].state = 1;
                g_fleets[f].ships[1] -= asw;
                ai_escort(f, nfw);
            } else
                g_fleets[nfw].owner = 0;
        }
    }
    need2 = 0;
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
                        need2++;
                        if (g_planets[i2].pdbs < 15)
                            need2 += 5;
                    } else if (g_planets[i2].pdbs < 5)
                        need2++;
                    if (g_planets[i2].orig_owner != o) {
                        asw = 20 - g_planets[i2].pdbs;
                        if (asw < 1)
                            asw = 1;
                        need2 += asw;
                        if (g_planets[i2].pdbs * 2 < g_planets[i2].pop_cur) {
                            if (g_advanced) {
                                n22 = g_fleets[f].ships[1];
                                if (n22 > g_planets[i2].pop_cur - g_planets[i2].armies * 4)
                                    n22 = g_planets[i2].pop_cur - g_planets[i2].armies * 4;
                            } else {
                                n22 = g_fleets[f].ships[1];
                                if (n22 > g_planets[i2].pop_cur - g_planets[i2].pdbs * 2)
                                    n22 = g_planets[i2].pop_cur - g_planets[i2].pdbs * 2;
                            }
                            if (n22 > 0) {
                                nfw = fleet_new(g_fleets[f].star, o, 0, n22, 0, 0, 0, 0);
                                if (nfw > 0) {
                                    g_fleets[nfw].dest = -js;
                                    g_fleets[nfw].state = 2;
                                    g_fleets[f].ships[1] -= n22;
                                } else
                                    g_fleets[nfw].owner = 0;
                            }
                            need2++;
                        }
                    } else if (g_planets[i2].pop_cur < 15) {
                        n22 = g_fleets[f].ships[1];
                        if (n22 > 10)
                            n22 = 10;
                        if (n22 > 0) {
                            nfw = fleet_new(g_fleets[f].star, o, 0, n22, 0, 0, 0, 0);
                            if (nfw > 0) {
                                g_fleets[nfw].dest = -js;
                                g_fleets[nfw].state = 2;
                                g_fleets[f].ships[1] -= n22;
                            } else
                                g_fleets[nfw].owner = 0;
                        }
                        need2++;
                    }
                }
        }
        if (need2 > 0) {
            nfw = fleet_new(g_fleets[f].star, o, 0, 0, 0, 0, 0, 0);
            if (nfw < 1 && lastfp > 0) {
                g_fleets[nfw].owner = 0;
                nfw = lastfp;
            }
            if (nfw > 0) {
                lastfp = nfw;
                g_fleets[nfw].dest = g_fleets[f].star;
                g_fleets[nfw].state = 1;
                moved_h = 0;
            if (g_fleets[f].ships[2] > 0) {
                asw = need2;
                if (asw > g_fleets[f].ships[2])
                    asw = g_fleets[f].ships[2];
                g_fleets[nfw].ships[2] += asw;
                g_fleets[f].ships[2] -= asw;
                need2 -= asw;
                moved_h = 1;
            }
            if (need2 > 0 && g_fleets[f].ships[3] > 0) {
                asw = need2;
                if (asw > g_fleets[f].ships[3])
                    asw = g_fleets[f].ships[3];
                g_fleets[nfw].ships[3] += asw;
                g_fleets[f].ships[3] -= asw;
                need2 -= asw;
                moved_h = 1;
            }
            if (need2 > 0 && g_fleets[f].ships[4] > 0) {
                asw = need2;
                if (asw > g_fleets[f].ships[4])
                    asw = g_fleets[f].ships[4];
                g_fleets[nfw].ships[4] += asw;
                g_fleets[f].ships[4] -= asw;
                need2 -= asw;
                moved_h = 1;
            }
            if (need2 > 0 && g_fleets[f].ships[5] > 0) {
                asw = need2;
                if (asw > g_fleets[f].ships[5])
                    asw = g_fleets[f].ships[5];
                g_fleets[nfw].ships[5] = asw;
                g_fleets[f].ships[5] -= asw;
                need2 -= asw;
                moved_h = 1;
            }
                if (moved_h == 0)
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
                    if (lastfp > 0) {
                        nfw = lastfp;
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
    int nx, m;

    if (g_fleets[nf].ships[1] < 1)
        return;
    nx = g_fleets[nf].ships[1] / 10 + 1;
    if (g_fleets[f].ships[5] > 0 && nx > 0) {
        m = nx;
        if (m > g_fleets[f].ships[5])
            m = g_fleets[f].ships[5];
        g_fleets[nf].ships[5] = m;
        nx -= m;
        g_fleets[f].ships[5] -= m;
    }
    if (g_fleets[f].ships[4] > 0 && nx > 0) {
        m = nx;
        if (m > g_fleets[f].ships[4])
            m = g_fleets[f].ships[4];
        g_fleets[nf].ships[4] = m;
        nx -= m;
        g_fleets[f].ships[4] -= m;
    }
    if (g_fleets[f].ships[3] > 0 && nx > 0) {
        m = nx;
        if (m > g_fleets[f].ships[3])
            m = g_fleets[f].ships[3];
        g_fleets[nf].ships[3] = m;
        nx -= m;
        g_fleets[f].ships[3] -= m;
    }
    if (g_fleets[f].ships[2] > 0 && nx > 0) {
        m = nx;
        if (m > g_fleets[f].ships[2])
            m = g_fleets[f].ships[2];
        g_fleets[nf].ships[2] = m;
        g_fleets[f].ships[2] -= m;
    }
}

/* 0A4C:53FF -- the nearest safe star in range of player p to star s,
 * with some randomness; -1 if none within 50 */
int ai_refuge(s, p)
int s, p;
{
    int best, d, js, res;

    best = 50;
    res = -1;
    js = 0;
    do
        if (js != s && !g_stars[js].nova && (!g_advanced || in_range(js, p))) {
            d = star_dist(&g_stars[s], &g_stars[js]) + rnd(5);
            if (d < best) {
                best = d;
                res = js;
            }
        }
    while (++js < 54);
    return res;
}
