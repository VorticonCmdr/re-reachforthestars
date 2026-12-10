/*
 * rfts.h -- shared declarations for the reconstruction.
 * Globals are named by their DGROUP offset until we know what they are.
 * K&R style (no prototypes) to match MSC 4.0-era code.
 */


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>

/* ---- window library types (segment 0F96). Fields named _xx are not
 * understood yet; the number is the byte offset. */
typedef struct item {            /* menu item / field in a window, 16 bytes */
    int  y;                     /* +00 */
    int  x;                     /* +02 */
    char *label;                /* +04 */
    unsigned flags;             /* +06 see ITEM_*; low 7 bits: cursor column in text */
    int  value;                 /* +08 number, or char * for 0x400 items */
    int  min;                   /* +0A */
    int  max;                   /* +0C */
    struct item *next;          /* +0E */
} ITEM;

/* ITEM.flags bits, as far as known */
#define ITEM_NOLIMITS   0x0080          /* number field shown without (min-max) */
#define ITEM_BRIGHT     0x0100
#define ITEM_TICK       0x0200          /* marker: check mark (0xFB) */
#define ITEM_TEXT       0x0400          /* label left of x, string value at x */
#define ITEM_ARROW      0x0800          /* marker: 0x09 */
#define ITEM_DOT        0x1000          /* marker: 0xFA */
#define ITEM_BUTTON     0x2000          /* selectable, drawn highlighted */
#define ITEM_NUMBER     0x4000          /* numeric field with min/max */
#define ITEM_OFF        0x8000          /* set while not highlighted */

typedef struct event {          /* 8 bytes, queued at g_evq */
    int  type;                  /* +00 1 = key */
    int  _02;
    int  key;                   /* +04 */
    struct event *next;         /* +06 */
} EVENT;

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
    int  btnmode;               /* +22 navigate buttons (1) or fields (0) */
    int  row;                   /* +24 cursor */
    int  col;                   /* +26 */
    int  _28;
    int  f2a;                   /* +2A */
    struct window *next;        /* +2C */
    int  _2e, _30;
    ITEM *items;                /* +32 */
    ITEM *cur;                  /* +34 selected item */
} WINDOW;


/* ---- asm.asm (segment 0F96, 0F96:1C63-30AF) */
void gotoxy();          /* 0F96:1C73 (int x, int y) cursor of g_curwin */
void win_putc();        /* 0F96:1D09 (int c) */
void win_putca();       /* 0F96:1D49 (int c, int attr) */
void win_show();        /* 0F96:1DFC (WINDOW *w) */
void win_redraw();      /* 0F96:1F83 (WINDOW *w) the frame's top edge and title */
void win_hide();        /* 0F96:1FA9 (WINDOW *w) */
void rect_attr();       /* 0F96:2186 (RECT *r, int attr) */
void rect_invert();     /* 0F96:2191 (RECT *r) */
int  poll_event();      /* 0F96:222A (int *ev) -> 1 if a key was read */
void kbd_flush();       /* 0F96:226D */
void hgc_clear_bottom(); /* 0F96:227A */
void scr_init();        /* 0F96:22AF video variables for g_card */
void video_off();       /* 0F96:23A1 */
void scr_page();        /* 0F96:23C2 (int page) 1 text, 0 graphics */
void scr_swap();        /* 0F96:2507 text screen <-> shadow buffer */
void scr_save();        /* 0F96:2524 text screen -> shadow buffer */
void shadow_clear();    /* 0F96:253A */
int  dir_list();        /* 0F96:2964 (char names[][9], int *n, char *pattern) */
void spk_on();          /* 0F96:29BA */
void spk_off();         /* 0F96:29C1 */
void spk_freq();        /* 0F96:29C8 (int hz) */
long bios_ticks();      /* 0F96:29E0 */
void set_drive();       /* 0F96:29F4 (int letter) */
int  rnd();             /* 0F96:2A06 (int n) -> 1..n */
void int24_hook();      /* 0F96:2A1C critical errors fail quietly */
void int24_unhook();    /* 0F96:2A38 and back to text mode 3 */
void video_mode();      /* 0F96:2AE2 (int card) */
int  pcx_load();        /* 0F96:2B45 (int card, char *name) -> -1/-2 on failure */
void buf_free();        /* 0F96:3081 */
void mem_claim();       /* 0F96:3095 */

/* ---- win.c (segment 0F96) */
void delay();           /* 0F96:1BBD  (long ticks) */
void tone();            /* 0F96:1C08  (int hz, long ticks) */

/* ---- win.c (segment 0F96) */
void win_unlink();      /* 0F96:04D8 */
void win_free();        /* 0F96:0497 */
void win_highlight();   /* 0F96:05B8 */
void win_select();      /* 0F96:03C7 */
void win_current();     /* 0F96:03EE */
void item_draw();       /* 0F96:0865 */
void item_mark();       /* 0F96:07EB */
void item_hilite();     /* 0F96:1308  (ITEM *it, int on) */
void item_flash();      /* 0F96:11E6 */
void item_next();       /* 0F96:124B */
void item_clamp();      /* 0F96:11AA */
void win_drawitems();   /* 0F96:0A15 */
int  win_getkey();      /* 0F96:0CE5 */
int  str_len2();        /* 0F96:1C40 */
void page_lists();      /* 0F96:0A9D */
void page_set();        /* 0F96:0ACE */
void win_nop();         /* 0F96:0CD7 */
int  win_input();       /* 0F96:0D16 */

WINDOW *win_create();   /* 0F96:0181 */
void err_puts();        /* 0F96:0351 */
void win_puts();        /* 0F96:036B */
void item_add();        /* 0F96:06E3 */
int  win_dialog();      /* 0F96:0AFF */

/* ---- more of win.c (segment 0F96) */
void win_pad();         /* 0F96:06A5 */
void rect_set();        /* 0F96:1427 */
void rect_clear();      /* 0F96:064D */

/* ---- not yet reconstructed */
void hgc_font();       /* 1BFD:0C9D  (char *buf) */
void idle_hook();       /* 12DD:05C1 */

/* ---- sfx.c (segment 12A1) */
void buzz();            /* 12A1:0366  (int n) */
void sfx_trill();       /* 12A1:00CA */
void sfx_double_buzz(); /* 12A1:01F9 */
void sfx_zap();         /* 12A1:0254 */

/* ---- globals (DGROUP) */
extern int    g_flags_0F5C;         /* DGROUP:0F5C, bit 1 skips the title pause */
extern int g_idle_hook_on;          /* DGROUP:2960 */
extern int g_sound_on;              /* DGROUP:2998, probably the SETUP "Sound" option */

extern WINDOW *g_curwin;            /* DGROUP:58C8 current window */
extern WINDOW *g_winlist;           /* DGROUP:587A */
extern WINDOW *g_winlist1;          /* DGROUP:5B70 */
extern WINDOW *g_winlist2;          /* DGROUP:5100 */
extern int g_page;                  /* DGROUP:57F6 display page 0/1 */
extern int g_xinc;                      /* DGROUP:32D0 column step of the window drawing code */
extern int g_yinc;                      /* DGROUP:2D96 row step (set to 1 by win_select) */
extern unsigned char g_card;        /* DGROUP:5076 display: 0..4, 2 = Hercules */
extern unsigned char g_hires;           /* DGROUP:2AAC RFTS.INI byte 3: 80 columns on CGA/Tandy */
extern int g_scr_cols;              /* DGROUP:5B5C 40/80/90 */
extern int g_scr_rows;              /* DGROUP:5B5A 24/25 */
extern int g_scr_top;                   /* DGROUP:5B56 screen origin, always 0 */
extern int g_scr_left;                  /* DGROUP:5B58 screen origin, always 0 */
extern RECT g_scr;                  /* DGROUP:5B5E */
extern int g_focus_ch;                  /* DGROUP:2956 title-bar fill of the active window (page 1) */
extern char *g_hgcbuf;              /* DGROUP:44D0 */
extern WINDOW g_filewin;            /* DGROUP:31AC "Choose File" dialog */
extern int g_attr_hi;               /* DGROUP:58D4 */
extern int g_attr_lo;               /* DGROUP:3288 */
extern char g_tmp[];                /* DGROUP:5B0A scratch for sprintf */
extern EVENT *g_evq;                /* DGROUP:2A74 pending events */
extern unsigned char g_mono;            /* DGROUP:3296 */
extern int g_attr_btn;                  /* DGROUP:2D78 attribute of a highlighted button (page 0) */

/* ================================================================
 * Game state (DGROUP). Field names starting with _ are not
 * understood yet; the number is the byte offset.
 * ================================================================ */

typedef struct hexpos {         /* a map position; map is a 23 x 34 torus */
    int x, y;
} HEXPOS;

typedef struct star {           /* 30 bytes, g_stars[54] */
    int  x, y;                  /* +00 */
    int  seen[5];               /* +04 by player 1..4 */
    int  _0e, _10, _12, _14, _16;
    int  nplanets;              /* +18 */
    int  first_planet;          /* +1A index into g_planets */
    int  nova;                  /* +1C >= 2: blocked */
} STAR;

typedef struct fleet {          /* 22 bytes, g_fleets[108], [0] unused */
    int  star;                  /* +00 where it is */
    unsigned owner : 3;         /* +02 player 1..4, 0 = free slot */
    unsigned state : 5;         /*     0 idle, 1 ordered, 2 moving */
    int  x, y;                  /* +04 */
    int  dest;                  /* +08 star, or -(planet+1) */
    int  ships[6];              /* +0A by ship type */
} FLEET;

typedef struct planet {         /* 26 bytes */
    int  star;                  /* +00 */
    int  num;
    unsigned klass : 2;         /* +04 index into g_planet_class */
    unsigned planned : 1;       /*     cleared after production */
    unsigned event : 3;         /*     1 riots, 2 rebels, 3 quakes, 4 pollution, 5 plague */
    unsigned : 10;
    int  owner;                 /* +06 */
    int  orig_owner;            /* +08 original owner (shown as "(n)") */
    int  pop_max, pop_cur;      /* +0A population: maximum, current */
    int  ind_max, industry;     /* +0E industry: second, first figure */
    int  soc_env, planet_env;   /* +12 environment */
    int  pdbs, armies;          /* +16 defence (second figure only in g_advanced games) */
} PLANET;

typedef struct player {         /* 22 bytes */
    int  home;                  /* +00 */
    int  rps, ship_rps, ind_rps, nav_rps;
    int  develop, battles;      /* +0A victory points by category */
    int  conquest, destruct;    /* +0E */
    unsigned w_dev : 3;         /* +12 weights of the four categories */
    unsigned w_bat : 3;
    unsigned level : 2;
    unsigned w_con : 3;
    unsigned w_des : 3;
    unsigned tech_ship : 2;     /*     planet defence type: ships[1..3] */
    unsigned tech_i : 2;        /* +14 industry tech level, 3 counts as 4 */
    unsigned tech_r : 2;
    unsigned has_moved : 1;
    unsigned may_produce : 1;   /*     cleared after the AI's production */
    unsigned : 10;
} PLAYER;

extern STAR   g_stars[];                /* DGROUP:5166 */
extern FLEET  g_fleets[];               /* DGROUP:200E */
extern PLANET g_planets[];              /* DGROUP:457E */
typedef struct plan {           /* 42 bytes: a planet's orders for this turn */
    int  rp_avail;              /* +00 RPs left, added to the owner's PLAYER.rps */
    int  borrowed;
    int  industry;              /* +04 added to PLANET.industry */
    int  social;                /* +06 social environment, PLANET.soc_env */
    int  envir;                 /* +08 planet environment, PLANET.planet_env */
    int  service;               /* +0A service population */
    int  pdb_maint, pdb_new;    /* +0C planetary defence bases (PLANET.pdbs) */
    int  army_maint, army_new;  /* +10 armies (PLANET.armies), option 10 only */
    int  ships[6];              /* +14 colonists, scouts, Mark 1-4 */
    int  ship_tech;             /* +20 RPs added to PLAYER.ship_rps */
    int  nav_tech;              /* +22 PLAYER.nav_rps, option 10 only */
    int  ind_tech;              /* +24 PLAYER.ind_rps, option 10 only */
    int  interdicted;
    int  mult;                  /* +28 cost multiplier */
} PLAN;

extern PLAN   g_plans[];                /* DGROUP:32D6 per planet, saved whole (0x11B8 bytes) */
extern PLAYER g_players[];              /* DGROUP:5088 */
extern int    g_starfleet[][5];         /* DGROUP:58DE fleet of player p at star s */
extern int    g_grid[][23];             /* DGROUP:5BB6 star at each hex */
extern int    g_speed[];                /* DGROUP:2D68 by ship type */
extern int    g_range[];                /* DGROUP:0760 by tech level */
extern char   g_typed[];                /* DGROUP:075A star name typed so far */
extern char   g_blank4[];               /* DGROUP:0768 "    " */
extern char  *g_starnames[];            /* DGROUP:038C */
extern WINDOW *g_fleetwin;              /* DGROUP:2D30 */
extern WINDOW *g_colwin;                /* DGROUP:5078 colonise/invade dialog */
extern WINDOW *g_filemenu;              /* DGROUP:5B74 */
extern WINDOW g_filemenu_s;             /* DGROUP:57C0 */
extern WINDOW *g_statmenu;              /* DGROUP:513A "Status Menu" */
extern WINDOW g_statmenu_s;             /* DGROUP:1FA2 */
extern WINDOW *g_quitmenu;              /* DGROUP:50FE */
extern WINDOW g_quitmenu_s;             /* DGROUP:2F12 */
extern WINDOW *g_cmdbar;                /* DGROUP:61D8 bottom command bar */
extern WINDOW g_cmdbar_s;               /* DGROUP:5844 */
extern WINDOW *g_mapwin;                /* DGROUP:44C4 the hex map */
extern WINDOW g_mapwin_s;               /* DGROUP:2A3E */
extern WINDOW *g_optwin;                /* DGROUP:61D6 Options dialog */
extern WINDOW g_optwin_s;               /* DGROUP:448E */
extern char  *g_optnames[];             /* DGROUP:03FA option labels */
extern char  *g_opttitle[];             /* DGROUP:041A */
extern char  *g_levels[];               /* DGROUP:0412 */
extern int    g_options[];              /* DGROUP:514E option flags */
/* Names for single elements, as the code uses them. They are not separate
 * variables: each would otherwise be a global of its own in the link. */
#define g_disasters  g_options[2]       /* DGROUP:5152 random events on */
#define g_debris  g_options[4]          /* DGROUP:5156 */
#define g_tf_setup  g_options[6]        /* DGROUP:515A */
#define g_advanced  g_options[10]       /* DGROUP:5162 */
extern int    g_map_cols;               /* DGROUP:44CC hexes shown across */
extern int    g_map_rows;               /* DGROUP:44CA hexes shown down */
extern int    g_map_lines;              /* DGROUP:31EA */
extern int    g_twinkle_frame[];        /* DGROUP:44D8 per star: index % 3 */
extern int    g_attr_dim;               /* DGROUP:44D4 attribute */
extern int    g_attr_alert;             /* DGROUP:5140 bombardment message window (white on red) */
extern char  *g_savebase;               /* DGROUP:31E2 */
extern int    g_have_savename;          /* DGROUP:1662 */
extern int    g_page1_on;               /* DGROUP:31EC reports are on page 1: F10 switches pages */
extern int    g_map_y0;                 /* DGROUP:5084 map row shown at the top */
extern int    g_map_x0;                 /* DGROUP:5086 map column shown at the left */
extern int    g_starglyph[][3];         /* DGROUP:036E by spectral class, 3 frames */
extern int    g_starattr[];             /* DGROUP:0364 by spectral class */
extern int    g_cellch[];               /* DGROUP:2E6A characters under the marks */
extern int    g_cellattr[];             /* DGROUP:2E7A their attributes */
extern int    g_drawn_x0;               /* DGROUP:2F88 */
extern int    g_drawn_y0;               /* DGROUP:2F86 */
extern int    g_map_drawn;              /* DGROUP:5142 */
extern int    g_curattr[];              /* DGROUP:507A attributes under the cursor */
extern int    g_fullcuratt;                   /* DGROUP:513C same, in the full map */
extern int    g_fullmap_open;           /* DGROUP:2F8A full map shown */
extern WINDOW *g_fullmap;               /* DGROUP:31E6 full map window */
extern WINDOW g_fullmap_s;              /* DGROUP:588A */
extern unsigned char g_card_saved;      /* DGROUP:5B7E display before the full map */
extern int    g_vp_open;                /* DGROUP:58C4 */
extern WINDOW *g_vpwin;                 /* DGROUP:5B06 Victory Points */
extern WINDOW g_vpwin_s;                /* DGROUP:29D0 */
extern int    g_game_over;              /* DGROUP:44C6 show weighted totals for all */
extern int    g_optwin_open;            /* DGROUP:61D2 */
extern int    g_costwin_open;           /* DGROUP:2CF4 */
extern int    g_movewin_open;           /* DGROUP:2D7A */
extern int    g_exp_open;               /* DGROUP:2AAE */
extern WINDOW *g_expwin;                /* DGROUP:5B6E Exploration Report */
extern WINDOW g_expwin_s;               /* DGROUP:5104 */
extern int    g_exp_last;               /* DGROUP:5B02 last useful top star */
extern int    g_exp_top;                /* DGROUP:57BE star shown first */
extern int    g_exp_next;               /* DGROUP:58C0 first star not shown */
extern int    g_task_open;              /* DGROUP:5B4C */
extern WINDOW *g_taskwin;               /* DGROUP:513E Task Report */
extern WINDOW g_taskwin_s;              /* DGROUP:2E1E */
extern char  *g_savename;               /* DGROUP:1660 -> "01234567.RFS" at 1622 */
extern int    g_floppy;                 /* DGROUP:44D6 program and saves on drive A/B: prompt for disks */
extern char  *g_curdir;                 /* DGROUP:5B00 directory at start */
extern char  *g_savedir;                /* DGROUP:2F8C from RFTS.INI */
extern WINDOW g_busywin;                /* DGROUP:2D32 "Saving game..." */
extern char  *g_names[];                /* DGROUP:0350 player names [1..4] */
extern int    g_plan_shown;             /* DGROUP:2E54 */
extern WINDOW *g_planwin;               /* DGROUP:2F0C */
extern WINDOW *g_costwin;               /* DGROUP:2D74 */
extern WINDOW *g_movewin;               /* DGROUP:2D94 */
extern int    g_end_turn;               /* DGROUP:2AB6 */
extern int    g_restored;               /* DGROUP:61DA */
typedef struct ai {             /* 26 bytes, g_ai[5]: computer player state */
    unsigned mode : 2;          /* +00 0 idle, 1 build up, 2 attack */
    unsigned wait : 4;          /*     turns left in attack mode */
    unsigned lv_ship : 2;       /*     wanted tech levels: ships, */
    unsigned lv_r : 2;          /*     range, */
    unsigned lv_i : 2;          /*     industry */
    unsigned wait2 : 4;         /*     turns left in build-up mode */
    int  atk_need;              /* +02 */
    int  target;                /* +04 star to attack */
    int  base;                  /* +06 star the attack starts from */
    int  homebase;              /* +08 star */
    int  grudge[5];             /* +0A per player */
    int  ships;                 /* +14 ships of type 0 (type 2 with option 10) */
    int  tech_focus, thrift;    /* +16 */
} AI;
extern AI     g_ai[];                   /* DGROUP:3206 saved, 0x82 bytes */
typedef struct mark {           /* 6 bytes: highlighted map cell */
    int  y, x, on;
} MARK;
extern MARK   g_xeno[];                 /* DGROUP:2E56 the two xenophobe fleets, saved */
extern int    g_costs[];                /* DGROUP:2F48 production costs, saved (31 words) */
extern int    g_turn;                   /* DGROUP:587E */
extern int    g_init_rps;               /* DGROUP:2AB4 */
extern int    g_game_len;               /* DGROUP:03F8 */
extern int    g_prod_turn;              /* DGROUP:5B78 */
extern int    g_ovw_check;              /* DGROUP:587C */
extern int    g_resume_player;          /* DGROUP:58DC */
extern unsigned char g_video_flags;     /* DGROUP:5804 */
extern int    g_twinkle_on;             /* DGROUP:5AFC */
extern WINDOW g_colwin_s;               /* DGROUP:2DE8 */
extern int    g_col_ships;              /* DGROUP:2D8E transports available to land */
extern int    g_syswin_open;            /* DGROUP:328A */
extern WINDOW *g_syswin;                /* DGROUP:32D2 star-system report */
extern WINDOW g_syswin_s;               /* DGROUP:2DAE */
extern int    g_syscol[];               /* DGROUP:31F2 column x of each planet */
extern int    g_attr_mark;              /* DGROUP:3192 selected planet column in Prod Orders */
extern int    g_fullmap_1page;          /* DGROUP:583E */
extern int    g_starclass[];            /* DGROUP:099C spectral class per star */
extern char  *g_specnames[];            /* DGROUP:035A */
extern char  *g_planet_class[];         /* DGROUP:058A */
extern WINDOW g_fleetwin_s;             /* DGROUP:5B80 */
extern char   g_fleettitle[];           /* DGROUP:2D7E "TFC:" + star name */
extern ITEM  *g_fleetbtn_std;           /* DGROUP:2D9A buttons: normal turn */
extern ITEM  *g_fleetbtn_wd;            /* DGROUP:2AB0 buttons: colonising */
extern ITEM  *g_fleetbtn_atk;           /* DGROUP:583C buttons: attacking */
extern int    g_fleetwin_open;          /* DGROUP:31A2 */
extern RECT   g_editrect;               /* DGROUP:2D9C field being edited */
extern int    g_typed_len;              /* DGROUP:2D92 */
extern int    g_shiptype;               /* DGROUP:514C column: 0 dest, 1-6 ships */
extern int    g_editing;                /* DGROUP:50F8 */
extern int    g_edit_orig;              /* DGROUP:295A */
extern int    g_avail;                  /* DGROUP:57FE */
extern int    g_enemy_rows;             /* DGROUP:3290 */
extern int    g_cur_planet;             /* DGROUP:2DA4 */
extern int    g_attr_emph;              /* DGROUP:5AFA "Enemy", "INTDCT", highlighted planet */
extern int    g_idle_trn;               /* DGROUP:3298 */
extern int    g_idle_mk1;               /* DGROUP:31A4 */
extern int    g_idle_mk2;               /* DGROUP:31E4 */
extern int    g_idle_mk3;               /* DGROUP:31F0 */
extern int    g_idle_mk4;               /* DGROUP:3294 */
extern int    g_idle_sct;               /* DGROUP:5B50 */
extern int    g_cur_fleet;              /* DGROUP:2F90 */
extern int    g_cur_star;               /* DGROUP:5AFE */
extern int    g_cur_player;             /* DGROUP:2DAA */
extern int    g_phase;                  /* DGROUP:2CF0 */
extern int    g_edit_val;               /* DGROUP:2CF2 */
extern int    g_cursor_row;             /* DGROUP:2E64 */
extern int    g_cursor_col;             /* DGROUP:2E66 */
extern int    g_ftop;                   /* DGROUP:2F0E */
extern int    g_tasksel;                /* DGROUP:2DA8 */

/* ---- fleet.c (segment 043D) */
int  fleet_new();       /* 043D:0163 */
void fleet_add();       /* 043D:006A */
int  fleet_speed();     /* 043D:06F7 */
int  star_dist();       /* 043D:07A5 */
int  star_dir();        /* 043D:084D */
int  hex_dist();        /* 043D:0907 */
int  hex_dir();         /* 043D:099D */
void hex_step();        /* 043D:0AAA */
int  in_range();        /* 043D:0B8C */
void fleet_find_here(); /* 043D:0E9F */
void fleet_next();      /* 043D:0FD0 */
int  fleet_ships();     /* 043D:108A */
void fleet_setships();  /* 043D:1113 */
void fleet_key();       /* 043D:1333 */
int  fleet_list_fit();  /* 043D:1A67 */
void fleet_ship_info(); /* 043D:1AF6 */
void fleet_row();       /* 043D:1DB5 */
void fleet_list_draw(); /* 043D:2193 */
void fleet_command();   /* 043D:243C */
void fleet_buttons();   /* 043D:2934 */
void fleet_title();     /* 043D:2A9E */
void fleet_open();      /* 043D:2ADE */
void fleet_close();     /* 043D:2BAD */
void fleet_init();      /* 043D:2BD4 */

/* ---- other segments, not yet reconstructed */
void map_nop();         /* 12DD:0000, in sfx.c */
int  odd_col();         /* 12DD:000E (y) */
void hex_putc();        /* 12DD:0030 */
void hex_blank();       /* 12DD:00F2 */
void star_draw();       /* 12DD:01AA */
void map_cell();        /* 12DD:0330 */
void star_label();      /* 12DD:0857 */
void map_draw_adv();    /* 12DD:0955 */
void map_draw();        /* 12DD:0C0E */
void star_mark();       /* 12DD:0E01 (star, player) */
void stars_redraw();    /* 12DD:0EDD */
void star_redraw();     /* 12DD:0FE1 */
void cursor_show();     /* 12DD:10A8 */
void cursor_hide();     /* 12DD:1261 */

/* ---- report.c (segment 1A7C) */
void win_center();      /* 1A7C:0009 (int *x, int *y, int *page, w, h) */
void status_turn();     /* 1A7C:007D */
void pages_restore();   /* 1A7C:0149 */
void optwin_close();    /* 1A7C:01A1 */
void costwin_close();   /* 1A7C:01E7 */
void movewin_close();   /* 1A7C:022D */
void vp_open();         /* 1A7C:0273 */
void vp_draw();         /* 1A7C:0331 */
void vp_close();        /* 1A7C:087A */
void exp_open();        /* 1A7C:08C0 */
void exp_close();       /* 1A7C:09C4 */
void exp_draw();        /* 1A7C:0A0A */
void exp_key();         /* 1A7C:0DEA */
void task_open();       /* 1A7C:0EDB */
void task_close();      /* 1A7C:0FA0 */
void task_key();        /* 1A7C:0FE6 */
void task_draw();       /* 1A7C:10E5 */
void fullmap_open();    /* 1A7C:133A */
void fullmap_draw();    /* 1A7C:1455 */
void fullmap_close();   /* 1A7C:14FF */
void cursor_key();      /* 1A7C:1622 */
void fullmap_cell();    /* 1A7C:16E2 */
void hook_hline();   /* 12A1:0320 */
void sfx_growl();       /* 12A1:010B */
void hook_bold();   /* 12A1:032E */

/* ---- combat.c (segment 1828) */
typedef struct combat {         /* 26 bytes, g_combat[5] at DGROUP:2E8A */
    int  ships[5];              /* +00 ship types 1..5 */
    int  lost[5];               /* +0A this round */
    int  lost_vp;               /* +14 */
    int  active;                /* +16 still in the fight */
    int  fleet;                 /* +18 */
} COMBAT;
extern COMBAT g_combat[];               /* DGROUP:2E8A */
extern int    g_combat_open;            /* DGROUP:58CA */
extern WINDOW *g_combatwin;             /* DGROUP:5B46 */
extern WINDOW g_combatwin_s;            /* DGROUP:2A08 */
void combat_space();    /* 1828:0007 */
void combat_planets();  /* 1828:0277 */
int  combat_check();    /* 1828:0454 (star) */
void combat_scouts();   /* 1828:04E8 (star) */
void combat_open();     /* 1828:064A (kind) */
void combat_close();    /* 1828:081C */
void combat_round();    /* 1828:0855 */
void combat_end();      /* 1828:0E03 */
void combat_buttons();  /* 1828:0E5F */
void combat_draw();     /* 1828:0FA3 (star) */
void combat_apply();    /* 1828:1107 */
void combat_side();     /* 1828:12D5 (p, RECT *, POINT *) */
void combat_num();      /* 1828:1518 (x, y, n) */
void combat_wait();     /* 1828:155B */
void combat_withdraw(); /* 1828:161E (p) */
void combat_retreat();  /* 1828:2071 (p) */
void fleet_modal();     /* 1828:171B */
int  planet_attackable(); /* 1828:19D3 (star) */
extern int    g_show_fleets;            /* DGROUP:32D4 map shows fleet markers (human turns) */
void win_focus();       /* 0F96:05F9 */
int  ev_get();          /* 0F96:14EC (EVENT *) */
void hook_style();   /* 12A1:0304 */
void hook_back();   /* 12A1:033C */
void hook_ready();   /* 12A1:034A */
void ai_combat();     /* 0A4C:2981 */
void ai_attack();     /* 0A4C:2E54 (star, player) */
void game_save();       /* 1BFD:0007 */
void err_box();         /* 1BFD:0284 (msg, detail or 0 for strerror) */
void game_save_as();    /* 1BFD:03C7 */
void game_save_quick(); /* 1BFD:0450 */
void game_restore();    /* 1BFD:0477 */
void save_name_set();   /* 1BFD:05D2 */
void game_load();       /* 1BFD:05F7 */
void busy_show();       /* 1BFD:08A4 */
void disk_prompt();     /* 1BFD:0949 */
void config_load();     /* 1BFD:0B0E */
void opt_items();       /* 0720:0C77 */
int  costs_window();    /* 0720:198A (buttons) */
int  moves_window();    /* 0720:2058 (buttons) */
void grid_init();       /* 0720:18D8 */
void colors_init();     /* 09B7:0007 */
void game_setup();      /* 09B7:00F4 */
void view_init();       /* 09B7:07F9 */
void speeds_init();     /* 09B7:0925 */
void costs_std();       /* 0720:17CC */
void sys_open();        /* 030E:000C */
void sys_refresh();     /* 030E:0137 */
void sys_draw();        /* 030E:0199 */
void sys_close();       /* 030E:0A1A */
void sys_mark();        /* 030E:0A4D */
void sys_hilite();      /* 030E:0ACA */
void colon_header();    /* 03C5:0001 */
int  colon_update();    /* 03C5:00DD */
void colonise();        /* 03C5:0261 */
void colonise_check();  /* 03C5:06E9 */
void invade();          /* 1828:211F (fleet, planet) */
void bombard_ask();     /* 1828:23CD (fleet, planet) */
int  planet_attack();   /* 1828:1AF5 (fleet, planet) */
int  combat_more();     /* 1828:1FA7 */
void planet_kill();     /* 1420:387E (planet) */
/* prod.c -- segment 1420 */
void plan_produce();    /* 1420:0001 (planet) */
void plan_hide();       /* 1420:0201 */
void plan_set();        /* 1420:024E (item, old, new) */
void plan_key();        /* 1420:0510 (key) */
void plan_field();      /* 1420:0811 (item, int *old, int *val, int *max) */
void plan_draw();       /* 1420:0A5F (planet) */
void plan_limits();     /* 1420:15AD (planet) */
void plan_rpshow();     /* 1420:3B7B */
void plan_labels();     /* 1420:1917 */
void plan_redraw();     /* 1420:1B56 (planet) */
void plan_open();       /* 1420:1B83 */
void plan_select();     /* 1420:1CD6 (planet) */
void plan_init();       /* 1420:1E32 (planet) */
int  plan_button();     /* 1420:20B8 (event) */
void planet_turn();     /* 1420:233A (planet) */
void plan_endturn();    /* 1420:2207 (player) */
void ai_produce();      /* 0A4C:1777 (planet) */
void sfx_warble();      /* 12A1:0048 */
void ev_push();         /* 0F96:1477 (type, a, b) */
extern int    g_nav_up;                 /* DGROUP:58D8 nav tech went up */
void plan_calc();       /* 1420:2E46 (planet) */
void plan_buttons();    /* 1420:37EA */
int  plan_svcost();     /* 1420:38EF (planet) */
void plan_begin();      /* 1420:3982 (planet) */
void plan_end();        /* 1420:39B3 */
void plan_charge();     /* 1420:39D3 (planet, cost) */
void plan_rphead();     /* 1420:3ABA */
extern int    g_plan_active;            /* DGROUP:57BA production window open */
void plan_unmark();     /* 1420:4061 */
void plan_refresh();     /* 1420:4040 */
void win_raise();       /* 0F96:0A63 */
extern WINDOW g_planwin_s;              /* DGROUP:2AB8 the Prod Orders window */
extern WINDOW *g_prodwin;               /* DGROUP:57FA the Prod Orders window again (set with g_planwin) */
extern int    g_plan_xtech;             /* DGROUP:5B7A */
extern int    g_plan_edit;              /* DGROUP:31E8 a number is being typed */
extern int    g_plan_item;              /* DGROUP:2D7C field 1..17 */
extern int    g_plan_old;               /* DGROUP:4546 its value before editing */
extern int    g_plan_val;               /* DGROUP:57F8 the value typed */
extern int    g_plan_max;               /* DGROUP:2D98 the most allowed */
extern RECT   g_plan_rect;              /* DGROUP:5144 where the field is */
/* Limits of the 17 order rows of the Prod Orders window (plan_calc, prod.c):
 * g_m<row> is the most that may be ordered, shown in the "Max" column;
 * g_c<row> is the physical cap before the cost is considered, and the row's
 * units and RPs are shown only while it is above 0.  Rows: ind soc env
 * svc(service, no cap) pdm/pdn (PDB maint/new) arm/arn (armies) col sct
 * mk1-mk4 stc/ntc/itc (ship, nav, industry tech).  Short names: newgame.c
 * defines five of them and is sensitive to name length. */
extern int    g_mind;                   /* DGROUP:2AB2 Industry, Max */
extern int    g_msoc;                   /* DGROUP:2DE4 Social Env, Max */
extern int    g_menv;                   /* DGROUP:2D90 Planet Env, Max */
extern int    g_msvc;                   /* DGROUP:2F10 Service Pop, Max */
extern int    g_mpdm;                   /* DGROUP:2958 PDB Maint, Max */
extern int    g_mpdn;                   /* DGROUP:295E PDB New, Max */
extern int    g_marm;                   /* DGROUP:44CE Army Maint, Max */
extern int    g_marn;                   /* DGROUP:31EE Army New, Max */
extern int    g_mcol;                   /* DGROUP:2A06 Colonists, Max */
extern int    g_msct;                   /* DGROUP:2E62 Scouts, Max */
extern int    g_mmk1;                   /* DGROUP:5B6A Mark 1, Max */
extern int    g_mmk2;                   /* DGROUP:5B6C Mark 2, Max */
extern int    g_mmk3;                   /* DGROUP:5B72 Mark 3, Max */
extern int    g_mmk4;                   /* DGROUP:5B76 Mark 4, Max */
extern int    g_mstc;                   /* DGROUP:328C Ship Tech, Max */
extern int    g_mntc;                   /* DGROUP:31A6 Nav Tech, Max */
extern int    g_mitc;                   /* DGROUP:2E68 Ind Tech, Max */
extern char  *g_blanks[];               /* DGROUP:10C8 */
extern int    g_cind;                   /* DGROUP:5B4E Industry, cap before cost */
extern int    g_csoc;                   /* DGROUP:2CF6 Social Env, cap before cost */
extern int    g_cenv;                   /* DGROUP:2D76 Planet Env, cap before cost */
extern int    g_cpdm;                   /* DGROUP:31A0 PDB Maint, cap before cost */
extern int    g_cpdn;                   /* DGROUP:2DAC PDB New, cap before cost */
extern int    g_carm;                   /* DGROUP:31AA Army Maint, cap before cost */
extern int    g_carn;                   /* DGROUP:2F8E Army New, cap before cost */
extern int    g_ccol;                   /* DGROUP:5840 Colonists, cap before cost */
extern int    g_csct;                   /* DGROUP:44C8 Scouts, cap before cost */
extern int    g_cmk1;                   /* DGROUP:5082 Mark 1, cap before cost */
extern int    g_cmk2;                   /* DGROUP:50F6 Mark 2, cap before cost */
extern int    g_cmk3;                   /* DGROUP:50FA Mark 3, cap before cost */
extern int    g_cmk4;                   /* DGROUP:50FC Mark 4, cap before cost */
extern int    g_cstc;                   /* DGROUP:5B52 Ship Tech, cap before cost */
extern int    g_cntc;                   /* DGROUP:57FC Nav Tech, cap before cost */
extern int    g_citc;                   /* DGROUP:4544 Ind Tech, cap before cost */
extern int    g_plan_xmax;              /* DGROUP:5B4A */
extern int    g_plan_xunits;            /* DGROUP:5B66 */
extern int    g_plan_xrps;              /* DGROUP:5B68 */
extern char   g_plan_col[][17];         /* DGROUP:10CC screen line of each field */
void sfx_steps2();      /* 12A1:0241 */
void win_close();       /* 0F96:0476 */

/* ---- segment 0A4C: computer players (src/ai.c) ---- */
void view_refresh();    /* 043D:0CF7 */
extern int    g_speed_transports;       /* DGROUP:2D6A */
void ai_scouts();       /* 0A4C:000D (player) */
void ai_scouts10();     /* 0A4C:025E (player) */
extern int    g_early_attacker;         /* DGROUP:1FA0 player whose early attack is under way */
void ai_turn();         /* 0A4C:0449 (player) */
void ai_home_score();   /* 0A4C:0BF1 (sit, player) */
void ai_assess();       /* 0A4C:0E71 (sit, player) */
void ai_pick_base();     /* 0A4C:1BCE (player) */
void ai_grudge();     /* 0A4C:2717 (player) */
int  ai_near_own();     /* 0A4C:51C0 (planet, player) */
int  ai_near_human();   /* 0A4C:5237 distance to the nearest human-owned planet (planet; callers pass a second argument) */
extern int    g_ai_col_ordered[];       /* DGROUP:5880 per player */
void ai_hit();          /* 0A4C:166A (player, owner, planet) */
void ai_production();   /* 0A4C:16E6 (player) */
void ai_want();     /* 0A4C:1D86 (planet, want) */
void ai_fleets();       /* 0A4C:267B (player) */
void ai_fleet_local();  /* 0A4C:4616 (fleet) */
void ai_fleet_attack(); /* 0A4C:34BC (fleet) */
void ai_colonize();     /* 0A4C:3AF8 (fleet) */
void ai_settle();     /* 0A4C:40D9 (fleet) */
void ai_retreat();      /* 0A4C:2AF2 (side) */
void ai_transports_out(); /* 0A4C:2CC2 (side) */
int  ai_refuge();     /* 0A4C:53FF (star, player) */
void ai_escort();     /* 0A4C:52B0 (fleet, newfleet) */

/* ---- segment 0720: new game (src/newgame.c) ---- */
void ai_init();         /* 0A4C:511B */
int  str_len();         /* 0F96:03A4 */
void item_setflags();   /* 0F96:0782 (win, index, flags) */
void game_new();        /* 0720:0001 */
void setup_screen();    /* 0720:0211 */
void player_items();    /* 0720:0E2D */
void planet_new();      /* 0720:0F4E (klass, star) */
void homes_place();     /* 0720:109B */
void planets_make();    /* 0720:1363 */
void stars_scatter();   /* 0720:14C6 */
int  opt_callback();    /* 0720:15D6 (win, flags) */
void opt_dialog();      /* 0720:1632 */
void costs_opt10();     /* 0720:184A */
void ng_nothing();      /* 0720:197C */
void costs_edit();      /* 0720:1EBA */
void costs_read();      /* 0720:1F13 */
void moves_edit();      /* 0720:21EB */
void vp_select();       /* 0720:2282 */
void vp_callback();     /* 0720:23A2 (win) */
void vp_edit();         /* 0720:2408 (player) */
void homes_random();    /* 0720:26AB */
void pcx_show();        /* 0720:27FB */
void pcx_done();        /* 0720:291D */

/* ---- segment 0000: main loop (src/main.c) ---- */
void win_open();        /* 0000:01A9 (WINDOW *) */
void menu_run();        /* 0000:01ED (WINDOW *menu) pull-down menu */
void cmd_key();         /* 0000:0519 */
void turn_begin();      /* 0000:067C */
void player_pick();     /* 0000:0A6B */
void human_turn();      /* 0000:0CB4 */
void btn_key();         /* 0000:1012 (key) */
void win_raise2();      /* 0000:1099 (WINDOW *) */
void win_cycle();       /* 0000:115F */
void win_del();         /* 0000:11BD (WINDOW *) */
void key_other();       /* 0000:12BA (key) */
void ins_key();         /* 0000:1312 */
void arrow_key();       /* 0000:1334 (key) */
void page_toggle();     /* 0000:138F */
void mouse_event();     /* 0000:146D (EVENT *) */
void reports_close();   /* 0000:147B */
void wins_close();      /* 0000:14E1 */
void ai_done();         /* 0000:1512 */
void map_goto();        /* 0000:152A (star, centre) */
void star_select();     /* 0000:16A9 */
void map_key();         /* 0000:195A (key) */
void wins_end();        /* 0000:1C8B */
void turn_end();        /* 0000:1D02 */
void player_at();       /* 0000:2347 (int *, int *, player, star) */
void player_at2();      /* 0000:23C9 (int *, int *, player, star) */
void ai_announce();     /* 0000:248C (player) */
void game_over();       /* 0000:264B */
void novas();           /* 0000:284B */
void vp_vary();         /* 0000:2AE0 */
void xeno_turn();       /* 0000:2D0F */
void xeno_move();       /* 0000:2E8D (i) */
void hook_restart();   /* 12A1:02F6 (far function pointer) */
void exit();
