/*
 * progdir.h - the directory the program was run from (src/progdir.c).
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#ifndef ROGUE16_PROGDIR_H
#define ROGUE16_PROGDIR_H

#define PROGDIR_MAX 80

/* The directory, ending in a backslash (C:\GAMES\ROGUE16\), or "" (the
 * current directory) if DOS does not say (DOS 2). */
char *progdir(void);

#endif
