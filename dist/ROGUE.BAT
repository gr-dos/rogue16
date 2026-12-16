@ECHO OFF
REM rogue16 @VERSION@: Rogue. Run from the directory that holds ROGUE16.
IF NOT EXIST ROGUE16\ROGUE.EXE GOTO MISSING
ROGUE16\ROGUE.EXE %1 %2 %3 %4 %5 %6 %7 %8 %9
GOTO END
:MISSING
ECHO ROGUE16\ROGUE.EXE not found.
ECHO Run ROGUE from the directory that holds ROGUE16.
:END
