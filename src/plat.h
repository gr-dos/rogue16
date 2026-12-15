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

/* Attributes of a cell, as plat_put takes them. */
#define PLAT_NORMAL   0
#define PLAT_STANDOUT 1

/* Screen */
void plat_scr_init(void);       /* enter full-screen mode */
void plat_scr_end(void);        /* leave it; the screen is left as it is */
void plat_put(int y, int x, int ch, int attr);
void plat_cursor(int y, int x);

/*
 * Keyboard: plat_getkey waits for a key and returns its character
 * (1 to 255), or PLAT_KEY + the BIOS scan code for a key without one
 * (an arrow, for instance).
 */
#define PLAT_KEY 0x100
int  plat_getkey(void);
void plat_flushkeys(void);

#endif
