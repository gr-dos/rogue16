/*
 * plat.h - the screen and keyboard under src/curses.c.
 *
 * DOS: src/dosscr.c (the text-mode screen) and src/doskey.c (the BIOS
 * keyboard).  The tests link other keyboards (tests/dos/feedkey.c,
 * tests/host/hostplat.c); see tests/README.md.
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#ifndef ROGUE16_PLAT_H
#define ROGUE16_PLAT_H

#define PLAT_LINES 25
#define PLAT_COLS  80

/*
 * plat_put's attribute: the IBM text-mode attribute byte (background in
 * the high nibble, foreground in the low one).  Rogue's Unix
 * presentation has only these two (src/present.c).
 */
#define PLAT_NORMAL   0x07      /* light grey on black */
#define PLAT_STANDOUT 0x70      /* black on light grey: reverse video */

/* Screen */
void plat_scr_init(void);       /* enter full-screen mode */
void plat_scr_end(void);        /* leave it; the screen is left as it is */
void plat_put(int y, int x, int ch, int attr);  /* ch: a CP437 byte */
void plat_cursor(int y, int x);
void plat_cursor_show(int on);  /* 1: the cursor is seen; 0: hidden */
int  plat_colour(void);         /* 1: the screen shows colour; 0: not */

/*
 * Keyboard: plat_getkey waits for a key and returns its character
 * (1 to 255), or PLAT_KEY + the BIOS scan code for a key without one
 * (an arrow, for instance).
 */
#define PLAT_KEY 0x100
int  plat_getkey(void);
void plat_flushkeys(void);

#endif
