/*
 * rfts.h -- shared declarations for the reconstruction.
 * Globals are named by their DGROUP offset until we know what they are.
 * K&R style (no prototypes) to match MSC 4.0-era code.
 */

#include <stdio.h>
#include <stdlib.h>

/* ---- window library types (segment 0F96). Fields named _xx are not
 * understood yet; the number is the byte offset. */
typedef struct item {            /* menu item / field in a window, 16 bytes */
    int  y;                     /* +00 */
    int  x;                     /* +02 */
    int  _04;
    int  flags;                 /* +06 0x200 tick, 0x1000 dot, 0x800 arrow */
    int  _08, _0a, _0c;
    struct item *next;          /* +0E */
} ITEM;

typedef struct point {
    int y, x;
} POINT;

typedef struct rect {
    int top, left, bottom, right;
} RECT;

typedef struct window {         /* 0x36 bytes */
    RECT frame;                 /* +00 on screen, including the border */
    RECT view;                  /* +08 part of the buffer shown */
    int  rows;                  /* +10 buffer size in cells */
    int  cols;                  /* +12 */
    char *title;                /* +14 */
    int  shown;                 /* +16 nonzero while on screen */
    unsigned char *buf;         /* +18 char/attribute pairs */
    int  attr;                  /* +1A current text attribute */
    int  _1c;
    int  flags;                 /* +1E bit 0 page, bits 0-2 type, 0x10 highlight */
    int  border;                /* +20 border width (0/1) */
    int  _22;
    int  row;                   /* +24 cursor */
    int  col;                   /* +26 */
    int  _28;
    int  f2a;                   /* +2A */
    struct window *next;        /* +2C */
    int  _2e, _30;
    ITEM *items;                /* +32 */
    ITEM *cur;                  /* +34 selected item */
} WINDOW;


/* ---- speaker.asm (segment 0F96) */
void spk_on();          /* 0F96:29BA */
void spk_off();         /* 0F96:29C1 */
void spk_freq();        /* 0F96:29C8  (int hz) */
long bios_ticks();      /* 0F96:29E0 */

/* ---- timer.c (segment 0F96) */
void delay();           /* 0F96:1BBD  (long ticks) */
void tone();            /* 0F96:1C08  (int hz, long ticks) */

/* ---- win.c (segment 0F96) */
void win_unlink();      /* 0F96:04D8 */
void win_free();        /* 0F96:0497 */
void win_highlight();   /* 0F96:05B8 */
void win_select();      /* 0F96:03C7 */
void win_current();     /* 0F96:03EE */
void item_draw();       /* 0F96:0865 */
void page_lists();      /* 0F96:0A9D */
void page_set();        /* 0F96:0ACE */
void win_nop();         /* 0F96:0CD7 */
int  win_input();       /* 0F96:0D16 */

WINDOW *win_create();   /* 0F96:0181 */
void err_puts();        /* 0F96:0351 */
void win_puts();        /* 0F96:036B */
void item_add();        /* 0F96:06E3 */

/* ---- window assembly routines (segment 0F96) */
void scr_init();        /* 0F96:22AF */
void gotoxy();          /* 0F96:1C73  (int x, int y) */
void win_putc();        /* 0F96:1D09  (int c) */
void win_putca();       /* 0F96:1D49  (int c, int attr) */
void win_redraw();      /* 0F96:1F83  (WINDOW *w) */
void win_hide();        /* 0F96:1FA9  (WINDOW *w) */
void win_show();        /* 0F96:1DFC  (WINDOW *w) */
void scr_23A1();        /* 0F96:23A1 */
void scr_2507();        /* 0F96:2507 */
void scr_23C2();        /* 0F96:23C2  (int page) */

/* ---- not yet reconstructed */
void hgc_font();       /* 1BFD:0C9D  (char *buf) */
int  poll_event();      /* 0F96:222A  (char *ev) -> nonzero on key/mouse event (guess) */
void idle_hook();       /* 12DD:05C1 */

/* ---- sfx.c (segment 12A1) */
void buzz();            /* 12A1:0366  (int n) */

/* ---- globals (DGROUP) */
extern unsigned char g_flags_0F5C;  /* DGROUP:0F5C, bit 1 skips the title pause */
extern int g_idle_hook_on;          /* DGROUP:2960 */
extern int g_sound_on;              /* DGROUP:2998, probably the SETUP "Sound" option */

extern WINDOW *g_curwin;            /* DGROUP:58C8 current window */
extern WINDOW *g_winlist;           /* DGROUP:587A */
extern WINDOW *g_winlist1;          /* DGROUP:5B70 */
extern WINDOW *g_winlist2;          /* DGROUP:5100 */
extern int g_page;                  /* DGROUP:57F6 display page 0/1 */
extern int g_32D0;                  /* DGROUP:32D0 */
extern int g_2D96;                  /* DGROUP:2D96 */
extern unsigned char g_card;        /* DGROUP:5076 display: 0..4, 2 = Hercules */
extern unsigned char g_2AAC;        /* DGROUP:2AAC */
extern int g_scr_cols;              /* DGROUP:5B5C 40/80/90 */
extern int g_scr_rows;              /* DGROUP:5B5A 24/25 */
extern int g_5B56, g_5B58;          /* DGROUP:5B56, 5B58 */
extern RECT g_scr;                  /* DGROUP:5B5E */
extern int g_2956;                  /* DGROUP:2956 */
extern char *g_hgcbuf;              /* DGROUP:44D0 */
extern WINDOW g_filewin;            /* DGROUP:31AC "Choose File" dialog */
