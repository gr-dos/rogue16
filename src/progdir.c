/*
 * progdir.c - the directory the program was run from.
 *
 * DOS 3.0 and later put the program's full path after its environment:
 * the environment's strings, an empty string, a word (1), then the path
 * (Ralf Brown's Interrupt List, INT 21h 4Bh).  libc16's argv[0] is "",
 * so read it from there.  DOS 2 has no path: the current directory is
 * used then.
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#include <dos.h>
#include "progdir.h"

char *
progdir(void)
{
    static char dir[PROGDIR_MAX];
    static int done = 0;
    union REGS r;
    unsigned envseg;
    char __far *p;
    int i, end;

    if (done)
        return dir;
    done = 1;
    dir[0] = '\0';

    r.h.ah = 0x30;                      /* DOS version */
    r.h.al = 0;
    intdos(&r, &r);
    if (r.h.al < 3)
        return dir;
    envseg = *(unsigned __far *) MK_FP(_psp, 0x2c);
    if (envseg == 0)
        return dir;
    p = (char __far *) MK_FP(envseg, 0);
    while (*p != '\0')                  /* the environment's strings */
        while (*p++ != '\0')
            continue;
    p++;
    if (*(unsigned __far *) p == 0)     /* no strings after it */
        return dir;
    p += 2;
    end = 0;
    for (i = 0; p[i] != '\0'; i++)
    {
        if (i >= PROGDIR_MAX - 1)
        {
            dir[0] = '\0';              /* too long: the current directory */
            return dir;
        }
        dir[i] = p[i];
        if (p[i] == '\\' || p[i] == '/' || p[i] == ':')
            end = i + 1;
    }
    dir[end] = '\0';
    return dir;
}
