/*
 * fleet.c -- fleets: creation, merging, movement and the hex map
 * geometry they move on. Segment 043D (image 0x043DA-0x071FF).
 */
#include <ctype.h>
#include "rfts.h"

char g_typed[] = "?????";
int  g_range[] = { 3, 4, 5, 7 };
char g_blank4[] = "    ";

void fleets_init()
{
    int s, p;

    for (s = 1; s < 108; s++)
        g_fleets[s].owner = 0;
    for (s = 0; s < 54; s++)
        for (p = 1; p < 5; p++)
            g_starfleet[s][p] = 0;
}

void fleet_add(star, player, a, b, c, d, e, f, redraw)
int star, player, a, b, c, d, e, f, redraw;
{
    int n;

    if (g_stars[star].nova < 2) {
        if (g_starfleet[star][player] == 0)
            g_starfleet[star][player] = fleet_new(star, player, a, b, c, d, e, f);
        else {
            n = g_starfleet[star][player];
            g_fleets[n].ships[0] += a;
            g_fleets[n].ships[1] += b;
            g_fleets[n].ships[2] += c;
            g_fleets[n].ships[3] += d;
            g_fleets[n].ships[4] += e;
            g_fleets[n].ships[5] += f;
        }
        if (redraw)
            star_mark(star, player);
    } else {
        map_goto(star, 0);
        star_mark(star, player);
        cursor_hide(g_cursor_row, g_cursor_col);
        sfx_zap();
    }
}

int fleet_new(star, player, a, b, c, d, e, f)
int star, player, a, b, c, d, e, f;
{
    int found, n;

    found = 0;
    for (n = 1; n < 108; n++) {
        if (found)
            break;
        if (g_fleets[n].owner == 0) {
            g_fleets[n].star = star;
            g_fleets[n].owner = player;
            g_fleets[n].dest = star;
            g_fleets[n].state = 0;
            g_fleets[n].y = g_stars[star].y;
            g_fleets[n].x = g_stars[star].x;
            g_fleets[n].ships[0] = a;
            g_fleets[n].ships[1] = b;
            g_fleets[n].ships[2] = c;
            g_fleets[n].ships[3] = d;
            g_fleets[n].ships[4] = e;
            g_fleets[n].ships[5] = f;
            found = n;
        }
    }
    return found;
}

int fleet_order(star)
int star;
{
    int ok;

    if (g_advanced)
        ok = in_range(star, g_cur_player);
    else
        ok = 1;
    if (!ok || star == g_cur_star
        || g_phase > 0 && g_fleets[g_cur_fleet].star == star) {
        sfx_double_buzz();
        g_fleets[g_cur_fleet].dest = g_cur_star;
        g_fleets[g_cur_fleet].state = 0;
        if (g_starfleet[g_cur_star][g_cur_player] == 0)
            g_starfleet[g_cur_star][g_cur_player] = g_cur_fleet;
        return 0;
    }
    g_fleets[g_cur_fleet].dest = star;
    g_fleets[g_cur_fleet].state = 1;
    if (g_starfleet[g_cur_star][g_cur_player] == g_cur_fleet)
        fleet_find_here();
    return 1;
}

void fleets_move()
{
    int n, planet, hit, i, player, step;

    for (player = 1; player < 5; player++) {
        for (i = 1; i < 108; i++) {
            if (g_fleets[i].owner == player) {
                if (g_fleets[i].state == 1)
                    g_fleets[i].state = 2;
                if (g_fleets[i].state == 2) {
                    if (g_fleets[i].dest >= 0) {
                        hit = 0;
                        for (step = 0; step < fleet_speed(i); step++) {
                            if (hit)
                                break;
                            hex_step(&g_fleets[i].x,
                                star_dir(&g_fleets[i].x, &g_stars[g_fleets[i].dest]));
                            if (g_grid[g_fleets[i].y][g_fleets[i].x] >= 55 && g_debris)
                                hit = 1;
                            else if (g_grid[g_fleets[i].y][g_fleets[i].x] == g_fleets[i].dest) {
                                g_fleets[i].owner = 0;
                                fleet_add(g_fleets[i].dest, player,
                                    g_fleets[i].ships[0], g_fleets[i].ships[1],
                                    g_fleets[i].ships[2], g_fleets[i].ships[3],
                                    g_fleets[i].ships[4], g_fleets[i].ships[5], 1);
                                hit = 1;
                            }
                        }
                    } else {
                        planet = -g_fleets[i].dest - 1;
                        planet += g_stars[g_fleets[i].star].first_planet;
                        if (g_planets[planet].orig_owner == player) {
                            g_planets[planet].pop_cur += g_fleets[i].ships[1];
                            g_plans[planet].service += g_fleets[i].ships[1];
                        } else {
                            if (g_planets[planet].pop_cur == 0) {
                                g_planets[planet].pop_cur = g_fleets[i].ships[1];
                                g_plans[planet].service = g_planets[planet].pop_cur;
                                g_planets[planet].owner = player;
                                g_planets[planet].orig_owner = player;
                                g_players[player].home = g_planets[planet].star;
                            } else {
                                if (g_advanced)
                                    g_planets[planet].armies += g_fleets[i].ships[1];
                                else
                                    g_planets[planet].pdbs += g_fleets[i].ships[1];
                                g_planets[planet].owner = player;
                                g_players[player].home = g_planets[planet].star;
                            }
                        }
                        g_fleets[i].owner = 0;
                    }
                }
            }
        }
        delay(33L);
        stars_redraw();
    }
}

void fleets_merge(p)
int p;
{
    register int s, n;
    int star;

    for (s = 0; s < 54; s++)
        if ((n = g_starfleet[s][p]) != 0 && g_fleets[n].state != 0)
            g_starfleet[s][p] = 0;
    for (s = 1; s < 108; s++) {
        if (g_fleets[s].owner == p) {
            star = g_fleets[s].star;
            n = g_starfleet[star][p];
            if (g_fleets[s].ships[0] == 0 && g_fleets[s].ships[1] == 0
                && g_fleets[s].ships[2] == 0 && g_fleets[s].ships[3] == 0
                && g_fleets[s].ships[4] == 0 && g_fleets[s].ships[5] == 0) {
                g_fleets[s].owner = 0;
                if (s == n)
                    g_starfleet[star][p] = 0;
            } else if (g_fleets[s].dest == star && s != n) {
                g_fleets[s].owner = 0;
                fleet_add(star, p, g_fleets[s].ships[0], g_fleets[s].ships[1],
                    g_fleets[s].ships[2], g_fleets[s].ships[3],
                    g_fleets[s].ships[4], g_fleets[s].ships[5], 0);
            }
        }
    }
}

void stars_update_seen()
{
    register int s, p;

    for (s = 0; s < 54; s++)
        for (p = 1; p < 5; p++)
            if (g_starfleet[s][p] > 0)
                g_stars[s].seen[p] = 1;
}

int fleet_speed(f)
int f;
{
    int sp;

    sp = 999;
    if (g_fleets[f].ships[0] > 0)
        sp = g_speed[0];
    if (g_fleets[f].ships[1] > 0 && sp > g_speed[1])
        sp = g_speed[1];
    if (g_fleets[f].ships[2] > 0 && sp > g_speed[2])
        sp = g_speed[2];
    if (g_fleets[f].ships[3] > 0 && sp > g_speed[3])
        sp = g_speed[3];
    if (g_fleets[f].ships[4] > 0 && sp > g_speed[4])
        sp = g_speed[4];
    if (g_fleets[f].ships[5] > 0 && sp > g_speed[5])
        sp = g_speed[5];
    return sp;
}

int star_dist(a, b)
HEXPOS *a, *b;
{
    int d2, i, j02, i02, best0;
    HEXPOS p;
    int js;

    if (a->y < 17)
        i02 = -1;
    else
        i02 = 0;
    if (a->x < 11)
        j02 = -1;
    else
        j02 = 0;
    best0 = 9999;
    for (i = i02; i < i02 + 2; i++)
        for (js = j02; js < j02 + 2; js++) {
            p.y = b->y + 34 * i;
            p.x = b->x + 23 * js;
            d2 = hex_dist(a, &p);
            if (d2 < best0)
                best0 = d2;
        }
    return best0;
}

int star_dir(a, b)
HEXPOS *a, *b;
{
    int d2, i, j02, i02, best0;
    HEXPOS p;
    int dir, j0;

    if (a->y < 17)
        i02 = -1;
    else
        i02 = 0;
    if (a->x < 11)
        j02 = -1;
    else
        j02 = 0;
    best0 = 9999;
    for (i = i02; i < i02 + 2; i++)
        for (j0 = j02; j0 < j02 + 2; j0++) {
            p.y = b->y + 34 * i;
            p.x = b->x + 23 * j0;
            d2 = hex_dist(a, &p);
            if (d2 < best0) {
                best0 = d2;
                dir = hex_dir(a, &p);
            }
        }
    return dir;
}

int hex_dist(a, b)
HEXPOS *a, *b;
{
    int t0, dxx, dyw, adx, ady2, h;

    dyw = b->y - a->y;
    ady2 = dyw < 0 ? -dyw : dyw;
    dxx = a->x - b->x;
    if (dxx > 0) {
        adx = dxx;
        h = !odd_col(a->y);
    } else {
        adx = -dxx;
        h = odd_col(a->y);
    }
    t0 = (ady2 + h) / 2;
    if (t0 > adx)
        t0 = adx;
    return ady2 + adx - t0;
}

int hex_dir(a, b)
HEXPOS *a, *b;
{
    int dxw, dyv, adx, adys, odd, dir;

    odd = odd_col(a->y);
    dyv = b->y - a->y;
    adys = dyv;
    if (dyv < 0)
        adys = -dyv;
    dxw = a->x - b->x;
    adx = dxw;
    if (dxw < 0)
        adx = -dxw;
    if (dyv == 0 && dxw == 0)
        dir = 0;
    else if (odd) {
        if (dxw >= 0) {
            if (adys * 1.5 <= adx)
                dir = 1;
            else if (dyv >= 0)
                dir = 2;
            else
                dir = 6;
        } else {
            if (adys * 1.5 < adx)
                dir = 4;
            else if (dyv < 0)
                dir = 5;
            else
                dir = 3;
        }
    } else {
        if (dxw > 0) {
            if (adys * 1.5 < adx)
                dir = 1;
            else if (dyv < 0)
                dir = 6;
            else
                dir = 2;
        } else {
            if (adys * 1.5 <= adx)
                dir = 4;
            else if (dyv < 0)
                dir = 5;
            else
                dir = 3;
        }
    }
    return dir;
}

void hex_step(pos, dir)
HEXPOS *pos;
int dir;
{
    if (dir > 0 && dir < 7) {
        if (odd_col(pos->y) == 0)
            switch (dir) {
            case 1: pos->x--; break;
            case 2: pos->y++; pos->x--; break;
            case 3: pos->y++; break;
            case 4: pos->x++; break;
            case 5: pos->y--; break;
            case 6: pos->y--; pos->x--; break;
            }
        else
            switch (dir) {
            case 1: pos->x--; break;
            case 2: pos->y++; break;
            case 3: pos->y++; pos->x++; break;
            case 4: pos->x++; break;
            case 5: pos->y--; pos->x++; break;
            case 6: pos->y--; break;
            }
    }
    if (pos->y < 0)
        pos->y = 33;
    else if (pos->y >= 34)
        pos->y = 0;
    if (pos->x < 0)
        pos->x = 22;
    else if (pos->x >= 23)
        pos->x = 0;
}

int in_range(star, player)
int star, player;
{
    int last, i, rangew, av, found, bp;

    player_at(&av, &bp, player, star);
    if (bp)
        return 1;
    rangew = g_range[g_players[player].tech_r];
    if (g_players[player].tech_r > 0 && g_players[player].tech_r < 3
        && g_players[player].level < 3)
        rangew++;
    last = -1;
    found = 0;
    for (i = 0; i < 108; i++) {
        if (found)
            break;
        if (g_planets[i].star != last && g_planets[i].owner == player) {
            if (star_dist(&g_stars[star], &g_stars[g_planets[i].star]) <= rangew)
                found = 1;
            else
                last = g_planets[i].star;
        }
    }
    return found;
}

void fleets_reindex()
{
    int s, p;

    for (s = 0; s < 54; s++)
        for (p = 1; p < 5; p++)
            g_starfleet[s][p] = 0;
    for (s = 1; s < 108; s++)
        if (g_fleets[s].owner > 0 && g_fleets[s].state == 0)
            g_starfleet[g_fleets[s].star][g_fleets[s].owner] = s;
}

void view_refresh()
{
    int w;

    win_current(&w);
    if (g_fleetwin_open) {
        g_ftop = 0;
        g_514C = -1;
        fleet_list_draw();
    } else {
        g_tasksel = -1;
        task_draw();
    }
    win_select(w);
}

void fleets_cancel()
{
    register int i;

    for (i = 1; i < 108; i++)
        if (g_fleets[i].owner == g_cur_player && g_fleets[i].star == g_cur_star
            && g_fleets[i].state == 1) {
            g_fleets[i].owner = 0;
            fleet_add(g_cur_star, g_cur_player, g_fleets[i].ships[0],
                g_fleets[i].ships[1], g_fleets[i].ships[2], g_fleets[i].ships[3],
                g_fleets[i].ships[4], g_fleets[i].ships[5], 0);
        }
}

void fleets_gather()
{
    register int i, n;

    n = g_starfleet[g_cur_star][g_cur_player];
    if (n == 0) {
        n = fleet_new(g_cur_star, g_cur_player, 0, 0, 0, 0, 0, 0);
        g_starfleet[g_cur_star][g_cur_player] = n;
    }
    for (i = 1; i < 108; i++) {
        if (g_fleets[i].owner == g_cur_player && g_fleets[i].star == g_cur_star) {
            if (g_fleets[i].state == 0 && i != n) {
                g_fleets[i].owner = 0;
                fleet_add(g_cur_star, g_cur_player, g_fleets[i].ships[0],
                    g_fleets[i].ships[1], g_fleets[i].ships[2], g_fleets[i].ships[3],
                    g_fleets[i].ships[4], g_fleets[i].ships[5], 0);
            } else if (g_fleets[i].state == 1)
                g_fleets[i].state = 2;
        }
    }
}

void fleet_find_here()
{
    register int i, found;

    found = 0;
    i = 1;
    while (!found) {
        if (i >= 108)
            break;
        if (g_fleets[i].owner == g_cur_player && g_fleets[i].star == g_cur_star
            && g_fleets[i].state == 0) {
            found = 1;
            g_starfleet[g_cur_star][g_cur_player] = i;
        }
        i++;
    }
    if (!found)
        g_starfleet[g_cur_star][g_cur_player] = 0;
}

void fleet_prev()
{
    int wrap2, start, found;

    if (wrap2 = g_cur_fleet < 1 || g_cur_fleet > 108)
        g_cur_fleet = 108;
    start = g_cur_fleet;
    g_cur_fleet--;
    found = 0;
    do {
        if (start == g_cur_fleet && (!wrap2 || g_cur_fleet == 108))
            break;
        if (g_cur_fleet == 0)
            g_cur_fleet = 107;
        if (g_fleets[g_cur_fleet].star == g_cur_star
            && g_fleets[g_cur_fleet].owner == g_cur_player
            && g_fleets[g_cur_fleet].state != 2)
            found = 1;
        if (!found)
            g_cur_fleet--;
    } while (!found);
    if (wrap2 && !found)
        g_cur_fleet = 0;
}

void fleet_next()
{
    int wrap2, start, found;

    if (wrap2 = g_cur_fleet < 1 || g_cur_fleet > 108)
        g_cur_fleet = 0;
    start = g_cur_fleet;
    g_cur_fleet++;
    found = 0;
    do {
        if (start == g_cur_fleet && (!wrap2 || g_cur_fleet == 108))
            break;
        if (g_cur_fleet >= 108)
            g_cur_fleet = 1;
        if (g_fleets[g_cur_fleet].star == g_cur_star
            && g_fleets[g_cur_fleet].owner == g_cur_player
            && g_fleets[g_cur_fleet].state != 2)
            found = 1;
        if (!found)
            g_cur_fleet++;
    } while (!found);
    if (wrap2 && !found || start == g_cur_fleet)
        g_cur_fleet = 0;
}

int fleet_ships(type)
int type;
{
    switch (type) {
    case 1: return g_fleets[g_cur_fleet].ships[1];
    case 2: return g_fleets[g_cur_fleet].ships[2];
    case 3: return g_fleets[g_cur_fleet].ships[3];
    case 4: return g_fleets[g_cur_fleet].ships[4];
    case 5: return g_fleets[g_cur_fleet].ships[5];
    case 6: return g_fleets[g_cur_fleet].ships[0];
    }
}

void fleet_setships(type, a, b)
int type, a, b;
{
    switch (type) {
    case 1: g_fleets[g_cur_fleet].ships[1] = a + b; break;
    case 2: g_fleets[g_cur_fleet].ships[2] = a + b; break;
    case 3: g_fleets[g_cur_fleet].ships[3] = a + b; break;
    case 4: g_fleets[g_cur_fleet].ships[4] = a + b; break;
    case 5: g_fleets[g_cur_fleet].ships[5] = a + b; break;
    case 6: g_fleets[g_cur_fleet].ships[0] = a + b; break;
    }
}

void fleet_transfer(type, from, to)
int type, from, to;
{
    int first, diff, found, savex, n;

    if (type == 0)
        return;
    diff = to - from;
    savex = g_cur_fleet;
    g_cur_fleet = 0;
    found = 0;
    if (diff < 0) {
        for (first = 0; !found; ) {
            if (first < g_cur_fleet || first == 0) {
                first = g_cur_fleet;
                fleet_next();
                if (g_fleets[g_cur_fleet].state == 0 && savex != g_cur_fleet
                    && g_cur_fleet)
                    found = 1;
            } else
                break;
        }
        if (!found) {
            g_cur_fleet = fleet_new(g_cur_star, g_cur_player, 0, 0, 0, 0, 0, 0);
            if (g_starfleet[g_cur_star][g_cur_player] == 0)
                g_starfleet[g_cur_star][g_cur_player] = g_cur_fleet;
        }
        fleet_setships(type, fleet_ships(type), -diff);
    } else if (diff > 0) {
        for (; !found; ) {
            fleet_next();
            if (g_fleets[g_cur_fleet].state == 0 && savex != g_cur_fleet) {
                n = fleet_ships(type);
                if (n >= diff) {
                    found = 1;
                    fleet_setships(type, n, -diff);
                } else {
                    fleet_setships(type, n, -n);
                    diff -= n;
                }
            }
        }
    }
    g_cur_fleet = savex;
    fleet_setships(type, 0, g_edit_val);
}

void fleet_key(key)
int key;
{
    int k, newcurv, redraw, found2, i, n2, s, matchv, spares, valuep, count,
        digitp, start2, mode, dir;

    if (g_cur_fleet == 0 && key != -1)
        return;
    win_select(g_fleetwin);
    redraw = 0;
    mode = -1;
    if (key == 0x14b || key == 0x10f || key == 8 && g_editing == 0) {
        mode = 1;
        dir = -1;
    } else if (key == 0x14d || key == 13 || key == 13 || key == 9) {
        mode = 1;
        dir = 1;
    } else if (key == 0x148) {
        mode = 2;
        dir = -1;
        n2 = 1;
    } else if (key == 0x150) {
        mode = 2;
        dir = 1;
        n2 = 1;
    } else if (key == 0x149) {
        mode = 3;
        dir = -1;
        n2 = 8;
    } else if (key == 0x151) {
        mode = 3;
        dir = 1;
        n2 = 8;
    } else if (key == 0x147)
        mode = 4;
    if (mode > 0) {
        if (g_editing == 1) {
            fleet_transfer(g_shiptype, g_edit_orig, g_edit_val);
            fleet_list_fit();
            redraw = 1;
            g_editing = 0;
        } else
            rect_invert(&g_editrect);
        switch (mode) {
        case 1:
            g_avail = 0;
            while (g_avail == 0) {
                g_shiptype += dir;
                if (g_shiptype == -1)
                    g_shiptype = 6;
                else if (g_shiptype > 6)
                    g_shiptype = 0;
                fleet_ship_info(g_shiptype, &g_edit_orig, &g_edit_val, &g_avail);
            }
            break;
        case 3:
            g_shiptype = 0;
            redraw = 1;
        case 2:
            start2 = g_cur_fleet;
            if (dir < 0) {
                for (; n2 > 0; n2--) {
                    fleet_prev();
                    fleet_ship_info(g_shiptype, &g_edit_orig, &g_edit_val, &g_avail);
                    if (start2 > g_cur_fleet && g_cur_fleet) {
                        if (g_avail) {
                            start2 = g_cur_fleet;
                            if (mode == 3)
                                g_ftop--;
                        } else
                            n2++;
                    } else {
                        if (g_ftop) {
                            g_ftop = 0;
                            redraw = 1;
                        }
                        n2 = 1;
                    }
                }
                if (g_ftop < 0)
                    g_ftop = 0;
                g_cur_fleet = start2;
            } else {
                newcurv = g_cur_fleet;
                i = g_ftop;
                for (; n2 > 0; n2--) {
                    fleet_next();
                    fleet_ship_info(g_shiptype, &g_edit_orig, &g_edit_val, &g_avail);
                    if (start2 < g_cur_fleet) {
                        if (g_avail) {
                            newcurv = g_cur_fleet;
                            i++;
                        } else
                            n2++;
                    } else {
                        newcurv = start2;
                        n2 = 1;
                    }
                }
                g_cur_fleet = newcurv;
                if (mode == 3 && start2 != g_cur_fleet)
                    g_ftop = i;
            }
            redraw |= fleet_list_fit();
            break;
        case 4:
            if (g_ftop) {
                g_ftop = 0;
                redraw = 1;
            }
            fleet_key(-1);
            break;
        }
        if (!redraw)
            rect_invert(&g_editrect);
    } else if (key == 8) {
        if (g_shiptype == 0) {
            if (g_typed_len && g_phase != 5) {
                g_typed_len--;
                gotoxy(g_editrect.left + g_typed_len, g_editrect.top);
                win_putc(' ');
            }
        } else {
            g_edit_val /= 10;
            gotoxy(g_editrect.left, g_editrect.top);
            sprintf(g_tmp, "%3d", g_edit_val);
            win_puts(g_tmp);
        }
    } else if (key > 47 && key < 58) {
        digitp = key - 48;
        if (g_phase == 5 && g_shiptype == 0) {
            count = 0;
            for (i = g_stars[g_cur_star].first_planet;
                 i < g_stars[g_cur_star].first_planet + g_stars[g_cur_star].nplanets; i++)
                if (g_planets[i].num == digitp && g_planets[i].owner
                    && g_planets[i].owner != g_cur_player) {
                    fleet_order(g_stars[g_cur_star].first_planet - i - 1);
                    gotoxy(g_editrect.left, g_editrect.top);
                    sprintf(g_tmp, "Planet %1d  ATK", digitp);
                    win_puts(g_tmp);
                    g_editing = 0;
                    rect_invert(&g_editrect);
                    count++;
                    sys_hilite(g_cur_planet = i);
                }
            if (!count)
                buzz(1);
        } else if (g_shiptype) {
            if (g_editing == 0) {
                valuep = digitp;
                rect_invert(&g_editrect);
                g_editing = 1;
            } else
                valuep = g_edit_val * 10 + digitp;
            if (valuep > g_avail) {
                buzz(1);
                valuep = fleet_ships(g_shiptype);
                g_editing = 0;
            }
            g_edit_val = valuep;
            gotoxy(g_editrect.left, g_editrect.top);
            sprintf(g_tmp, "%3d", g_edit_val);
            win_puts(g_tmp);
            if (!g_editing)
                rect_invert(&g_editrect);
        }
    } else if (g_shiptype == 0 && key == ' ') {
        fleet_order(g_cur_star);
        g_editing = 0;
        redraw = 1;
    } else if (g_shiptype == 0 && g_phase != 5
               && (key >= 'a' && key <= 'z' || key >= 'A' && key <= 'Z')) {
        if (g_editing == 0) {
            g_typed[0] = key;
            g_typed_len = 1;
            rect_clear(&g_editrect);
            gotoxy(g_editrect.left, g_editrect.top);
            win_putc(key);
            g_editing = 1;
        } else if (g_typed_len < 4) {
            g_typed[g_typed_len] = key;
            gotoxy(g_editrect.left + g_typed_len, g_editrect.top);
            win_putc(key);
            g_typed_len++;
        }
        count = 0;
        for (s = 0; s < 54 && count <= 1; s++) {
            matchv = 1;
            for (k = 1; k <= g_typed_len && matchv; k++)
                if (toupper(g_typed[k - 1]) != toupper(g_starnames[s][k - 1]))
                    matchv = 0;
            if (matchv) {
                count++;
                if (!g_advanced || in_range(s, g_cur_player)) {
                    found2 = s;
                    continue;
                }
                count--;
            }
        }
        if (count == 0) {
            g_editing = 0;
            buzz(1);
            redraw = 1;
        } else if (count == 1) {
            if (fleet_order(found2))
                sfx_blip();
            kbd_flush();
            g_editing = 0;
            redraw = 1;
        }
    } else if (key == -1) {
        g_cur_fleet = 0;
        fleet_next();
        g_shiptype = 0;
        fleet_ship_info(0, &g_edit_orig, &g_edit_val, &g_avail);
        fleet_list_fit();
        g_editing = 0;
    }
    if (redraw)
        fleet_list_draw();
}

int fleet_list_fit()
{
    int changed, ns, save;

    changed = 0;
    ns = 1;
    if (g_enemy_rows > 0)
        ns++;
    save = g_cur_fleet;
    g_cur_fleet = 0;
    for (; fleet_next(), save > g_cur_fleet; ns++)
        ;
    g_cur_fleet = save;
    if ((g_editrect.top = ns - g_ftop) < 1) {
        changed = 1;
        g_ftop = ns - 1;
        g_editrect.top = 1;
    } else if (g_editrect.top > 8) {
        changed = 1;
        g_ftop = ns - 8;
        g_editrect.top = 8;
    }
    g_editrect.bottom = g_editrect.top + 1;
    return changed;
}

void fleet_ship_info(type, have, edit, avail)
int type, *have, *edit, *avail;
{
    int last, spares, dest, save;

    if (type >= 1 && type <= 6) {
        save = g_cur_fleet;
        last = 0;
        g_cur_fleet = 0;
        fleet_next();
    }
    *avail = 0;
    switch (type) {
    case 0:
        *have = 0;
        *avail = -1;
        g_editrect.left = 0;
        g_editrect.right = 9;
        break;
    case 1:
        for (; last < g_cur_fleet; ) {
            last = g_cur_fleet;
            if (g_fleets[g_cur_fleet].state == 0 || save == g_cur_fleet)
                *avail += g_fleets[g_cur_fleet].ships[1];
            fleet_next();
        }
        g_cur_fleet = save;
        *have = g_fleets[g_cur_fleet].ships[1];
        break;
    case 2:
        for (; last < g_cur_fleet; ) {
            last = g_cur_fleet;
            if (g_fleets[g_cur_fleet].state == 0 || save == g_cur_fleet)
                *avail += g_fleets[g_cur_fleet].ships[2];
            fleet_next();
        }
        g_cur_fleet = save;
        *have = g_fleets[g_cur_fleet].ships[2];
        break;
    case 3:
        for (; last < g_cur_fleet; ) {
            last = g_cur_fleet;
            if (g_fleets[g_cur_fleet].state == 0 || save == g_cur_fleet)
                *avail += g_fleets[g_cur_fleet].ships[3];
            fleet_next();
        }
        g_cur_fleet = save;
        *have = g_fleets[g_cur_fleet].ships[3];
        break;
    case 4:
        for (; last < g_cur_fleet; ) {
            last = g_cur_fleet;
            if (g_fleets[g_cur_fleet].state == 0 || save == g_cur_fleet)
                *avail += g_fleets[g_cur_fleet].ships[4];
            fleet_next();
        }
        g_cur_fleet = save;
        *have = g_fleets[g_cur_fleet].ships[4];
        break;
    case 5:
        for (; last < g_cur_fleet; ) {
            last = g_cur_fleet;
            if (g_fleets[g_cur_fleet].state == 0 || save == g_cur_fleet)
                *avail += g_fleets[g_cur_fleet].ships[5];
            fleet_next();
        }
        g_cur_fleet = save;
        *have = g_fleets[g_cur_fleet].ships[5];
        break;
    case 6:
        for (; last < g_cur_fleet; ) {
            last = g_cur_fleet;
            if (g_fleets[g_cur_fleet].state == 0 || save == g_cur_fleet)
                *avail += g_fleets[g_cur_fleet].ships[0];
            fleet_next();
        }
        g_cur_fleet = save;
        *have = g_fleets[g_cur_fleet].ships[0];
        break;
    }
    *edit = *have;
    dest = g_fleets[g_cur_fleet].dest;
    if (type && dest >= -3 && dest <= -1 && g_phase != 5)
        *avail = 0;
    if (type)
        g_editrect.right = (g_editrect.left = type * 4 + 10) + 3;
}

void fleet_row(row, col, state, dest, fleet, s1, s0, s2, s3, s4, s5, enemy, wide)
int row, col, state, dest, fleet, s1, s0, s2, s3, s4, s5, enemy, wide;
{
    int eta0, dist, attr, skip0;

    skip0 = 0;
    if (enemy) {
        attr = g_fleetwin->attr;
        g_fleetwin->attr = g_5AFA;
        gotoxy(col, row);
        win_puts("Enemy        ");
        if (wide)
            win_puts(g_blank4);
    } else if (state == 0) {
        gotoxy(col, row);
        win_puts("........  ---");
        if (wide)
            win_puts(g_blank4);
    } else if (dest <= -1 && dest >= -3) {
        if (g_phase == 5) {
            gotoxy(col, row);
            sprintf(g_tmp, "Planet %1d  ATK",
                g_planets[g_stars[g_fleets[fleet].star].first_planet - dest - 1].num);
            win_puts(g_tmp);
            if (wide)
                win_puts(g_blank4);
        } else {
            skip0 = 1;
            gotoxy(col, row);
            win_puts("Colonise ");
            win_puts(" ---");
            if (wide)
                win_puts(g_blank4);
            gotoxy(col + (wide ? 4 : 0) + 18, row);
            sprintf(g_tmp, "Planet #%2d",
                g_planets[g_stars[g_fleets[fleet].star].first_planet - dest - 1].num);
            win_puts(g_tmp);
            win_pad(col + (wide ? 4 : 0) + 37);
        }
    } else {
        gotoxy(col, row);
        win_puts(g_starnames[dest]);
        win_pad(col + 9);
        dist = star_dist(&g_fleets[fleet].x, &g_stars[dest]);
        eta0 = (dist - 1) / fleet_speed(fleet) + 1;
        if (s1 || s2 || s3 || s4 || s5 || s0) {
            sprintf(g_tmp, " %3d", eta0);
            win_puts(g_tmp);
        } else
            win_puts(" ---");
        if (wide) {
            sprintf(g_tmp, " %3d", dist);
            win_puts(g_tmp);
        }
    }
    gotoxy(col + (wide ? 4 : 0) + 13, row);
    if (s1 || g_idle_trn && !enemy) {
        sprintf(g_tmp, " %3d", s1);
        win_puts(g_tmp);
    } else
        win_puts(g_blank4);
    if (!skip0) {
        if (s2 || g_idle_mk1 && !enemy) {
            sprintf(g_tmp, " %3d", s2);
            win_puts(g_tmp);
        } else
            win_puts(g_blank4);
        if (s3 || g_idle_mk2 && !enemy) {
            sprintf(g_tmp, " %3d", s3);
            win_puts(g_tmp);
        } else
            win_puts(g_blank4);
        if (s4 || g_idle_mk3 && !enemy) {
            sprintf(g_tmp, " %3d", s4);
            win_puts(g_tmp);
        } else
            win_puts(g_blank4);
        if (s5 || g_idle_mk4 && !enemy) {
            sprintf(g_tmp, " %3d", s5);
            win_puts(g_tmp);
        } else
            win_puts(g_blank4);
        if (!g_advanced && s0 || g_idle_sct && !enemy) {
            sprintf(g_tmp, " %3d", s0);
            win_puts(g_tmp);
        } else
            win_puts(g_blank4);
    }
    if (enemy)
        g_fleetwin->attr = attr;
}

void fleet_list_draw()
{
    int t0, t52, i, t4, morev, t3, countx, t2, roww, t1;
    RECT r_c;

    g_tasksel = -1;
    task_draw();
    win_select(g_fleetwin);
    roww = 0;
    if (g_ftop == 0) {
        t1 = 0;
        t0 = 0;
        t2 = 0;
        t3 = 0;
        t4 = 0;
        t52 = 0;
        g_enemy_rows = 0;
        for (i = 1; i < 108; i++)
            if (g_fleets[i].star == g_cur_star && g_fleets[i].owner != g_cur_player
                && g_fleets[i].owner != 0 && g_fleets[i].state != 2) {
                g_enemy_rows++;
                t0 += g_fleets[i].ships[0];
                t1 += g_fleets[i].ships[1];
                t2 += g_fleets[i].ships[2];
                t3 += g_fleets[i].ships[3];
                t4 += g_fleets[i].ships[4];
            last:                       /* unused label: it ends the common */
                t52 += g_fleets[i].ships[5]; /* subexpression, as in the original */
            }
        if (g_enemy_rows) {
            fleet_row(roww + 1, 0, 0, 0, 0, t1, t0, t2, t3, t4, t52, 1, 0);
            roww++;
        }
    }
    g_idle_trn = 0;
    g_idle_mk1 = 0;
    g_idle_mk2 = 0;
    g_idle_mk3 = 0;
    g_idle_mk4 = 0;
    g_idle_sct = 0;
    for (i = 1; i < 108; i++)
        if (g_fleets[i].star == g_cur_star && g_fleets[i].owner == g_cur_player
            && g_fleets[i].state == 0) {
            g_idle_trn += g_fleets[i].ships[1];
            g_idle_mk1 += g_fleets[i].ships[2];
            g_idle_mk2 += g_fleets[i].ships[3];
            g_idle_mk3 += g_fleets[i].ships[4];
            g_idle_mk4 += g_fleets[i].ships[5];
            g_idle_sct += g_fleets[i].ships[0];
        }
    morev = 1;
    countx = 0;
    for (i = 1; morev && i < 108; i++) {
        if (g_fleets[i].star == g_cur_star && g_fleets[i].owner == g_cur_player
            && g_fleets[i].state != 2) {
            countx++;
            if (roww >= g_ftop)
                fleet_row(roww - g_ftop + 1, 0, g_fleets[i].state, g_fleets[i].dest, i,
                    g_fleets[i].ships[1], g_fleets[i].ships[0], g_fleets[i].ships[2],
                    g_fleets[i].ships[3], g_fleets[i].ships[4], g_fleets[i].ships[5],
                    0, 0);
            roww++;
            if (roww == g_ftop + 8)
                morev = 0;
        }
    }
    if (morev) {
        rect_set(&r_c, 0, roww - g_ftop + 1, g_fleetwin->view.right, 9);
        rect_clear(&r_c);
    }
    if (countx) {
        if (g_shiptype == -1)
            fleet_key(-1);
        if (g_cur_fleet && g_editing == 0)
            rect_invert(&g_editrect);
    } else
        g_cur_fleet = 0;
}

void fleet_command(arg)
int arg;
{
    int bestv, minep, plw[3], spare2p, sp, redraw, best_starv, n2, p0, ks;
    register int i;

    if ((ks = win_getkey(g_fleetwin, arg)) < 0)
        return;
    redraw = 1;
    if (g_editing == 1) {
        fleet_transfer(g_shiptype, g_edit_orig, g_edit_val);
        fleet_list_fit();
        g_editing = 0;
    }
    if (ks == 0) {                                      /* New TF */
        if (g_cur_fleet == 0)
            redraw = 0;
        else {
            g_cur_fleet = fleet_new(g_cur_star, g_cur_player, 0, 0, 0, 0, 0, 0);
            g_shiptype = 0;
        }
    } else if (ks == 3 && g_phase == 0 || ks == 1 && g_phase) {  /* Reform */
        if (g_cur_fleet == 0)
            redraw = 0;
        else {
            g_fleets[g_cur_fleet].state = 0;
            g_cur_fleet = g_starfleet[g_cur_star][g_cur_player];
            for (i = 1; i < 108; i++)
                if (g_fleets[i].owner == g_cur_player && g_fleets[i].star == g_cur_star
                    && g_fleets[i].state == 0 && g_cur_fleet != i) {
                    g_fleets[i].owner = 0;
                    g_fleets[i].dest = g_cur_star;
                    fleet_add(g_cur_star, g_cur_player, g_fleets[i].ships[0],
                        g_fleets[i].ships[1], g_fleets[i].ships[2], g_fleets[i].ships[3],
                        g_fleets[i].ships[4], g_fleets[i].ships[5], 0);
                }
            g_cur_fleet = g_starfleet[g_cur_star][g_cur_player];
            g_shiptype = 0;
        }
    } else if (g_phase == 1 && ks == 2 || g_phase == 5 && ks == 3) {  /* Cancel */
        fleets_cancel();
        fleet_close();
    } else if (g_phase == 1 && ks == 3)                  /* Done */
        fleet_close();
    else if (g_phase == 5 && ks == 4) {                  /* Attack */
        fleet_close();
        for (i = 0; i < 3; i++)
            plw[i] = 0;
        for (i = 1; i < 108; i++)
            if (g_fleets[i].owner == g_cur_player && g_fleets[i].star == g_cur_star
                && g_fleets[i].state == 1 && g_fleets[i].dest <= -1
                && g_fleets[i].dest >= -3) {
                n2 = -1 - g_fleets[i].dest;
                if (plw[n2] == 0) {
                    plw[n2] = i;
                    g_fleets[i].state = 0;
                cse:
                    g_fleets[i].dest = g_cur_star;
                } else {
                    g_fleets[plw[n2]].ships[1] += g_fleets[i].ships[1];
                    g_fleets[plw[n2]].ships[0] += g_fleets[i].ships[0];
                    g_fleets[plw[n2]].ships[2] += g_fleets[i].ships[2];
                    g_fleets[plw[n2]].ships[3] += g_fleets[i].ships[3];
                    g_fleets[plw[n2]].ships[4] += g_fleets[i].ships[4];
                last:                   /* see fleet_list_draw */
                    g_fleets[plw[n2]].ships[5] += g_fleets[i].ships[5];
                    g_fleets[i].owner = 0;
                }
            }
        i = 0;
        while (i < 3) {
            if (plw[i]) {
                sys_hilite(g_cur_planet = g_stars[g_cur_star].first_planet + i);
                if (g_planets[g_cur_planet].pdbs < 1)
                    bombard_ask(plw[i], g_cur_planet);
                else
                    planet_attack(plw[i], g_cur_planet);
            }
            i++;
        }
    } else if (g_phase == 5 && ks == 2) {                /* Next Plt */
        if (g_shiptype == 0) {
            do {
                g_cur_planet++;
                if (g_stars[g_cur_star].first_planet + g_stars[g_cur_star].nplanets
                    < g_cur_planet)
                    g_cur_planet = g_stars[g_cur_star].first_planet;
            } while (g_planets[g_cur_planet].owner == 0
                     || g_cur_player == g_planets[g_cur_planet].owner);
            fleet_key(g_planets[g_cur_planet].num + 48);
            redraw = 0;
        }
    } else if (g_phase == 0) {
        if (ks == 2 || ks == 1) {                       /* Next/Prev Star */
            best_starv = g_cur_star;
            bestv = 999;
            for (i = 1; i < 108; i++) {
                if (g_fleets[i].state != 2 && g_fleets[i].owner > 0) {
                    if (!(minep = g_fleets[i].owner == g_cur_player)) {
                        sp = g_fleets[i].star;
                        for (p0 = 0; p0 < g_stars[sp].nplanets; p0++)
                            if (g_planets[g_stars[sp].first_planet + p0].owner
                                == g_cur_player)
                                minep = 1;
                    }
                } else
                    minep = 0;
                if (minep) {
                    sp = g_fleets[i].star - g_cur_star;
                    if (ks == 2)
                        sp = -sp;
                    if (sp < 0)
                        sp += 54;
                    if (sp && sp < bestv) {
                        bestv = sp;
                        best_starv = g_fleets[i].star;
                    }
                }
            }
            g_shiptype = -1;
            g_cur_fleet = 0;
            g_ftop = 0;
            g_cur_star = best_starv;
            map_goto(best_starv, 1);
            star_select(1);
            redraw = 0;
        } else if (ks == 4) {
            colonise();
            view_refresh();
            redraw = 0;
        }
    }
    if (g_fleetwin_open && redraw) {
        fleet_ship_info(g_shiptype, &g_edit_orig, &g_edit_val, &g_avail);
        fleet_list_fit();
        fleet_list_draw();
    }
}

void fleet_buttons()
{
    register int i, planned;
    int any;

    if (g_phase == 0) {
        any = planned = 0;
        i = 1;
        while ((!planned || !any) && i < 108) {
            if (g_fleets[i].owner == g_cur_player && g_fleets[i].state != 2) {
                if (g_fleets[i].star != g_cur_star)
                    planned = 0x100;
                else if (g_fleets[i].ships[1] > 0)
                    any = 1;
            }
            i++;
        }
        item_setflags(g_fleetwin, 1, planned + ITEM_BUTTON);
        item_setflags(g_fleetwin, 2, planned + ITEM_BUTTON);
        planned = 0;
        if (any)
            for (i = g_stars[g_cur_star].first_planet;
                 i < g_stars[g_cur_star].first_planet + g_stars[g_cur_star].nplanets; i++)
                if ((g_planets[i].owner == 0 || g_planets[i].owner == g_cur_player)
                    && g_planets[i].pop_max)
                    planned = 0x100;
        item_setflags(g_fleetwin, 4, planned + ITEM_BUTTON);
    } else if (g_phase == 5) {
        i = g_cur_planet;
        do {
            i++;
            if (g_stars[g_cur_star].first_planet + g_stars[g_cur_star].nplanets < i)
                i = g_stars[g_cur_star].first_planet;
        } while (g_planets[i].owner == 0 || g_planets[i].owner == g_cur_player);
        planned = g_cur_planet == i ? 0 : 0x100;
        item_setflags(g_fleetwin, 2, planned + ITEM_BUTTON);
    }
}

void fleet_title()
{
    register int i, j;

    for (i = 0, j = 4; g_fleettitle[j] = g_starnames[g_cur_star][i]; i++, j++)
        ;
    win_settitle(g_fleetwin, g_fleettitle);
}

void fleet_open()
{
    g_cur_fleet = 0;
    g_shiptype = -1;
    if (g_fleetwin_open) {
        win_select(g_fleetwin);
        fleet_title();
        fleet_list_draw();
        fleet_buttons();
    } else {
        g_ftop = 0;
        g_fleetwin_open = 1;
        g_fleetwin->next = g_winlist;
        g_winlist = g_fleetwin;
        fleet_title();
        fleet_list_draw();
        gotoxy(0, 9);
        win_pad(g_fleetwin->view.right);
        if (g_phase == 1)
            g_fleetwin->items = g_fleetbtn_wd;
        else if (g_phase == 5)
            g_fleetwin->items = g_fleetbtn_atk;
        else
            g_fleetwin->items = g_fleetbtn_std;
        fleet_buttons();
        win_drawitems(g_fleetwin);
        win_show(g_fleetwin);
    }
    win_focus();
}

void fleet_close()
{
    if (g_fleetwin_open) {
        g_fleetwin_open = 0;
        win_unlink(g_fleetwin);
    }
}

void fleet_init()
{
    int unused;

    unused = 0;
    g_fleetwin = win_create(&g_fleetwin_s, 0, g_scr_rows - 13, 0, 0, 38, 10, 38, 10,
        0, 31, 1, "", 0, (WINDOW *)-1);
    strcpy(g_fleettitle, "TFC:");
    item_add(g_fleetwin, 1, 9, "New TF", 0x2100);
    item_add(g_fleetwin, 8, 9, "Next Star", 0x2100);
    item_add(g_fleetwin, 18, 9, "Prev Star", 0x2100);
    item_add(g_fleetwin, 28, 9, "Reform", 0x2100);
    item_add(g_fleetwin, 35, 9, "Col", 0x2100);
    g_fleetbtn_std = g_fleetwin->items;
    g_fleetwin->items = 0;
    item_add(g_fleetwin, 1, 9, "New TF", 0x2100);
    item_add(g_fleetwin, 8, 9, "Reform", 0x2100);
    item_add(g_fleetwin, 15, 9, "Next Plt", 0x2100);
    item_add(g_fleetwin, 24, 9, "Cancel", 0x2100);
    item_add(g_fleetwin, 31, 9, "Attack", 0x2100);
    g_fleetbtn_atk = g_fleetwin->items;
    g_fleetwin->items = 0;
    item_add(g_fleetwin, 1, 9, "New TF", 0x2100);
    item_add(g_fleetwin, 8, 9, "Reform", 0x2100);
    item_add(g_fleetwin, 15, 9, "Cancel", 0x2100);
    item_add(g_fleetwin, 22, 9, "Done", 0x2100);
    g_fleetbtn_wd = g_fleetwin->items;
    win_select(g_fleetwin);
    gotoxy(0, 0);
    win_puts("Dest      ETA Trn Mk1 Mk2 Mk3 Mk4");
    if (!g_advanced)
        win_puts(" Sct");
    win_unlink(g_fleetwin);
    g_fleetwin_open = 0;
}
