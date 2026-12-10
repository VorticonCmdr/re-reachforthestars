/*
 * save.c -- saving and restoring games, RFTS.INI, disk prompts
 * (code segment 1BFD)
 *
 * Reconstructed from RFTS.EXE v3.01, image 0x1BFD7-0x1CCD4.
 */

#include "rfts.h"

char *g_savename = "01234567.RFS";  /* save_name_set overwrites the 8 digits */
int g_have_savename = 0;

/* 1BFD:0007 -- write the game to g_savename */
void game_save()
{
    int lenv, fh, u, i, ver;

    busy_show(1);
    fh = open(g_savename, 0x8102, 0x180);
    if (fh == -1) {
        err_box("Error when opening file", 0);
        return;
    }
    ver = 8;
    if (write(fh, &ver, 2) != -1
        && write(fh, g_stars, 0x654) != -1
        && write(fh, g_planets, 0xaf8) != -1
        && write(fh, g_plans, 0x11b8) != -1
        && write(fh, g_players, 0x6e) != -1
        && write(fh, g_ai, 0x82) != -1
        && write(fh, g_fleets, 0x948) != -1
        && write(fh, g_xeno, 0xc) != -1
        && write(fh, g_options, 0x18) != -1
        && write(fh, g_costs, 0x3e) != -1
        && write(fh, g_speed, 0xc) != -1
        && write(fh, &g_turn, 2) != -1
        && write(fh, &g_init_rps, 2) != -1
        && write(fh, &g_game_len, 2) != -1
        && write(fh, &g_prod_turn, 2) != -1
        && write(fh, &g_cur_player, 2) != -1
        && write(fh, &g_ovw_check, 2) != -1) {
        i = 1;
        do {
            lenv = str_len2(g_names[i]) + 1;
            if (write(fh, &lenv, 2) == -1)
                break;
            if (write(fh, g_names[i], lenv) == -1)
                break;
        } while (++i < 5);
        if (i == 5) {
            close(fh);
            win_close(&g_busywin);
            return;
        }
    }
    err_box("Error while writing file", 0);
    close(fh);
}

/* 1BFD:0284 -- error box: two centred lines, a buzz, wait for a key.
 * detail 0 shows the C library's message for errno. */
void err_box(msg, detail)
char *msg, *detail;
{
    int wptr, mlen, key, wd, i;
    WINDOW win;
    int dlen;

    if (g_winlist == &g_busywin)
        win_close(&g_busywin);
    g_have_savename = 0;
    if (detail == 0) {
        detail = strerror(0);
        for (i = 0; detail[i] != '\n'; i++)
            ;
        detail[i] = 0;
    }
    dlen = str_len2(detail);
    mlen = str_len2(msg);
    wd = mlen > dlen ? mlen : dlen;
    wd += 3;
    wptr = win_create(&win, 0, 0, 0, 0, wd, 2, wd, 2, 0, 31, 1, "",
                     g_page ? 1 : 0, (WINDOW *)-1);
    gotoxy((wd - mlen) / 2, 0);
    win_puts(msg);
    gotoxy((wd - dlen) / 2, 1);
    win_puts(detail);
    win_raise(wptr);
    buzz(5);
    while (!poll_event(&key))
        ;
    win_close(wptr);
}

/* 1BFD:03C7 -- "Save Game As.." */
void game_save_as()
{
    int err;
    char *name;

    disk_prompt(0);
    name = g_savebase;
    if ((err = file_choose(&name, "*.RFS")) >= 0) {
        if (err) {
            free(name);
            g_have_savename = 0;
            err_box("Error accessing directory", "");
        } else {
            free(g_savebase);
            g_savebase = name;
            g_have_savename = 1;
            save_name_set();
            game_save();
        }
    }
    disk_prompt(1);
}

/* 1BFD:0450 -- "Save Game" */
void game_save_quick()
{
    disk_prompt(0);
    game_save();
    disk_prompt(1);
}

/* 1BFD:0477 -- "Restore Game.." */
void game_restore()
{
    int err, adv;
    char *fname;

    disk_prompt(0);
    fname = g_savebase;
    if ((err = file_choose(&fname, "*.RFS")) >= 0) {
        if (err) {
            free(fname);
            g_have_savename = 0;
            err_box("Error accessing directory", "");
        } else {
            free(g_savebase);
            g_savebase = fname;
            g_have_savename = 1;
            save_name_set();
            game_load();
            if (g_idle_hook_on) {
                g_plan_shown = 0;
                wins_close();
                page_lists(0);
                page_set(0);
                stars_redraw();
                ai_done();
                /* adv is never set: the windows are rebuilt at random */
                if (adv != g_advanced) {
                    win_close(g_planwin);
                    plan_open();
                    win_close(g_fleetwin);
                    fleet_init();
                }
                opt_items();
                win_drawitems(g_optwin);
                win_close(g_costwin);
                costs_window(0);
                win_drawitems(g_costwin);
                win_unlink(g_costwin);
                win_close(g_movewin);
                moves_window(0);
                win_drawitems(g_movewin);
                win_unlink(g_movewin);
            }
        }
    }
    disk_prompt(1);
}

/* 1BFD:05D2 -- copy the chosen name over the first 8 characters */
void save_name_set()
{
    register int i;

    for (i = 0; i < 8; i++)
        g_savename[i] = g_savebase[i];
}

/* 1BFD:05F7 -- read the game from g_savename */
void game_load()
{
    int lenv, fh, u, i, ver;

    busy_show(0);
    fh = open(g_savename, 0x8002, 0x100);
    if (fh == -1) {
        err_box("Error when opening file", 0);
        return;
    }
    if (read(fh, &ver, 2) != -1) {
        if (ver <= 7 || ver > 8) {
            err_box("Unable to read file", "File created by incompatible version of RFTS");
            return;
        }
        if (read(fh, g_stars, 0x654) != -1
            && read(fh, g_planets, 0xaf8) != -1
            && read(fh, g_plans, 0x11b8) != -1
            && read(fh, g_players, 0x6e) != -1
            && read(fh, g_ai, 0x82) != -1
            && read(fh, g_fleets, 0x948) != -1
            && read(fh, g_xeno, 0xc) != -1
            && read(fh, g_options, 0x18) != -1
            && read(fh, g_costs, 0x3e) != -1
            && read(fh, g_speed, 0xc) != -1
            && read(fh, &g_turn, 2) != -1
            && read(fh, &g_init_rps, 2) != -1
            && read(fh, &g_game_len, 2) != -1
            && read(fh, &g_prod_turn, 2) != -1
            && read(fh, &g_resume_player, 2) != -1
            && read(fh, &g_ovw_check, 2) != -1) {
            i = 1;
            do {
                if (read(fh, &lenv, 2) == -1)
                    break;
                g_names[i] = malloc(lenv);
                if (read(fh, g_names[i], lenv) == -1)
                    break;
            } while (++i < 5);
            if (i == 5) {
                close(fh);
                if (ver < 8)
                    g_have_savename = 0;
                grid_init();
                fleets_reindex();
                g_end_turn = 1;
                g_restored = 1;
                win_close(&g_busywin);
                return;
            }
        }
    }
    err_box("Error while reading file");
    close(fh);
}

/* 1BFD:08A4 -- "Saving game..." / "Loading saved game..." */
void busy_show(saving)
int saving;
{
    int pgno, xpos, top_y, width;

    width = saving ? 14 : 21;
    win_center(&xpos, &top_y, &pgno, width, 2);
    win_create(&g_busywin, 0, 0, 0, 0, width, 1, width, 1, 0, 31, 1, (char *)0, pgno, (WINDOW *)-1);
    win_select(&g_busywin);
    gotoxy(0, 0);
    win_puts(saving ? "Saving game..." : "Loading saved game...");
    win_show(&g_busywin);
}

/* 1BFD:0949 -- on floppy systems, ask for the program (after = 1) or the
 * saved-game disk, then change to that disk's directory */
void disk_prompt(after)
int after;
{
    int vidpage, left, top, ok;
    WINDOW *dialog;
    int fh, evt, width;
    WINDOW win;

    if (g_floppy) {
        width = after ? 26 : 29;
        win_center(&left, &top, &vidpage, width, 2);
        win_select(dialog = win_create(&win, 0, 0, 0, 0, width, 2, width, 2, 0, 31, 1,
                                    (char *)0, vidpage, (WINDOW *)-1));
        gotoxy(0, 0);
        win_puts("Please insert ");
        win_puts(after ? "program" : "saved game");
        win_puts(" disk");
        gotoxy((width - 23) / 2, 1);
        win_puts("Press RETURN when ready");
        win_show(dialog);
        do {
            while (!poll_event(&evt) || evt != 13)
                ;
            if (after) {
                set_drive(g_curdir[1]);
                if (chdir(g_curdir) < 0 || (fh = open("RFTS.EXE", 0x8002, 0x100), fh == -1)) {
                    ok = 0;
                    buzz(1);
                } else {
                    close(fh);
                    ok = 1;
                }
            } else
                ok = 1;
        } while (!ok);
        win_close(dialog);
    }
    set_drive(*(after ? g_curdir : g_savedir));
    if (chdir(after ? g_curdir : g_savedir) < 0)
        err_box("Error when changing directory", 0);
}

/* 1BFD:0B0E -- read RFTS.INI (written by SETUP) */
void config_load()
{
    int length, fd, ver;

    g_curdir = getcwd((char *)0, 50);
    fd = open("RFTS.INI", 0x8002, 0x100);
    if (fd == -1)
        printf("Error when opening setup file");
    else if (read(fd, &ver, 2) == -1)
        ;
    else if (ver != 0xa02)
        printf("Setup file created by incompatible version of RFTS");
    else if (read(fd, &g_card, 1) != -1
             && read(fd, &g_hires, 1) != -1
             && read(fd, &g_mono, 1) != -1
             && read(fd, &g_video_flags, 1) != -1
             && read(fd, &g_sound_on, 2) != -1
             && read(fd, &g_twinkle_on, 2) != -1
             && read(fd, &length, 2) != -1
             && (g_savedir = malloc(length), read(fd, g_savedir, length) != -1)) {
        close(fd);
        g_floppy = *g_savedir == *g_curdir && (*g_savedir == 'B' || *g_savedir == 'A');
        return;
    } else
        printf("Error when reading Setup file");
    printf("\nPlease run SETUP\n");
    close(fd);
    exit(1);
}

/* 1BFD:0C9D -- load the Hercules font */
void hgc_font(buf)
char *buf;
{
    register int fd;

    fd = open("HGC.FNT", 0x8002, 0x100);
    if (fd != -1 && read(fd, buf, 0x700) != -1)
        close(fd);
    else {
        printf("Error when opening font file\nUnable to run RFTS\n");
        close(fd);
        exit(1);
    }
}
