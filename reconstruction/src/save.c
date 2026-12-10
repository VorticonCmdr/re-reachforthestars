/*
 * save.c -- saving and restoring games, RFTS.INI, disk prompts
 * (code segment 1BFD)
 *
 * Reconstructed from RFTS.EXE v3.01, image 0x1BFD7-0x1CCD4.
 */

#include "rfts.h"

char *g_savename = "01234567.RFS";  /* save_name_set overwrites the 8 digits */
int g_1662 = 0;

/* 1BFD:0007 -- write the game to g_savename */
void game_save()
{
    int lenv, fd0, u, i, ver;

    busy_show(1);
    fd0 = open(g_savename, 0x8102, 0x180);
    if (fd0 == -1) {
        err_box("Error when opening file", 0);
        return;
    }
    ver = 8;
    if (write(fd0, &ver, 2) != -1
        && write(fd0, g_stars, 0x654) != -1
        && write(fd0, g_planets, 0xaf8) != -1
        && write(fd0, g_plans, 0x11b8) != -1
        && write(fd0, g_players, 0x6e) != -1
        && write(fd0, g_3206, 0x82) != -1
        && write(fd0, g_fleets, 0x948) != -1
        && write(fd0, g_marks, 0xc) != -1
        && write(fd0, g_options, 0x18) != -1
        && write(fd0, g_costs, 0x3e) != -1
        && write(fd0, g_speed, 0xc) != -1
        && write(fd0, &g_587E, 2) != -1
        && write(fd0, &g_2AB4, 2) != -1
        && write(fd0, &g_03F8, 2) != -1
        && write(fd0, &g_5B78, 2) != -1
        && write(fd0, &g_cur_player, 2) != -1
        && write(fd0, &g_587C, 2) != -1) {
        i = 1;
        do {
            lenv = str_len2(g_names[i]) + 1;
            if (write(fd0, &lenv, 2) == -1)
                break;
            if (write(fd0, g_names[i], lenv) == -1)
                break;
        } while (++i < 5);
        if (i == 5) {
            close(fd0);
            win_close(&g_busywin);
            return;
        }
    }
    err_box("Error while writing file", 0);
    close(fd0);
}

/* 1BFD:0284 -- error box: two centred lines, a buzz, wait for a key.
 * detail 0 shows the C library's message for errno. */
void err_box(msg, detail)
char *msg, *detail;
{
    int wpw, l12, evx, width0, i;
    WINDOW win;
    int l2;

    if (g_winlist == &g_busywin)
        win_close(&g_busywin);
    g_1662 = 0;
    if (detail == 0) {
        detail = strerror(0);
        for (i = 0; detail[i] != '\n'; i++)
            ;
        detail[i] = 0;
    }
    l2 = str_len2(detail);
    l12 = str_len2(msg);
    width0 = l12 > l2 ? l12 : l2;
    width0 += 3;
    wpw = win_create(&win, 0, 0, 0, 0, width0, 2, width0, 2, 0, 31, 1, "",
                     g_page ? 1 : 0, (WINDOW *)-1);
    gotoxy((width0 - l12) / 2, 0);
    win_puts(msg);
    gotoxy((width0 - l2) / 2, 1);
    win_puts(detail);
    win_raise(wpw);
    buzz(5);
    while (!poll_event(&evx))
        ;
    win_close(wpw);
}

/* 1BFD:03C7 -- "Save Game As.." */
void game_save_as()
{
    int r2;
    char *name;

    disk_prompt(0);
    name = g_31E2;
    if ((r2 = file_choose(&name, "*.RFS")) >= 0) {
        if (r2) {
            free(name);
            g_1662 = 0;
            err_box("Error accessing directory", "");
        } else {
            free(g_31E2);
            g_31E2 = name;
            g_1662 = 1;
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
    int r0, adv;
    char *names;

    disk_prompt(0);
    names = g_31E2;
    if ((r0 = file_choose(&names, "*.RFS")) >= 0) {
        if (r0) {
            free(names);
            g_1662 = 0;
            err_box("Error accessing directory", "");
        } else {
            free(g_31E2);
            g_31E2 = names;
            g_1662 = 1;
            save_name_set();
            game_load();
            if (g_idle_hook_on) {
                g_2E54 = 0;
                f_0000_14E1();
                page_lists(0);
                page_set(0);
                stars_redraw();
                f_0000_1512();
                /* adv is never set: the windows are rebuilt at random */
                if (adv != g_5162) {
                    win_close(g_2F0C);
                    plan_open();
                    win_close(g_fleetwin);
                    fleet_init();
                }
                f_0720_0C77();
                win_drawitems(g_optwin);
                win_close(g_2D74);
                f_0720_198A(0);
                win_drawitems(g_2D74);
                win_unlink(g_2D74);
                win_close(g_2D94);
                f_0720_2058(0);
                win_drawitems(g_2D94);
                win_unlink(g_2D94);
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
        g_savename[i] = g_31E2[i];
}

/* 1BFD:05F7 -- read the game from g_savename */
void game_load()
{
    int lenv, fd0, u, i, ver;

    busy_show(0);
    fd0 = open(g_savename, 0x8002, 0x100);
    if (fd0 == -1) {
        err_box("Error when opening file", 0);
        return;
    }
    if (read(fd0, &ver, 2) != -1) {
        if (ver <= 7 || ver > 8) {
            err_box("Unable to read file", "File created by incompatible version of RFTS");
            return;
        }
        if (read(fd0, g_stars, 0x654) != -1
            && read(fd0, g_planets, 0xaf8) != -1
            && read(fd0, g_plans, 0x11b8) != -1
            && read(fd0, g_players, 0x6e) != -1
            && read(fd0, g_3206, 0x82) != -1
            && read(fd0, g_fleets, 0x948) != -1
            && read(fd0, g_marks, 0xc) != -1
            && read(fd0, g_options, 0x18) != -1
            && read(fd0, g_costs, 0x3e) != -1
            && read(fd0, g_speed, 0xc) != -1
            && read(fd0, &g_587E, 2) != -1
            && read(fd0, &g_2AB4, 2) != -1
            && read(fd0, &g_03F8, 2) != -1
            && read(fd0, &g_5B78, 2) != -1
            && read(fd0, &g_58DC, 2) != -1
            && read(fd0, &g_587C, 2) != -1) {
            i = 1;
            do {
                if (read(fd0, &lenv, 2) == -1)
                    break;
                g_names[i] = malloc(lenv);
                if (read(fd0, g_names[i], lenv) == -1)
                    break;
            } while (++i < 5);
            if (i == 5) {
                close(fd0);
                if (ver < 8)
                    g_1662 = 0;
                f_0720_18D8();
                fleets_reindex();
                g_2AB6 = 1;
                g_61DA = 1;
                win_close(&g_busywin);
                return;
            }
        }
    }
    err_box("Error while reading file");
    close(fd0);
}

/* 1BFD:08A4 -- "Saving game..." / "Loading saved game..." */
void busy_show(saving)
int saving;
{
    int cw, a, bx, w;

    w = saving ? 14 : 21;
    win_center(&a, &bx, &cw, w, 2);
    win_create(&g_busywin, 0, 0, 0, 0, w, 1, w, 1, 0, 31, 1, (char *)0, cw, (WINDOW *)-1);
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
    int cw, a, bx, ok;
    WINDOW *wpw;
    int fds, ev2, width;
    WINDOW win;

    if (g_floppy) {
        width = after ? 26 : 29;
        win_center(&a, &bx, &cw, width, 2);
        win_select(wpw = win_create(&win, 0, 0, 0, 0, width, 2, width, 2, 0, 31, 1,
                                    (char *)0, cw, (WINDOW *)-1));
        gotoxy(0, 0);
        win_puts("Please insert ");
        win_puts(after ? "program" : "saved game");
        win_puts(" disk");
        gotoxy((width - 23) / 2, 1);
        win_puts("Press RETURN when ready");
        win_show(wpw);
        do {
            while (!poll_event(&ev2) || ev2 != 13)
                ;
            if (after) {
                f_0F96_29F4(g_curdir[1]);
                if (chdir(g_curdir) < 0 || (fds = open("RFTS.EXE", 0x8002, 0x100), fds == -1)) {
                    ok = 0;
                    buzz(1);
                } else {
                    close(fds);
                    ok = 1;
                }
            } else
                ok = 1;
        } while (!ok);
        win_close(wpw);
    }
    f_0F96_29F4(*(after ? g_curdir : g_savedir));
    if (chdir(after ? g_curdir : g_savedir) < 0)
        err_box("Error when changing directory", 0);
}

/* 1BFD:0B0E -- read RFTS.INI (written by SETUP) */
void config_load()
{
    int len0, fd, ver;

    g_curdir = getcwd((char *)0, 50);
    fd = open("RFTS.INI", 0x8002, 0x100);
    if (fd == -1)
        printf("Error when opening setup file");
    else if (read(fd, &ver, 2) == -1)
        ;
    else if (ver != 0xa02)
        printf("Setup file created by incompatible version of RFTS");
    else if (read(fd, &g_card, 1) != -1
             && read(fd, &g_2AAC, 1) != -1
             && read(fd, &g_3296, 1) != -1
             && read(fd, &g_5804, 1) != -1
             && read(fd, &g_sound_on, 2) != -1
             && read(fd, &g_5AFC, 2) != -1
             && read(fd, &len0, 2) != -1
             && (g_savedir = malloc(len0), read(fd, g_savedir, len0) != -1)) {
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
