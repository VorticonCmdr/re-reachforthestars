/*
 * newgame.c -- a new game: the set-up screen, options, production
 * costs, the galaxy (standard or random map), planets and home worlds
 * (code segment 0720)
 *
 * Reconstructed from RFTS.EXE v3.01, image 0x07201-0x09B76.
 */

#include "rfts.h"

/* Globals defined by this module. MSC's reuse of temporaries in game_new
 * and vp_edit depends on how many globals the module has defined before
 * them.
 * Which globals the original module defined is not known; these are
 * ones its own code does not use (defining a global the code uses does
 * not have the same effect). */
int     g_typed_len;    /* DGROUP:2D92 */
int     g_yinc;         /* DGROUP:2D96 */
int     g_plan_max;     /* DGROUP:2D98 */
int     g_tasksel;      /* DGROUP:2DA8 */
int     g_cpdn;        /* DGROUP:2DAC */
int     g_msoc;         /* DGROUP:2DE4 */
int     g_msct;         /* DGROUP:2E62 */
int     g_mitc;         /* DGROUP:2E68 */
int     g_ftop;         /* DGROUP:2F0E */
int     g_msvc;         /* DGROUP:2F10 */

/* DGROUP:08C4 -- star positions of the standard map (row, column) */
int g_star_pos[54][2] = {
    {0, 0}, {14, 2}, {5, 3}, {9, 4}, {13, 5}, {17, 5}, {21, 5}, {2, 6},
    {6, 6}, {11, 6}, {5, 9}, {9, 9}, {14, 10}, {18, 10}, {3, 12}, {11, 12},
    {14, 12}, {8, 13}, {16, 13}, {18, 14}, {1, 15}, {4, 16}, {12, 16}, {14, 16},
    {7, 17}, {0, 18}, {10, 18}, {11, 19}, {16, 19}, {0, 20}, {8, 20}, {5, 21},
    {13, 21}, {4, 22}, {21, 23}, {18, 24}, {1, 25}, {0, 26}, {4, 26}, {10, 26},
    {14, 26}, {7, 27}, {21, 27}, {13, 29}, {15, 29}, {4, 30}, {6, 30}, {11, 30},
    {20, 30}, {17, 31}, {21, 31}, {2, 32}, {10, 32}, {13, 32}
};

/* DGROUP:099C -- spectral class of each star */
int g_starclass[54] = {
    0, 0, 0, 3, 3, 4, 4, 4, 2, 1, 4, 1, 1, 1, 2, 2, 0, 3,
    4, 2, 1, 4, 1, 3, 1, 0, 3, 3, 4, 2, 2, 2, 2, 1, 0, 3,
    1, 0, 2, 2, 2, 1, 2, 2, 3, 1, 1, 2, 1, 2, 2, 4, 0, 1
};

/* DGROUP:0A08 -- nebula hexes (row, column) */
int g_neb[35][2] = {
    {19, 8}, {18, 8}, {17, 8}, {16, 9}, {16, 10}, {12, 13}, {12, 14}, {11, 14},
    {10, 15}, {10, 16}, {16, 15}, {16, 16}, {15, 17}, {15, 18}, {14, 18}, {6, 16},
    {5, 17}, {5, 18}, {4, 18}, {3, 19}, {13, 20}, {12, 20}, {11, 21}, {10, 21},
    {10, 22}, {17, 21}, {17, 22}, {16, 22}, {15, 23}, {15, 24}, {6, 23}, {6, 24},
    {6, 25}, {6, 26}, {5, 27}
};

/* DGROUP:0A94 -- grid code of each nebula hex, minus 54 */
int g_nebtype[35] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1
};

/* DGROUP:0ADA -- per spectral class: d100 limits for planet classes 0, 1, 2 */
int g_classprob[5][3] = {
    {7, 26, 63}, {13, 44, 63}, {55, 68, 81}, {19, 44, 57}, {0, 13, 50}
};

/* DGROUP:0AF8 -- new planets by class: population, industry and environment
 * bases (0AF8, 0B00, 0B08), plus five times a d(n) of 0B10, 0B18, 0B20 */
int g_nppop[4] = {65, 35, 5, 5};
int g_npind[4] = {20, 20, 20, 20};
int g_npenv[4] = {50, 25, 5, 0};
int g_nppopd[4] = {7, 9, 9, 5};
int g_npindd[4] = {8, 10, 11, 15};
int g_npenvd[4] = {10, 11, 10, 4};

/* DGROUP:0B28 -- production costs: standard game (0B28-0B38), option 10 (0B40-0B60) */
int g_shp_s[4] = {0, 400, 1000, 2000};
int g_pdm_s[4] = {1, 2, 2, 2};
int g_pdc_s[4] = {4, 8, 16, 16};
int g_shp_a[4] = {0, 700, 2000, 5000};
int g_nav_a[4] = {0, 400, 1500, 4000};
int g_ind_a[4] = {0, 500, 1800, 6500};
int g_pdm_a[4] = {0, 0, 0, 0};
int g_pdc_a[4] = {50, 50, 50, 50};

/* DGROUP:0B68 -- title picture per display adapter */
char *g_pcx[7] = {
    "EGA.PCX", "CGA.PCX", "HGC.PCX", "CGA.PCX", "CGA.PCX", "CGA.PCX", "EGA.PCX"
};
unsigned char g_pcx_mode[7] = { 7, 1, 2, 1, 1, 1, 7 };      /* DGROUP:0B76 */

/* Uninitialised globals used only here. MSC 4.0 makes them communal
 * variables (COMDEF), so they don't appear in _DATA. */
WINDOW  g_costwin_s;            /* DGROUP:1FD8 Production Costs window */
WINDOW  g_movewin_s;            /* DGROUP:2962 Movement Points window */
WINDOW  g_vpmwin_s;             /* DGROUP:299A Victory Point Multipliers window */
WINDOW  g_selwin_s;             /* DGROUP:2CF8 Player Select window */
int     g_vpm_ok;       /* DGROUP:328E Victory Point Multipliers built */
WINDOW *g_vpmwin;       /* DGROUP:3292 Victory Point Multipliers */
WINDOW  g_paramwin_s;           /* DGROUP:4548 Change Param window */
int     g_quit;         /* DGROUP:5802 set: leave the set-up screen */
int     g_sel_ok;       /* DGROUP:58C2 Player Select built */
WINDOW *g_pmenu;        /* DGROUP:58D6 Change Param menu */
int     g_nextpl;       /* DGROUP:58DA next free planet slot */
WINDOW *g_selwin;       /* DGROUP:5B04 Player Select */
int     g_5B08;                 /* DGROUP:5B08 set by the set-up screen */
int     g_hr_sv;                /* DGROUP:295C g_hires saved by pcx_show, restored by pcx_done */
int     g_col_sv;               /* DGROUP:5102 screen columns saved by pcx_show */


/* 0720:0001 -- resets stars, players, planets, fleets and the map grid
 * for a new game */
void game_new()
{
    int i0, j;

    g_game_over = 0;
    point_set(&g_map_y0, 0, 0);
    point_set(&g_drawn_y0, 0, 0);
    point_set(&g_cursor_row, g_map_cols / 2, g_map_rows / 2);
    for (i0 = 0; i0 < 54; i0++) {
        g_stars[i0].x = g_star_pos[i0][0];
        g_stars[i0].y = g_star_pos[i0][1];
        for (j = 1; j < 5; j++)
            g_stars[i0].seen[j] = 0;
        g_stars[i0].nova = 0;
    }
    for (i0 = 1; i0 < 5; i0++) {
        g_players[i0].level = 2;
        g_players[i0].rps = 200;
        g_players[i0].ship_rps = 0;
        g_players[i0].tech_ship = 0;
        g_players[i0].nav_rps = 0;
        g_players[i0].tech_r = 0;
        g_players[i0].ind_rps = 0;
        g_players[i0].tech_i = 0;
        g_players[i0].has_moved = 0;
        g_players[i0].develop = 0;
        g_players[i0].battles = 0;
        g_players[i0].destruct = 0;
        g_players[i0].conquest = 0;
        g_players[i0].w_dev = 2;
        g_players[i0].w_bat = 2;
        g_players[i0].w_des = 2;
        g_players[i0].w_con = 2;
    }
    g_players[1].level = 3;
    g_options[11] = 0;
    for (i0 = 0; i0 < 108; i0++) {
        g_planets[i0].owner = 0;
        g_planets[i0].orig_owner = 0;
        g_planets[i0].star = -1;
    }
    g_xeno[0].on = 0;
    g_xeno[1].on = 0;
    fleets_init();
    ai_init();
    for (i0 = 0; i0 < 34; i0++)
        for (j = 0; j < 23; j++)
            g_grid[i0][j] = -1;
    g_turn = 1;
    g_prod_turn = 1;
    g_ovw_check = 1;
}

/* 0720:0211 -- the set-up screen: players, levels and game length on the
 * map window, the File/Option/Start bar, then the galaxy is generated.
 * Large enough that MSC compiles it without optimisation. */
void setup_screen()
{
    ITEM *saveds;
    int nv, k;
    ITEM *cur_it;
    int j, row0, xbw, dx2, i;
    ITEM *next_item;
    int xav;
    ITEM *it0;
    int done;
    RECT area;

    g_5B08 = 1;
    g_init_rps = g_players[1].rps;
    g_have_savename = 0;
    g_idle_hook_on = 0;
    g_mapwin->shown = 0;
    gotoxy(0, g_scr_rows - 1);
    win_pad(40);
    g_mapwin->shown = 1;
    pcx_show();
    g_costwin_open = 0;
    g_movewin_open = 0;
    g_sel_ok = 0;
    g_vpm_ok = 0;
    g_optwin->view.bottom += 2;
    g_optwin->frame.bottom += 2;
    g_pmenu = win_create(&g_paramwin_s, 7, g_scr_rows - 7, 0, 0, 18, 4, 18, 4,
        0x1f, 3, 1, "Change Param", 0, -1);
    item_add(g_pmenu, 0, 0, "Production Costs", 0x2100);
    item_add(g_pmenu, 0, 1, "Victory Conditions", 0x2100);
    item_add(g_pmenu, 0, 2, "Movement Points", 0x2100);
    item_add(g_pmenu, 0, 3, "Optional Rules", 0x2100);
    win_drawitems(g_pmenu);
    win_unlink(g_pmenu);
    saveds = g_mapwin->items;
    g_mapwin->items = 0;
    g_mapwin->attr = 15;
    if (g_scr_cols > 50) {
        row0 = 1;
        dx2 = 40;
        xbw = 22;
    } else {
        row0 = 1;
        dx2 = 0;
        xbw = 24;
    }
    xav = 4;
    for (i = 1; i < 5; i++) {
        item_add(g_mapwin, xav, row0++, "", 0x500, g_names[i]);
        item_add(g_mapwin, xav, row0, "Human", (i == 1 ? 0x200 : 0) + i + 0x900);
        item_add(g_mapwin, xbw, row0++, "Beginner", i + 0x900);
        item_add(g_mapwin, xav, row0, "Experienced", i + 0x900);
        item_add(g_mapwin, xbw, row0++, "Veteran", (i != 1 ? 0x200 : 0) + i + 0x900);
        row0++;
        if (dx2) {
            if (i & 1) {
                row0 -= 4;
                xav += dx2;
                xbw += dx2;
            } else {
                xav -= dx2;
                xbw -= dx2;
            }
        }
    }
    if (g_game_len > 150)
        g_game_len = 40;
    item_add(g_mapwin, 28, row0++, "Game Length", 0x4100, g_game_len, 40, 150);
    item_add(g_mapwin, 1, g_scr_rows - 1, "File", 0x2100);
    item_add(g_mapwin, 7, g_scr_rows - 1, "Option", 0x2100);
    item_add(g_mapwin, 14, g_scr_rows - 1, "Start", 0x2100);
    if (g_scr_cols > 50) {
        if (g_card == 2)
            row0--;
        rect_set(&area, 0, 0, g_scr_cols, row0 + 2);
        nv = area.right * area.bottom * 2;
        for (j = 0; j < nv; g_mapwin->buf[j++] = 0, j++)
            ;                           /* the characters, not attributes */
        rect_clear(&area);
    }
    win_drawitems(g_mapwin);
    win_select(g_mapwin);
    item_setflags(g_filemenu, 0, 0x2000);
    item_setflags(g_filemenu, 1, 0x2000);
    item_setflags(g_filemenu, 3, 0x2000);
    g_restored = 0;
    done = 0;
    g_mapwin->btnmode = 0;
    g_mapwin->cur = g_mapwin->items;
    item_hilite(g_mapwin->cur, 1);
    while (!done) {
        item_setflags(g_pmenu, 1, g_options[11] ? 0x2100 : 0x2000);
        while (!poll_event(&k))
            ;
        if (k == 0x1b) {
            item_hilite(g_mapwin->cur, 0);
            if (g_mapwin->btnmode) {
                g_mapwin->cur = cur_it;
                g_mapwin->btnmode = 0;
                item_hilite(g_mapwin->cur, 1);
            } else {
                cur_it = g_mapwin->cur;
                g_mapwin->cur = 0;
                win_getkey(g_mapwin, -1);
            }
        } else {
            if (k >= 0x13b && k <= 0x143 && !g_mapwin->btnmode)
                cur_it = g_mapwin->cur;
            k = win_getkey(g_mapwin, k);
            switch (k) {
            case 0x15:                          /* File */
                menu_run(g_filemenu);
                player_items();
                g_mapwin->cur = cur_it;
                g_mapwin->btnmode = 0;
                item_hilite(g_mapwin->cur, 1);
                break;
            case 0x16:                          /* Option */
                menu_run(g_pmenu);
                g_mapwin->cur = cur_it;
                g_mapwin->btnmode = 0;
                item_hilite(g_mapwin->cur, 1);
                break;
            case 0x17:                          /* Start */
                done = 1;
                break;
            default:
                it0 = g_mapwin->items;
                for (i = 1; i < 5; i++) {
                    it0 = it0->next;
                    if (it0->flags & ITEM_TICK)
                        g_players[i].level = 3;
                    it0 = it0->next;
                    if (it0->flags & ITEM_TICK)
                        g_players[i].level = 0;
                    it0 = it0->next;
                    if (it0->flags & ITEM_TICK)
                        g_players[i].level = 1;
                    it0 = it0->next;
                    if (it0->flags & ITEM_TICK)
                        g_players[i].level = 2;
                    it0 = it0->next;
                }
                g_game_len = it0->value;
            }
        }
        if (g_quit)
            return;
    }
    if (done) {
        if (!g_restored) {
            if (g_options[11])
                for (j = 1; j < 5; j++)
                    if (g_players[j].level < 3) {
                        g_players[j].w_dev = rnd(3);
                        g_players[j].w_bat = rnd(3);
                        g_players[j].w_con = rnd(3);
                        if (g_players[j].w_bat + g_players[j].w_con + g_players[j].w_dev > 7)
                            g_players[j].w_con = 1;
                        else if (g_players[j].w_bat + g_players[j].w_con + g_players[j].w_dev < 4)
                            g_players[j].w_con = 3;
                        g_players[j].w_des = 8 - (g_players[j].w_bat + g_players[j].w_con
                            + g_players[j].w_dev);
                    }
            if (g_options[0])
                srand(23);
            if (g_options[5])
                stars_scatter();
            planets_make();
            if (g_options[6])
                homes_random();
            else
                homes_place();
        }
        win_free(g_pmenu);
        opt_items();
        win_drawitems(g_optwin);
        g_optwin->view.bottom -= 2;
        g_optwin->frame.bottom -= 2;
        g_show_fleets = 0;
        g_idle_hook_on = 1;
        grid_init();
        if (g_have_savename)
            item_setflags(g_filemenu, 0, 0x2100);
        item_setflags(g_filemenu, 1, 0x2100);
        item_setflags(g_filemenu, 3, 0x2100);
        win_select(g_mapwin);
        it0 = g_mapwin->items;
        while (it0) {
            next_item = it0->next;
            free(it0);
            it0 = next_item;
        }
        g_mapwin->items = saveds;
        pcx_done();
        rect_set(&area, g_map_cols * 2, 0, g_scr_cols, g_scr_rows);
        rect_clear(&area);
        gotoxy(0, g_scr_rows - 1);
        win_pad(40);
        win_drawitems(g_mapwin);
        win_select(g_mapwin);
        for (j = 0; j < 4; j++)
            g_curattr[j] = 0;
        map_draw_adv(0, 0);
        costs_window(0);
        win_drawitems(g_costwin);
        win_unlink(g_costwin);
        moves_window(0);
        win_drawitems(g_movewin);
        win_unlink(g_movewin);
        win_select(g_mapwin);
        plan_open();
        fleet_init();
        g_page1_on = 0;
        g_fullmap_1page = 0;
    }
}

/* 0720:0C77 -- sets the ticks of the Optional Rules dialog from
 * g_options; options 7 and 8 are greyed with option 10 */
void opt_items()
{
    ITEM *it;

    it = g_optwin->items;
    it->flags = (g_options[0] ? ITEM_TICK : 0) + 0x1100;
    it = it->next;
    it->flags = (g_options[1] ? ITEM_TICK : 0) + 0x1100;
    it = it->next;
    it->flags = (g_options[2] ? ITEM_TICK : 0) + 0x1100;
    it = it->next;
    it->flags = (g_options[3] ? ITEM_TICK : 0) + 0x1100;
    it = it->next;
    it->flags = (g_options[4] ? ITEM_TICK : 0) + 0x1100;
    it = it->next;
    it->flags = (g_options[5] ? ITEM_TICK : 0) + 0x1100;
    it = it->next;
    /* the cast makes C1 evaluate the left term first, as the original */
    it->flags = (g_options[6] ? ITEM_TICK : 0) + (unsigned)(g_advanced ? 0 : ITEM_BRIGHT) + 0x1000;
    it = it->next;
    it->flags = (g_options[7] ? ITEM_TICK : 0) + (unsigned)(g_advanced ? 0 : ITEM_BRIGHT) + 0x1000;
    it = it->next;
    it->flags = (g_options[8] ? ITEM_TICK : 0) + 0x1100;
    it = it->next;
    it->flags = (g_options[9] ? ITEM_TICK : 0) + 0x1100;
    it = it->next;
    it->flags = (g_advanced ? ITEM_TICK : 0) + 0x1100;
    it = it->next;
    it->flags = (g_options[11] ? ITEM_TICK : 0) + 0x1100;
}

/* 0720:0E2D -- fills the player rows of the set-up screen: name and a
 * tick for Human, Beginner, Experienced or Veteran */
void player_items()
{
    int p;
    ITEM *it;

    it = g_mapwin->items;
    p = 1;
    do {
        it->value = (int)g_names[p];
        it = it->next;
        it->flags = (g_players[p].level == 3 ? ITEM_TICK : 0) + p + 0x900;
        it = it->next;
        it->flags = (!g_players[p].level ? ITEM_TICK : 0) + p + 0x900;
        it = it->next;
        it->flags = (g_players[p].level == 1 ? ITEM_TICK : 0) + p + 0x900;
        it = it->next;
        it->flags = (g_players[p].level == 2 ? ITEM_TICK : 0) + p + 0x900;
        it = it->next;
    } while (++p < 5);
    it->flags = 0x4100;
    it->value = g_game_len;
    win_drawitems(g_mapwin);
}

/* 0720:0F4E -- adds planet g_nextpl of class klass at star s */
void planet_new(klass, s)
int klass, s;
{
    if (g_stars[s].first_planet == g_nextpl)
        g_planets[g_nextpl].num = rnd(4) - 1;
    else
        g_planets[g_nextpl].num = g_planets[g_nextpl - 1].num + rnd(3);
    g_planets[g_nextpl].star = s;
    g_planets[g_nextpl].klass = klass;
    g_planets[g_nextpl].event = 0;
    g_planets[g_nextpl].owner = 0;
    g_planets[g_nextpl].orig_owner = 0;
    g_planets[g_nextpl].pop_max = g_nppop[klass] + rnd(g_nppopd[klass]) * 5;
    g_planets[g_nextpl].ind_max = g_npind[klass] + rnd(g_npindd[klass]) * 5;
    g_planets[g_nextpl].planet_env = g_npenv[klass] + rnd(g_npenvd[klass]) * 5;
    g_planets[g_nextpl].pop_cur = 0;
    g_planets[g_nextpl].industry = 0;
    g_planets[g_nextpl].soc_env = 0;
    g_planets[g_nextpl].pdbs = 0;
    g_planets[g_nextpl].armies = 0;
    g_planets[g_nextpl].planned = 0;
    g_nextpl++;
}

/* 0720:109B -- places the four home worlds: a star with planets, at
 * least 6 hexes from the other homes and, with option 10, within 4 of
 * another star for computer players. The home planet becomes class 0
 * with fixed starting values; the star's other planets are emptied. */
void homes_place()
{
    int u2v, u1w, home_planet, j, ps, good, bonus2, home, close, roll;

    ps = 1;
    do {
        good = 0;
        do {
            good = 1;
            home = rnd(54) - 1;
            if (g_options[0] && ps == 2)
                home = 38;
            if (g_stars[home].nplanets == 0)
                good = 0;
            for (j = 1; j < ps; j++)
                if (star_dist(&g_stars[home], &g_stars[g_players[j].home]) < 6)
                    good = 0;
            if (g_advanced && g_players[ps].level < 3) {
                close = 0;
                for (j = 0; j < 54 && !close; j++)
                    if (j != home && star_dist(&g_stars[home], &g_stars[j]) < 4)
                        close = 1;
                if (!close)
                    good = 0;
            }
        } while (!good);
        if (g_stars[home].nplanets > 1) {
            for (home_planet = g_stars[home].first_planet + 1;
                    home_planet < g_stars[home].first_planet + g_stars[home].nplanets; home_planet++) {
                g_planets[home_planet].pop_max = 0;
                g_planets[home_planet].ind_max = 0;
                g_planets[home_planet].planet_env = 0;
            }
            g_stars[home].nplanets = 1;
        }
        home_planet = g_stars[home].first_planet;
        g_planets[home_planet].owner = ps;
        g_planets[home_planet].orig_owner = ps;
        g_planets[home_planet].klass = 0;
        roll = rnd(8);
        bonus2 = 10;
        if (roll == 1)
            bonus2 = 5;
        else if (roll == 8)
            bonus2 = 15;
        g_planets[home_planet].pop_max = bonus2 + 80;
        roll = rnd(8);
        if (roll == 1)
            bonus2 = 5;
        else if (roll == 8)
            bonus2 = 15;
        g_planets[home_planet].ind_max = bonus2 + 30;
        roll = rnd(8);
        if (roll == 1)
            bonus2 = 5;
        else if (roll == 8)
            bonus2 = 15;
        g_planets[home_planet].planet_env = bonus2 + 65;
        if (g_planets[home_planet].planet_env > 75)
            g_planets[home_planet].planet_env = 75;
        if (g_options[0] && ps == 1) {
            g_planets[home_planet].pop_max = 90;
            g_planets[home_planet].ind_max = 40;
            g_planets[home_planet].planet_env = 75;
        }
        g_planets[home_planet].pop_cur = 50;
        g_planets[home_planet].industry = 15;
        g_planets[home_planet].soc_env = 52;
        g_planets[home_planet].pdbs = 12;
        if (g_advanced)
            g_planets[home_planet].armies = 6;
        g_players[ps].home = home;
        g_stars[home].seen[ps] = 1;
    } while (++ps < 5);
}

/* 0720:1363 -- gives every star 0 to 3 planets, their classes drawn
 * by the star's spectral class (at most one class 0 and one class 1) */
void planets_make()
{
    int die, pclass, have_zero, s, k2, have_one;

    g_nextpl = 1;
    s = 0;
    do {
        g_stars[s].nplanets = (rnd(4) + rnd(4) - 1) / 2;
        if (g_stars[s].nplanets + g_nextpl > 108)
            g_stars[s].nplanets = 0;
        have_zero = 0;
        have_one = 0;
        if (g_stars[s].nplanets > 0)
            g_stars[s].first_planet = g_nextpl;
        for (k2 = 0; k2 < g_stars[s].nplanets; k2++) {
            die = rnd(100);
            pclass = 3;
            if (die <= g_classprob[g_starclass[s]][0])
                pclass = 0;
            else if (die <= g_classprob[g_starclass[s]][1])
                pclass = 1;
            else if (die <= g_classprob[g_starclass[s]][2])
                pclass = 2;
            if (pclass == 0) {
                if (have_zero)
                    pclass = 1;
                have_zero = 1;
            }
            if (pclass == 1) {
                if (have_one)
                    pclass = 2;
                have_one = 1;
            }
            planet_new(pclass, s);
        }
    } while (++s < 54);
}

/* 0720:14C6 -- random map: scatters the 54 stars, away from the
 * nebula hexes and at least 2 hexes apart */
void stars_scatter()
{
    int u2v, u1w, ss, kp, ok;     /* u1w, u2v unused */

    ss = 0;
    do {
        point_set(&g_stars[ss], rnd(34) - 1, rnd(22) - 1);
        ok = 0;
again:  /* a while (!ok) would have its first test threaded away */
        if (!ok) {
            ok = 1;
            for (kp = 0; kp < 35; kp++)
                if (point_eq(&g_stars[ss], g_neb[kp])) {
                    ok = 0;
                    g_stars[ss].y++;
                    if (g_stars[ss].y >= 34)
                        g_stars[ss].y = 0;
                }
            kp = 0;
next:
            if (kp >= ss)
                goto again;
            if (star_dist(&g_stars[ss], &g_stars[kp]) < 2) {
                ok = 0;
                g_stars[ss].y++;
                if (g_stars[ss].y >= 34) {
                    g_stars[ss].y = 0;
                    g_stars[ss].x++;
                    if (g_stars[ss].x >= 23)
                        g_stars[ss].x = 0;
                }
            }
            kp++;
            goto next;
        }
    } while (++ss < 54);
}

/* 0720:15D6 -- Optional Rules dialog callback: ticking option 10 greys
 * options 7 and 8 */
int opt_callback(w, flags)
WINDOW *w;
int flags;
{
    if ((flags & 0x7f) == 10)
        if (flags & ITEM_TICK) {
            item_setflags(w, 7, 0x1000);
            item_setflags(w, 6, 0x1000);
        } else {
            item_setflags(w, 7, 0x1100);
            item_setflags(w, 6, 0x1100);
        }
}

/* 0720:1632 -- the Optional Rules dialog */
void opt_dialog()
{
    int button, x2, x1;
    ITEM *it;

    opt_items();
    button = win_dialog(g_optwin, opt_callback, 0);
    if (button == 12) {
        it = g_optwin->items;
        g_options[0] = it->flags & ITEM_TICK ? 1 : 0;
        it = it->next;
        g_options[1] = it->flags & ITEM_TICK ? 1 : 0;
        it = it->next;
        g_options[2] = it->flags & ITEM_TICK ? 1 : 0;
        it = it->next;
        g_options[3] = it->flags & ITEM_TICK ? 1 : 0;
        it = it->next;
        g_options[4] = it->flags & ITEM_TICK ? 1 : 0;
        it = it->next;
        g_options[5] = it->flags & ITEM_TICK ? 1 : 0;
        it = it->next;
        g_options[6] = it->flags & ITEM_TICK ? 1 : 0;
        it = it->next;
        g_options[7] = it->flags & ITEM_TICK ? 1 : 0;
        it = it->next;
        g_options[8] = it->flags & ITEM_TICK ? 1 : 0;
        it = it->next;
        g_options[9] = it->flags & ITEM_TICK ? 1 : 0;
        it = it->next;
        g_advanced = it->flags & ITEM_TICK ? 1 : 0;
        it = it->next;
        g_options[11] = it->flags & ITEM_TICK ? 1 : 0;
        if (g_advanced)
            costs_opt10();
        else
            costs_std();
    }
}

/* 0720:17CC -- production costs of the standard game */
void costs_std()
{
    int k;

    g_costs[0] = 10;
    g_costs[1] = 5;
    for (k = 0; k < 4; k++) {
        g_costs[2 + k] = g_shp_s[k];
        g_costs[14 + k] = g_pdm_s[k];
        g_costs[18 + k] = g_pdc_s[k];
    }
    g_costs[22] = 4;
    g_costs[23] = 12;
    g_costs[24] = 3;
    g_costs[25] = 14;
    g_costs[26] = 30;
    g_costs[27] = 80;
    g_costs[28] = 120;
    g_costs[29] = 4;
    g_costs[30] = 8;
}

/* 0720:184A -- production costs with option 10 */
void costs_opt10()
{
    int k;

    g_costs[0] = 10;
    g_costs[1] = 25;
    for (k = 0; k < 4; k++) {
        g_costs[2 + k] = g_shp_a[k];
        g_costs[6 + k] = g_nav_a[k];
        g_costs[10 + k] = g_ind_a[k];
        g_costs[14 + k] = g_pdm_a[k];
        g_costs[18 + k] = g_pdc_a[k];
    }
    g_costs[22] = 4;
    g_costs[23] = 12;
    g_costs[24] = 3;
    g_costs[25] = 40;
    g_costs[26] = 90;
    g_costs[27] = 200;
    g_costs[28] = 500;
    g_costs[29] = 4;
    g_costs[30] = 10;
}

/* 0720:18D8 -- fills the hex grid: nebulae and stars */
void grid_init()
{
    int i0, j;

    for (i0 = 0; i0 < 34; i0++)
        for (j = 0; j < 23; j++)
            g_grid[i0][j] = -1;
    for (i0 = 0; i0 < 35; i0++)
        g_grid[g_neb[i0][1]][g_neb[i0][0]] = g_nebtype[i0] + 54;
    for (i0 = 0; i0 < 54; i0++)
        g_grid[g_stars[i0].y][g_stars[i0].x] = i0;
}

/* 0720:197C */
void ng_nothing()
{
}

/* 0720:198A -- builds the Production Costs window; with buttons, adds
 * Done and Cancel and returns their row */
int costs_window(buttons)
int buttons;
{
    int upper, height;
    register int row;
    int ws, lower;

    if (g_advanced)
        height = 22;
    else
        height = 18;
    if (!buttons)
        height -= 2;
    ws = 30;
    g_costwin = win_create(&g_costwin_s, 0, 0, 0, 0, ws, height, ws, height, 0x1f, 0x1f, 1,
        "Production Costs", 0, -1);
    win_select(g_costwin);
    row = 0;
    lower = 5;
    upper = 50;
first:  /* a join point here: the original reloads lower and upper instead of
         * using the constants just stored, as it does for Mk 2 PDBs */
    item_add(g_costwin, 24, row++, "Industry", 0x4100, g_costs[0], lower, upper);
    item_add(g_costwin, 24, row++, "Social Env", 0x4100, g_costs[29], 3, 10);
    item_add(g_costwin, 24, row++, "Planet Env", 0x4100, g_costs[30], 6, 25);
    if (!g_advanced)
        item_add(g_costwin, 24, row++, "Scouts", 0x4100, g_costs[24], 2, 10);
    if (g_advanced) {
        lower = 15;
        upper = 40;
    } else {
        lower = 2;
        upper = 15;
    }
    item_add(g_costwin, 24, row++, "Transports", 0x4100, g_costs[1], lower, upper);
    if (g_advanced) {
        lower = 20;
        upper = 70;
    } else {
        lower = 10;
        upper = 20;
    }
    item_add(g_costwin, 24, row++, "Mark 1s", 0x4100, g_costs[25], lower, upper);
    if (g_advanced) {
        lower = 50;
        upper = 140;
    } else {
        lower = 10;
        upper = 50;
    }
    item_add(g_costwin, 24, row++, "Mark 2s", 0x4100, g_costs[26], lower, upper);
    if (g_advanced) {
        lower = 120;
        upper = 350;
    } else {
        lower = 30;
        upper = 100;
    }
    item_add(g_costwin, 24, row++, "Mark 3s", 0x4100, g_costs[27], lower, upper);
    if (g_advanced) {
        lower = 300;
        upper = 900;
    } else {
        lower = 50;
        upper = 200;
    }
    item_add(g_costwin, 24, row++, "Mark 4s", 0x4100, g_costs[28], lower, upper);
    if (g_advanced) {
        lower = 30;
        upper = 120;
    } else {
        lower = 1;
        upper = 10;
    }
    item_add(g_costwin, 24, row++, "Mk 1 PDBs", 0x4100, g_costs[18], lower, upper);
    if (!g_advanced) {
        lower = 4;
        upper = 16;
        item_add(g_costwin, 24, row++, "Mk 2 PDBs", 0x4100, g_costs[19], lower, upper);
        lower = 10;
        upper = 20;
        item_add(g_costwin, 24, row++, "Mk 3 PDBs", 0x4100, g_costs[20], lower, upper);
    }
    if (g_advanced)
        item_add(g_costwin, 24, row++, "Army", 0x4100, g_costs[23], 8, 20);
    item_add(g_costwin, 24, row++, "Mk 2 Tech", 0x4100, g_costs[3] / 100, 1, 97);
    item_add(g_costwin, 24, row++, "Mk 3 Tech", 0x4100, g_costs[4] / 100, 2, 98);
    item_add(g_costwin, 24, row++, "Mk 4 Tech", 0x4100, g_costs[5] / 100, 3, 99);
    if (g_advanced) {
        item_add(g_costwin, 24, row++, "Nav 2 Tech", 0x4100, g_costs[7] / 100, 1, 97);
        item_add(g_costwin, 24, row++, "Nav 3 Tech", 0x4100, g_costs[8] / 100, 2, 98);
        item_add(g_costwin, 24, row++, "Nav 4 Tech", 0x4100, g_costs[9] / 100, 3, 99);
        item_add(g_costwin, 24, row++, "Ind 2 Tech", 0x4100, g_costs[11] / 100, 1, 97);
        item_add(g_costwin, 24, row++, "Ind 3 Tech", 0x4100, g_costs[12] / 100, 2, 98);
        item_add(g_costwin, 24, row++, "Ind 4 Tech", 0x4100, g_costs[13] / 100, 3, 99);
    }
    item_add(g_costwin, 24, row++, "Initial RPs", 0x4100, g_init_rps / 100, 2, 30);
    if (buttons) {
        item_add(g_costwin, 1, ++row, "Done", 0x2100);
        item_add(g_costwin, 6, row, "Cancel", 0x2100);
        return row;
    }
}

/* 0720:1EBA -- the Production Costs dialog */
void costs_edit()
{
    register int row, button;

    if (!g_costwin_open)
        row = costs_window(1);
    button = win_dialog(g_costwin, ng_nothing, 0);
    if (row - 1 == button)
        costs_read();
    win_free(g_costwin);
}

/* 0720:1F13 -- reads the Production Costs window back into g_costs */
void costs_read()
{
    register ITEM *it;
    register int p;

    it = g_costwin->items;
    g_costs[0] = it->value;
    it = it->next;
    g_costs[29] = it->value;
    it = it->next;
    g_costs[30] = it->value;
    it = it->next;
    if (!g_advanced) {
        g_costs[24] = it->value;
        it = it->next;
    }
    g_costs[1] = it->value;
    it = it->next;
    g_costs[25] = it->value;
    it = it->next;
    g_costs[26] = it->value;
    it = it->next;
    g_costs[27] = it->value;
    it = it->next;
    g_costs[28] = it->value;
    it = it->next;
    g_costs[18] = it->value;
    it = it->next;
    if (g_advanced) {
        g_costs[19] = g_costs[18];
        g_costs[20] = g_costs[18];
        g_costs[21] = g_costs[18];
    } else {
        g_costs[19] = it->value;
        it = it->next;
        g_costs[20] = it->value;
        it = it->next;
        g_costs[21] = g_costs[20];
    }
    if (g_advanced) {
        g_costs[23] = it->value;
        it = it->next;
    }
    g_costs[3] = 100 * it->value;
    it = it->next;
    g_costs[4] = 100 * it->value;
    it = it->next;
    g_costs[5] = 100 * it->value;
    it = it->next;
    if (g_advanced) {
        g_costs[7] = 100 * it->value;
        it = it->next;
        g_costs[8] = 100 * it->value;
        it = it->next;
        g_costs[9] = 100 * it->value;
        it = it->next;
        g_costs[11] = 100 * it->value;
        it = it->next;
        g_costs[12] = 100 * it->value;
        it = it->next;
        g_costs[13] = 100 * it->value;
        it = it->next;
    }
    if (!g_restored)
        for (p = 1; p < 5; p++)
            g_players[p].rps = 100 * it->value;
}

/* 0720:2058 -- builds the Movement Points window; with buttons, adds
 * Done and Cancel and returns their row */
int moves_window(buttons)
int buttons;
{
    int upper, height;
    register int row;
    int ws, lower;

    height = 8;
    if (g_advanced)
        height--;
    if (!buttons)
        height -= 2;
    ws = 30;
    g_movewin = win_create(&g_movewin_s, 0, 0, 0, 0, ws, height, ws, height, 0x1f, 0x1f, 1,
        "Movement Points", 0, -1);
    win_select(g_movewin);
    row = 0;
    lower = 1;
    upper = 30;
    if (!g_advanced)
        item_add(g_movewin, 24, row++, "Scouts", 0x4100, g_speed[0], lower, upper);
    item_add(g_movewin, 24, row++, "Transports", 0x4100, g_speed[1], lower, upper);
    item_add(g_movewin, 24, row++, "Mark 1s", 0x4100, g_speed[2], lower, upper);
    item_add(g_movewin, 24, row++, "Mark 2s", 0x4100, g_speed[3], lower, upper);
    item_add(g_movewin, 24, row++, "Mark 3s", 0x4100, g_speed[4], lower, upper);
    item_add(g_movewin, 24, row++, "Mark 4s", 0x4100, g_speed[5], lower, upper);
    if (buttons) {
        item_add(g_movewin, 1, ++row, "Done", 0x2100);
        item_add(g_movewin, 6, row, "Cancel", 0x2100);
        return row;
    }
}

/* 0720:21EB -- the Movement Points dialog */
void moves_edit()
{
    register ITEM *it;
    register int row;
    int button;

    if (!g_movewin_open)
        row = moves_window(1);
    button = win_dialog(g_movewin, ng_nothing, 0);
    if (button == row - 1) {
        it = g_movewin->items;
        if (!g_advanced) {
            g_speed[0] = it->value;
            it = it->next;
        }
        g_speed[1] = it->value;
        it = it->next;
        g_speed[2] = it->value;
        it = it->next;
        g_speed[3] = it->value;
        it = it->next;
        g_speed[4] = it->value;
        it = it->next;
        g_speed[5] = it->value;
    }
    win_free(g_movewin);
}

/* 0720:2282 -- Player Select: picks a human player whose victory
 * multipliers to edit */
void vp_select()
{
    int h0, w, i;

    w = 0;
    for (i = 1; i < 5; i++)
        if (str_len(g_names[i]) + 4 > w)
            w = str_len(g_names[i]) + 4;
    h0 = 4;
    g_selwin = win_create(&g_selwin_s, 10, 10, 0, 0, w, h0, w, h0, 0x1f, 0x1f, 1,
        "Player Select", 0, -1);
    g_sel_ok = 1;
    win_select(g_selwin);
    for (i = 1; i < 5; i++)
        item_add(g_selwin, 1, i - 1, g_names[i],
            g_players[i].level == 3 ? 0x2100 : 0x2000);
    i = win_dialog(g_selwin, ng_nothing, 0) + 1;
    win_close(g_selwin);
    if (i > 0)
        vp_edit(i);
}

/* 0720:23A2 -- dialog callback: Done is enabled only while the four
 * multipliers add up to 8 */
void vp_callback(w)
WINDOW *w;
{
    int total;
    ITEM *it;

    it = w->items;
    total = it->value;
    it = it->next;
    total += it->value;
    it = it->next;
    total += it->value;
    it = it->next;
    total += it->value;
    item_setflags(g_vpmwin, 4, total == 8 ? 0x2100 : 0x2000);
}

/* 0720:2408 -- Victory Point Multipliers of player p */
void vp_edit(p)
int p;
{
    int resw, hiw, h0, w, los;
    ITEM *it;

    if (!g_vpm_ok) {
        h0 = 8;
        w = 40;
        g_vpmwin = win_create(&g_vpmwin_s, 0, 0, 0, 0, w, h0, w, h0, 0x1f, 0x1f, 1,
            "Victory Point Multipliers", 0, -1);
        win_select(g_vpmwin);
        gotoxy((w - str_len(g_names[p])) / 2, 0);
        win_puts(g_names[p]);
        los = 1;
        hiw = 4;
        item_add(g_vpmwin, 30, 2, "Colony Development", 0x4100,
            g_players[p].w_dev, los, hiw);
        item_add(g_vpmwin, 30, 3, "Starship Battles", 0x4100,
            g_players[p].w_bat, los, hiw);
        item_add(g_vpmwin, 30, 4, "Planetary Conquest", 0x4100,
            g_players[p].w_con, los, hiw);
        item_add(g_vpmwin, 30, 5, "Colony Destruction", 0x4100,
            g_players[p].w_des, los, hiw);
        item_add(g_vpmwin, 1, 7, "Done", 0x2100);
        item_add(g_vpmwin, 6, 7, "Cancel", 0x2100);
        vp_callback(g_vpmwin, 0);
    }
    resw = win_dialog(g_vpmwin, vp_callback, 0);
    if (resw == 4) {
        it = g_vpmwin->items;
        g_players[p].w_dev = it->value;
        it = it->next;
        g_players[p].w_bat = it->value;
        it = it->next;
        g_players[p].w_con = it->value;
        it = it->next;
        g_players[p].w_des = it->value;
    }
}

/* 0720:26AB -- the alternative to homes_place: each player's home is a
 * random star at least 6 from the homes before it; its planets are
 * cleared and a fleet of 4 scouts, 40 transports and 2 Mark 1s set up */
void homes_random()
{
    int planet, prev, s, p, valid, fleet;

    for (p = 1; p < 5; p++) {
        valid = 0;
        while (!valid) {
            valid = 1;
            s = rnd(54) - 1;
            for (prev = 1; prev < p; prev++)
                if (star_dist(&g_stars[s], &g_stars[g_players[prev].home]) < 6)
                    valid = 0;
        }
        if (g_stars[s].nplanets > 0) {
            for (planet = g_stars[s].first_planet;
                 planet < g_stars[s].first_planet + g_stars[s].nplanets; planet++) {
                g_planets[planet].pop_max = 0;
                g_planets[planet].ind_max = 0;
                g_planets[planet].planet_env = 0;
            }
            g_stars[s].nplanets = 0;
        }
        g_players[p].home = s;
        g_stars[s].seen[p] = 1;
        fleet = fleet_new(s, p, 4, 40, 2, 0, 0, 0);
        g_starfleet[s][p] = fleet;
        if (g_players[p].rps == 200)
            g_players[p].rps = 400;
    }
}

/* 0720:27FB -- switches to the set-up screen's display mode and shows its
 * picture (g_pcx by card); a missing picture falls back to the title */
void pcx_show()
{
    int err, total, j;

    g_card_saved = g_card;
    g_card = g_pcx_mode[g_card_saved];
    g_col_sv = g_scr_cols;
    if (g_card == 1) {
        g_hr_sv = g_hires;
        g_hires = 0;
        g_scr_cols = 40;
    }
    colors_init();
    g_flags_0F5C |= 1;
    scr_init();
    video_mode(g_card);
    err = 0;
    if ((!(g_flags_0F5C & 2) || g_card != 1)
        && (err = pcx_load(g_card, g_pcx[g_card_saved])) == -1)
        title_wait();
    else {
        if (err == -2)
            title_wait();
        g_flags_0F5C--;
        total = g_mapwin->cols * g_mapwin->rows * 2;
        for (j = 0; j < total; ) {
            g_mapwin->buf[j++] = ' ';
            g_mapwin->buf[j++] = 7;
        }
    }
    if (g_card == 1) {
        if (!(g_flags_0F5C & 1) && g_card_saved == 3) {
            g_card = g_card_saved;
            scr_init();
            colors_init();
        }
        video_mode(g_card);
    }
    kbd_flush();
    g_flags_0F5C |= 2;
}

/* 0720:291D -- back to the display mode in use before pcx_show */
void pcx_done()
{
    g_card = g_card_saved;
    if (g_card == 1 || g_card == 3)
        g_hires = g_hr_sv;
    g_flags_0F5C &= ~1;
    video_mode(g_card);
    scr_init();
    g_scr_cols = g_col_sv;
    colors_init();
    scr_page(0);
    buf_free();
    shadow_clear();
}
