/*
 * mdkey.c - md_readchar, the command keys: Rogue's md_ function that
 * reads a key, for DOS and for the host builds of the tests alike.
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#include <curses.h>
#include "extern.h"
#include "plat.h"

/*
 * Read a command character.  As upstream's md_readchar does for PDCurses
 * on DOS and Windows, the cursor keys and the keypad move (hjklyubn,
 * and 5 rests), and with Ctrl or Alt they run (^H ^J ^K ^L ^Y ^U ^B ^N).
 * Shift with a keypad key gives its digit, as upstream's table shows.
 * Other keys without a character are ignored.
 */
int
md_readchar(void)
{
    int ch;

    for (;;)
    {
        ch = getch();
        if (ch < PLAT_KEY)
            break;
        switch (ch - PLAT_KEY)
        {
        case 0x4b: ch = 'h'; break;             /* Left */
        case 0x50: ch = 'j'; break;             /* Down */
        case 0x48: ch = 'k'; break;             /* Up */
        case 0x4d: ch = 'l'; break;             /* Right */
        case 0x47: ch = 'y'; break;             /* Home */
        case 0x49: ch = 'u'; break;             /* Page Up */
        case 0x4f: ch = 'b'; break;             /* End */
        case 0x51: ch = 'n'; break;             /* Page Down */
        case 0x4c: ch = '.'; break;             /* keypad 5 */
        case 0x73: ch = CTRL('H'); break;       /* Ctrl-Left */
        case 0x91: ch = CTRL('J'); break;       /* Ctrl-Down */
        case 0x8d: ch = CTRL('K'); break;       /* Ctrl-Up */
        case 0x74: ch = CTRL('L'); break;       /* Ctrl-Right */
        case 0x77: ch = CTRL('Y'); break;       /* Ctrl-Home */
        case 0x84: ch = CTRL('U'); break;       /* Ctrl-Page Up */
        case 0x75: ch = CTRL('B'); break;       /* Ctrl-End */
        case 0x76: ch = CTRL('N'); break;       /* Ctrl-Page Down */
        case 0x9b: ch = CTRL('H'); break;       /* Alt-Left */
        case 0xa0: ch = CTRL('J'); break;       /* Alt-Down */
        case 0x98: ch = CTRL('K'); break;       /* Alt-Up */
        case 0x9d: ch = CTRL('L'); break;       /* Alt-Right */
        case 0x97: ch = CTRL('Y'); break;       /* Alt-Home */
        case 0x99: ch = CTRL('U'); break;       /* Alt-Page Up */
        case 0x9f: ch = CTRL('B'); break;       /* Alt-End */
        case 0xa1: ch = CTRL('N'); break;       /* Alt-Page Down */
        default: continue;
        }
        break;
    }
    return ch & 0x7f;
}
