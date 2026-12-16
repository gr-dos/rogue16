/*
 * savedir.h - where saves and scores go when GRSAVE is set (src/savedir.c).
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#ifndef ROGUE16_SAVEDIR_H
#define ROGUE16_SAVEDIR_H

#define SAVEDIR_MAX 80                   /* a DOS path, 79 and a NUL */
#define SAVEDIR_ROOT (-1)
#define SAVEDIR_LONG (-2)

/*
 * savedir(GRSAVE, PROGDIR, DIR): put in DIR (SAVEDIR_MAX bytes) the
 * directory saves go in, GRSAVE's directory named after the program's:
 * "D:\SAVES" and "C:\GAMES\ROGUE16\" give "D:\SAVES\ROGUE16\".  It
 * returns the length of DIR's GRSAVE part ("D:\SAVES\", 9).  DIR is left
 * as it was, and it returns 0 if GRSAVE is unset, empty or only spaces;
 * SAVEDIR_ROOT if GRSAVE is set but the program is in a root directory,
 * or one DOS did not say, so there is no name for its directory; and
 * SAVEDIR_LONG if GRSAVE is set but DIR and an 8.3 name would pass 79
 * characters.
 */
int savedir(const char *grsave, const char *progdir, char *dir);

/* A file name with no drive or directory: MINE.SAV, not A:MINE.SAV or "". */
int savedir_bare(const char *name);

#endif
