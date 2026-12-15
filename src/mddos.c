/*
 * mddos.c - Rogue's machine-dependent functions (the md_ functions of
 * extern.h) for DOS, in place of upstream's mdport.c, which this port
 * does not build.  Each follows what mdport.c does for its DOS and
 * Windows targets (DJGPP, Win32), except where a comment says otherwise.
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <signal.h>
#include <process.h>
#include <dos.h>
#include <io.h>
#include <sys/stat.h>
#include <time.h>
#include <ctype.h>
#include <curses.h>
#include "extern.h"
#include "plat.h"
#include "progdir.h"

#define NOOP(x) (x += 0)

/*
 * On a critical error (a write-protected disk, a drive not ready) fail
 * the DOS call, so that Rogue reports it, rather than ask "Abort, Retry,
 * Fail?" over the game.
 */
static int __cdecl __far
harderr(unsigned deverror, unsigned errcode, unsigned __far *devhdr)
{
    (void) deverror;
    (void) errcode;
    (void) devhdr;
    return _HARDERR_FAIL;
}

/*
 * Which rogue16 this is, for anyone looking in ROGUE.EXE (tests/check-dist
 * finds it). The game's own v command still says Rogue 5.4.4's version.
 */
const char rogue16_id[] = "rogue16 " ROGUE16_VERSION;

void
md_init(void)
{
    _harderr(harderr);
    /*
     * The keyboard gives Ctrl-C to Rogue as a character (readchar asks
     * "really quit?"), as a terminal in raw mode does.  Ignore the
     * Ctrl-C or Ctrl-Break that DOS itself may find, which would end the
     * program in the middle of the game.
     */
    signal(SIGINT, SIG_IGN);
}

/* Unix signals that DOS does not have: nothing to do. */
void md_onsignal_default(void) { }
void md_onsignal_exit(void) { }
void md_onsignal_autosave(void) { }
void md_tstphold(void) { }
void md_tstpresume(void) { }
void md_tstpsignal(void) { }

void
md_ignoreallsignals(void)
{
    int i;

    for (i = 1; i < NSIG; i++)
        signal(i, SIG_IGN);
}

int
md_hasclreol(void)
{
    return TRUE;
}

/*
 * The score list is written with printf after endwin, through DOS, which
 * has no standout.  As in upstream's DOS and Windows builds with PDCurses,
 * the player's own score is not highlighted.
 */
void md_raw_standout(void) { }
void md_raw_standend(void) { }

/* DOS cannot remove a read-only file, or an open one; Rogue makes its
 * save files read-only (md_chmod(file, 0400)). */
int
md_unlink(char *file)
{
    chmod(file, S_IREAD | S_IWRITE);
    return unlink(file);
}

int
md_unlink_open_file(char *file, FILE *inf)
{
    fclose(inf);
    return md_unlink(file);
}

int
md_chmod(char *filename, int mode)
{
    return chmod(filename, mode);
}

void md_normaluser(void) { }

/* DOS has no users; upstream's value without getuid. */
int
md_getuid(void)
{
    return 42;
}

int
md_getpid(void)
{
    return getpid();
}

/* As upstream for DOS: USERNAME, LOGNAME or USER, else "nobody".  The
 * name can also be given with ROGUEOPTS=name=... */
char *
md_getusername(void)
{
    static char login[80];
    char *l;

    if ((l = getenv("USERNAME")) == NULL)
        if ((l = getenv("LOGNAME")) == NULL)
            if ((l = getenv("USER")) == NULL)
                l = "nobody";
    strncpy(login, l, 80);
    login[79] = 0;
    return login;
}

/*
 * Rogue's home directory holds the save file (ROGUE.SAV).  On DOS it is
 * the directory ROGUE.EXE was run from, not the current one, with a
 * backslash at its end (progdir.c).  Upstream's DOS build uses HOME.
 */
char *
md_gethomedir(void)
{
    return progdir();
}

/* The score file, ROGUE.SCR, in the same directory (config.h). */
char *
md_scorefile(void)
{
    static char path[PROGDIR_MAX + 13];

    strcpy(path, progdir());
    strcat(path, "ROGUE.SCR");
    return path;
}

void
md_sleep(int s)
{
    time_t t = time(NULL) + s;

    while (time(NULL) < t)
        continue;
}

static char *
md_getshell(void)
{
    char *s;

    if ((s = getenv("COMSPEC")) == NULL)
        s = "C:\\COMMAND.COM";
    return s;
}

int
md_shellescape(void)
{
    return spawnl(P_WAIT, md_getshell(), md_getshell(), NULL);
}

int
md_erasechar(void)
{
    return erasechar();
}

int
md_killchar(void)
{
    return killchar();
}

/* There is no job control: no suspend characters. */
int md_dsuspchar(void) { return 0; }
int md_setdsuspchar(int c) { NOOP(c); return 0; }
int md_suspchar(void) { return 0; }
int md_setsuspchar(int c) { NOOP(c); return 0; }
