/*
 * fixtime.c - time and getpid for the test build, ROGUET.EXE, in place
 * of libc16's: the values of ROGUE16_TIME and ROGUE16_PID, so that a test
 * plays the dungeon it chose (Rogue seeds its dungeon with the time plus
 * the process id).  tests/host/hostplat.c does the same for the host
 * builds.
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#include <stdlib.h>
#include <time.h>
#include <process.h>

time_t __cdecl
time(time_t *t)
{
    char *e = getenv("ROGUE16_TIME");
    time_t v = e != NULL ? atol(e) : 0;

    if (t != NULL)
        *t = v;
    return v;
}

int __cdecl
getpid(void)
{
    char *e = getenv("ROGUE16_PID");

    return e != NULL ? atoi(e) : 0;
}
