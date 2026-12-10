/*
 * rfts.h -- shared declarations for the reconstruction.
 * Globals are named by their DGROUP offset until we know what they are.
 * K&R style (no prototypes) to match MSC 4.0-era code.
 */

#include <stdio.h>
#include <stdlib.h>

/* ---- window library types (segment 0F96). Fields named _xx are not
 * understood yet; the number is the byte offset. */
typedef struct item {
    int  _00, _02, _04, _06, _08, _0a, _0c;
    struct item *next;          /* +0E */
} ITEM;

typedef struct window {
    int  _00;
    int  x;                     /* +02 */
    int  _04, _06, _08, _0a, _0c, _0e, _10;
    int  cols;                  /* +12 width of the buffer in cells */
    int  f14;                   /* +14 */
    int  shown;                 /* +16 nonzero while on screen */
    unsigned char *buf;         /* +18 char/attribute pairs */
    int  _1a, _1c;
    unsigned char flags;        /* +1E bits 0-2 type, 0x10 highlight */
    unsigned char _1f;
    int  f20;                   /* +20 */
    int  _22;
    int  row;                   /* +24 cursor */
    int  col;                   /* +26 */
    int  _28;
    int  f2a;                   /* +2A */
    struct window *next;        /* +2C */
    int  _2e, _30;
    ITEM *items;                /* +32 */
} WINDOW;

typedef struct rect {
    int top, left, bottom, right;
} RECT;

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

/* ---- window assembly routines (segment 0F96) */
void gotoxy();          /* 0F96:1C73  (int x, int y) */
void win_putc();        /* 0F96:1D09  (int c) */
void win_redraw();      /* 0F96:1F83  (WINDOW *w) */
void win_hide();        /* 0F96:1FA9  (WINDOW *w) */

/* ---- not yet reconstructed */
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
extern int g_57F6;                  /* DGROUP:57F6 */
extern int g_32D0;                  /* DGROUP:32D0 */
extern int g_2D96;                  /* DGROUP:2D96 */
