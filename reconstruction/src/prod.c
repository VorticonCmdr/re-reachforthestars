/*
 * prod.c -- planet production and the production window (code segment 1420)
 *
 * Reconstructed from RFTS.EXE v3.01, image 0x14201-0x18286.
 * g_plans[pl] holds planet pl's orders for the turn, g_costs the prices.
 */

#include "rfts.h"

char *g_blanks[] = { "   ", "    " };
char g_plan_col[2][17] = {
    { 1, 2, 3, 4, 5, 6, 0, 0, 7, 8, 9, 10, 11, 12, 13, 0, 0 },
    { 1, 2, 3, 4, 0, 5, 6, 7, 8, 0, 9, 10, 11, 12, 13, 14, 15 }
};


/* 1420:0001 -- carry out a planet's orders at the end of the turn */
void plan_produce(pl)
int pl;
{
    int pop_loss;

    pop_loss = 0;
    g_planets[pl].industry += g_plans[pl].industry;
    g_planets[pl].soc_env += g_plans[pl].social;
    g_planets[pl].planet_env += g_plans[pl].envir;
    if (g_plans[pl].army_maint < g_planets[pl].armies)
        pop_loss -= g_planets[pl].armies - g_plans[pl].army_maint;
    g_planets[pl].armies = g_plans[pl].army_maint + g_plans[pl].army_new;
    pop_loss += g_plans[pl].army_new;
    if (g_advanced) {
        g_planets[pl].pdbs += g_plans[pl].pdb_new;
        if (g_planets[pl].pdbs > g_planets[pl].armies * 2)
            g_planets[pl].pdbs = g_planets[pl].armies * 2;
    } else
        g_planets[pl].pdbs = g_plans[pl].pdb_maint + g_plans[pl].pdb_new;
    if (g_advanced && g_planets[pl].pdbs > g_planets[pl].armies * 2)
        g_planets[pl].pdbs = g_planets[pl].armies * 2;
    g_players[g_planets[pl].owner].ship_rps += g_plans[pl].ship_tech;
    g_players[g_planets[pl].owner].nav_rps += g_plans[pl].nav_tech;
    g_players[g_planets[pl].owner].ind_rps += g_plans[pl].ind_tech;
    if (g_plans[pl].ships[1] + g_plans[pl].ships[0] + g_plans[pl].ships[2] + g_plans[pl].ships[3]
        + g_plans[pl].ships[4] + g_plans[pl].ships[5] > 0)
        fleet_add(g_planets[pl].star, g_planets[pl].owner, g_plans[pl].ships[1],
                  g_plans[pl].ships[0], g_plans[pl].ships[2], g_plans[pl].ships[3],
                  g_plans[pl].ships[4], g_plans[pl].ships[5],
                  g_players[g_planets[pl].owner].level == 3);
    if (g_plans[pl].ships[0] > 0)
        pop_loss += g_plans[pl].ships[0];
    g_planets[pl].pop_cur -= pop_loss;
    g_plans[pl].service -= pop_loss;
    if (g_players[g_planets[pl].owner].rps < 28000
        || g_players[g_planets[pl].owner].rps < 30000 && g_plans[pl].rp_avail <= 2000)
        g_players[g_planets[pl].owner].rps += g_plans[pl].rp_avail;
    else
        g_players[g_planets[pl].owner].rps = 30000;
    g_planets[pl].planned = 0;
}

/* 1420:0201 */
void plan_hide()
{
    if (g_plan_shown) {
        plan_key(13);
        g_plan_shown = 0;
        wins_close();
        page_lists(0);
        page_set(0);
        wins_close();
        g_curwin = g_winlist;
    }
}

/* 1420:024E -- an order of the current planet changed from old to new:
 * store it and charge the difference */
void plan_set(item, old, new)
int item, old, new;
{
    int tech, cost, per_unit, d;

    d = new - old;
    switch (item) {
    case 1:
        cost = g_plans[g_cur_planet].mult * d * g_costs[0];
        g_plans[g_cur_planet].industry = new;
        break;
    case 2:
        cost = g_plans[g_cur_planet].mult * d * g_costs[29];
        g_plans[g_cur_planet].social = new;
        break;
    case 3:
        cost = g_plans[g_cur_planet].mult * d * g_costs[30];
        g_plans[g_cur_planet].envir = new;
        break;
    case 4:
        per_unit = plan_svcost(g_cur_planet);
        cost = d * per_unit;
        g_plans[g_cur_planet].service = new;
        break;
    case 5:
        tech = g_players[g_planets[g_cur_planet].owner].tech_ship;
        cost = g_costs[tech + 14] * g_plans[g_cur_planet].mult * d;
        g_plans[g_cur_planet].pdb_maint = new;
        break;
    case 6:
        tech = g_players[g_planets[g_cur_planet].owner].tech_ship;
        cost = g_costs[tech + 18] * g_plans[g_cur_planet].mult * d;
        g_plans[g_cur_planet].pdb_new = new;
        break;
    case 7:
        cost = g_plans[g_cur_planet].mult * d * g_costs[22];
        g_plans[g_cur_planet].army_maint = new;
        break;
    case 8:
        cost = d * g_costs[23];
        g_plans[g_cur_planet].army_new = new;
        break;
    case 9:
        cost = d * g_costs[1];
        g_plans[g_cur_planet].ships[0] = new;
        break;
    case 10:
        cost = g_plans[g_cur_planet].mult * d * g_costs[24];
        g_plans[g_cur_planet].ships[1] = new;
        break;
    case 11:
        cost = g_plans[g_cur_planet].mult * d * g_costs[25];
        g_plans[g_cur_planet].ships[2] = new;
        break;
    case 12:
        cost = g_plans[g_cur_planet].mult * d * g_costs[26];
        g_plans[g_cur_planet].ships[3] = new;
        break;
    case 13:
        cost = g_plans[g_cur_planet].mult * d * g_costs[27];
        g_plans[g_cur_planet].ships[4] = new;
        break;
    case 14:
        cost = g_plans[g_cur_planet].mult * d * g_costs[28];
        g_plans[g_cur_planet].ships[5] = new;
        break;
    case 15:
        cost = d;
        g_plans[g_cur_planet].ship_tech = new;
        break;
    case 16:
        cost = d;
        g_plans[g_cur_planet].nav_tech = new;
        break;
    case 17:
        cost = d;
        g_plans[g_cur_planet].ind_tech = new;
        break;
    }
    plan_charge(g_cur_planet, cost);
}

/* 1420:0510 -- keys in the production window: arrows and Tab move
 * between the 17 order fields, digits type a number, Backspace deletes */
void plan_key(key)
int key;
{
    int up, value, digit;

    win_select(g_planwin);
    if (key == 0x14b || key == 0x148 || key == 8 && !g_plan_edit) {
        if (g_plan_edit == 1) {
            plan_set(g_plan_item, g_plan_old, g_plan_val);
            g_plan_edit = 0;
            plan_limits(g_cur_planet);
            plan_draw(g_cur_planet);
            rect_invert(&g_plan_rect);
            plan_rpshow();
        }
        rect_invert(&g_plan_rect);
        g_plan_max = 0;
        while (!g_plan_max) {
            g_plan_item--;
            if (g_plan_item < 1)
                g_plan_item = 17;
            plan_field(g_plan_item, &g_plan_old, &g_plan_val, &g_plan_max);
        }
        rect_invert(&g_plan_rect);
    } else if (key == 0x14d || key == 0x150 || key == 13 || key == 13 || key == 9) {
        if (g_plan_edit == 1) {
            plan_set(g_plan_item, g_plan_old, g_plan_val);
            g_plan_edit = 0;
            plan_limits(g_cur_planet);
            plan_draw(g_cur_planet);
            rect_invert(&g_plan_rect);
            plan_rpshow();
        }
        rect_invert(&g_plan_rect);
        g_plan_max = 0;
        while (!g_plan_max) {
            g_plan_item++;
            if (g_plan_item > 17)
                g_plan_item = 1;
            plan_field(g_plan_item, &g_plan_old, &g_plan_val, &g_plan_max);
        }
        rect_invert(&g_plan_rect);
    } else if (key == 8) {
        g_plan_val /= 10;
        rect_clear(&g_plan_rect);
        gotoxy(g_plan_rect.left, g_plan_rect.top);
        sprintf(g_tmp, "%3d", g_plan_val);
        win_puts(g_tmp);
    } else if (key > 0x2f && key < 0x3a) {
        digit = key - 0x30;
        if (!g_plan_edit) {
            value = digit;
            rect_invert(&g_plan_rect);
            g_plan_edit = 1;
        } else
            value = g_plan_val * 10 + digit;
        if (value > g_plan_max)
            buzz(1);
        else {
            g_plan_val = value;
            rect_clear(&g_plan_rect);
            gotoxy(g_plan_rect.left, g_plan_rect.top);
            sprintf(g_tmp, "%3d", g_plan_val);
            win_puts(g_tmp);
        }
    } else if (key == -1) {
        g_plan_max = 0;
        g_plan_item = 0;
        while (!g_plan_max) {
            g_plan_item++;
            if (g_plan_item > 17)
                g_plan_item = 1;
            plan_field(g_plan_item, &g_plan_old, &g_plan_val, &g_plan_max);
        }
        rect_invert(&g_plan_rect);
        g_plan_edit = 0;
    } else if (key == -2) {
        rect_clear(&g_plan_rect);
        gotoxy(g_plan_rect.left, g_plan_rect.top);
        sprintf(g_tmp, "%3d", g_plan_val);
        win_puts(g_tmp);
        if (!g_plan_edit)
            rect_invert(&g_plan_rect);
    }
}

/* 1420:0811 -- a field's current value, its limit and its place */
void plan_field(item, old, val, max)
int item, *old, *val, *max;
{
    switch (item) {
    case 1:
        *old = g_plans[g_cur_planet].industry;
        *max = g_mind;
        break;
    case 2:
        *old = g_plans[g_cur_planet].social;
        *max = g_msoc;
        break;
    case 3:
        *old = g_plans[g_cur_planet].envir;
        *max = g_menv;
        break;
    case 4:
        *old = g_plans[g_cur_planet].service;
        *max = g_msvc;
        break;
    case 5:
        *old = g_plans[g_cur_planet].pdb_maint;
        *max = g_mpdm;
        break;
    case 6:
        *old = g_plans[g_cur_planet].pdb_new;
        *max = g_mpdn;
        break;
    case 7:
        *old = g_plans[g_cur_planet].army_maint;
        *max = g_marm;
        break;
    case 8:
        *old = g_plans[g_cur_planet].army_new;
        *max = g_marn;
        break;
    case 9:
        *old = g_plans[g_cur_planet].ships[0];
        *max = g_mcol;
        break;
    case 10:
        *old = g_plans[g_cur_planet].ships[1];
        *max = g_msct;
        break;
    case 11:
        *old = g_plans[g_cur_planet].ships[2];
        *max = g_mmk1;
        break;
    case 12:
        *old = g_plans[g_cur_planet].ships[3];
        *max = g_mmk2;
        break;
    case 13:
        *old = g_plans[g_cur_planet].ships[4];
        *max = g_mmk3;
        break;
    case 14:
        *old = g_plans[g_cur_planet].ships[5];
        *max = g_mmk4;
        break;
    case 15:
        *old = g_plans[g_cur_planet].ship_tech;
        *max = g_mstc;
        break;
    case 16:
        *old = g_plans[g_cur_planet].nav_tech;
        *max = g_mntc;
        break;
    case 17:
        *old = g_plans[g_cur_planet].ind_tech;
        *max = g_mitc;
        break;
    }
    *val = *old;
    item--;
    rect_set(&g_plan_rect, g_plan_xunits, g_plan_col[g_advanced][item], g_plan_xrps - 1,
             g_plan_col[g_advanced][item] + 1);
}

/* 1420:0A5F -- draw planet pl's orders: amount and cost of each field,
 * blank where the field does not apply */
void plan_draw(pl)
int pl;
{
    int svc_cost, ship_lv, u5;
    WINDOW *saved;
    register int row;
    int u3, u2, u1;

    if (g_plan_shown) {
        win_current(&saved);
        win_select(g_planwin);
        ship_lv = g_players[g_planets[pl].owner].tech_ship;
        row = 1;
        gotoxy(g_plan_xunits, row);
        if (g_cind > 0) {
            sprintf(g_tmp, "%3d", g_plans[pl].industry);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[0]);
        gotoxy(g_plan_xrps, row++);
        if (g_cind > 0) {
            sprintf(g_tmp, "%4d", g_plans[pl].industry * g_plans[pl].mult * g_costs[0]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[1]);
        gotoxy(g_plan_xunits, row);
        if (g_csoc > 0) {
            sprintf(g_tmp, "%3d", g_plans[pl].social);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[0]);
        gotoxy(g_plan_xrps, row++);
        if (g_csoc > 0) {
            sprintf(g_tmp, "%4d", g_plans[pl].social * g_plans[pl].mult * g_costs[29]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[1]);
        gotoxy(g_plan_xunits, row);
        if (g_cenv > 0) {
            sprintf(g_tmp, "%3d", g_plans[pl].envir);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[0]);
        gotoxy(g_plan_xrps, row++);
        if (g_cenv > 0) {
            sprintf(g_tmp, "%4d", g_plans[pl].envir * g_plans[pl].mult * g_costs[30]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[1]);
        gotoxy(g_plan_xunits, row);
        sprintf(g_tmp, "%3d", g_plans[pl].service);
        win_puts(g_tmp);
        svc_cost = plan_svcost(pl);
        gotoxy(g_plan_xrps, row++);
        sprintf(g_tmp, "%4d", g_plans[pl].service * svc_cost);
        win_puts(g_tmp);
        if (!g_advanced) {
            gotoxy(g_plan_xunits, row);
            if (g_cpdm > 0) {
                sprintf(g_tmp, "%3d", g_plans[pl].pdb_maint);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[0]);
            gotoxy(g_plan_xrps, row++);
            if (g_cpdm > 0) {
                sprintf(g_tmp, "%4d", g_costs[ship_lv + 14] * g_plans[pl].pdb_maint * g_plans[pl].mult);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[1]);
        }
        gotoxy(g_plan_xunits, row);
        if (g_cpdn > 0) {
            sprintf(g_tmp, "%3d", g_plans[pl].pdb_new);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[0]);
        gotoxy(g_plan_xrps, row++);
        if (g_cpdn > 0) {
            sprintf(g_tmp, "%4d", g_costs[ship_lv + 18] * g_plans[pl].pdb_new * g_plans[pl].mult);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[1]);
        if (g_advanced) {
            gotoxy(g_plan_xunits, row);
            if (g_carm > 0) {
                sprintf(g_tmp, "%3d", g_plans[pl].army_maint);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[0]);
            gotoxy(g_plan_xrps, row++);
            if (g_carm > 0) {
                sprintf(g_tmp, "%4d", g_plans[pl].army_maint * g_plans[pl].mult * g_costs[22]);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[1]);
            gotoxy(g_plan_xunits, row);
            if (g_carn > 0) {
                sprintf(g_tmp, "%3d", g_plans[pl].army_new);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[0]);
            gotoxy(g_plan_xrps, row++);
            if (g_carn > 0) {
                sprintf(g_tmp, "%4d", g_plans[pl].army_new * g_costs[23]);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[1]);
        }
        gotoxy(g_plan_xunits, row);
        if (g_ccol > 0) {
            sprintf(g_tmp, "%3d", g_plans[pl].ships[0]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[0]);
        gotoxy(g_plan_xrps, row++);
        if (g_ccol > 0) {
            sprintf(g_tmp, "%4d", g_plans[pl].ships[0] * g_costs[1]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[1]);
        if (!g_advanced) {
            gotoxy(g_plan_xunits, row);
            if (g_csct > 0) {
                sprintf(g_tmp, "%3d", g_plans[pl].ships[1]);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[0]);
            gotoxy(g_plan_xrps, row++);
            if (g_csct > 0) {
                sprintf(g_tmp, "%4d", g_plans[pl].ships[1] * g_plans[pl].mult * g_costs[24]);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[1]);
        }
        gotoxy(g_plan_xunits, row);
        if (g_cmk1 > 0) {
            sprintf(g_tmp, "%3d", g_plans[pl].ships[2]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[0]);
        gotoxy(g_plan_xrps, row++);
        if (g_cmk1 > 0) {
            sprintf(g_tmp, "%4d", g_plans[pl].ships[2] * g_plans[pl].mult * g_costs[25]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[1]);
        gotoxy(g_plan_xunits, row);
        if (g_cmk2 > 0) {
            sprintf(g_tmp, "%3d", g_plans[pl].ships[3]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[0]);
        gotoxy(g_plan_xrps, row++);
        if (g_cmk2 > 0) {
            sprintf(g_tmp, "%4d", g_plans[pl].ships[3] * g_plans[pl].mult * g_costs[26]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[1]);
        gotoxy(g_plan_xunits, row);
        if (g_cmk3 > 0) {
            sprintf(g_tmp, "%3d", g_plans[pl].ships[4]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[0]);
        gotoxy(g_plan_xrps, row++);
        if (g_cmk3 > 0) {
            sprintf(g_tmp, "%4d", g_plans[pl].ships[4] * g_plans[pl].mult * g_costs[27]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[1]);
        gotoxy(g_plan_xunits, row);
        if (g_cmk4 > 0) {
            sprintf(g_tmp, "%3d", g_plans[pl].ships[5]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[0]);
        gotoxy(g_plan_xrps, row++);
        if (g_cmk4 > 0) {
            sprintf(g_tmp, "%4d", g_plans[pl].ships[5] * g_plans[pl].mult * g_costs[28]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[1]);
        gotoxy(g_plan_xunits, row);
        if (g_cstc > 0) {
            sprintf(g_tmp, "%3d", g_plans[pl].ship_tech);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[0]);
        gotoxy(g_plan_xrps, row++);
        if (g_cstc > 0) {
            sprintf(g_tmp, "%4d", g_plans[pl].ship_tech);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[1]);
        if (g_advanced) {
            gotoxy(g_plan_xunits, row);
            if (g_cntc > 0) {
                sprintf(g_tmp, "%3d", g_plans[pl].nav_tech);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[0]);
            gotoxy(g_plan_xrps, row++);
            if (g_cntc > 0) {
                sprintf(g_tmp, "%4d", g_plans[pl].nav_tech);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[1]);
            gotoxy(g_plan_xunits, row);
            if (g_citc > 0) {
                sprintf(g_tmp, "%3d", g_plans[pl].ind_tech);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[0]);
            gotoxy(g_plan_xrps, row++);
            if (g_citc > 0) {
                sprintf(g_tmp, "%4d", g_plans[pl].ind_tech);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[1]);
        }
        win_select(saved);
    }
}

/* 1420:15AD -- draw the limit of each field */
void plan_limits(pl)
int pl;
{
    int u4, u3, u2, u1;
    register int y;
    WINDOW *old_win;

    if (g_plan_shown) {
        win_current(&old_win);
        win_select(g_planwin);
        y = 1;
        gotoxy(g_plan_xmax, y++);
        sprintf(g_tmp, "(%3d)", g_mind);
        win_puts(g_tmp);
        gotoxy(g_plan_xmax, y++);
        sprintf(g_tmp, "(%3d)", g_msoc);
        win_puts(g_tmp);
        gotoxy(g_plan_xmax, y++);
        sprintf(g_tmp, "(%3d)", g_menv);
        win_puts(g_tmp);
        gotoxy(g_plan_xmax, y++);
        sprintf(g_tmp, "(%3d)", g_msvc);
        win_puts(g_tmp);
        if (!g_advanced) {
            gotoxy(g_plan_xmax, y++);
            sprintf(g_tmp, "(%3d)", g_mpdm);
            win_puts(g_tmp);
        }
        gotoxy(g_plan_xmax, y++);
        sprintf(g_tmp, "(%3d)", g_mpdn);
        win_puts(g_tmp);
        if (g_advanced) {
            gotoxy(g_plan_xmax, y++);
            sprintf(g_tmp, "(%3d)", g_marm);
            win_puts(g_tmp);
            gotoxy(g_plan_xmax, y++);
            sprintf(g_tmp, "(%3d)", g_marn);
            win_puts(g_tmp);
        }
        gotoxy(g_plan_xmax, y++);
        sprintf(g_tmp, "(%3d)", g_mcol);
        win_puts(g_tmp);
        if (!g_advanced) {
            gotoxy(g_plan_xmax, y++);
            sprintf(g_tmp, "(%3d)", g_msct);
            win_puts(g_tmp);
        }
        gotoxy(g_plan_xmax, y++);
        sprintf(g_tmp, "(%3d)", g_mmk1);
        win_puts(g_tmp);
        gotoxy(g_plan_xmax, y++);
        sprintf(g_tmp, "(%3d)", g_mmk2);
        win_puts(g_tmp);
        gotoxy(g_plan_xmax, y++);
        sprintf(g_tmp, "(%3d)", g_mmk3);
        win_puts(g_tmp);
        gotoxy(g_plan_xmax, y++);
        sprintf(g_tmp, "(%3d)", g_mmk4);
        win_puts(g_tmp);
        gotoxy(g_plan_xmax, y++);
        sprintf(g_tmp, "(%3d)", g_mstc);
        win_puts(g_tmp);
        if (g_advanced) {
            gotoxy(g_plan_xmax, y++);
            sprintf(g_tmp, "(%3d)", g_mntc);
            win_puts(g_tmp);
            gotoxy(g_plan_xmax, y);
            sprintf(g_tmp, "(%3d)", g_mitc);
            win_puts(g_tmp);
        }
        win_select(old_win);
    }
}

/* 1420:1917 -- the row labels and column headings */
void plan_labels()
{
    int u60;
    WINDOW *oldwin;
    int u4, u3, u2;
    register int y;

    win_current(&oldwin);
    win_select(g_planwin);
    y = 0;
    gotoxy(g_plan_xmax, y);
    win_puts("Max");
    gotoxy(g_plan_xunits, y++);
    win_puts("Units/RPs");
    gotoxy(1, y++);
    win_puts("Industry ");
    gotoxy(1, y++);
    win_puts("Social Env ");
    gotoxy(1, y++);
    win_puts("Planet Env ");
    gotoxy(1, y++);
    win_puts("Service Pop ");
    if (!g_advanced) {
        gotoxy(1, y++);
        win_puts("PDB Maint ");
    }
    gotoxy(1, y++);
    win_puts("PDB New ");
    if (g_advanced) {
        gotoxy(1, y++);
        win_puts("Army Maint ");
        gotoxy(1, y++);
        win_puts("Army New ");
    }
    gotoxy(1, y++);
    win_puts("Colonists ");
    if (!g_advanced) {
        gotoxy(1, y++);
        win_puts("Scouts ");
    }
    gotoxy(1, y++);
    win_puts("Mark 1 ");
    gotoxy(1, y++);
    win_puts("Mark 2 ");
    gotoxy(1, y++);
    win_puts("Mark 3 ");
    gotoxy(1, y++);
    win_puts("Mark 4 ");
    gotoxy(1, y++);
    win_puts("Ship Tech ");
    if (g_advanced) {
        gotoxy(1, y++);
        win_puts("Nav Tech ");
        gotoxy(1, y++);
        win_puts("Ind Tech ");
    }
    win_select(oldwin);
}

/* 1420:1B56 */
void plan_redraw(pl)
int pl;
{
    plan_limits(pl);
    plan_draw(pl);
    win_raise(g_planwin);
}

/* 1420:1B83 -- create the "Prod Orders" window.  The window selected at
 * the end is an uninitialised local. */
void plan_open()
{
    int height, width, old_page;
    WINDOW *old_win;

    win_select(old_win);
    old_page = g_page;
    g_plan_xmax = str_len(" Service Pop ");
    g_plan_xunits = str_len("(999) ") + g_plan_xmax;
    g_plan_xrps = str_len("999 ") + g_plan_xunits;
    g_plan_xtech = str_len("999 ") + g_plan_xrps;
    width = 78;
    height = 20;
    win_select(g_prodwin = g_planwin = win_create(&g_planwin_s, 0, 0, 0, 0, width, height, width, height, 0, 31, 1,
                                             "Prod Orders", 1, (WINDOW *)-1));
    item_add(g_planwin, 2, height - 1, "Advice", 0x2100);
    item_add(g_planwin, 9, height - 1, "Next Planet", 0x2100);
    item_add(g_planwin, 0x15, height - 1, "Prev Planet", 0x2100);
    item_add(g_planwin, 0x21, height - 1, "End Production", 0x2100);
    g_page = 1;
    win_drawitems(g_planwin);
    g_page = old_page;
    plan_labels();
    win_select(old_win);
}

/* 1420:1CD6 -- open the production window on planet pl */
void plan_select(pl)
int pl;
{
    int old_attr;
    register WINDOW *w;

    if (g_plan_shown)
        plan_key(13);
    g_cur_planet = pl;
    if (!g_planets[pl].planned)
        plan_init(pl);
    if (!g_plan_shown)
        g_plan_shown = 1;
    page_lists(1);
    page_set(1);
    for (w = g_winlist; w; w = w->next) {
        if (g_planwin != w)
            continue;
        break;
    }
    if (!w)
        win_open(g_planwin);
    else
        win_raise2(g_planwin);
    win_select(g_cmdbar);
    gotoxy(0x42, g_scr_rows - 1);
    old_attr = g_cmdbar->attr;
    g_cmdbar->attr = 15;
    sprintf(g_tmp, "Turn %3d", g_turn);
    win_puts(g_tmp);
    g_cmdbar->attr = old_attr;
    win_select(g_planwin);
    plan_calc(pl);
    plan_buttons();
    plan_refresh();
    plan_redraw(pl);
    sys_draw(g_planets[pl].star, 0x28, 1, 0x20, 11);
    sys_mark(pl, 0x28, 1);
    plan_key(-1);
}

/* 1420:1E32 -- a planet's orders at the start of its turn: nothing
 * ordered, the RPs it produces, and the upkeep already charged */
void plan_init(pl)
int pl;
{
    int u20, i, pop, fl0, uv, tech_lv, p;

    g_plans[pl].industry = 0;
    g_plans[pl].ships[0] = 0;
    g_plans[pl].ships[1] = 0;
    g_plans[pl].ships[2] = 0;
    g_plans[pl].ships[3] = 0;
    g_plans[pl].ships[4] = 0;
    g_plans[pl].ships[5] = 0;
    g_plans[pl].service = 0;
    g_plans[pl].social = 0;
    g_plans[pl].envir = 0;
    g_plans[pl].ship_tech = 0;
    g_plans[pl].nav_tech = 0;
    g_plans[pl].ind_tech = 0;
    g_plans[pl].borrowed = 0;
cse:
    g_plans[pl].pdb_new = 0;
    g_plans[pl].pdb_maint = 0;
    g_plans[pl].army_maint = 0;
    g_plans[pl].army_new = 0;
    g_plans[pl].interdicted = 0;
    p = 1;
    do {
        if (g_plans[pl].interdicted)
            break;
        if (g_planets[pl].owner != p && g_starfleet[g_planets[pl].star][p] > 0) {
            fl0 = g_starfleet[g_planets[pl].star][p];
            if (g_fleets[fl0].ships[1] + g_fleets[fl0].ships[2] + g_fleets[fl0].ships[3]
                + g_fleets[fl0].ships[4] + g_fleets[fl0].ships[5] > 0)
                g_plans[pl].interdicted = 1;
        }
    } while (++p < 5);
    for (i = 0; i < 2; i++)
        if (g_xeno[i].on && g_stars[g_planets[pl].star].x == g_xeno[i].y
            && g_stars[g_planets[pl].star].y == g_xeno[i].x)
            g_plans[pl].interdicted = 1;
    if (g_advanced && g_planets[pl].owner != g_planets[pl].orig_owner)
        g_plans[pl].mult = 2;
    else
        g_plans[pl].mult = 1;
    pop = g_planets[pl].pop_cur;
    if (!g_advanced && g_planets[pl].pop_max < pop)
        pop = g_planets[pl].pop_max;
    g_plans[pl].rp_avail = g_planets[pl].industry * g_planets[pl].soc_env / 16 + pop * 2;
    if (g_advanced) {
        tech_lv = g_players[g_planets[pl].owner].tech_i;
        if (tech_lv == 3)
            tech_lv++;
        g_plans[pl].rp_avail += tech_lv * g_plans[pl].rp_avail / 4;
    }
    plan_calc(pl);
    plan_set(4, 0, g_msvc);
    plan_set(5, 0, g_mpdm);
    plan_set(7, 0, g_marm);
    g_planets[pl].planned = 1;
}

/* 1420:20B8 -- the buttons of the production window: Advice, Next and
 * Prev Planet, End Production.  Returns 0 when production has ended. */
int plan_button(ev)
int ev;
{
    int planet, i, rc, step, choice, found;

    choice = win_getkey(g_planwin, ev);
    if (choice < 0)
        return 1;
    rc = 1;
    if (choice == 1 || choice == 2) {
        if (choice == 1)
            step = -1;
        else
            step = 1;
        planet = g_cur_planet;
        found = 0;
        for (i = 0; i < 108 && !found; i++) {
            planet += step;
            if (planet < 0)
                planet = 107;
            else if (planet >= 108)
                planet = 0;
            if (g_planets[planet].owner == g_cur_player) {
                if (g_planets[g_cur_planet].star != g_planets[planet].star)
                    g_cur_star = g_planets[planet].star;
                plan_select(planet);
                plan_rpshow();
                found = 1;
            }
        }
    } else if (choice == 3) {
        sfx_warble();
        plan_end();
        hook_back();
        plan_endturn(g_cur_player);
        rc = 0;
        ev_push(3, 0, -1);
    } else {
        plan_key(13);
        ai_produce(g_cur_planet);
        plan_limits(g_cur_planet);
        plan_draw(g_cur_planet);
        plan_key(-1);
        plan_rpshow();
    }
    return rc;
}

/* 1420:2207 -- end of a player's production: carry out every planet's
 * orders, then raise tech levels whose RP thresholds are reached */
void plan_endturn(player)
int player;
{
    int u, tech;

    for (g_cur_planet = 1; g_cur_planet < 108; g_cur_planet++)
        if (g_planets[g_cur_planet].pop_cur > 0 && g_planets[g_cur_planet].owner == player) {
            if (!g_planets[g_cur_planet].planned)
                plan_init(g_cur_planet);
            plan_produce(g_cur_planet);
        }
    g_nav_up = 0;
    for (tech = 0; tech < 4; tech++) {
        if (g_costs[tech + 2] <= g_players[player].ship_rps)
            g_players[player].tech_ship = tech;
        if (g_advanced) {
            if (g_costs[tech + 6] <= g_players[g_cur_player].nav_rps && tech > g_players[g_cur_player].tech_r) {
                g_nav_up = 1;
                g_players[g_cur_player].tech_r = tech;
            }
            if (g_costs[tech + 10] <= g_players[g_cur_player].ind_rps)
                g_players[g_cur_player].tech_i = tech;
        }
    }
}

/* 1420:233A -- a planet's turn: environment drifts, population grows
 * or shrinks, and riots, rebellions, quakes, pollution and plague
 * (PLANET.event 1-5) start, run and end */
void planet_turn(pl)
int pl;
{
    int change, growth, spread;

    if (g_planets[pl].pop_cur > g_planets[pl].pop_max) {
        if (g_advanced)
            g_planets[pl].pop_cur = g_planets[pl].pop_max;
        else {
            g_planets[pl].planet_env -= 5;
            if (g_planets[pl].planet_env < 0) {
                g_planets[pl].planet_env = 0;
                planet_kill(pl);
            }
        }
    }
    if (g_planets[pl].soc_env < g_planets[pl].planet_env)
        g_planets[pl].soc_env += rnd(5);
    else if (g_planets[pl].soc_env > g_planets[pl].planet_env)
        g_planets[pl].soc_env -= rnd(5);
    if (g_planets[pl].soc_env > 100)
        g_planets[pl].soc_env = 100;
    else if (g_planets[pl].soc_env < 0)
        g_planets[pl].soc_env = 0;
    if (g_advanced && g_planets[pl].soc_env >= 80 && g_planets[pl].planet_env >= 80) {
        if (rnd(7) - g_planets[pl].klass + 4 > 7) {
            g_planets[pl].pop_max += 5;
            if (g_planets[pl].pop_max > 100)
                g_planets[pl].pop_max = 100;
        }
        if (rnd(7) - g_planets[pl].klass + 4 > 7) {
            g_planets[pl].ind_max += 5;
            if (g_planets[pl].ind_max > 200)
                g_planets[pl].ind_max = 200;
        }
    }
    if (g_planets[pl].pop_cur > 0) {
        if (g_planets[pl].soc_env < 40)
            growth = -1;
        else if (g_planets[pl].soc_env > 80)
            growth = 2;
        else if (g_planets[pl].soc_env > 60)
            growth = 1;
        else
            growth = 0;
        if (g_planets[pl].owner == g_planets[pl].orig_owner) {
            change = g_planets[pl].soc_env * 4 / 40 - 4;
            if (change < 0) {
                spread = -change;
                change += rnd(spread);
            } else if (change > 1) {
                spread = change / 2;
                change -= rnd(spread);
            }
            growth += change;
            if (g_plans[pl].service < g_planets[pl].pop_cur)
                growth -= (g_planets[pl].pop_cur - g_plans[pl].service) / 8 * 3 + 3;
        }
        g_planets[pl].pop_cur += growth;
        g_plans[pl].service += growth;
        if (g_plans[pl].service < 0)
            g_plans[pl].service = 0;
        if (g_plans[pl].service > g_planets[pl].pop_cur)
            g_plans[pl].service = g_planets[pl].pop_cur;
        if (g_planets[pl].pop_cur < 1)
            planet_kill(pl);
    }
    if (g_planets[pl].event == 1 || g_planets[pl].event == 2 || g_planets[pl].event == 3
        || g_planets[pl].pop_cur < 1)
        g_planets[pl].event = 0;
    if (g_planets[pl].pop_cur > 0 && g_plans[pl].service < g_planets[pl].pop_cur) {
        if (g_players[g_planets[pl].owner].level == 2)
            change = 0;
        else if (g_players[g_planets[pl].owner].level == 1)
            change = 25;
        else
            change = 50;
        if (rnd(100) <= change) {
            g_planets[pl].event = 1;
            change = (g_planets[pl].pop_cur - g_plans[pl].service) / 8 + 1;
            if (rnd(33) < change)
                g_planets[pl].industry = 0;
            else {
                g_planets[pl].industry -= change / 2 + 1;
                if (g_planets[pl].industry < 0)
                    g_planets[pl].industry = 0;
            }
            if (g_planets[pl].pop_cur >= 6)
                g_planets[pl].soc_env /= 4;
        }
    }
    if (g_planets[pl].owner != g_planets[pl].orig_owner) {
        if (g_advanced && g_planets[pl].armies * 4 < g_planets[pl].pop_cur) {
            g_planets[pl].event = 2;
            change = g_planets[pl].pop_cur - g_planets[pl].armies * 4;
            change = rnd(change / 4) + change / 4 + 1;
cse2:
            g_planets[pl].armies -= change;
            if (g_planets[pl].armies < 1) {
                g_planets[pl].armies = 0;
                g_planets[pl].owner = g_planets[pl].orig_owner;
                g_planets[pl].event = 0;
            }
            if (g_planets[pl].pdbs > g_planets[pl].armies * 2)
                g_planets[pl].pdbs = g_planets[pl].armies * 2;
        } else if (!g_advanced && g_planets[pl].pdbs * 2 < g_planets[pl].pop_cur) {
            g_planets[pl].event = 2;
            change = g_planets[pl].pop_cur - g_planets[pl].pdbs * 2;
            change = rnd(change / 4) + change / 4 + 1;
            g_planets[pl].pdbs -= change;
cse:
            if (g_planets[pl].pdbs < 1) {
                g_planets[pl].pdbs = 0;
                g_planets[pl].owner = g_planets[pl].orig_owner;
                g_planets[pl].event = 0;
            }
        }
    }
    if (g_disasters && g_planets[pl].pop_cur > 0) {
        if (g_planets[pl].event == 4) {
            if (g_advanced) {
                if (rnd(150) + 50 > g_planets[pl].industry)
                    g_planets[pl].event = 0;
            } else if (g_planets[pl].industry < rnd(90) + 10)
                g_planets[pl].event = 0;
        } else if (g_planets[pl].event == 5) {
            if (g_advanced) {
                if (rnd(140) + 60 > g_planets[pl].pop_cur)
                    g_planets[pl].event = 0;
            } else if (g_planets[pl].pop_cur < rnd(60) + 10)
                g_planets[pl].event = 0;
        } else if (rnd(100) < 3) {
            g_planets[pl].event = 3;
            if (g_advanced) {
                if (g_planets[pl].pop_cur > rnd(100) + 50)
                    g_planets[pl].event = 5;
                if (g_planets[pl].industry > rnd(140) + 70)
                    g_planets[pl].event = 4;
            } else {
                if (g_planets[pl].pop_cur > rnd(60) + 10)
                    g_planets[pl].event = 5;
                if (g_planets[pl].industry > rnd(90) + 10)
                    g_planets[pl].event = 4;
            }
        }
        switch (g_planets[pl].event) {
        case 3:
            g_planets[pl].pop_cur -= rnd(10);
            if (g_planets[pl].pop_cur < 1)
                g_planets[pl].pop_cur = 1;
            g_planets[pl].industry -= rnd(3) - 1;
            if (g_planets[pl].industry < 0)
                g_planets[pl].industry = 0;
            if (g_advanced) {
                g_planets[pl].armies -= rnd(3) - 1;
                if (g_planets[pl].armies < 0) {
                    g_planets[pl].armies = 0;
                    if (g_planets[pl].owner != g_planets[pl].orig_owner)
                        g_planets[pl].owner = g_planets[pl].orig_owner;
                }
            } else {
                g_planets[pl].pdbs -= rnd(3) - 1;
                if (g_planets[pl].pdbs < 0) {
                    g_planets[pl].pdbs = 0;
                    if (g_planets[pl].owner != g_planets[pl].orig_owner)
                        g_planets[pl].owner = g_planets[pl].orig_owner;
                }
            }
            break;
        case 4:
            g_planets[pl].pop_cur -= rnd(5);
            if (g_planets[pl].pop_cur < 1)
                g_planets[pl].pop_cur = 1;
            if (g_advanced) {
                g_planets[pl].armies -= rnd(5);
                if (g_planets[pl].armies < 0) {
                    g_planets[pl].armies = 0;
                    if (g_planets[pl].owner != g_planets[pl].orig_owner)
                        g_planets[pl].owner = g_planets[pl].orig_owner;
                }
                if (g_planets[pl].pdbs > g_planets[pl].armies * 2)
                    g_planets[pl].pdbs = g_planets[pl].armies * 2;
            }
            g_planets[pl].planet_env -= rnd(5);
            if (g_planets[pl].planet_env < 0)
                g_planets[pl].planet_env = 0;
            g_planets[pl].industry--;
            if (g_planets[pl].industry < 0)
                g_planets[pl].industry = 0;
            break;
        case 5:
            g_planets[pl].pop_cur -= rnd(10);
            if (g_planets[pl].pop_cur < 1)
                g_planets[pl].pop_cur = 1;
            if (g_advanced) {
                g_planets[pl].armies -= rnd(5);
                if (g_planets[pl].armies < 0) {
                    g_planets[pl].armies = 0;
                    if (g_planets[pl].owner != g_planets[pl].orig_owner)
                        g_planets[pl].owner = g_planets[pl].orig_owner;
                }
                if (g_planets[pl].pdbs > g_planets[pl].armies * 2)
                    g_planets[pl].pdbs = g_planets[pl].armies * 2;
            }
            g_planets[pl].soc_env -= rnd(10);
            if (g_planets[pl].soc_env < 0)
                g_planets[pl].soc_env = 0;
            break;
        }
    }
}

/* 1420:2E46 -- work out how much of each order planet pl can afford
 * (g_pmNN) and which fields apply (g_ponNN) */
void plan_calc(pl)
int pl;
{
    int ship_lv, k, budget, avail, nav_rp, built, max_rps, ind_rps, ship_rps;

    if (g_plans[pl].interdicted)
        budget = g_plans[pl].rp_avail;
    else {
        if (g_players[g_cur_player].rps > 25000)
            max_rps = 25000;
        else
            max_rps = g_players[g_cur_player].rps;
        budget = g_plans[pl].rp_avail + max_rps;
    }
    ship_lv = g_players[g_planets[pl].owner].tech_ship;
    if (g_advanced) {
        built = g_plans[pl].ships[0] + g_plans[pl].ships[2] + g_plans[pl].ships[3]
            + g_plans[pl].ships[4] + g_plans[pl].ships[5];
        avail = g_planets[pl].industry / 8 - built;
    } else {
        built = g_plans[pl].ships[2] + g_plans[pl].ships[3] + g_plans[pl].ships[4]
            + g_plans[pl].ships[5];
        avail = g_planets[pl].industry - built;
    }
    g_mind = g_planets[pl].ind_max - g_planets[pl].industry;
    if (g_advanced && g_mind > g_planets[pl].pop_cur / 2)
        g_mind = g_planets[pl].pop_cur / 2;
    g_cind = g_mind;
    if (g_mind > budget / (g_plans[pl].mult * g_costs[0]) + g_plans[pl].industry)
        g_mind = budget / (g_plans[pl].mult * g_costs[0]) + g_plans[pl].industry;
    g_csoc = 100 - g_planets[pl].soc_env;
    g_msoc = budget / (g_plans[pl].mult * g_costs[29]) + g_plans[pl].social;
    if (g_msoc > g_csoc)
        g_msoc = g_csoc;
    if (g_msoc > 100 / (g_plans[pl].mult * g_costs[29]))
        g_msoc = 100 / (g_plans[pl].mult * g_costs[29]);
    g_cenv = 100 - g_planets[pl].planet_env;
    g_menv = budget / (g_plans[pl].mult * g_costs[30]) + g_plans[pl].envir;
    if (g_menv > g_cenv)
        g_menv = g_cenv;
    if (g_menv > 100 / (g_plans[pl].mult * g_costs[30]))
        g_menv = 100 / (g_plans[pl].mult * g_costs[30]);
    g_msvc = g_planets[pl].pop_cur;
    if (budget / plan_svcost(pl) + g_plans[pl].service < g_msvc)
        g_msvc = budget / plan_svcost(pl) + g_plans[pl].service;
    if (g_advanced) {
        g_mpdm = 0;
        g_cpdm = 0;
    } else {
        g_mpdm = g_planets[pl].pdbs;
        g_cpdm = g_mpdm;
        if (g_mpdm > budget / g_costs[ship_lv + 14] + g_plans[pl].pdb_maint)
            g_mpdm = budget / g_costs[ship_lv + 14] + g_plans[pl].pdb_maint;
    }
    if (g_advanced) {
        g_mpdn = g_planets[pl].industry / 8;
        if (g_mpdn > g_planets[pl].armies * 2 - g_planets[pl].pdbs)
            g_mpdn = g_planets[pl].armies * 2 - g_planets[pl].pdbs;
        if (g_mpdn < 0)
            g_mpdn = 0;
    } else if (g_planets[pl].owner == g_planets[pl].orig_owner) {
        g_mpdn = 50 - g_planets[pl].pdbs;
        if (g_mpdn > 5)
            g_mpdn = 5;
        else if (g_mpdn < 0)
            g_mpdn = 0;
    } else
        g_mpdn = 0;
    g_cpdn = g_mpdn;
    if (g_mpdn > budget / (g_costs[ship_lv + 18] * g_plans[pl].mult) + g_plans[pl].pdb_new)
        g_mpdn = budget / (g_costs[ship_lv + 18] * g_plans[pl].mult) + g_plans[pl].pdb_new;
    if (g_advanced) {
        if (g_planets[pl].owner != g_planets[pl].orig_owner)
            g_mcol = 0;
        else {
            g_mcol = g_planets[pl].pop_cur / 8 - g_plans[pl].army_new;
            if (g_mcol > g_plans[pl].ships[0] + avail)
                g_mcol = g_plans[pl].ships[0] + avail;
        }
    } else {
        g_mcol = g_planets[pl].pop_cur / 4;
        if (g_planets[pl].pop_cur > g_planets[pl].pop_max)
            g_mcol = g_planets[pl].pop_max / 4 + g_planets[pl].pop_cur - g_planets[pl].pop_max;
        if (g_planets[pl].owner != g_planets[pl].orig_owner && g_mcol > 5)
            g_mcol = 5;
    }
    if (g_stars[g_planets[pl].star].nova == 1)
        g_mcol = g_planets[pl].pop_cur - 1;
    g_ccol = g_mcol;
    if (g_mcol > g_plans[pl].ships[0] + budget / g_costs[1])
        g_mcol = g_plans[pl].ships[0] + budget / g_costs[1];
    else if (g_mcol < 0)
        g_mcol = 0;
    g_marm = g_planets[pl].armies;
    g_carm = g_marm;
    if (g_marm > budget / (g_plans[pl].mult * g_costs[22]) + g_plans[pl].army_maint)
        g_marm = budget / (g_plans[pl].mult * g_costs[22]) + g_plans[pl].army_maint;
    g_carn = 0;
    if (g_advanced) {
        if (g_planets[pl].owner != g_planets[pl].orig_owner)
            g_marn = 0;
        else {
            g_marn = g_planets[pl].pop_cur / 8 - g_plans[pl].ships[0];
            g_carn = g_marn;
            if (g_marn > budget / g_costs[23] + g_plans[pl].army_new)
                g_marn = budget / g_costs[23] + g_plans[pl].army_new;
            if (g_marn < 0)
                g_marn = 0;
        }
    } else
        g_marn = 0;
    if (g_advanced) {
        g_msct = 0;
        g_csct = 0;
    } else {
        g_msct = 5;
        g_csct = 5;
        if (g_plans[pl].ships[1] + budget / g_costs[24] < 5)
            g_msct = g_plans[pl].ships[1] + budget / g_costs[24];
    }
    if (g_msct < 0)
        g_msct = 0;
    g_mmk1 = budget / (g_plans[pl].mult * g_costs[25]) + g_plans[pl].ships[2];
    if (g_mmk1 > g_plans[pl].ships[2] + avail)
        g_mmk1 = g_plans[pl].ships[2] + avail;
    if (g_mmk1 < 0)
        g_mmk1 = 0;
    g_cmk1 = g_mmk1;
    if (ship_lv > 0) {
        g_mmk2 = budget / (g_plans[pl].mult * g_costs[26]) + g_plans[pl].ships[3];
        if (g_mmk2 > g_plans[pl].ships[3] + avail)
            g_mmk2 = g_plans[pl].ships[3] + avail;
        if (g_mmk2 < 0)
            g_mmk2 = 0;
    } else
        g_mmk2 = 0;
    g_cmk2 = g_mmk2;
    if (ship_lv > 1) {
        g_mmk3 = budget / (g_plans[pl].mult * g_costs[27]) + g_plans[pl].ships[4];
        if (g_mmk3 > g_plans[pl].ships[4] + avail)
            g_mmk3 = g_plans[pl].ships[4] + avail;
        if (g_mmk3 < 0)
            g_mmk3 = 0;
    } else
        g_mmk3 = 0;
    g_cmk3 = g_mmk3;
    if (ship_lv > 2) {
        g_mmk4 = budget / (g_plans[pl].mult * g_costs[28]) + g_plans[pl].ships[5];
        if (g_mmk4 > g_plans[pl].ships[5] + avail)
            g_mmk4 = g_plans[pl].ships[5] + avail;
        if (g_mmk4 < 0)
            g_mmk4 = 0;
    } else
        g_mmk4 = 0;
    g_cmk4 = g_mmk4;
    ship_rps = 0;
    nav_rp = 0;
    ind_rps = 0;
    for (k = 1; k < 108; k++)
        if (g_planets[pl].owner == g_planets[k].owner && g_planets[k].planned) {
            ship_rps += g_plans[k].ship_tech;
            nav_rp += g_plans[k].nav_tech;
            ind_rps += g_plans[k].ind_tech;
        }
    g_cstc = 0;
    if (g_players[g_cur_player].tech_ship > 2)
        g_mstc = 0;
    else {
        g_mstc = g_costs[5] - g_players[g_planets[pl].owner].ship_rps + g_plans[pl].ship_tech - ship_rps;
        g_cstc = g_mstc;
        if (g_mstc > budget / g_plans[pl].mult + g_plans[pl].ship_tech)
            g_mstc = budget / g_plans[pl].mult + g_plans[pl].ship_tech;
        if (g_mstc > 100)
            g_mstc = 100;
    }
    g_cntc = 0;
    g_citc = 0;
    if (g_advanced) {
        if (g_players[g_cur_player].tech_r > 2)
            g_mntc = 0;
        else {
            g_mntc = g_costs[9] - g_players[g_planets[pl].owner].nav_rps + g_plans[pl].nav_tech - nav_rp;
            g_cntc = g_mntc;
            if (g_mntc > budget / g_plans[pl].mult + g_plans[pl].nav_tech)
                g_mntc = budget / g_plans[pl].mult + g_plans[pl].nav_tech;
            if (g_mntc > 100)
                g_mntc = 100;
        }
        if (g_players[g_cur_player].tech_i > 2)
            g_mitc = 0;
        else {
            g_mitc = g_costs[13] - g_players[g_planets[pl].owner].ind_rps + g_plans[pl].ind_tech - ind_rps;
            g_citc = g_mitc;
            if (g_mitc > budget / g_plans[pl].mult + g_plans[pl].ind_tech)
                g_mitc = budget / g_plans[pl].mult + g_plans[pl].ind_tech;
            if (g_mitc > 100)
                g_mitc = 100;
            if (g_plans[pl].mult == 2)
                g_mitc = 0;
        }
    } else {
        g_mntc = 0;
        g_mitc = 0;
    }
}

/* 1420:37EA -- End Production only once every planet has been seen,
 * Next/Prev Planet only with more than one planet */
void plan_buttons()
{
    int flags, i, owned;

    owned = 0;
    flags = 0x2100;
    for (i = 0; i < 108; i++)
        if (g_planets[i].owner == g_cur_player) {
            owned++;
            if (!g_planets[i].planned)
                flags = 0x2000;
        }
    item_setflags(g_prodwin, 3, flags);
    if (owned > 1)
        flags = 0x2100;
    else
        flags = 0x2000;
    item_setflags(g_prodwin, 2, flags);
    item_setflags(g_prodwin, 1, flags);
}

/* 1420:387E -- a colony dies out */
void planet_kill(pl)
int pl;
{
    if (g_planets[pl].pop_max > 90)
        g_planets[pl].pop_max = 90;
    if (g_planets[pl].ind_max > 100)
        g_planets[pl].ind_max = 100;
    g_planets[pl].event = 0;
    g_planets[pl].owner = 0;
    g_planets[pl].orig_owner = 0;
    g_planets[pl].pop_cur = 0;
    g_planets[pl].industry = 0;
    g_planets[pl].soc_env = 0;
    g_planets[pl].pdbs = 0;
    g_planets[pl].armies = 0;
}

/* 1420:38EF -- RPs per unit of service population: with option 10 a
 * better social environment costs more; computer players pay one less */
int plan_svcost(pl)
int pl;
{
    int cost;

    if (g_advanced && g_plans[pl].mult != 2) {
        if (g_planets[pl].soc_env > 90)
            cost = 4;
        else if (g_planets[pl].soc_env > 75)
            cost = 3;
        else if (g_planets[pl].soc_env > 60)
            cost = 2;
        else
            cost = 1;
    } else
        cost = 1;
    if (g_players[g_planets[pl].owner].level < 3 && cost > 1)
        cost--;
    return cost;
}

/* 1420:3982 */
void plan_begin(pl)
int pl;
{
    if (!g_plan_active)
        g_plan_active = 1;
    else
        win_select(g_prodwin);
    plan_select(pl);
}

/* 1420:39B3 */
void plan_end()
{
    if (g_plan_active) {
        g_plan_active = 0;
        plan_hide();
    }
}

/* 1420:39D3 -- pay for an order: from the planet's RPs first, then from
 * the player's global RPs; a refund goes back the other way */
void plan_charge(pl, cost)
int pl, cost;
{
    if (cost > 0) {
        if (g_plans[pl].rp_avail < cost) {
            cost -= g_plans[pl].rp_avail;
            g_players[g_planets[pl].owner].rps -= cost;
            g_plans[pl].borrowed += cost;
            g_plans[pl].rp_avail = 0;
        } else
            g_plans[pl].rp_avail -= cost;
    } else if (cost < 0) {
        cost = -cost;
        if (g_plans[pl].borrowed < cost) {
            g_players[g_planets[pl].owner].rps += g_plans[pl].borrowed;
            cost -= g_plans[pl].borrowed;
            g_plans[pl].rp_avail += cost;
            g_plans[pl].borrowed = 0;
        } else {
            g_players[g_planets[pl].owner].rps += cost;
            g_plans[pl].borrowed -= cost;
        }
    }
    plan_calc(pl);
}

/* 1420:3ABA -- headings of the RP summary */
void plan_rphead()
{
    int x, u;
    WINDOW *prevwin;
    int row;

    win_current(&prevwin);
    win_select(g_prodwin);
    hook_bold(1);
    x = 0x43;
    row = 13;
    gotoxy(x - 11, row++);
    win_puts("Global RPs:");
    gotoxy(x - 11, row++);
    win_puts("Planet RPs:");
    gotoxy(x - 4, row++);
    win_puts("GPP:");
    gotoxy(g_plan_xtech, 12);
    win_puts("  RPs Lev Next");
    win_select(prevwin);
}

/* 1420:3B7B -- the RP summary: planet name, global and planet RPs, GPP
 * and, per tech, the RPs spent, the level and the RPs needed for the
 * next level */
void plan_rpshow()
{
    int u16x, nav_rps_sum, u14, gpp, v, u11p;
    WINDOW *saved_w;
    int u9x, u8, u7, col_x, ind_rps, ship_rps, row;
    register int i, lev;

    v = g_planets[g_cur_planet].pop_cur;
    if (!g_advanced && g_planets[g_cur_planet].pop_max < v)
        v = g_planets[g_cur_planet].pop_max;
    gpp = g_planets[g_cur_planet].industry * g_planets[g_cur_planet].soc_env / 16 + v * 2;
    if (g_advanced) {
        lev = g_players[g_planets[g_cur_planet].owner].tech_i;
        if (lev == 3)
            lev++;
        gpp += gpp * lev / 4;
    }
    ship_rps = 0;
    nav_rps_sum = 0;
    ind_rps = 0;
    for (i = 1; i < 108; i++)
        if (g_planets[g_cur_planet].owner == g_planets[i].owner && g_planets[i].planned) {
            ship_rps += g_plans[i].ship_tech;
            nav_rps_sum += g_plans[i].nav_tech;
            ind_rps += g_plans[i].ind_tech;
        }
    win_current(&saved_w);
    win_select(g_prodwin);
    gotoxy(40, 0);
    win_pad((32 - str_len2(g_starnames[g_planets[g_cur_planet].star])) / 2 + 40);
    win_puts(g_starnames[g_planets[g_cur_planet].star]);
    win_pad(72);
    row = 13;
    col_x = 0x43;
    gotoxy(0x43, row++);
    if (g_plans[g_cur_planet].interdicted) {
        g_planwin->attr = g_attr_emph;
        win_puts("INTDCT");
        g_planwin->attr = 31;
    } else {
        sprintf(g_tmp, " %5d", g_players[g_cur_player].rps);
        win_puts(g_tmp);
    }
    win_pad(col_x + 6);
    gotoxy(col_x, row++);
    sprintf(g_tmp, " %5d", g_plans[g_cur_planet].rp_avail);
    win_puts(g_tmp);
    gotoxy(col_x, row++);
    sprintf(g_tmp, " %5d", gpp);
    win_puts(g_tmp);
    row = 13;
    gotoxy(g_plan_xtech, row++);
    sprintf(g_tmp, " %4d", g_players[g_cur_player].ship_rps + ship_rps);
    win_puts(g_tmp);
    lev = g_players[g_cur_player].tech_ship;
    goto t1;
    do {
        if (g_players[g_cur_player].ship_rps + ship_rps < g_costs[lev + 3])
            break;
        lev++;
    t1:;
    } while (lev < 3);
    sprintf(g_tmp, " (%1d)", lev + 1);
    win_puts(g_tmp);
    win_puts(lev < 3 ? (sprintf(g_tmp, " %4d", g_costs[lev + 3]), g_tmp) : "      ");
    if (g_advanced) {
        gotoxy(g_plan_xtech, row++);
        sprintf(g_tmp, " %4d", g_players[g_cur_player].nav_rps + nav_rps_sum);
        win_puts(g_tmp);
        lev = g_players[g_cur_player].tech_r;
        goto t2;
        do {
            if (g_players[g_cur_player].nav_rps + nav_rps_sum < g_costs[lev + 7])
                break;
            lev++;
        t2:;
        } while (lev < 3);
        sprintf(g_tmp, " (%1d)", lev + 1);
        win_puts(g_tmp);
        win_puts(lev < 3 ? (sprintf(g_tmp, " %4d", g_costs[lev + 7]), g_tmp) : "      ");
        gotoxy(g_plan_xtech, row++);
        sprintf(g_tmp, " %4d", g_players[g_cur_player].ind_rps + ind_rps);
        win_puts(g_tmp);
        lev = g_players[g_cur_player].tech_i;
        goto t3;
        do {
            if (g_players[g_cur_player].ind_rps + ind_rps < g_costs[lev + 11])
                break;
            lev++;
        t3:;
        } while (lev < 3);
        sprintf(g_tmp, " (%1d)", lev + 1);
        win_puts(g_tmp);
        win_puts(lev < 3 ? (sprintf(g_tmp, " %4d", g_costs[lev + 11]), g_tmp) : "      ");
    }
    win_select(saved_w);
}

/* 1420:4040 */
void plan_refresh()
{
    plan_rphead();
    plan_rpshow();
    win_drawitems(g_prodwin);
}

/* 1420:4061 -- forget which planets have been looked at */
void plan_unmark()
{
    register int i;

    for (i = 1; i < 108; i++)
        g_planets[i].planned = 0;
}
