/*
 * cmdline.h - rogue16's own command-line options (src/cmdline.c), taken
 * out of argv before Rogue's main reads the rest as 5.4.4 does
 * (patches/0009-presentation-option.patch).
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#ifndef ROGUE16_CMDLINE_H
#define ROGUE16_CMDLINE_H

void md_cmdline(int *argc, char **argv);

#endif
