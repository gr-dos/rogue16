/*
 * savedir.h - where saves and scores go when GRSAVE is set (src/savedir.c).
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#ifndef ROGUE16_SAVEDIR_H
#define ROGUE16_SAVEDIR_H

#define SAVEDIR_MAX 80

/*
 * savedir(GRSAVE, PROGDIR, DIR): put in DIR (SAVEDIR_MAX bytes) the
 * directory saves go in, GRSAVE's directory named after the program's:
 * "D:\SAVES" and "C:\GAMES\ROGUE16\" give "D:\SAVES\ROGUE16\".  It
 * returns the length of DIR's GRSAVE part ("D:\SAVES\", 9), or 0, and
 * DIR is left as it was, if GRSAVE is not used: unset, empty or only
 * spaces; the program in a root directory, or in one DOS did not say;
 * or too long, with an 8.3 name, for 79 characters.
 */
int savedir(const char *grsave, const char *progdir, char *dir);

/* A file name with no drive or directory: MINE.SAV, not A:MINE.SAV or "". */
int savedir_bare(const char *name);

#endif
