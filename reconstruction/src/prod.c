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
    int losts;

    losts = 0;
    g_planets[pl].industry += g_plans[pl].industry;
    g_planets[pl].soc_env += g_plans[pl].social;
    g_planets[pl].planet_env += g_plans[pl].envir;
    if (g_plans[pl].army_maint < g_planets[pl].armies)
        losts -= g_planets[pl].armies - g_plans[pl].army_maint;
    g_planets[pl].armies = g_plans[pl].army_maint + g_plans[pl].army_new;
    losts += g_plans[pl].army_new;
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
        losts += g_plans[pl].ships[0];
    g_planets[pl].pop_cur -= losts;
    g_plans[pl].service -= losts;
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
    int tech, cost, t2, d;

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
        t2 = plan_svcost(g_cur_planet);
        cost = d * t2;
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
    int up, v, dg;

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
        dg = key - 0x30;
        if (!g_plan_edit) {
            v = dg;
            rect_invert(&g_plan_rect);
            g_plan_edit = 1;
        } else
            v = g_plan_val * 10 + dg;
        if (v > g_plan_max)
            buzz(1);
        else {
            g_plan_val = v;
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
        *max = g_pm01;
        break;
    case 2:
        *old = g_plans[g_cur_planet].social;
        *max = g_pm02;
        break;
    case 3:
        *old = g_plans[g_cur_planet].envir;
        *max = g_pm03;
        break;
    case 4:
        *old = g_plans[g_cur_planet].service;
        *max = g_pm04;
        break;
    case 5:
        *old = g_plans[g_cur_planet].pdb_maint;
        *max = g_pm05;
        break;
    case 6:
        *old = g_plans[g_cur_planet].pdb_new;
        *max = g_pm06;
        break;
    case 7:
        *old = g_plans[g_cur_planet].army_maint;
        *max = g_pm07;
        break;
    case 8:
        *old = g_plans[g_cur_planet].army_new;
        *max = g_pm08;
        break;
    case 9:
        *old = g_plans[g_cur_planet].ships[0];
        *max = g_pm09;
        break;
    case 10:
        *old = g_plans[g_cur_planet].ships[1];
        *max = g_pm10;
        break;
    case 11:
        *old = g_plans[g_cur_planet].ships[2];
        *max = g_pm11;
        break;
    case 12:
        *old = g_plans[g_cur_planet].ships[3];
        *max = g_pm12;
        break;
    case 13:
        *old = g_plans[g_cur_planet].ships[4];
        *max = g_pm13;
        break;
    case 14:
        *old = g_plans[g_cur_planet].ships[5];
        *max = g_pm14;
        break;
    case 15:
        *old = g_plans[g_cur_planet].ship_tech;
        *max = g_pm15;
        break;
    case 16:
        *old = g_plans[g_cur_planet].nav_tech;
        *max = g_pm16;
        break;
    case 17:
        *old = g_plans[g_cur_planet].ind_tech;
        *max = g_pm17;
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
    int t, tech0, u5;
    WINDOW *ws;
    register int row;
    int u3, u2, u1;

    if (g_plan_shown) {
        win_current(&ws);
        win_select(g_planwin);
        tech0 = g_players[g_planets[pl].owner].tech_ship;
        row = 1;
        gotoxy(g_plan_xunits, row);
        if (g_pon01 > 0) {
            sprintf(g_tmp, "%3d", g_plans[pl].industry);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[0]);
        gotoxy(g_plan_xrps, row++);
        if (g_pon01 > 0) {
            sprintf(g_tmp, "%4d", g_plans[pl].industry * g_plans[pl].mult * g_costs[0]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[1]);
        gotoxy(g_plan_xunits, row);
        if (g_pon02 > 0) {
            sprintf(g_tmp, "%3d", g_plans[pl].social);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[0]);
        gotoxy(g_plan_xrps, row++);
        if (g_pon02 > 0) {
            sprintf(g_tmp, "%4d", g_plans[pl].social * g_plans[pl].mult * g_costs[29]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[1]);
        gotoxy(g_plan_xunits, row);
        if (g_pon03 > 0) {
            sprintf(g_tmp, "%3d", g_plans[pl].envir);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[0]);
        gotoxy(g_plan_xrps, row++);
        if (g_pon03 > 0) {
            sprintf(g_tmp, "%4d", g_plans[pl].envir * g_plans[pl].mult * g_costs[30]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[1]);
        gotoxy(g_plan_xunits, row);
        sprintf(g_tmp, "%3d", g_plans[pl].service);
        win_puts(g_tmp);
        t = plan_svcost(pl);
        gotoxy(g_plan_xrps, row++);
        sprintf(g_tmp, "%4d", g_plans[pl].service * t);
        win_puts(g_tmp);
        if (!g_advanced) {
            gotoxy(g_plan_xunits, row);
            if (g_pon05 > 0) {
                sprintf(g_tmp, "%3d", g_plans[pl].pdb_maint);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[0]);
            gotoxy(g_plan_xrps, row++);
            if (g_pon05 > 0) {
                sprintf(g_tmp, "%4d", g_costs[tech0 + 14] * g_plans[pl].pdb_maint * g_plans[pl].mult);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[1]);
        }
        gotoxy(g_plan_xunits, row);
        if (g_pon06 > 0) {
            sprintf(g_tmp, "%3d", g_plans[pl].pdb_new);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[0]);
        gotoxy(g_plan_xrps, row++);
        if (g_pon06 > 0) {
            sprintf(g_tmp, "%4d", g_costs[tech0 + 18] * g_plans[pl].pdb_new * g_plans[pl].mult);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[1]);
        if (g_advanced) {
            gotoxy(g_plan_xunits, row);
            if (g_pon07 > 0) {
                sprintf(g_tmp, "%3d", g_plans[pl].army_maint);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[0]);
            gotoxy(g_plan_xrps, row++);
            if (g_pon07 > 0) {
                sprintf(g_tmp, "%4d", g_plans[pl].army_maint * g_plans[pl].mult * g_costs[22]);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[1]);
            gotoxy(g_plan_xunits, row);
            if (g_pon08 > 0) {
                sprintf(g_tmp, "%3d", g_plans[pl].army_new);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[0]);
            gotoxy(g_plan_xrps, row++);
            if (g_pon08 > 0) {
                sprintf(g_tmp, "%4d", g_plans[pl].army_new * g_costs[23]);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[1]);
        }
        gotoxy(g_plan_xunits, row);
        if (g_pon09 > 0) {
            sprintf(g_tmp, "%3d", g_plans[pl].ships[0]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[0]);
        gotoxy(g_plan_xrps, row++);
        if (g_pon09 > 0) {
            sprintf(g_tmp, "%4d", g_plans[pl].ships[0] * g_costs[1]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[1]);
        if (!g_advanced) {
            gotoxy(g_plan_xunits, row);
            if (g_pon10 > 0) {
                sprintf(g_tmp, "%3d", g_plans[pl].ships[1]);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[0]);
            gotoxy(g_plan_xrps, row++);
            if (g_pon10 > 0) {
                sprintf(g_tmp, "%4d", g_plans[pl].ships[1] * g_plans[pl].mult * g_costs[24]);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[1]);
        }
        gotoxy(g_plan_xunits, row);
        if (g_pon11 > 0) {
            sprintf(g_tmp, "%3d", g_plans[pl].ships[2]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[0]);
        gotoxy(g_plan_xrps, row++);
        if (g_pon11 > 0) {
            sprintf(g_tmp, "%4d", g_plans[pl].ships[2] * g_plans[pl].mult * g_costs[25]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[1]);
        gotoxy(g_plan_xunits, row);
        if (g_pon12 > 0) {
            sprintf(g_tmp, "%3d", g_plans[pl].ships[3]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[0]);
        gotoxy(g_plan_xrps, row++);
        if (g_pon12 > 0) {
            sprintf(g_tmp, "%4d", g_plans[pl].ships[3] * g_plans[pl].mult * g_costs[26]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[1]);
        gotoxy(g_plan_xunits, row);
        if (g_pon13 > 0) {
            sprintf(g_tmp, "%3d", g_plans[pl].ships[4]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[0]);
        gotoxy(g_plan_xrps, row++);
        if (g_pon13 > 0) {
            sprintf(g_tmp, "%4d", g_plans[pl].ships[4] * g_plans[pl].mult * g_costs[27]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[1]);
        gotoxy(g_plan_xunits, row);
        if (g_pon14 > 0) {
            sprintf(g_tmp, "%3d", g_plans[pl].ships[5]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[0]);
        gotoxy(g_plan_xrps, row++);
        if (g_pon14 > 0) {
            sprintf(g_tmp, "%4d", g_plans[pl].ships[5] * g_plans[pl].mult * g_costs[28]);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[1]);
        gotoxy(g_plan_xunits, row);
        if (g_pon15 > 0) {
            sprintf(g_tmp, "%3d", g_plans[pl].ship_tech);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[0]);
        gotoxy(g_plan_xrps, row++);
        if (g_pon15 > 0) {
            sprintf(g_tmp, "%4d", g_plans[pl].ship_tech);
            win_puts(g_tmp);
        } else
            win_puts(g_blanks[1]);
        if (g_advanced) {
            gotoxy(g_plan_xunits, row);
            if (g_pon16 > 0) {
                sprintf(g_tmp, "%3d", g_plans[pl].nav_tech);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[0]);
            gotoxy(g_plan_xrps, row++);
            if (g_pon16 > 0) {
                sprintf(g_tmp, "%4d", g_plans[pl].nav_tech);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[1]);
            gotoxy(g_plan_xunits, row);
            if (g_pon17 > 0) {
                sprintf(g_tmp, "%3d", g_plans[pl].ind_tech);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[0]);
            gotoxy(g_plan_xrps, row++);
            if (g_pon17 > 0) {
                sprintf(g_tmp, "%4d", g_plans[pl].ind_tech);
                win_puts(g_tmp);
            } else
                win_puts(g_blanks[1]);
        }
        win_select(ws);
    }
}

/* 1420:15AD -- draw the limit of each field */
void plan_limits(pl)
int pl;
{
    int u4, u3, u2, u1;
    register int rowv;
    WINDOW *wp;

    if (g_plan_shown) {
        win_current(&wp);
        win_select(g_planwin);
        rowv = 1;
        gotoxy(g_plan_xmax, rowv++);
        sprintf(g_tmp, "(%3d)", g_pm01);
        win_puts(g_tmp);
        gotoxy(g_plan_xmax, rowv++);
        sprintf(g_tmp, "(%3d)", g_pm02);
        win_puts(g_tmp);
        gotoxy(g_plan_xmax, rowv++);
        sprintf(g_tmp, "(%3d)", g_pm03);
        win_puts(g_tmp);
        gotoxy(g_plan_xmax, rowv++);
        sprintf(g_tmp, "(%3d)", g_pm04);
        win_puts(g_tmp);
        if (!g_advanced) {
            gotoxy(g_plan_xmax, rowv++);
            sprintf(g_tmp, "(%3d)", g_pm05);
            win_puts(g_tmp);
        }
        gotoxy(g_plan_xmax, rowv++);
        sprintf(g_tmp, "(%3d)", g_pm06);
        win_puts(g_tmp);
        if (g_advanced) {
            gotoxy(g_plan_xmax, rowv++);
            sprintf(g_tmp, "(%3d)", g_pm07);
            win_puts(g_tmp);
            gotoxy(g_plan_xmax, rowv++);
            sprintf(g_tmp, "(%3d)", g_pm08);
            win_puts(g_tmp);
        }
        gotoxy(g_plan_xmax, rowv++);
        sprintf(g_tmp, "(%3d)", g_pm09);
        win_puts(g_tmp);
        if (!g_advanced) {
            gotoxy(g_plan_xmax, rowv++);
            sprintf(g_tmp, "(%3d)", g_pm10);
            win_puts(g_tmp);
        }
        gotoxy(g_plan_xmax, rowv++);
        sprintf(g_tmp, "(%3d)", g_pm11);
        win_puts(g_tmp);
        gotoxy(g_plan_xmax, rowv++);
        sprintf(g_tmp, "(%3d)", g_pm12);
        win_puts(g_tmp);
        gotoxy(g_plan_xmax, rowv++);
        sprintf(g_tmp, "(%3d)", g_pm13);
        win_puts(g_tmp);
        gotoxy(g_plan_xmax, rowv++);
        sprintf(g_tmp, "(%3d)", g_pm14);
        win_puts(g_tmp);
        gotoxy(g_plan_xmax, rowv++);
        sprintf(g_tmp, "(%3d)", g_pm15);
        win_puts(g_tmp);
        if (g_advanced) {
            gotoxy(g_plan_xmax, rowv++);
            sprintf(g_tmp, "(%3d)", g_pm16);
            win_puts(g_tmp);
            gotoxy(g_plan_xmax, rowv);
            sprintf(g_tmp, "(%3d)", g_pm17);
            win_puts(g_tmp);
        }
        win_select(wp);
    }
}

/* 1420:1917 -- the row labels and column headings */
void plan_labels()
{
    int u60;
    WINDOW *w;
    int u4, u3, u2;
    register int rowx;

    win_current(&w);
    win_select(g_planwin);
    rowx = 0;
    gotoxy(g_plan_xmax, rowx);
    win_puts("Max");
    gotoxy(g_plan_xunits, rowx++);
    win_puts("Units/RPs");
    gotoxy(1, rowx++);
    win_puts("Industry ");
    gotoxy(1, rowx++);
    win_puts("Social Env ");
    gotoxy(1, rowx++);
    win_puts("Planet Env ");
    gotoxy(1, rowx++);
    win_puts("Service Pop ");
    if (!g_advanced) {
        gotoxy(1, rowx++);
        win_puts("PDB Maint ");
    }
    gotoxy(1, rowx++);
    win_puts("PDB New ");
    if (g_advanced) {
        gotoxy(1, rowx++);
        win_puts("Army Maint ");
        gotoxy(1, rowx++);
        win_puts("Army New ");
    }
    gotoxy(1, rowx++);
    win_puts("Colonists ");
    if (!g_advanced) {
        gotoxy(1, rowx++);
        win_puts("Scouts ");
    }
    gotoxy(1, rowx++);
    win_puts("Mark 1 ");
    gotoxy(1, rowx++);
    win_puts("Mark 2 ");
    gotoxy(1, rowx++);
    win_puts("Mark 3 ");
    gotoxy(1, rowx++);
    win_puts("Mark 4 ");
    gotoxy(1, rowx++);
    win_puts("Ship Tech ");
    if (g_advanced) {
        gotoxy(1, rowx++);
        win_puts("Nav Tech ");
        gotoxy(1, rowx++);
        win_puts("Ind Tech ");
    }
    win_select(w);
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
    int hgt0, wdt, old;
    WINDOW *wp;

    win_select(wp);
    old = g_page;
    g_plan_xmax = str_len(" Service Pop ");
    g_plan_xunits = str_len("(999) ") + g_plan_xmax;
    g_plan_xrps = str_len("999 ") + g_plan_xunits;
    g_plan_xtech = str_len("999 ") + g_plan_xrps;
    wdt = 78;
    hgt0 = 20;
    win_select(g_prodwin = g_planwin = win_create(&g_planwin_s, 0, 0, 0, 0, wdt, hgt0, wdt, hgt0, 0, 31, 1,
                                             "Prod Orders", 1, (WINDOW *)-1));
    item_add(g_planwin, 2, hgt0 - 1, "Advice", 0x2100);
    item_add(g_planwin, 9, hgt0 - 1, "Next Planet", 0x2100);
    item_add(g_planwin, 0x15, hgt0 - 1, "Prev Planet", 0x2100);
    item_add(g_planwin, 0x21, hgt0 - 1, "End Production", 0x2100);
    g_page = 1;
    win_drawitems(g_planwin);
    g_page = old;
    plan_labels();
    win_select(wp);
}

/* 1420:1CD6 -- open the production window on planet pl */
void plan_select(pl)
int pl;
{
    int oldw;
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
    oldw = g_cmdbar->attr;
    g_cmdbar->attr = 15;
    sprintf(g_tmp, "Turn %3d", g_turn);
    win_puts(g_tmp);
    g_cmdbar->attr = oldw;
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
    int u20, i, pop, fl0, uv, tl, p;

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
        tl = g_players[g_planets[pl].owner].tech_i;
        if (tl == 3)
            tl++;
        g_plans[pl].rp_avail += tl * g_plans[pl].rp_avail / 4;
    }
    plan_calc(pl);
    plan_set(4, 0, g_pm04);
    plan_set(5, 0, g_pm05);
    plan_set(7, 0, g_pm07);
    g_planets[pl].planned = 1;
}

/* 1420:20B8 -- the buttons of the production window: Advice, Next and
 * Prev Planet, End Production.  Returns 0 when production has ended. */
int plan_button(ev)
int ev;
{
    int pl2, n2, r, dir0, ks, found;

    ks = win_getkey(g_planwin, ev);
    if (ks < 0)
        return 1;
    r = 1;
    if (ks == 1 || ks == 2) {
        if (ks == 1)
            dir0 = -1;
        else
            dir0 = 1;
        pl2 = g_cur_planet;
        found = 0;
        for (n2 = 0; n2 < 108 && !found; n2++) {
            pl2 += dir0;
            if (pl2 < 0)
                pl2 = 107;
            else if (pl2 >= 108)
                pl2 = 0;
            if (g_planets[pl2].owner == g_cur_player) {
                if (g_planets[g_cur_planet].star != g_planets[pl2].star)
                    g_cur_star = g_planets[pl2].star;
                plan_select(pl2);
                plan_rpshow();
                found = 1;
            }
        }
    } else if (ks == 3) {
        sfx_warble();
        plan_end();
        sfx_hook_033C();
        plan_endturn(g_cur_player);
        r = 0;
        ev_push(3, 0, -1);
    } else {
        plan_key(13);
        ai_produce(g_cur_planet);
        plan_limits(g_cur_planet);
        plan_draw(g_cur_planet);
        plan_key(-1);
        plan_rpshow();
    }
    return r;
}

/* 1420:2207 -- end of a player's production: carry out every planet's
 * orders, then raise tech levels whose RP thresholds are reached */
void plan_endturn(player)
int player;
{
    int u, t;

    for (g_cur_planet = 1; g_cur_planet < 108; g_cur_planet++)
        if (g_planets[g_cur_planet].pop_cur > 0 && g_planets[g_cur_planet].owner == player) {
            if (!g_planets[g_cur_planet].planned)
                plan_init(g_cur_planet);
            plan_produce(g_cur_planet);
        }
    g_nav_up = 0;
    for (t = 0; t < 4; t++) {
        if (g_costs[t + 2] <= g_players[player].ship_rps)
            g_players[player].tech_ship = t;
        if (g_advanced) {
            if (g_costs[t + 6] <= g_players[g_cur_player].nav_rps && t > g_players[g_cur_player].tech_r) {
                g_nav_up = 1;
                g_players[g_cur_player].tech_r = t;
            }
            if (g_costs[t + 10] <= g_players[g_cur_player].ind_rps)
                g_players[g_cur_player].tech_i = t;
        }
    }
}

/* 1420:233A -- a planet's turn: environment drifts, population grows
 * or shrinks, and riots, rebellions, quakes, pollution and plague
 * (PLANET.event 1-5) start, run and end */
void planet_turn(pl)
int pl;
{
    int nv, growth, r;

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
            nv = g_planets[pl].soc_env * 4 / 40 - 4;
            if (nv < 0) {
                r = -nv;
                nv += rnd(r);
            } else if (nv > 1) {
                r = nv / 2;
                nv -= rnd(r);
            }
            growth += nv;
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
            nv = 0;
        else if (g_players[g_planets[pl].owner].level == 1)
            nv = 25;
        else
            nv = 50;
        if (rnd(100) <= nv) {
            g_planets[pl].event = 1;
            nv = (g_planets[pl].pop_cur - g_plans[pl].service) / 8 + 1;
            if (rnd(33) < nv)
                g_planets[pl].industry = 0;
            else {
                g_planets[pl].industry -= nv / 2 + 1;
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
            nv = g_planets[pl].pop_cur - g_planets[pl].armies * 4;
            nv = rnd(nv / 4) + nv / 4 + 1;
cse2:
            g_planets[pl].armies -= nv;
            if (g_planets[pl].armies < 1) {
                g_planets[pl].armies = 0;
                g_planets[pl].owner = g_planets[pl].orig_owner;
                g_planets[pl].event = 0;
            }
            if (g_planets[pl].pdbs > g_planets[pl].armies * 2)
                g_planets[pl].pdbs = g_planets[pl].armies * 2;
        } else if (!g_advanced && g_planets[pl].pdbs * 2 < g_planets[pl].pop_cur) {
            g_planets[pl].event = 2;
            nv = g_planets[pl].pop_cur - g_planets[pl].pdbs * 2;
            nv = rnd(nv / 4) + nv / 4 + 1;
            g_planets[pl].pdbs -= nv;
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
    int techv, i0, budget, avail, nt, sum, cap, itx, st;

    if (g_plans[pl].interdicted)
        budget = g_plans[pl].rp_avail;
    else {
        if (g_players[g_cur_player].rps > 25000)
            cap = 25000;
        else
            cap = g_players[g_cur_player].rps;
        budget = g_plans[pl].rp_avail + cap;
    }
    techv = g_players[g_planets[pl].owner].tech_ship;
    if (g_advanced) {
        sum = g_plans[pl].ships[0] + g_plans[pl].ships[2] + g_plans[pl].ships[3]
            + g_plans[pl].ships[4] + g_plans[pl].ships[5];
        avail = g_planets[pl].industry / 8 - sum;
    } else {
        sum = g_plans[pl].ships[2] + g_plans[pl].ships[3] + g_plans[pl].ships[4]
            + g_plans[pl].ships[5];
        avail = g_planets[pl].industry - sum;
    }
    g_pm01 = g_planets[pl].ind_max - g_planets[pl].industry;
    if (g_advanced && g_pm01 > g_planets[pl].pop_cur / 2)
        g_pm01 = g_planets[pl].pop_cur / 2;
    g_pon01 = g_pm01;
    if (g_pm01 > budget / (g_plans[pl].mult * g_costs[0]) + g_plans[pl].industry)
        g_pm01 = budget / (g_plans[pl].mult * g_costs[0]) + g_plans[pl].industry;
    g_pon02 = 100 - g_planets[pl].soc_env;
    g_pm02 = budget / (g_plans[pl].mult * g_costs[29]) + g_plans[pl].social;
    if (g_pm02 > g_pon02)
        g_pm02 = g_pon02;
    if (g_pm02 > 100 / (g_plans[pl].mult * g_costs[29]))
        g_pm02 = 100 / (g_plans[pl].mult * g_costs[29]);
    g_pon03 = 100 - g_planets[pl].planet_env;
    g_pm03 = budget / (g_plans[pl].mult * g_costs[30]) + g_plans[pl].envir;
    if (g_pm03 > g_pon03)
        g_pm03 = g_pon03;
    if (g_pm03 > 100 / (g_plans[pl].mult * g_costs[30]))
        g_pm03 = 100 / (g_plans[pl].mult * g_costs[30]);
    g_pm04 = g_planets[pl].pop_cur;
    if (budget / plan_svcost(pl) + g_plans[pl].service < g_pm04)
        g_pm04 = budget / plan_svcost(pl) + g_plans[pl].service;
    if (g_advanced) {
        g_pm05 = 0;
        g_pon05 = 0;
    } else {
        g_pm05 = g_planets[pl].pdbs;
        g_pon05 = g_pm05;
        if (g_pm05 > budget / g_costs[techv + 14] + g_plans[pl].pdb_maint)
            g_pm05 = budget / g_costs[techv + 14] + g_plans[pl].pdb_maint;
    }
    if (g_advanced) {
        g_pm06 = g_planets[pl].industry / 8;
        if (g_pm06 > g_planets[pl].armies * 2 - g_planets[pl].pdbs)
            g_pm06 = g_planets[pl].armies * 2 - g_planets[pl].pdbs;
        if (g_pm06 < 0)
            g_pm06 = 0;
    } else if (g_planets[pl].owner == g_planets[pl].orig_owner) {
        g_pm06 = 50 - g_planets[pl].pdbs;
        if (g_pm06 > 5)
            g_pm06 = 5;
        else if (g_pm06 < 0)
            g_pm06 = 0;
    } else
        g_pm06 = 0;
    g_pon06 = g_pm06;
    if (g_pm06 > budget / (g_costs[techv + 18] * g_plans[pl].mult) + g_plans[pl].pdb_new)
        g_pm06 = budget / (g_costs[techv + 18] * g_plans[pl].mult) + g_plans[pl].pdb_new;
    if (g_advanced) {
        if (g_planets[pl].owner != g_planets[pl].orig_owner)
            g_pm09 = 0;
        else {
            g_pm09 = g_planets[pl].pop_cur / 8 - g_plans[pl].army_new;
            if (g_pm09 > g_plans[pl].ships[0] + avail)
                g_pm09 = g_plans[pl].ships[0] + avail;
        }
    } else {
        g_pm09 = g_planets[pl].pop_cur / 4;
        if (g_planets[pl].pop_cur > g_planets[pl].pop_max)
            g_pm09 = g_planets[pl].pop_max / 4 + g_planets[pl].pop_cur - g_planets[pl].pop_max;
        if (g_planets[pl].owner != g_planets[pl].orig_owner && g_pm09 > 5)
            g_pm09 = 5;
    }
    if (g_stars[g_planets[pl].star].nova == 1)
        g_pm09 = g_planets[pl].pop_cur - 1;
    g_pon09 = g_pm09;
    if (g_pm09 > g_plans[pl].ships[0] + budget / g_costs[1])
        g_pm09 = g_plans[pl].ships[0] + budget / g_costs[1];
    else if (g_pm09 < 0)
        g_pm09 = 0;
    g_pm07 = g_planets[pl].armies;
    g_pon07 = g_pm07;
    if (g_pm07 > budget / (g_plans[pl].mult * g_costs[22]) + g_plans[pl].army_maint)
        g_pm07 = budget / (g_plans[pl].mult * g_costs[22]) + g_plans[pl].army_maint;
    g_pon08 = 0;
    if (g_advanced) {
        if (g_planets[pl].owner != g_planets[pl].orig_owner)
            g_pm08 = 0;
        else {
            g_pm08 = g_planets[pl].pop_cur / 8 - g_plans[pl].ships[0];
            g_pon08 = g_pm08;
            if (g_pm08 > budget / g_costs[23] + g_plans[pl].army_new)
                g_pm08 = budget / g_costs[23] + g_plans[pl].army_new;
            if (g_pm08 < 0)
                g_pm08 = 0;
        }
    } else
        g_pm08 = 0;
    if (g_advanced) {
        g_pm10 = 0;
        g_pon10 = 0;
    } else {
        g_pm10 = 5;
        g_pon10 = 5;
        if (g_plans[pl].ships[1] + budget / g_costs[24] < 5)
            g_pm10 = g_plans[pl].ships[1] + budget / g_costs[24];
    }
    if (g_pm10 < 0)
        g_pm10 = 0;
    g_pm11 = budget / (g_plans[pl].mult * g_costs[25]) + g_plans[pl].ships[2];
    if (g_pm11 > g_plans[pl].ships[2] + avail)
        g_pm11 = g_plans[pl].ships[2] + avail;
    if (g_pm11 < 0)
        g_pm11 = 0;
    g_pon11 = g_pm11;
    if (techv > 0) {
        g_pm12 = budget / (g_plans[pl].mult * g_costs[26]) + g_plans[pl].ships[3];
        if (g_pm12 > g_plans[pl].ships[3] + avail)
            g_pm12 = g_plans[pl].ships[3] + avail;
        if (g_pm12 < 0)
            g_pm12 = 0;
    } else
        g_pm12 = 0;
    g_pon12 = g_pm12;
    if (techv > 1) {
        g_pm13 = budget / (g_plans[pl].mult * g_costs[27]) + g_plans[pl].ships[4];
        if (g_pm13 > g_plans[pl].ships[4] + avail)
            g_pm13 = g_plans[pl].ships[4] + avail;
        if (g_pm13 < 0)
            g_pm13 = 0;
    } else
        g_pm13 = 0;
    g_pon13 = g_pm13;
    if (techv > 2) {
        g_pm14 = budget / (g_plans[pl].mult * g_costs[28]) + g_plans[pl].ships[5];
        if (g_pm14 > g_plans[pl].ships[5] + avail)
            g_pm14 = g_plans[pl].ships[5] + avail;
        if (g_pm14 < 0)
            g_pm14 = 0;
    } else
        g_pm14 = 0;
    g_pon14 = g_pm14;
    st = 0;
    nt = 0;
    itx = 0;
    for (i0 = 1; i0 < 108; i0++)
        if (g_planets[pl].owner == g_planets[i0].owner && g_planets[i0].planned) {
            st += g_plans[i0].ship_tech;
            nt += g_plans[i0].nav_tech;
            itx += g_plans[i0].ind_tech;
        }
    g_pon15 = 0;
    if (g_players[g_cur_player].tech_ship > 2)
        g_pm15 = 0;
    else {
        g_pm15 = g_costs[5] - g_players[g_planets[pl].owner].ship_rps + g_plans[pl].ship_tech - st;
        g_pon15 = g_pm15;
        if (g_pm15 > budget / g_plans[pl].mult + g_plans[pl].ship_tech)
            g_pm15 = budget / g_plans[pl].mult + g_plans[pl].ship_tech;
        if (g_pm15 > 100)
            g_pm15 = 100;
    }
    g_pon16 = 0;
    g_pon17 = 0;
    if (g_advanced) {
        if (g_players[g_cur_player].tech_r > 2)
            g_pm16 = 0;
        else {
            g_pm16 = g_costs[9] - g_players[g_planets[pl].owner].nav_rps + g_plans[pl].nav_tech - nt;
            g_pon16 = g_pm16;
            if (g_pm16 > budget / g_plans[pl].mult + g_plans[pl].nav_tech)
                g_pm16 = budget / g_plans[pl].mult + g_plans[pl].nav_tech;
            if (g_pm16 > 100)
                g_pm16 = 100;
        }
        if (g_players[g_cur_player].tech_i > 2)
            g_pm17 = 0;
        else {
            g_pm17 = g_costs[13] - g_players[g_planets[pl].owner].ind_rps + g_plans[pl].ind_tech - itx;
            g_pon17 = g_pm17;
            if (g_pm17 > budget / g_plans[pl].mult + g_plans[pl].ind_tech)
                g_pm17 = budget / g_plans[pl].mult + g_plans[pl].ind_tech;
            if (g_pm17 > 100)
                g_pm17 = 100;
            if (g_plans[pl].mult == 2)
                g_pm17 = 0;
        }
    } else {
        g_pm16 = 0;
        g_pm17 = 0;
    }
}

/* 1420:37EA -- End Production only once every planet has been seen,
 * Next/Prev Planet only with more than one planet */
void plan_buttons()
{
    int fl2, i, n;

    n = 0;
    fl2 = 0x2100;
    for (i = 0; i < 108; i++)
        if (g_planets[i].owner == g_cur_player) {
            n++;
            if (!g_planets[i].planned)
                fl2 = 0x2000;
        }
    item_setflags(g_prodwin, 3, fl2);
    if (n > 1)
        fl2 = 0x2100;
    else
        fl2 = 0x2000;
    item_setflags(g_prodwin, 2, fl2);
    item_setflags(g_prodwin, 1, fl2);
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
    int c;

    if (g_advanced && g_plans[pl].mult != 2) {
        if (g_planets[pl].soc_env > 90)
            c = 4;
        else if (g_planets[pl].soc_env > 75)
            c = 3;
        else if (g_planets[pl].soc_env > 60)
            c = 2;
        else
            c = 1;
    } else
        c = 1;
    if (g_players[g_planets[pl].owner].level < 3 && c > 1)
        c--;
    return c;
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
    WINDOW *w;
    int row;

    win_current(&w);
    win_select(g_prodwin);
    sfx_hook_032E(1);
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
    win_select(w);
}

/* 1420:3B7B -- the RP summary: planet name, global and planet RPs, GPP
 * and, per tech, the RPs spent, the level and the RPs needed for the
 * next level */
void plan_rpshow()
{
    int u16x, nt0, u14, gpp, v, u11p;
    WINDOW *wx;
    int u9x, u8, u7, x2, itx, st, rowv;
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
    st = 0;
    nt0 = 0;
    itx = 0;
    for (i = 1; i < 108; i++)
        if (g_planets[g_cur_planet].owner == g_planets[i].owner && g_planets[i].planned) {
            st += g_plans[i].ship_tech;
            nt0 += g_plans[i].nav_tech;
            itx += g_plans[i].ind_tech;
        }
    win_current(&wx);
    win_select(g_prodwin);
    gotoxy(40, 0);
    win_pad((32 - str_len2(g_starnames[g_planets[g_cur_planet].star])) / 2 + 40);
    win_puts(g_starnames[g_planets[g_cur_planet].star]);
    win_pad(72);
    rowv = 13;
    x2 = 0x43;
    gotoxy(0x43, rowv++);
    if (g_plans[g_cur_planet].interdicted) {
        g_planwin->attr = g_attr_emph;
        win_puts("INTDCT");
        g_planwin->attr = 31;
    } else {
        sprintf(g_tmp, " %5d", g_players[g_cur_player].rps);
        win_puts(g_tmp);
    }
    win_pad(x2 + 6);
    gotoxy(x2, rowv++);
    sprintf(g_tmp, " %5d", g_plans[g_cur_planet].rp_avail);
    win_puts(g_tmp);
    gotoxy(x2, rowv++);
    sprintf(g_tmp, " %5d", gpp);
    win_puts(g_tmp);
    rowv = 13;
    gotoxy(g_plan_xtech, rowv++);
    sprintf(g_tmp, " %4d", g_players[g_cur_player].ship_rps + st);
    win_puts(g_tmp);
    lev = g_players[g_cur_player].tech_ship;
    goto t1;
    do {
        if (g_players[g_cur_player].ship_rps + st < g_costs[lev + 3])
            break;
        lev++;
    t1:;
    } while (lev < 3);
    sprintf(g_tmp, " (%1d)", lev + 1);
    win_puts(g_tmp);
    win_puts(lev < 3 ? (sprintf(g_tmp, " %4d", g_costs[lev + 3]), g_tmp) : "      ");
    if (g_advanced) {
        gotoxy(g_plan_xtech, rowv++);
        sprintf(g_tmp, " %4d", g_players[g_cur_player].nav_rps + nt0);
        win_puts(g_tmp);
        lev = g_players[g_cur_player].tech_r;
        goto t2;
        do {
            if (g_players[g_cur_player].nav_rps + nt0 < g_costs[lev + 7])
                break;
            lev++;
        t2:;
        } while (lev < 3);
        sprintf(g_tmp, " (%1d)", lev + 1);
        win_puts(g_tmp);
        win_puts(lev < 3 ? (sprintf(g_tmp, " %4d", g_costs[lev + 7]), g_tmp) : "      ");
        gotoxy(g_plan_xtech, rowv++);
        sprintf(g_tmp, " %4d", g_players[g_cur_player].ind_rps + itx);
        win_puts(g_tmp);
        lev = g_players[g_cur_player].tech_i;
        goto t3;
        do {
            if (g_players[g_cur_player].ind_rps + itx < g_costs[lev + 11])
                break;
            lev++;
        t3:;
        } while (lev < 3);
        sprintf(g_tmp, " (%1d)", lev + 1);
        win_puts(g_tmp);
        win_puts(lev < 3 ? (sprintf(g_tmp, " %4d", g_costs[lev + 11]), g_tmp) : "      ");
    }
    win_select(wx);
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
