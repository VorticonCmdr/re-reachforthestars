/*
 * setup.c -- start-up: colours, menus, map and command-bar windows
 * (code segment 09B7)
 *
 * Reconstructed from RFTS.EXE v3.01, image 0x09B77-0x0A4CC.
 */

#include "rfts.h"

/* 09B7:0007 -- text attributes for the display adapter */
void colors_init()
{
    if (g_card == 1 && !g_hires || g_card == 3 && g_hires == 1) {
        g_attr_dim = 3;
        g_attr_alert = 0x31;
        g_attr_hi = 2;
        g_attr_lo = 3;
        g_attr_btn = 0x32;
        g_attr_emph = 0x1e;
        g_attr_mark = 0x1e;
        g_starattr[2] = 1;
    } else {
        g_attr_dim = 1;
        g_attr_alert = 0x4f;
        g_attr_hi = 0xf;
        g_attr_lo = 7;
        g_attr_btn = 0x4f;
        g_attr_emph = 0x1e;
        g_attr_mark = 0x1e;
        g_starattr[2] = 0xe;
    }
    if (g_card == 2 || g_card == 1 && g_hires == 1) {
        g_attr_dim = 0xd;
        g_attr_lo = 0xd;
        g_attr_btn = 0x80;
        g_attr_emph = 0x80;
    }
    if (g_mono == 1) {
        g_attr_mark = 0x80;
        g_attr_emph = 0x80;
        g_attr_btn = 0x80;
        if (g_card == 0 || g_card == 5 || g_card == 6)
            g_attr_dim = 0x80;
    }
}

/* 09B7:00F4 -- set up the screen, menus and windows */
void game_setup()
{
    long now;
    int u2v, width, row, u1;

    config_load();
    int24_hook();
    win_init();
    if (g_card == 3)
        mem_claim();
    now = bios_ticks();
    srand((unsigned)now);
    view_init();
    colors_init();
    speeds_init();
    g_savebase = strdup("        ");
    g_have_savename = 0;
    g_page1_on = 0;
    row = g_scr_rows - 1;

    width = str_len("Restore Game..");
    g_filemenu = win_create(&g_filemenu_s, 1, row - 7, 0, 0, width, 5, width, 5, 0, 3, 1,
                            "File Menu", 0, (WINDOW *)-1);
    width = str_len("Explored Systems ");
    g_statmenu = win_create(&g_statmenu_s, 7, row - 9, 0, 0, width, 7, width, 7, 0, 3, 1,
                            "Status Menu", 0, (WINDOW *)-1);
    width = str_len("Return to DOS");
    g_quitmenu = win_create(&g_quitmenu_s, 10, 10, 0, 0, width, 2, width, 2, 0, 3, 1,
                            "Quit", 0, (WINDOW *)-1);
    item_add(g_filemenu, 0, 0, "Save Game", 0x2100);
    item_add(g_filemenu, 0, 1, "Save Game As..", 0x2100);
    item_add(g_filemenu, 0, 2, "Restore Game..", 0x2100);
    item_add(g_filemenu, 0, 3, "End Game", 0x2100);
    item_add(g_filemenu, 0, 4, "Quit", 0x2100);
    item_add(g_statmenu, 0, 0, "Full Map", 0x2100);
    item_add(g_statmenu, 0, 1, "VP Report", 0x2100);
    item_add(g_statmenu, 0, 2, "Task Force Report", 0x2100);
    item_add(g_statmenu, 0, 3, "Explored Systems", 0x2100);
    item_add(g_statmenu, 0, 4, "Options", 0x2100);
    item_add(g_statmenu, 0, 5, "Production Costs", 0x2100);
    item_add(g_statmenu, 0, 6, "Movement Points", 0x2100);
    item_add(g_quitmenu, 0, 0, "Cancel", 0x2100);
    item_add(g_quitmenu, 0, 1, "Return to DOS", 0x2100);
    win_drawitems(g_filemenu);
    win_drawitems(g_statmenu);
    win_drawitems(g_quitmenu);
    win_unlink(g_filemenu);
    win_unlink(g_statmenu);
    win_unlink(g_quitmenu);

    item_add(g_cmdbar, 1, row, "File", 0x2100);
    item_add(g_cmdbar, 7, row, "Status", 0x2100);
    item_add(g_cmdbar, 14, row, "AutoExp", 0x2000);
    item_add(g_cmdbar, 22, row, "EndTurn", 0x2100);
    item_add(g_cmdbar, 30, row, "AutoTurn", 0x2100);
    item_add(g_mapwin, 1, row, "File", 0x2100);
    item_add(g_mapwin, 7, row, "Status", 0x2100);
    item_add(g_mapwin, 14, row, "AutoExp", 0x2100);
    item_add(g_mapwin, 22, row, "EndTurn", 0x2100);
    item_add(g_mapwin, 30, row, "AutoTurn", 0x2100);

    width = str_len(g_optnames[7]) + 4;
    win_select(g_optwin = win_create(&g_optwin_s, 0, 0, 0, 0, width, 12, width, 14, 0, 31, 1,
                                     g_opttitle[0], 0, (WINDOW *)-1));
    item_add(g_optwin, 3, 0, g_optnames[0], (g_options[0] ? 0x200 : 0) + 0x1100);
    item_add(g_optwin, 3, 1, g_optnames[1], (g_options[1] ? 0x200 : 0) + 0x1100);
    item_add(g_optwin, 3, 2, g_optnames[2], (g_options[2] ? 0x200 : 0) + 0x1100);
    item_add(g_optwin, 3, 3, g_optnames[3], (g_options[3] ? 0x200 : 0) + 0x1100);
    item_add(g_optwin, 3, 4, g_optnames[4], (g_options[4] ? 0x200 : 0) + 0x1100);
    item_add(g_optwin, 3, 5, g_optnames[5], (g_options[5] ? 0x200 : 0) + 0x1100);
    item_add(g_optwin, 3, 6, g_optnames[6],
             g_advanced ? 0x1000 : (g_options[6] ? 0x200 : 0) + 0x1100);
    item_add(g_optwin, 3, 7, g_optnames[7],
             g_advanced ? 0x1000 : (g_options[7] ? 0x200 : 0) + 0x1100);
    item_add(g_optwin, 3, 8, g_optnames[8], (g_options[8] ? 0x200 : 0) + 0x1100);
    item_add(g_optwin, 3, 9, g_optnames[9], (g_options[9] ? 0x200 : 0) + 0x1100);
    item_add(g_optwin, 3, 10, g_optnames[10], (g_options[10] ? 0x200 : 0) + 0x1100);
    item_add(g_optwin, 3, 11, g_optnames[11], (g_options[11] ? 0x200 : 0) + 0x1100);
    item_add(g_optwin, 3, 13, "Done", 0x2100);
    item_add(g_optwin, 8, 13, "Cancel", 0x2100);
    win_drawitems(g_optwin);
    win_unlink(g_optwin);
    win_drawitems(g_cmdbar);
    win_show(g_cmdbar);
    scr_save();
    page_lists(0);
    g_page = 0;
    video_off();
    scr_page(0);
}

/* 09B7:07F9 -- the map window and the command bar */
void view_init()
{
    int u2;
    RECT screen_rc;
    int u1, i2;
    RECT bar_rc;
    int dy, dx;

    rect_set(&screen_rc, g_scr_left, g_scr_top, g_scr_cols, g_scr_rows);
    rect_set(&bar_rc, g_scr.left, g_scr.top, g_scr.right, g_scr.bottom);
    dx = screen_rc.right - screen_rc.left;
    dy = screen_rc.bottom - screen_rc.top;
    g_map_cols = dx / 2;
    g_map_rows = (dy - 2) / 2;
    if (g_map_cols >= 34)
        g_map_cols = 34;
    if (g_map_rows >= 23)
        g_map_rows = 23;
    g_mapwin = win_create(&g_mapwin_s, screen_rc.left, screen_rc.top, 0, 0, screen_rc.right, screen_rc.bottom,
                          screen_rc.right, screen_rc.bottom, 0, 7, 0, (char *)0, 10, (WINDOW *)-1);
    g_cmdbar = win_create(&g_cmdbar_s, bar_rc.left, bar_rc.top, 0, 0, bar_rc.right, bar_rc.bottom,
                          bar_rc.right, bar_rc.bottom, 0, 7, 0, (char *)0, 1, (WINDOW *)-1);
    g_map_lines = g_map_rows * 2;
    win_select(g_mapwin);
    for (i2 = 0; i2 < 54; i2++)
        g_twinkle_frame[i2] = i2 % 3;
}

/* 09B7:0925 -- ship speeds by type */
void speeds_init()
{
    int unused;

    costs_std();
    g_speed[0] = 10;
    g_speed[1] = 5;
    g_speed[2] = 5;
    g_speed[3] = 8;
    g_speed[4] = 12;
    g_speed[5] = 17;
}
