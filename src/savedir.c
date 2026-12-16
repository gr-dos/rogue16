/*
 * savedir.c - GR-DOS's GRSAVE convention: where saves and scores go.
 *
 * GR-DOS reformats C:, with its C:\GAMES, on every update, so a game
 * there must not keep its files beside itself.  If the environment
 * variable GRSAVE names a directory, a game keeps them in a directory
 * of it named after its own: C:\GAMES\ROGUE16\ROGUE.EXE saves in
 * D:\SAVES\ROGUE16 with GRSAVE=D:\SAVES (gr-dos's docs/games.md; z16
 * does the same).  Spaces around GRSAVE are ignored, and it may end in
 * a backslash.  Set but not usable, it is an error, never a reason to
 * save beside the game after all.  src/mddos.c uses it.
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#include <string.h>
#include "savedir.h"

#define SEP(c) ((c) == '\\' || (c) == '/' || (c) == ':')

int
savedir(const char *grsave, const char *progdir, char *dir)
{
    const char *name;
    int g, n, end;

    if (grsave == NULL)
        return 0;
    while (*grsave == ' ')
        grsave++;
    for (g = strlen(grsave); g > 0 && grsave[g - 1] == ' '; g--)
        continue;
    /* The program's directory's name: progdir ends in its separator. */
    n = strlen(progdir);
    if (g == 0)
        return 0;
    if (n < 2 || SEP(progdir[n - 2]))
        return SAVEDIR_ROOT;
    for (name = progdir + n - 1; name > progdir && !SEP(name[-1]); name--)
        continue;
    n = progdir + n - 1 - name;
    end = g + !SEP(grsave[g - 1]);      /* GRSAVE and its backslash */
    if (end + n + 1 + 12 > SAVEDIR_MAX - 1)
        return SAVEDIR_LONG;
    memcpy(dir, grsave, g);
    dir[g] = '\\';
    memcpy(dir + end, name, n);
    strcpy(dir + end + n, "\\");
    return end;
}

int
savedir_bare(const char *name)
{
    if (*name == '\0')
        return 0;
    for (; *name != '\0'; name++)
        if (SEP(*name))
            return 0;
    return 1;
}
