/*
 * main.c -- the main loop: menus, the turn sequence and the end of the
 * game (code segment 0000)
 *
 * Reconstructed from RFTS.EXE v3.01, image 0x00000-0x030EB.
 */

#include "rfts.h"

/* Globals defined by this module. page_toggle and map_goto only come out right
 * when the module has defined 16 to 22 global names before them (see
 * "Module context" in the README).
 * Which globals the original module defined is not known; these are
 * ones its own code does not use (defining a global the code uses does
 * not have the same effect). */
int     g_early_attacker; /* DGROUP:1FA0 */
int     g_focus_ch;         /* DGROUP:2956 */
int     g_mpdm;         /* DGROUP:2958 */
int     g_edit_orig;    /* DGROUP:295A */
int     g_mpdn;         /* DGROUP:295E */
int     g_sound_on;     /* DGROUP:2998 */
int     g_mcol;         /* DGROUP:2A06 */
int     g_mind;         /* DGROUP:2AB2 */
int     g_edit_val;     /* DGROUP:2CF2 */
int     g_csoc;        /* DGROUP:2CF6 */
int     g_speed_transports; /* DGROUP:2D6A */
int     g_cenv;        /* DGROUP:2D76 */
int     g_attr_btn;         /* DGROUP:2D78 */
int     g_plan_item;    /* DGROUP:2D7C */
int     g_col_ships;    /* DGROUP:2D8E */
int     g_menv;         /* DGROUP:2D90 */

extern int    g_quit;           /* DGROUP:5802 (newgame.c) */
extern WINDOW *g_pmenu;         /* DGROUP:58D6 Change Param menu (newgame.c) */

static int g_nova_timer; /* DGROUP:1EE4 (_BSS) turns until an unstable star calms down */

char *g_names[5] = {                    /* DGROUP:0350 player names [1..4] */
    "", "Player One          ", "Player Two          ",
    "Player Three        ", "Player Four         "
};
char *g_specnames[5] = {                /* DGROUP:035A */
    "M  Red", "K  Orange", "G  Yellow", "F  Green", "B  Blue"
};
int g_starattr[5] = { 6, 0xc, 0xe, 2, 9 };     /* DGROUP:0364 */
int g_starglyph[5][3] = {                       /* DGROUP:036E */
    { 0xb0, 0xb4, 0xc0 }, { 0xa4, 0xa8, 0xac }, { 0x98, 0x9c, 0xa0 },
    { 0x8c, 0x90, 0x94 }, { 0x80, 0x84, 0x88 }
};
char *g_starnames[54] = {               /* DGROUP:038C */
    "Castor", "Antares", "Diphda", "Procyon", "Kochab", "Adara", "Agena",
    "Saiph", "Vega", "Nihal", "Algol", "Schedar", "Rastaban", "Izar",
    "Mirzam", "Alioth", "Etamin", "Wesen", "Nunki", "Sirius", "Ascella",
    "Spica", "Dubhe", "Arneb", "Gemma", "Wolf", "Canopus", "Shedir",
    "Mintaka", "Phaeda", "Altair", "Sabik", "Mizar", "Enif", "Furud",
    "Polaris", "Pollux", "Aludra", "Megrez", "Regulus", "Nath", "Hamal",
    "Capella", "Thuban", "Caph", "Rigel", "Gienah", "Deneb", "Almak",
    "Alhena", "Zosma", "Acrux", "Ross", "Tarazed"
};
int g_game_len = 40;    /* DGROUP:03F8 game length */
char *g_optnames[12] = {                /* DGROUP:03FA */
    "Tutorial Game", "Novas", "Natural Disasters", "Xenophobes",
    "Solar Debris effects", "Random star map", "Task Force set up",
    "Automatic explorer move", "Hidden victory points", "Enhanced Veterans",
    "Advanced Rules", "Variable victory points"
};
char *g_levels[4] = { "Human", "Beginner", "Experienced", "Veteran" };  /* DGROUP:0412 */
char *g_opttitle[4] = {                 /* DGROUP:041A */
    "Optional Rules", "Victory Conditions", "Production Costs", "Movement Points"
};


/* 0000:0000 */
main()
{
    int i;

    game_setup();
    hook_restart(game_setup);
    g_idle_hook_on = 0;
    g_quit = 0;
    do {
        game_new();
        setup_screen();
        if (!g_quit) {
            while (!g_game_over) {
                g_restored = 0;
                plan_unmark();
                i = 0;
                do {
                    if (g_game_over || g_restored)
                        break;
                    turn_begin();
                    if ((((unsigned char *)&g_players[g_cur_player])[18] & 0xc0) == 0xc0) {
                        cursor_show(g_cursor_row, g_cursor_col);
                        human_turn();
                        if (g_advanced)
                            map_draw_adv(0, 0);
                        cursor_hide(g_cursor_row, g_cursor_col);
                    } else if ((((unsigned char *)&g_players[g_cur_player])[18] & 0xc0) < 0xc0) {
                        if (g_prod_turn) {
                            ai_production(g_cur_player);
                            plan_endturn(g_cur_player);
                        }
                        ai_turn(g_cur_player);
                        ai_scouts(g_cur_player);
                        fleets_merge(g_cur_player);
                        ai_fleets(g_cur_player);
                        fleets_merge(g_cur_player);
                        ai_done();
                    }
                    if (!g_restored)
                        g_players[g_cur_player].has_moved = 1;
                } while (++i < 4);
                if (g_restored)
                    for (g_cur_player = 1; g_cur_player < 5; g_cur_player++)
                        ai_turn(g_cur_player);
                else if (!g_game_over)
                    turn_end();
            }
            wins_end();
        }
    } while (!g_quit);
    int24_unhook();
    exit(0);
}

/* 0000:01A9 -- links a window in front and shows it */
void win_open(w)
WINDOW *w;
{
    w->next = g_winlist;
    g_winlist = w;
    w->flags = g_page ? 1 : 0;
    win_show(w);
    win_select(w);
}

/* 0000:01ED -- runs a pull-down menu and carries out the choice */
void menu_run(m)
WINDOW *m;
{
    int best_p, vp, key, waiting, best_vp, i;

    win_drawitems(m);
    win_open(m);
    win_getkey(m, -1);
    waiting = 1;
    do {
        if (g_idle_hook_on)
            idle_hook();
        if (poll_event(&key)) {
            if (key == 0x153) {
                waiting = 0;
                key = -1;
            }
            key = win_getkey(m, key);
            if (key >= 0)
                waiting = 0;
        }
    } while (waiting);
    win_unlink(m);
    if (m == g_statmenu) {
        switch (key) {
        case 0:
            fullmap_open();
            break;
        case 1:
            if (g_vp_open)
                win_raise2(g_vpwin);
            else
                vp_open();
            break;
        case 2:
            if (g_task_open) {
                win_raise2(g_taskwin);
                if (g_page)
                    task_draw();
            } else
                task_open();
            break;
        case 3:
            if (g_exp_open)
                win_raise2(g_expwin);
            else
                exp_open();
            break;
        case 4:
            if (g_optwin_open)
                win_raise2(g_optwin);
            else {
                g_optwin_open = 1;
                status_turn();
                win_open(g_optwin);
            }
            break;
        case 5:
            if (g_costwin_open)
                win_raise2(g_costwin);
            else {
                g_costwin_open = 1;
                status_turn();
                win_open(g_costwin);
            }
            break;
        case 6:
            if (g_movewin_open)
                win_raise2(g_movewin);
            else {
                g_movewin_open = 1;
                status_turn();
                win_open(g_movewin);
            }
            break;
        }
    } else if (m == g_filemenu) {
        switch (key) {
        case 0:
            game_save_quick();
            break;
        case 1:
            game_save_as();
            break;
        case 2:
            game_restore();
            break;
        case 3:                                 /* End Game */
            g_game_over = 1;
            best_vp = 0;
            best_p = 1;
            for (i = 1; i < 5; i++) {
                vp = (int)g_players[i].w_bat * g_players[i].battles / 2
                  + (int)g_players[i].w_con * g_players[i].conquest / 2
                  + (int)g_players[i].w_des * g_players[i].destruct / 2
                  + (int)g_players[i].w_dev * g_players[i].develop / 2;
                if (vp > best_vp) {
                    best_vp = vp;
                    best_p = i;
                }
            }
            vp_open();
            game_over(0, best_p);
            break;
        case 4:
            if (g_idle_hook_on)
                menu_run(g_quitmenu);
            else
                g_quit = 1;
            break;
        }
        item_setflags(g_filemenu, 0, (g_have_savename && (g_filemenu->items->next->flags & ITEM_BRIGHT)
            ? ITEM_BRIGHT : 0) + ITEM_BUTTON);
    } else if (m == g_pmenu) {
        switch (key) {
        case 0:
            costs_edit();
            break;
        case 1:
            vp_select();
            break;
        case 2:
            moves_edit();
            break;
        case 3:
            opt_dialog();
            break;
        }
    } else if (m == g_quitmenu && key == 1) {
        int24_unhook();
        exit(0);
    }
}

/* 0000:0519 -- a key for the command bar under the map */
void cmd_key(k)
int k;
{
    WINDOW *prev;
    int sel;

    win_current(&prev);
    if (g_page)
        win_select(g_cmdbar);
    else
        win_select(g_mapwin);
    sel = win_getkey(g_curwin, k);
    win_select(prev);
    if (sel >= 0)
        switch (sel) {
        case 0:
            menu_run(g_filemenu);
            break;
        case 2:
            ai_scouts(g_cur_player);
            item_setflags(g_mapwin, 2, ITEM_BUTTON);
            break;
        case 1:
            menu_run(g_statmenu);
            break;
        case 3:
            g_end_turn = 1;
            ai_done();
            if (g_players[g_cur_player].may_produce) {
                plan_endturn(g_cur_player);
                if (g_options[7] && !g_advanced)
                    ai_scouts(g_cur_player);
            }
            fleets_merge(g_cur_player);
            g_show_fleets = 0;
            stars_redraw();
            break;
        case 4:
            g_end_turn = 1;
            ai_done();
            if (g_players[g_cur_player].may_produce) {
                ai_production(g_cur_player);
                plan_endturn(g_cur_player);
            }
            ai_turn(g_cur_player);
            ai_scouts(g_cur_player);
            ai_fleets(g_cur_player);
            fleets_merge(g_cur_player);
            g_show_fleets = 0;
            stars_redraw();
            break;
        }
}

/* 0000:067C -- starts the next player's turn: picks the player, checks
 * that they still own something and chooses the star to show first */
void turn_begin()
{
    int top, waiting, i, star, fl, score, found, colony;

    page_lists(0);
    page_set(0);
    win_select(g_mapwin);
    if (g_card != 1 && g_card != 3 || g_hires) {
        gotoxy(66, g_scr_rows - 1);
        g_mapwin->attr = 15;
        sprintf(g_tmp, "Turn %3d", g_turn);
        win_puts(g_tmp);
    }
    g_cur_player = 0;
    waiting = 0;
    for (i = 1; i < 5; i++)
        if (!g_players[i].has_moved && (((unsigned char *)&g_players[i])[18] & 0xc0) == 0xc0)
            waiting++;
    if (waiting > 0) {
        player_pick();
        g_show_fleets = 1;
    } else
    {
        i = 1;
        do {
            if (g_cur_player)
                break;
            if (!g_players[i].has_moved && (((unsigned char *)&g_players[i])[18] & 0xc0) < 0xc0) {
                g_cur_player = i;
                g_show_fleets = 0;
                ai_announce(i);
            }
        } while (++i < 5);
    }
    if (g_cur_player > 0) {
        if (g_resume_player > 0 && g_cur_player == g_resume_player)
            g_resume_player = 0;
        else
            g_players[g_cur_player].may_produce = g_prod_turn;
        if ((((unsigned char *)&g_players[g_cur_player])[18] & 0xc0) > 0x80)
            if (!g_advanced && !g_players[g_cur_player].may_produce && !g_options[7])
                item_setflags(g_mapwin, 2, 0x2100);
            else
                item_setflags(g_mapwin, 2, 0x2000);
        found = 0;
        i = 0;
        do {
            if (found)
                break;
            if (g_cur_player == g_planets[i].owner || g_cur_player == g_planets[i].orig_owner)
                found = 1;
        } while (++i < 108);
        i = 1;
        do {
            if (found)
                break;
            if (g_fleets[i].owner == g_cur_player)
                found = 1;
        } while (++i < 108);
        if (found && g_players[g_cur_player].level == 3) {
            g_show_fleets = 1;
            star = g_players[g_cur_player].home;
            if (0) i = 0;       /* placeholder: a statement that compiles to nothing
                                 * stood here (a disabled debug line?); without it
                                 * the player index stays in SI for the next test */
            if (!g_players[g_cur_player].may_produce) {
                if (g_options[7])
                    ai_scouts(g_cur_player);
                top = 1;
                for (i = 0; i < 54; i++) {
                    player_at(&fl, &colony, g_cur_player, i);
                    score = 0;
                    if (fl)
                        score = 2;
                    if (colony)
                        score++;
                    if (score > top) {
                        top = score;
                        star = i;
                    }
                }
            } else {
                player_at(&fl, &colony, g_cur_player, star);
                if (!colony) {
                    top = 0;
                    for (i = 0; i < 54; i++) {
                        player_at(&fl, &colony, g_cur_player, i);
                        score = 0;
                        if (fl)
                            score = 1;
                        if (colony)
                            score += 2;
                        if (score > top) {
                            top = score;
                            star = i;
                        }
                    }
                    if (top < 2)
                        g_players[g_cur_player].may_produce = 0;
                }
            }
            item_setflags(g_statmenu, 0, (g_players[g_cur_player].may_produce ? 0 : ITEM_BRIGHT)
                + ITEM_BUTTON);
            g_map_drawn = 0;
            map_goto(star, 1);
            if (!g_map_drawn)
                map_draw(g_cur_player, g_show_fleets);
            star_select(1);
        } else if (!found) {
            if ((((unsigned char *)&g_players[g_cur_player])[18] & 0xc0) == 0xc0)
                sfx_fanfare();
            g_players[g_cur_player].level = 0;
        }
        if ((((unsigned char *)&g_players[g_cur_player])[18] & 0xc0) > 0x80)
            item_setflags(g_statmenu, 1, g_options[8] ? 0x2000 : 0x2100);
    }
}

/* 0000:0A6B -- asks which of the human players moves next */
void player_pick()
{
    int u2v;                            /* u2v, u1w, str, bufs unused */
    WINDOW *box;
    int u1w, key, waiting, i, height;
    char str[10];
    int cols;
    WINDOW win;
    char bufs[12];

    height = 7;
    cols = 0;
    for (i = 1; i < 5; i++)
        if (str_len(g_names[i]) + 2 > cols)
            cols = str_len(g_names[i]) + 2;
    if (str_len(" Production ") + 2 > cols)
        cols = str_len(" Production ") + 2;
    if (str_len(" Movement Only ") + 2 > cols)
        cols = str_len(" Movement Only ") + 2;
    box = win_create(&win, 0, 0, 0, 0, cols, height, cols, height, 0, 0x1f, 1, 0, g_page ? 1 : 0, -1);
    win_select(box);
    for (i = 1; i < 5; i++) {
        item_add(box, 1, i - 1, g_names[i], 0x2100);
        if (g_players[i].has_moved || (((unsigned char *)&g_players[i])[18] & 0xc0) < 0xc0)
            item_setflags(box, i - 1, 0x2000);
    }
    gotoxy(1, 4);
    sprintf(g_tmp, "Turn : %1d  ", g_turn);
    win_puts(g_tmp);
    gotoxy(1, 5);
    if (g_prod_turn) {
        win_puts("Movement and");
        gotoxy(1, 6);
        win_puts("Production");
    } else
        win_puts("Movement Only");
    hook_ready();
    win_drawitems(box);
    win_raise(box);
    win_getkey(box, -1);
    waiting = 1;
    do {
        if (g_idle_hook_on)
            idle_hook();
        if (poll_event(&key)) {
            key = win_getkey(box, key);
            if (key >= 0) {
                waiting = 0;
                g_cur_player = key + 1;
            }
        }
    } while (waiting);
    win_close(box);
    win_select(g_mapwin);
    hook_back();
}

/* 0000:0CB4 -- a human player's turn: the event loop until End Turn */
void human_turn()
{
    int u9;                             /* u1-u9 unused */
    EVENT evx;
    int u8;
    WINDOW *focused;
    int u7, keyv, u6, u5, u4, choice, sw, u3, u2, u1;

    hook_ready();
    g_end_turn = 0;
    for (; !g_game_over && !g_end_turn; idle_hook()) {
        if (!(g_curwin->flags & 0x10))
            win_focus();
        if (ev_get(&evx))
            switch (evx.type) {
            case 1:
                win_current(&focused);
                keyv = evx.key;
                if (keyv == 0x144 && (g_plan_shown || g_page1_on)) {
                    page_toggle();
                    break;
                }
                if (keyv == '-')
                    win_cycle();
                else if (keyv == 0x153)
                    win_del(focused);
                else if (keyv <= 0x270 && keyv >= 0x268)
                    cmd_key(keyv - 0x12d);
                else if (g_winlist != focused && (keyv == '+' || keyv == '=')) {
                    if (g_mapwin == focused || g_cmdbar == focused)
                        buzz(1);
                    else
                        win_raise2(focused);
                } else if (focused->btnmode) {
                    if (keyv == 0x1b) {
                        win_getkey(focused, -1);
                        gotoxy(focused->_30, focused->_2e);
                    } else
                        btn_key(keyv);
                } else if (keyv == 0x152)
                    ins_key();
                else if ((focused->flags & 8) && (keyv == 0x148 || keyv == 0x150 || keyv == 0x14b
                        || keyv == 0x14d || keyv == 8 || keyv == 2 || keyv == 4 || keyv == 6
                        || keyv == 0x149 || keyv == 0x151 || keyv == 0x14f || keyv == 0x147))
                    arrow_key(keyv);
                else if (g_winlist == focused || g_mapwin == focused || g_cmdbar == focused) {
                    if (keyv == 0x1b && focused->items) {
                        *(long *)&focused->_2e = *(long *)&focused->row;
                        win_getkey(focused, -1);
                    } else if (keyv >= 0x13b && keyv <= 0x143)
                        btn_key(keyv);
                    else
                        key_other(keyv);
                }
                break;
            case 2:
                mouse_event(evx._02);
                break;
            case 3:
                item_setflags(g_statmenu, 0, 0x2100);
                ai_turn(g_cur_player);
                if (!g_options[7] && !g_advanced)
                    item_setflags(g_mapwin, 2, 0x2100);
                else if (g_options[7] && !g_advanced)
                    ai_scouts(g_cur_player);
                g_map_drawn = 0;
                if (g_starfleet[g_cur_star][g_cur_player] > 0) {
                    map_goto(g_cur_star, 1);
                    star_select(1);
                } else {
                    choice = -1;
                    for (sw = 0; sw < 54; sw++)
                        if (g_starfleet[sw][g_cur_player] > 0
                            && (choice < 0 || g_players[g_cur_player].home == sw))
                            choice = sw;
                    if (choice > -1) {
                        g_cur_star = choice;
                        map_goto(choice, 1);
                        star_select(1);
                    } else
                        map_goto(g_cur_star, 0);
                }
                if (!g_map_drawn && g_nav_up)
                    map_draw_adv(g_cur_player, g_show_fleets);
                hook_ready();
                break;
            }
    }
}

/* 0000:1012 -- F1-F9 and Enter on a window with buttons */
void btn_key(k)
int k;
{
    if (g_curwin == g_mapwin)
        cmd_key(k);
    else if (g_curwin == g_cmdbar)
        cmd_key(k);
    else if (g_winlist == g_curwin) {
        if (g_winlist == g_planwin || g_winlist == g_prodwin)
            g_players[g_cur_player].may_produce = plan_button(k);
        else if (g_winlist == g_fleetwin)
            fleet_command(k);
    }
}

/* 0000:1099 -- brings a window to the front */
void win_raise2(w)
WINDOW *w;
{
    WINDOW *p;

    if (g_winlist != w)
        win_highlight(g_winlist, 0);
    page_lists(w->flags & 1);
    page_set(w->flags & 1);
    p = g_winlist;
    if (p != w) {
        while (p->next != w)
            p = p->next;
        p->next = w->next;
        w->next = g_winlist;
        g_winlist = w;
        win_select(w);
        win_highlight(w, 1);
        win_show(w);
    } else {
        win_select(w);
        win_highlight(w, 1);
    }
}

/* 0000:115F -- '-': moves the focus to the next window */
void win_cycle()
{
    WINDOW *w, *nxt;

    win_current(&w);
    if ((nxt = w->next) == 0)
        nxt = g_winlist;
    if (nxt != w) {
        win_highlight(w, 0);
        win_select(nxt);
        win_highlight(nxt, 1);
    }
}

/* 0000:11BD -- Del: closes a window */
void win_del(w)
WINDOW *w;
{
    if (w->btnmode)
        win_getkey(g_winlist, -1);
    if (g_winlist == w && g_mapwin != w && g_planwin != w && (g_fleetwin != w || !g_phase))
        win_select(w->next);
    if (g_syswin == w)
        sys_close();
    else if (g_fleetwin == w && !g_phase)
        fleet_close();
    else if (g_vpwin == w)
        vp_close();
    else if (g_expwin == w)
        exp_close();
    else if (g_fullmap == w)
        fullmap_close();
    else if (g_optwin == w)
        optwin_close();
    else if (g_costwin == w)
        costwin_close();
    else if (g_movewin == w)
        movewin_close();
    else if (g_taskwin == w)
        task_close();
    else if (g_mapwin == w)
        reports_close();
    hook_back();
}

/* 0000:12BA -- other keys: Enter on the map, keys for the front window */
void key_other(k)
int k;
{
    if (g_curwin == g_mapwin && k == 0xd)
        star_select(1);
    else if (g_winlist == g_curwin) {
        if (g_curwin == g_planwin)
            plan_key(k);
        else if (g_curwin == g_fleetwin)
            fleet_key(k);
    }
}

/* 0000:1312 -- Ins */
void ins_key()
{
    if (g_curwin == g_mapwin)
        star_select(0);
}

/* 0000:1334 -- cursor keys go to the window that has the focus */
void arrow_key(k)
int k;
{
    if (g_curwin == g_mapwin)
        map_key(k);
    else if (g_curwin == g_expwin)
        exp_key(k);
    else if (g_curwin == g_taskwin)
        task_key(k);
    else if (g_curwin == g_fullmap)
        cursor_key(k);
}

/* 0000:138F -- F10: switches between the two display pages */
void page_toggle()
{
    int saved;

    page_lists(!g_page);
    page_set(!g_page);
    g_curwin = g_winlist;
    if (!g_page && g_plan_shown) {
        map_goto(g_planets[g_cur_planet].star, 1);
        saved = g_players[g_cur_player].may_produce;
        g_players[g_cur_player].may_produce = 0;
        star_select(1);
        g_players[g_cur_player].may_produce = saved;
    }
    if (g_page && g_task_open && (g_taskwin->flags & 1))
        task_draw();
}

/* 0000:146D -- mouse events: nothing */
void mouse_event(x)
int x;
{
}

/* 0000:147B -- end of a turn: closes the report windows */
void reports_close()
{
    int u1, u2, u3, u4;                 /* unused */

    if (g_page1_on) {
        page_lists(1);
        page_set(1);
    }
    if (g_page)
        wins_close();
    page_lists(0);
    page_set(0);
    sys_close();
    if (!g_phase)
        fleet_close();
    wins_close();
}

/* 0000:14E1 -- closes the windows of the second page */
void wins_close()
{
    vp_close();
    exp_close();
    task_close();
    optwin_close();
    costwin_close();
    movewin_close();
    fullmap_close();
}

/* 0000:1512 -- end of a computer player's turn */
void ai_done()
{
    plan_hide();
    reports_close();
}

/* 0000:152A -- puts the cursor on a star, scrolling the map if it is
 * near the edge (or further in, when a report window covers the map) */
void map_goto(s, centre)
int s, centre;
{
    int redraw, dy, dx;
    WINDOW *cur;
    int h2;

    if (g_fleetwin_open || g_syswin_open)
        centre = 1;
    h2 = centre ? (g_syswin_open ? g_syswin->frame.top : 11) / 2 : g_map_rows - 1;
    cursor_hide(g_cursor_row, g_cursor_col);
    g_cursor_col = g_stars[s].y;
    g_cursor_row = g_stars[s].x;
    dx = (g_cursor_col < g_map_x0) * 34 + g_cursor_col - g_map_x0;
    dy = (g_cursor_row < g_map_y0) * 23 + g_cursor_row - g_map_y0;
    redraw = 0;
    if (dx < 1 || dx >= g_map_cols - 1 || dy < 1 || dy >= h2) {
        g_map_x0 = g_cursor_col - g_map_cols / 2;
        if (odd_col(g_map_x0))
            g_map_x0++;
        if (g_map_x0 < 0)
            g_map_x0 += 34;
        if ((g_map_y0 = g_cursor_row - g_map_rows / (centre ? 4 : 2)) < 0)
            g_map_y0 += 23;
        redraw = 1;
    }
    if (redraw) {
        win_current(&cur);
        win_select(g_mapwin);
        map_draw_adv(g_cur_player, g_show_fleets);
        win_select(cur);
    } else
        cursor_show(g_cursor_row, g_cursor_col);
}

/* 0000:16A9 -- the star under the cursor: opens its report and, when a
 * fleet is being ordered, sends the fleet there; with open set it also
 * opens the player's fleets or planets there */
void star_select(open)
int open;
{
    int planet;
    register int i;
    WINDOW *saved;
    int star, fl, bp, found;

    win_current(&saved);
    star = g_grid[g_cursor_col][g_cursor_row];
    if (star > -1 && star < 55) {
        if (g_syswin_open) {
            win_current(&saved);
            win_select(g_syswin);
            win_settitle(g_syswin, g_starnames[star]);
            win_select(saved);
            sys_refresh(star);
        } else
            sys_open(star);
        if (!g_shiptype && !g_editing && g_phase != 5 && g_cur_fleet
            && (g_winlist == g_fleetwin || g_fleetwin_open && g_fullmap_open) && !open) {
            if (star == g_cur_star) {
                g_fleets[g_cur_fleet].dest = g_cur_star;
                g_fleets[g_cur_fleet].state = 0;
                if (!g_starfleet[g_cur_star][g_cur_player])
                    g_starfleet[g_cur_star][g_cur_player] = g_cur_fleet;
            } else if (g_fleets[g_cur_fleet].star != star)
                fleet_order(star);
            win_select(g_fleetwin);
            fleet_list_draw();
            win_select(saved);
        } else {
            if (!g_fleetwin_open)
                g_cur_star = star;
            if (open && !g_phase) {
                player_at2(&fl, &bp, g_cur_player, star);
                found = 0;
                if (fl)
                    found = 1;
                else if (bp)
                    for (i = 1; !found && i < 108; i++)
                        if (g_fleets[i].star == star && g_fleets[i].owner > 0
                            && g_fleets[i].state != 2)
                            found = 1;
                if (found) {
                    g_cur_fleet = 0;
                    g_shiptype = -1;
                    fleet_open();
                } else
                    fleet_close();
                if (g_players[g_cur_player].may_produce) {
                    found = 0;
                    planet = g_stars[star].first_planet;
                    goto test;
                    do {
                        if (found)
                            break;
                        if (g_planets[planet].owner == g_cur_player) {
                            g_cur_planet = planet;
                            plan_begin(planet);
                            found = 1;
                        }
                        planet++;
                    test:;
                    } while (planet < g_stars[star].first_planet + g_stars[star].nplanets);
                }
            }
        }
    } else {
        win_current(&saved);
        sys_close();
        if (saved != g_syswin)
            win_select(saved);
    }
}

/* 0000:195A -- moves the map cursor; scrolls the map when the cursor
 * gets near the edge, Home centres it */
void map_key(k)
int k;
{
    int u100, u9, u8, u7;               /* u... unused */
    int scroll, u6, sy, sx, u5x, drow, dcol0;
    WINDOW *cur0;
    int u4, code, u3, u2, u1;

    win_current(&cur0);
    win_select(g_mapwin);
    cursor_hide(g_cursor_row, g_cursor_col);
    drow = 0;
    dcol0 = 0;
    scroll = 0;
    switch (k) {
    case 0x148:
        drow--;
        break;
    case 0x150:
        drow++;
        break;
    case 0x14b:
        dcol0--;
        break;
    case 0x14d:
        dcol0++;
        break;
    case 0x149:
    case 8:
        drow -= g_map_rows;
        break;
    case 0x151:
    case 2:
        drow += g_map_rows;
        break;
    case 4:
        dcol0 -= g_map_cols;
        break;
    case 6:
        dcol0 += g_map_cols;
        break;
    case 0x147:
        scroll = 1;
        break;
    }
    g_cursor_col += dcol0;
    g_cursor_row += drow;
    if (g_cursor_col >= 34)
        g_cursor_col -= 34;
    else if (g_cursor_col < 0)
        g_cursor_col += 34;
    if (g_cursor_row >= 23)
        g_cursor_row -= 23;
    else if (g_cursor_row < 0)
        g_cursor_row += 23;
    if (scroll) {
        code = g_grid[g_cursor_col][g_cursor_row];
        g_map_x0 = g_cursor_col - g_map_cols / 2;
        if (odd_col(g_map_x0))
            g_map_x0++;
        g_map_y0 = g_cursor_row - g_map_rows / (code > -1 && code < 55 ? 4 : 2);
    } else if (abs(drow + dcol0) > 1) {
        g_map_x0 += dcol0;
        if (odd_col(g_map_x0))
            g_map_x0++;
        g_map_y0 += drow;
        scroll = 1;
    } else {
        if ((sx = g_cursor_col - g_map_x0) < 0)
            sx += 34;
        if ((sy = g_cursor_row - g_map_y0) < 0)
            sy += 23;
        if (sx < 1 && g_map_cols != 34) {
            g_map_x0--;
            g_map_x0--;
            scroll = 1;
        } else if (sx >= g_map_cols - 1 && g_map_cols != 34) {
            g_map_x0++;
            g_map_x0++;
            scroll = 1;
        }
        if (sy < 1) {
            g_map_y0--;
            scroll = 1;
        } else if (sy >= g_map_rows - 1) {
            g_map_y0++;
            scroll = 1;
        }
        if (g_fleetwin_open && sx * 2 < g_fleetwin->frame.right
            && sy * 2 + odd_col(sx) + 1 >= g_fleetwin->frame.top) {
            scroll = 1;
            g_map_x0 = g_cursor_col - g_map_cols / 2;
            if (odd_col(g_map_x0))
                g_map_x0++;
            g_map_y0 = g_cursor_row - g_map_rows / 4;
        }
    }
    if (g_map_y0 >= 23)
        g_map_y0 -= 23;
    else if (g_map_y0 < 0)
        g_map_y0 += 23;
    if (g_map_x0 >= 34)
        g_map_x0 -= 34;
    else if (g_map_x0 < 0)
        g_map_x0 += 34;
    code = g_grid[g_cursor_col][g_cursor_row];
    g_map_drawn = 0;
    if (code > -1 && code < 55)
        map_goto(code, 1);
    if (scroll && !g_map_drawn)
        map_draw_adv(g_cur_player, g_show_fleets);
    else
        cursor_show(g_cursor_row, g_cursor_col);
    win_select(cur0);
    star_select(0);
}

/* 0000:1C8B -- end of the game: closes all windows */
void wins_end()
{
    int u;                              /* unused */

    if (!g_page && g_winlist2 != g_cmdbar) {
        page_lists(1);
        page_set(1);
        wins_close();
    }
    ai_done();
    win_close(g_planwin);
    win_close(g_fleetwin);
    win_close(g_costwin);
    win_close(g_movewin);
    g_idle_hook_on = 0;
}

/*
 * The original turn_end was too large for MSC's post-optimizer (warning
 * 63) and was compiled without optimisation. Our text gives the same code
 * but is smaller in the compiler's terms, so C2 would optimise it. What
 * the limit counts includes labels and statement lines, neither of which
 * adds code; the unused labels at the end of the function (about 90 are
 * needed) push it back over. What made the original larger is unknown.
 */
/* 0000:1D02 -- end of a turn: movement, combat, planets, victory points
 * and the end of the game */
void turn_end()
{
    int vp, best_p;
    register int j, i;
    int best, owp, sum;

    if (g_options[0] && g_turn < 4)
        for (j = 1; j < 108; j++)
            if (g_fleets[j].owner == 2 && g_fleets[j].dest == 34)
                g_fleets[j].dest = 35;
    fleets_move();
    for (g_cur_player = 1; g_cur_player < 5; g_cur_player++)
        fleets_merge(g_cur_player);
    for (i = 0; i < 108; i++)
        if (g_planets[i].pop_cur > 0) {
            planet_turn(i);
            if (g_options[0] && g_planets[i].owner == 2)
                if (g_turn == 6)
                    g_planets[i].pdbs = 20;
                else if (g_turn == 7)
                    g_fleets[g_starfleet[g_planets[i].star][2]].ships[2] = 4;
        }
    if (g_options[0])
        if (g_turn == 4)
            g_players[1].rps += 21;
        else if (g_turn == 5) {
            fleet_add(4, 3, 1, 0, 0, 0, 0, 0, 1);
            fleet_add(4, 4, 0, 0, 1, 0, 0, 0, 1);
        } else if (g_turn == 6) {
            g_players[1].rps += 14;
            if (g_starfleet[38][2] > 0) {
                g_fleets[g_starfleet[38][2]].owner = 0;
                g_starfleet[38][2] = 0;
            }
        } else if (g_turn == 8)
            if (g_starfleet[34][2] > 0) {
                g_fleets[g_starfleet[34][2]].owner = 0;
                g_starfleet[34][2] = 0;
            }
    combat_space();
    for (g_cur_player = 1; g_cur_player < 5; g_cur_player++)
        fleets_merge(g_cur_player);
    stars_update_seen();
    combat_planets();
    for (g_cur_player = 1; g_cur_player < 5; g_cur_player++)
        fleets_merge(g_cur_player);
    g_show_fleets = 0;
    g_cur_player = 0;
    if (g_options[1])
        novas();
    if (g_options[3])
        xeno_turn();
    for (i = 0; i < 108; i++)
        if (g_planets[i].owner > 0)
            if (g_planets[i].owner == g_planets[i].orig_owner)
                g_players[g_planets[i].owner].develop += (g_planets[i].pop_cur + g_planets[i].industry) / 16;
            else
                g_players[g_planets[i].owner].conquest += g_planets[i].pop_cur / 4
                    + g_planets[i].industry / 8 + g_planets[i].pdbs / 16;
    sum = 0;
    for (g_cur_player = 1; g_cur_player < 5; g_cur_player++) {
        g_players[g_cur_player].has_moved = 0;
        fleets_merge(g_cur_player);
        sum += (int)g_players[g_cur_player].w_bat * g_players[g_cur_player].battles / 2
            + (int)g_players[g_cur_player].w_con * g_players[g_cur_player].conquest / 2
            + (int)g_players[g_cur_player].w_des * g_players[g_cur_player].destruct / 2
            + (int)g_players[g_cur_player].w_dev * g_players[g_cur_player].develop / 2;
        if (g_options[9] && (((unsigned char *)&g_players[g_cur_player])[18] & 0xc0) == 0x80)
            g_players[g_cur_player].rps += 200;
        if (g_advanced && ((((unsigned char *)&g_players[g_cur_player])[18] & 0xc0) == 0x40
                       || (((unsigned char *)&g_players[g_cur_player])[18] & 0xc0) == 0x80))
            g_players[g_cur_player].rps += 50;
        if (!g_advanced)
            g_players[g_cur_player].rps += g_players[g_cur_player].rps / 16;
    }
    owp = 0;
    if (g_turn >= g_game_len) {
        g_game_over = 1;
        owp = 0;
        if (g_options[11])
            vp_vary();
    }
    best_p = 0;
    best = 0;
    if (g_turn > 15 && !g_advanced || g_turn > 25)
        for (g_cur_player = 1; g_cur_player < 5; g_cur_player++) {
            vp = (int)g_players[g_cur_player].w_bat * g_players[g_cur_player].battles / 2
                + (int)g_players[g_cur_player].w_con * g_players[g_cur_player].conquest / 2
                + (int)g_players[g_cur_player].w_des * g_players[g_cur_player].destruct / 2
                + (int)g_players[g_cur_player].w_dev * g_players[g_cur_player].develop / 2;
            if (vp > best) {
                best_p = g_cur_player;
                best = vp;
            }
            if (sum - vp < vp && g_ovw_check) {
                g_game_over = 1;
                owp = 1;
            }
        }
    if (g_game_over) {
        vp_open();
        game_over(owp, best_p);
    }
    g_prod_turn = !g_prod_turn;
    g_turn++;
    /* padding, see above */
    p00: p01: p02: p03: p04: p05: p06: p07: p08: p09:;
    p10: p11: p12: p13: p14: p15: p16: p17: p18: p19:;
    p20: p21: p22: p23: p24: p25: p26: p27: p28: p29:;
    p30: p31: p32: p33: p34: p35: p36: p37: p38: p39:;
    p40: p41: p42: p43: p44: p45: p46: p47: p48: p49:;
    p50: p51: p52: p53: p54: p55: p56: p57: p58: p59:;
    p60: p61: p62: p63: p64: p65: p66: p67: p68: p69:;
    p70: p71: p72: p73: p74: p75: p76: p77: p78: p79:;
    p80: p81: p82: p83: p84: p85: p86: p87: p88: p89:;
    p90: p91: p92: p93: p94: p95: p96: p97: p98: p99:;
}

/* 0000:2347 -- has player p a fleet (*fl) or a planet (*pl) at star s? */
void player_at(fl, pl, p, s)
int *fl, *pl, p, s;
{
    int i;

    if (g_starfleet[s][p] > 0)
        *fl = 1;
    else
        *fl = 0;
    *pl = 0;
    for (i = 0; i < g_stars[s].nplanets; i++)
        if (g_planets[g_stars[s].first_planet + i].owner == p)
            *pl = 1;
}

/* 0000:23C9 -- the same, also counting fleets not yet in g_starfleet */
void player_at2(fl, pl, p, s)
int *fl, *pl, p, s;
{
    register int i, found;

    if (g_starfleet[s][p] > 0)
        *fl = 1;
    else {
        found = 0;
        for (i = 1; !found && i < 108; i++)
            if (g_fleets[i].owner == p && g_fleets[i].star == s && g_fleets[i].state != 2)
                found = 1;
        *fl = found;
    }
    *pl = 0;
    for (i = 0; i < g_stars[s].nplanets; i++)
        if (g_planets[g_stars[s].first_planet + i].owner == p)
            *pl = 1;
}

/* 0000:248C -- shows "<name> Turn n" for two seconds before a computer
 * player moves */
void ai_announce(p)
int p;
{
    int u100;                           /* u... unused */
    WINDOW *ann_win;
    int u9, k;
    long deadline;
    int u8, rows, u7, u6, u5, u4, cols;
    WINDOW win;
    int u3, u2;
    char *text;
    int u1;

    if (g_prod_turn)
        text = "Movement and Production";
    else
        text = "Movement Only";
    rows = 2;
    hook_bold(1);
    cols = str_len(g_names[p]) + str_len(": Turn 999:") + 3;
    if (str_len(text) + 3 > cols)
        cols = str_len(text) + 3;
    hook_bold(0);
    ann_win = win_create(&win, 0, 0, 0, 0, cols, rows, cols, rows, 0, 0x1f, 1, 0, g_page ? 1 : 0, -1);
    win_select(ann_win);
    hook_style(9);
    hook_bold(1);
    gotoxy(0, 0);
    sprintf(g_tmp, " %s Turn %3d", g_names[p], g_turn);
    win_puts(g_tmp);
    gotoxy((cols - str_len(text)) / 2, 1);
    win_puts(text);
    win_raise(ann_win);
    deadline = bios_ticks() + 36;
    while (bios_ticks() < deadline) {
        if (g_idle_hook_on)
            idle_hook();
        if (poll_event(&k))
            deadline = 0;
    }
    win_close(ann_win);
    win_select(g_mapwin);
    hook_back();
}

/* 0000:264B -- the end of the game: who won, End Game or Continue Play */
void game_over(overwhelm, p)
int overwhelm, p;
{
    int page, u6, xxv, yy2;               /* u..., yy2 unused */
    WINDOW *wp2;
    int u5, key2, waitingw, u4, u3, hw, u2, w0;
    WINDOW winbuf;
    int u1, margin;

    w0 = str_len("Overwhelming victory for ") + str_len(g_names[p]) + 2;
    hw = 4;
    win_center(&xxv, &yy2, &page, w0, hw);
    wp2 = win_create(&winbuf, xxv, 0, 0, 0, w0, hw, w0, hw, 0, 0x1f, 1, 0, page, -1);
    win_select(wp2);
    item_add(wp2, 1, 3, "End Game", 0x2100);
    item_add(wp2, 11, 3, "Continue Play", 0x2100);
    if (overwhelm)
        margin = 1;
    else
        margin = 6;
    gotoxy(margin, 0);
    sprintf(g_tmp, "End of game on turn %1d  ", g_turn);
    win_puts(g_tmp);
    gotoxy(margin, 1);
    win_puts(overwhelm ? "Overwhelming victory for " : "Victory for ");
    wp2->attr = 0x1e;
    win_puts(g_names[p]);
    wp2->attr = 0x1f;
    waitingw = 1;
    win_drawitems(wp2);
    win_getkey(wp2, -1);
    win_raise(wp2);
    waitingw = 1;
    do {
        if (g_idle_hook_on)
            idle_hook();
        if (poll_event(&key2)) {
            key2 = win_getkey(wp2, key2);
            if (key2 >= 0) {
                waitingw = 0;
                if (key2 > 0) {
                    if (g_turn == g_game_len)
                        g_game_len += 100;
                    g_ovw_check = 0;
                    g_game_over = 0;
                    waitingw = 0;
                }
            }
        }
    } while (waitingw);
    win_close(wp2);
    vp_close();
    win_select(g_mapwin);
    hook_back();
}

/* 0000:284B -- novas (option 1): an unstable star may explode, destroying
 * its planets and the fleets there; then another star may become unstable */
void novas()
{
    int plx, cand, pv, s, chance, nnovas;

    cand = -1;
    nnovas = 0;
    for (s = 0; s < 54; s++)
        if (g_stars[s].nova == 1)
            cand = s;
        else if (g_stars[s].nova == 2)
            nnovas++;
    if (cand > -1) {
        chance = g_turn / 10 + (6 - g_nova_timer) * 5 + 8;
        if (rnd(100) < chance) {
            map_goto(cand, 0);
            g_stars[cand].nova = 2;
            map_draw(0, 0);
            cursor_hide(g_cursor_row, g_cursor_col);
            sfx_growl();
            for (plx = g_stars[cand].first_planet;
                 plx < g_stars[cand].first_planet + g_stars[cand].nplanets; plx++) {
                planet_kill(plx);
                g_planets[plx].ind_max = 0;
                g_planets[plx].pop_max = 0;
                g_planets[plx].planet_env = 0;
            }
            g_stars[cand].nplanets = 0;
            g_stars[cand].first_planet = 0;
            for (pv = 1; pv < 5; pv++)
                if (g_starfleet[cand][pv] > 0) {
                    g_fleets[g_starfleet[cand][pv]].owner = 0;
                    g_starfleet[cand][pv] = 0;
                }
            g_nova_timer = 0;
        } else for (;;) {          /* a loop only to leave with break: C2 then
                                     * moves "g_nova_timer--" out of line and keeps
                                     * this branch's "g_nova_timer = 0", as the
                                     * original has it */
            if (rnd(100) < (6 - g_nova_timer) * 5 + 10) {
                g_stars[cand].nova == 0;     /* sic: meant to calm the star */
                g_nova_timer = 0;
                break;
            }
            g_nova_timer--;
            break;
        }
    }
    do
        s = rnd(54) - 1;
    while (g_stars[s].nova == 2);
    chance = g_turn / 10;
    plx = g_stars[s].first_planet;  /* the for loop, written out: after the
                                     * for (;;) above C2 no longer inverts it */
    goto test;
    do {
        if (plx <= 0)
            break;
        if (g_players[g_planets[plx].owner].tech_ship > 1)
            chance += g_turn / 10 + 10;
        plx++;
test:   ;
    } while (plx < g_stars[s].first_planet + g_stars[s].nplanets);
    if (rnd(100) < chance) {
        g_stars[s].nova = 1;
        g_nova_timer = 5;
    }
}

/* 0000:2AE0 -- variable victory points (option 11), at the end of the
 * game: when a human player leads, the current player's weights are
 * changed to whichever set of weights (summing to 8) gives the highest
 * score. (found is never set, so the last best set wins; px is unused.) */
void vp_vary()
{
    int wdev, points, human, wbat, best, wconp, px, found, wdess;

    best = 0;
    for (px = 1; px < 5; px++) {
        points = (int)g_players[px].w_bat * g_players[px].battles / 2
          + (int)g_players[px].w_con * g_players[px].conquest / 2
          + (int)g_players[px].w_des * g_players[px].destruct / 2
          + (int)g_players[px].w_dev * g_players[px].develop / 2;
        if (points > best) {
            best = points;
            if ((((unsigned char *)&g_players[px])[18] & 0xc0) == 0xc0)
                human = 1;
            else
                human = 0;
        }
    }
    if (human) {
        found = 0;
        for (px = 1; px < 5; px++)
            for (wdev = 1; wdev < 5; wdev++)
                for (wbat = 1; wbat < 5; wbat++)
                    for (wdess = 1; wdess < 5; wdess++)
                        for (wconp = 1; wconp < 5; wconp++)
                            if (wconp + wdess + wbat + wdev == 8
                                && (rnd(4) > 3 || !found)) {
                                points = g_players[g_cur_player].develop * wdev / 2
                                  + g_players[g_cur_player].battles * wbat / 2
                                  + g_players[g_cur_player].conquest * wconp / 2
                                  + g_players[g_cur_player].destruct * wdess / 2;
                                if (points > best) {
                                    best = points;
                                    g_players[g_cur_player].w_dev = wdev;
                                    g_players[g_cur_player].w_bat = wbat;
                                    g_players[g_cur_player].w_con = wconp;
                                    g_players[g_cur_player].w_des = wdess;
                                }
                            }
    }
}

/* 0000:2D0F -- xenophobes (option 3): each of the two xenophobe fleets
 * may vanish, appear somewhere, or move on to another star */
void xeno_turn()
{
    int i;
    WINDOW *cur;

    win_current(&cur);
    win_select(g_mapwin);
    for (i = 0; i < 2; i++)
        if (g_xeno[i].on) {
            if (rnd(100) < 15) {
                g_xeno[i].on = 0;
                map_cell(g_xeno[i].x, g_xeno[i].y, 0, i * 4);
            } else if (g_grid[g_xeno[i].x][g_xeno[i].y] <= -1
                       || g_grid[g_xeno[i].x][g_xeno[i].y] >= 54
                       || rnd(10) > 6)
                xeno_move(i);
        } else if (rnd(100) < 15) {
            g_xeno[i].on = 1;
            g_xeno[i].y = rnd(23) - 1;
            g_xeno[i].x = rnd(34) - 1;
            map_cell(g_xeno[i].x, g_xeno[i].y, 1, i * 4);
        }
    win_select(cur);
}

/* 0000:2E8D -- moves xenophobe fleet i towards the most attractive star:
 * near, with many owned planets, not where the other fleet is */
void xeno_move(i)
int i;
{
    int k, plv, hi_score, sp, j, dest, here, score, moved;

    here = g_grid[g_xeno[i].x][g_xeno[i].y];
    hi_score = 0;
    dest = rnd(54) - 1;
    for (sp = 0; sp < 54; sp++) {
        if (sp == here)
            continue;
        score = rnd(5) - star_dist(&g_xeno[i], &g_stars[sp]) / 3 + 2;
        if (g_stars[sp].nplanets > 0)
            for (plv = g_stars[sp].first_planet;
                 plv < g_stars[sp].first_planet + g_stars[sp].nplanets; plv++)
                if (g_planets[plv].owner > 0) {
                    score += 2;
                    continue;
                }
        for (j = 0; j < 2; j++)
            if (g_stars[sp].x == g_xeno[j].y && g_stars[sp].y == g_xeno[j].x
                && g_xeno[i].on)
                score = 0;
        if (score > hi_score) {
            hi_score = score;
            dest = sp;
        }
    }
    moved = 0;
    for (k = 0; k < 12; k++) {
        if (moved)
            break;
        map_cell(g_xeno[i].x, g_xeno[i].y, 0, i * 4);
        hex_step(&g_xeno[i], star_dir(&g_xeno[i], &g_stars[dest]));
        map_cell(g_xeno[i].x, g_xeno[i].y, 1, i * 4);
        delay((long)4);
        if (g_grid[g_xeno[i].x][g_xeno[i].y] > -1 && g_grid[g_xeno[i].x][g_xeno[i].y] < 54)
            moved = 1;
    }
}
