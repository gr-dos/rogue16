/*
 * present.h - how the cells of the screen are shown (src/present.c):
 * Rogue's Unix presentation, its ASCII as curses has it, or the DOS
 * one, with the CP437 symbols and colours of Epyx's DOS Rogue
 * (docs/PRESENTATION.md).  It changes only what is shown, never what
 * Rogue holds.
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#ifndef ROGUE16_PRESENT_H
#define ROGUE16_PRESENT_H

#define PRESENT_UNIX 0
#define PRESENT_DOS  1

/* The presentation; PRESENT_DOS unless the command line chose another. */
extern int present_mode;

/*
 * Show cell y,x of curscr on the screen (plat_put), with the cells
 * beside it whose look depends on it (a wall's corner).  curses calls it
 * for each cell it paints.
 */
void present_paint(int y, int x);

#endif
