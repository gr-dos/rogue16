/*
 * mdhost.c - Rogue's md_ functions for the host builds of the tests,
 * as src/mddos.c gives them on DOS: the same user name, home directory
 * (the current one), score file and keys (src/mdkey.c), so that a host
 * build plays a key script as ROGUET.EXE does.
 *
 * Copyright (C) 2026 Graham Ollis.  MIT license: see LICENSE.
 */
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <sys/stat.h>
#include <curses.h>
#include "extern.h"

#define NOOP(x) (x += 0)

void md_init(void) { }
void md_onsignal_default(void) { }
void md_onsignal_exit(void) { }
void md_onsignal_autosave(void) { }
void md_tstphold(void) { }
void md_tstpresume(void) { }
void md_tstpsignal(void) { }
void md_ignoreallsignals(void) { }
int md_hasclreol(void) { return TRUE; }
void md_raw_standout(void) { }
void md_raw_standend(void) { }
void md_normaluser(void) { }
int md_getuid(void) { return 42; }
int md_getpid(void) { return getpid(); }

int
md_unlink(char *file)
{
    return unlink(file);
}

int
md_unlink_open_file(char *file, FILE *inf)
{
    fclose(inf);
    return unlink(file);
}

int
md_chmod(char *filename, int mode)
{
    return chmod(filename, mode);
}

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
 * The home directory is ROGUE16_HOME, which the tests set to what DOS
 * shows (C:\), so that the save file's name on the screen is the same:
 * on the host it names a file C:\ROGUE.SAV in the current directory.
 */
char *
md_gethomedir(void)
{
    char *h = getenv("ROGUE16_HOME");

    return h != NULL ? h : "";
}

char *
md_scorefile(void)
{
    static char path[256];

    strcpy(path, md_gethomedir());
    strcat(path, "ROGUE.SCR");
    return path;
}
/* The host has no GRSAVE (src/mddos.c): every name as it is. */
char *md_savename(char *name) { return name; }
void md_sleep(int s) { sleep(s); }
int md_shellescape(void) { return 0; }
int md_erasechar(void) { return erasechar(); }
int md_killchar(void) { return killchar(); }
int md_dsuspchar(void) { return 0; }
int md_setdsuspchar(int c) { NOOP(c); return 0; }
int md_suspchar(void) { return 0; }
int md_setsuspchar(int c) { NOOP(c); return 0; }
