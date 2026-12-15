/*
 * config.h - rogue16's configuration of Rogue 5.4.4, in place of the
 * one upstream's configure writes (extern.h includes it when
 * HAVE_CONFIG_H is defined).  It keeps upstream's defaults
 * (configure.ac): the top ten scores of all players (ALLSCORES,
 * NUMSCORES), a score file named after the program, and no wizard mode
 * (MASTER) or score-file lock (LOCKFILE: DOS runs one program at a
 * time).
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#ifndef ROGUE16_CONFIG_H
#define ROGUE16_CONFIG_H

#define ALLSCORES 1
#define NUMSCORES 10
#define NUMNAME "Ten"

/* ROGUE.SCR, in the directory ROGUE.EXE was run from (src/mddos.c). */
char *md_scorefile(void);
#define SCOREFILE md_scorefile()

/*
 * Allocation that ends the game when memory runs out instead of
 * returning a null pointer, which upstream never checks (src/alloc.c).
 * <stdlib.h> first, so that its own declarations are not renamed.
 */
#include <stdlib.h>
void *rogue16_malloc(size_t n);
void *rogue16_calloc(size_t n, size_t size);
#define malloc(n) rogue16_malloc(n)
#define calloc(n, size) rogue16_calloc(n, size)

/* Upstream's compilers have it; libc16 does not. */
#ifndef ROGUE16_HOST
#define toascii(c) ((c) & 0x7f)
#endif

/*
 * Functions given to signal: libc16 calls them __cdecl (its
 * docs/ABI.md, "Callbacks").  The host builds of the tests need nothing.
 */
#ifdef ROGUE16_HOST
#define ROGUE16_SIGFN
#else
#define ROGUE16_SIGFN __cdecl
#endif

#endif
