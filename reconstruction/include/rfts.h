/*
 * rfts.h -- shared declarations for the reconstruction.
 * Globals are named by their DGROUP offset until we know what they are.
 * K&R style (no prototypes) to match MSC 4.0-era code.
 */

/* ---- speaker.asm (segment 0F96) */
void spk_on();          /* 0F96:29BA */
void spk_off();         /* 0F96:29C1 */
void spk_freq();        /* 0F96:29C8  (int hz) */
long bios_ticks();      /* 0F96:29E0 */

/* ---- timer.c (segment 0F96) */
void delay();           /* 0F96:1BBD  (long ticks) */
void tone();            /* 0F96:1C08  (int hz, long ticks) */

/* ---- not yet reconstructed */
int  poll_event();      /* 0F96:222A  (char *ev) -> nonzero on key/mouse event (guess) */
void idle_hook();       /* 12DD:05C1 */

/* ---- sfx.c (segment 12A1) */
void buzz();            /* 12A1:0366  (int n) */

/* ---- globals (DGROUP) */
extern unsigned char g_flags_0F5C;  /* DGROUP:0F5C, bit 1 skips the title pause */
extern int g_idle_hook_on;          /* DGROUP:2960 */
extern int g_sound_on;              /* DGROUP:2998, probably the SETUP "Sound" option */
