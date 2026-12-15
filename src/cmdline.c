/*
 * cmdline.c - rogue16's own command-line options (src/cmdline.h):
 *
 *   --presentation=dos    the DOS presentation, CP437 symbols and colours
 *                         (the default; docs/PRESENTATION.md)
 *   --presentation=unix   Rogue 5.4.4's ASCII, as on a Unix terminal
 *   --help, /?            how to run Rogue, on standard output; exit 0
 *
 * Each may be anywhere on the line, and the value in any case; each one
 * is taken out of argv, so Rogue reads what is left (a save file, -r,
 * -s, -d) as it always did.  A presentation other than these two is an
 * error: a message and the usage on standard error, and exit status 1.
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cmdline.h"
#include "present.h"

#define PRESENTATION "--presentation="

static const char usage[] =
    "usage: ROGUE [--presentation=dos|unix] [-r | -s | SAVEFILE]\n"
    "\n"
    "  ROGUE              a new game\n"
    "  ROGUE -r           go on with the saved game\n"
    "  ROGUE SAVEFILE     go on with the saved game in that file\n"
    "  ROGUE -s           the top ten scores\n"
    "\n"
    "  --presentation=dos   CP437 symbols and colours, as Epyx's DOS Rogue\n"
    "                       showed them (the default)\n"
    "  --presentation=unix  Rogue 5.4.4's letters and punctuation, as on a\n"
    "                       Unix terminal\n"
    "  --help, /?           this\n";

/* Whether a and b are the same, but for the case of letters. */
static int
same(const char *a, const char *b)
{
    for (; *a != '\0' && *b != '\0'; a++, b++)
        if ((*a | 0x20) != (*b | 0x20))
            return 0;
    return *a == *b;
}

void
md_cmdline(int *argc, char **argv)
{
    const char *value;
    int i, n = 1;

    for (i = 1; i < *argc; i++)
    {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "/?") == 0)
        {
            fputs(usage, stdout);
            exit(0);
        }
        if (strncmp(argv[i], PRESENTATION, sizeof PRESENTATION - 1) != 0)
        {
            argv[n++] = argv[i];
            continue;
        }
        value = argv[i] + sizeof PRESENTATION - 1;
        if (same(value, "dos"))
            present_mode = PRESENT_DOS;
        else if (same(value, "unix"))
            present_mode = PRESENT_UNIX;
        else
        {
            fprintf(stderr, "rogue: no presentation '%s'\n\n%s", value, usage);
            exit(1);
        }
    }
    argv[n] = NULL;
    *argc = n;
}
