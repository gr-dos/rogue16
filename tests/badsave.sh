#!/bin/sh
# tests/badsave.sh - saving and restoring when it goes wrong, with
# ROGUET.EXE under DOSBox-X and with rogue-port (tests/README.md):
#
#   - Damaged saves: a good save (the save game's), cut short at many
#     lengths, with its version changed, and with numbers out of range
#     written into it. Restoring one that is damaged must fail with
#     status 1 and say so, and leave the file as it was; restoring one
#     that is good (numbers at the edge of the range) must start the game
#     and delete the file, as a save is used once. The ranges are the
#     builds' own: 65,536 is a damaged int on DOS, a good one on the host.
#     Damaged headers too: a version without its NUL, screen-size
#     records without one, with numbers negative, 0, too big or junk.
#   - A failed save: on DOS, a disk that fills up part way through the
#     save (a floppy image that is all but full), over a save already
#     there; on the host, a file size limit (ulimit -f), likewise. The
#     game must say it could not save, leave the old save byte for byte
#     and no file of its own, and go on: on DOS, saved over a read-only
#     save on C:, and restored from there; on the host, quit. Then, on
#     the host, a save over a read-only one that works.
#
#   tests/badsave.sh ROGUET.EXE ROGUE-PORT
#
# MACHINE, MEMKB, DOSBOX, WORK and KEEP as for tests/compare.sh.
set -u

top=$(cd "$(dirname "$0")/.." && pwd)
abs() { (cd "$(dirname "$1")" && echo "$(pwd)/$(basename "$1")"); }
roguet=$(abs "$1") port=$(abs "$2")
DOSBOX=${DOSBOX:-dosbox-x}
MACHINE=${MACHINE:-cga}
work=${WORK:-$top/build/run/badsave}

command -v "$DOSBOX" >/dev/null || { echo "$DOSBOX not found" >&2; exit 2; }
for t in mkfs.fat mcopy mdir perl; do
  command -v $t >/dev/null || { echo "$t not found" >&2; exit 2; }
done
rm -rf "$work"
mkdir -p "$work/dos" "$work/port"
d=$work/dos h=$work/port

pass=0 fail=0
ok()     { pass=$((pass + 1)); }
not_ok() { echo "FAIL: $*"; fail=$((fail + 1)); }
check()  { if eval "$2"; then ok; else not_ok "$1"; fi; }

# The host build, in directory $1 with keys $2 and the save game's seed.
host() {
  dir=$1 keys=$2
  shift 2
  (cd "$dir" &&
    ROGUE16_KEYS=$keys ROGUE16_LOG=L.TXT ROGUE16_TIME=1782911111 \
    ROGUE16_PID=4242 ROGUE16_HOME= ROGUEOPTS=name=Tester TZ=UTC \
    "$port" "$@" < /dev/null)
}

# The good save: the save game's first part (tests/games/save.game).
mkdir -p "$work/make"
cp "$top/tests/games/save1.keys" "$work/make/K.TXT"
host "$work/make" K.TXT > /dev/null 2>&1
good=$work/make/ROGUE.SAV
[ -f "$good" ] || { echo "no save made" >&2; exit 2; }
size=$(wc -c < "$good")

# A 4-byte number at an offset in a save. Each of the save's numbers is
# enciphered on its own (save.c's encwrite), with a key that does not
# depend on the data: so a number's bytes are its value XOR that key,
# which is noscore's bytes at offset 110, as noscore is 0.
setnum() {
  perl -e '
    my ($f, $off, $v) = @ARGV;
    open my $h, "+<:raw", $f or die "$f: $!";
    seek $h, 110, 0; read $h, my $key, 4;
    seek $h, $off, 0;
    print $h pack("V", ($v + 2**32) % 2**32) ^ $key;
    close $h or die;' "$@"
}
getnum() {
  perl -e '
    my ($f, $off) = @ARGV;
    open my $h, "<:raw", $f or die "$f: $!";
    seek $h, 110, 0; read $h, my $key, 4;
    seek $h, $off, 0; read $h, my $b, 4;
    print unpack("l<", $b ^ $key), "\n";' "$@"
}
# Offsets in this save (found with gdb at the entry of rs_read_str_t,
# rs_read_new_string, rs_read_string_index, rs_read_room_reference and
# rs_read_daemons): the first potion's guess string's length, 6; the
# player's strength, 16; the first string index, 22; the first room
# reference, 3; the first daemon's function, 4 (runners). A change to the
# save game moves them; then the test stops here, rather than test
# nothing.
LEN_OFF=4393 STR_OFF=8575 IDX_OFF=2229 ROOM_OFF=8616 DFUNC_OFF=31559
for x in $LEN_OFF:6 $STR_OFF:16 $IDX_OFF:22 $ROOM_OFF:3 $DFUNC_OFF:4; do
  if [ "$(getnum "$good" ${x%:*})" != "${x#*:}" ]; then
    echo "the good save's layout has changed: find the offsets again" >&2
    exit 2
  fi
done

# The header's plain text at an offset replaced: the version (28 bytes
# at 0) and the screen-size record (80 at 28) are each enciphered alone,
# so the key is the cipher text XOR the plain text the good save has.
# NEW is padded with NULs to the length, or with what PAD says.
VERSION='rogue (rogueforge) 09/05/07'
setplain() {
  perl -e '
    my ($f, $off, $len, $old, $new, $pad) = @ARGV;
    $old .= "\0" x ($len - length $old);
    $new .= ($pad eq "" ? "\0" : $pad) x ($len - length $new);
    open my $h, "+<:raw", $f or die "$f: $!";
    seek $h, $off, 0; read $h, my $c, $len;
    seek $h, $off, 0; print $h $c ^ $old ^ $new;
    close $h or die;' "$@"
}

# The cases: name, then what the DOS and host builds must do:
# "ok" (restored, and the save deleted), "damaged" (status 1, the save
# as it was, "is damaged" said), "notsave" ("not a saved game"), "old"
# ("out of date") or "screen" (upstream's "played on a screen with"
# more lines than this one).
cases=$work/cases
: > "$cases"
mk() { name=$1; cp "$good" "$work/$name.SAV"; chmod u+w "$work/$name.SAV"; }
add() { echo "$1 $2 $3" >> "$cases"; }

mk T0; : > "$work/T0.SAV";                                 add T0 notsave notsave
for n in 10 27 28 60 107; do
  mk T$n; head -c $n "$good" > "$work/T$n.SAV";            add T$n notsave notsave
done
for n in 108 109 112 1000 4395 8577 20000 $((size - 1)); do
  mk T$n; head -c $n "$good" > "$work/T$n.SAV";            add T$n damaged damaged
done
mk V1; printf 'X' | dd of="$work/V1.SAV" bs=1 seek=0 conv=notrunc 2>/dev/null
                                                           add V1 old old
mk I32767;  setnum "$work/I32767.SAV" 110 32767;           add I32767 ok ok
mk I32768;  setnum "$work/I32768.SAV" 110 32768;           add I32768 damaged ok
mk IN32768; setnum "$work/IN32768.SAV" 110 -32768;         add IN32768 ok ok
mk IN32769; setnum "$work/IN32769.SAV" 110 -32769;         add IN32769 damaged ok
mk U65535;  setnum "$work/U65535.SAV" $STR_OFF 65535;      add U65535 ok ok
mk U65536;  setnum "$work/U65536.SAV" $STR_OFF 65536;      add U65536 damaged ok
mk UMAX;    setnum "$work/UMAX.SAV" $STR_OFF -1;           add UMAX damaged ok
mk LNEG;    setnum "$work/LNEG.SAV" $LEN_OFF -1;           add LNEG damaged damaged
mk LBIG;    setnum "$work/LBIG.SAV" $LEN_OFF 40000;        add LBIG damaged damaged
mk XNEG;    setnum "$work/XNEG.SAV" $IDX_OFF -2;           add XNEG damaged damaged
mk XBIG;    setnum "$work/XBIG.SAV" $IDX_OFF 100000;       add XBIG damaged damaged
mk RMNEG;   setnum "$work/RMNEG.SAV" $ROOM_OFF -2;         add RMNEG damaged damaged
mk RMBIG;   setnum "$work/RMBIG.SAV" $ROOM_OFF 9;          add RMBIG damaged damaged
mk RMNONE;  setnum "$work/RMNONE.SAV" $ROOM_OFF -1;        add RMNONE ok ok
mk DFUNC;   setnum "$work/DFUNC.SAV" $DFUNC_OFF 10;        add DFUNC damaged damaged
mk DNEG;    setnum "$work/DNEG.SAV" $DFUNC_OFF -1;         add DNEG damaged damaged
for n in $((IDX_OFF + 2)) $((ROOM_OFF + 2)) $((DFUNC_OFF + 2)); do
  mk T$n; head -c $n "$good" > "$work/T$n.SAV";            add T$n damaged damaged
done
rec='25 x 80
'
mk VNONUL; setplain "$work/VNONUL.SAV" 0 28 "$VERSION" "$VERSION" X; add VNONUL old old
mk HNONUL; setplain "$work/HNONUL.SAV" 28 80 "$rec" "$rec" x;  add HNONUL notsave notsave
mk HNEG;   setplain "$work/HNEG.SAV" 28 80 "$rec" "-25 x 80
";                                                         add HNEG notsave notsave
mk HZERO;  setplain "$work/HZERO.SAV" 28 80 "$rec" "25 x 0
";                                                         add HZERO notsave notsave
mk HHUGE;  setplain "$work/HHUGE.SAV" 28 80 "$rec" "99999999999999999999 x 80
";                                                         add HHUGE notsave notsave
mk HBIG;   setplain "$work/HBIG.SAV" 28 80 "$rec" "1001 x 80
";                                                         add HBIG notsave notsave
mk HJUNK;  setplain "$work/HJUNK.SAV" 28 80 "$rec" "rogue
";                                                         add HJUNK notsave notsave
mk HTALL;  setplain "$work/HTALL.SAV" 28 80 "$rec" "50 x 80
";                                                         add HTALL screen screen

printf '%s\n' '# A restored game: quit.' 'Q y \r' > "$work/QUIT.TXT"
# The full disk: save over A:\ROGUE.SAV, go on, save over C:\ROGUE.SAV.
printf '%s\n' 'hjkl S n A:\\ROGUE.SAV \r y \s \s S y y' > "$d/FULL.TXT"
# The host's file size limit: save over X.SAV, go on, quit.
printf '%s\n' 'hjkl S n X.SAV \r y \s \s Q y \r' > "$h/FULL.TXT"
# The host: save over Y.SAV, which works.
printf '%s\n' 'hjkl S n Y.SAV \r y' > "$h/OVER.TXT"
# The old saves those overwrite: the good one, read-only.
cp "$good" "$work/OLD.SAV"
for f in "$d/ROGUE.SAV" "$h/X.SAV" "$h/Y.SAV"; do
  cp "$good" "$f" && chmod 0400 "$f"
done

# DOS: every case, then the full disk.
{
  printf '@echo off\r\nset ROGUEOPTS=name=Tester\r\nset ROGUE16_TIME=1782911111\r\n'
  printf 'set ROGUE16_PID=4242\r\nset ROGUE16_KEYS=QUIT.TXT\r\n'
  while read -r name dos host; do
    printf 'set ROGUE16_LOG=L%s.TXT\r\n' "$name"
    printf 'ROGUET %s.SAV <NUL >O%s.TXT\r\ncall RC %s\r\n' "$name" "$name" "$name"
  done < "$cases"
  printf 'set ROGUE16_KEYS=FULL.TXT\r\nset ROGUE16_LOG=LFULL.TXT\r\n'
  printf 'attrib +r ROGUE.SAV\r\n'
  printf 'ROGUET <NUL >OFULL.TXT\r\ncall RC FULL\r\n'
  printf 'dir A: >DIRA.TXT\r\ncopy A:\\ROGUE.SAV AOLD.SAV >NUL\r\n'
  printf 'dir C: >DIRC.TXT\r\n'
  printf 'if exist ROGUE.SAV copy ROGUE.SAV SFULL.SAV >NUL\r\n'
  printf 'set ROGUE16_KEYS=QUIT.TXT\r\nset ROGUE16_LOG=LREST.TXT\r\n'
  printf 'ROGUET -r <NUL >OREST.TXT\r\ncall RC REST\r\n'
} > "$d/GAME.BAT"
{
  printf '@echo off\r\n'
  for n in 99 98 97 3 2 1; do printf 'if errorlevel %s goto e%s\r\n' $n $n; done
  printf 'echo 0 >R%%1.TXT\r\ngoto end\r\n'
  for n in 99 98 97 3 2 1; do printf ':e%s\r\necho %s >R%%1.TXT\r\ngoto end\r\n' $n $n; done
  printf ':end\r\n'
} > "$d/RC.BAT"
cp "$roguet" "$d/ROGUET.EXE"
cp "$work/QUIT.TXT" "$d/QUIT.TXT"
cp "$work/QUIT.TXT" "$h/QUIT.TXT"
while read -r name dos host; do
  cp "$work/$name.SAV" "$d/$name.SAV"
  cp "$work/$name.SAV" "$h/$name.SAV"
done < "$cases"

# A 360 KB floppy with the old save and all but 12 KB taken: the new
# save (39 KB) fills it.
img=$work/full.img
mkfs.fat -C -n FULL "$img" 360 > /dev/null
mcopy -i "$img" "$good" ::ROGUE.SAV
free=$(mdir -i "$img" :: | grep 'bytes free' | tr -cd '0-9')
[ "${free:-0}" -gt 20000 ] || { echo "cannot make the full disk (free: $free)" >&2; exit 2; }
head -c $((free - 12288)) /dev/zero > "$work/FILLER.BIN"
mcopy -i "$img" "$work/FILLER.BIN" ::FILLER.BIN

SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout -s KILL 600 \
  "$DOSBOX" -defaultconf -silent -nogui -nomenu \
  -set "dosbox machine=$MACHINE" -set "cpu cputype=8086" \
  -set "cpu cycles=max" ${MEMKB:+-set "dosbox memsize=0" -set "dosbox memsizekb=$MEMKB"} \
  -c "imgmount a \"$img\" -t floppy" \
  -c "mount c \"$d\"" -c "c:" -c "GAME.BAT" -c "exit" \
  > "$d/dosbox.log" 2>&1

# The host: every case, then the file size limit, with the key log
# through a pipe so that the limit does not cut it short.
while read -r name dos host; do
  host "$h" QUIT.TXT "$name.SAV" > "$h/O$name.TXT" 2>&1
  echo $? > "$h/R$name.TXT"
  [ -f "$h/L.TXT" ] && mv "$h/L.TXT" "$h/L$name.TXT"
done < "$cases"
(cd "$h" && bash -c '
  trap "" XFSZ
  ulimit -f 24
  exec 3> >(cat > LFULL.TXT)
  ROGUE16_KEYS=FULL.TXT ROGUE16_LOG=/dev/fd/3 ROGUE16_TIME=1782911111 \
  ROGUE16_PID=4242 ROGUE16_HOME= ROGUEOPTS=name=Tester TZ=UTC \
  "$1" < /dev/null > OFULL.TXT 2>&1
  echo $? > RFULL.TXT
  exec 3>&-
  wait' sh "$port")
host "$h" OVER.TXT > "$h/OOVER.TXT" 2>&1
echo $? > "$h/ROVER.TXT"

status() { tr -d '\r ' < "$1/R$2.TXT" 2>/dev/null || echo missing; }
said() { tr -d '\r' < "$1" 2>/dev/null | grep -qF "$2"; }

while read -r name want_dos want_host; do
  for b in dos host; do
    if [ $b = dos ]; then dir=$d want=$want_dos; else dir=$h want=$want_host; fi
    st=$(status "$dir" "$name")
    case $want in
      ok)
        check "$b $name: status $st, not 0" '[ "$st" = 0 ]'
        check "$b $name: the save was not deleted" '[ ! -f "$dir/$name.SAV" ]' ;;
      *)
        check "$b $name: status $st, not 1" '[ "$st" = 1 ]'
        check "$b $name: the save was changed" 'cmp -s "$dir/$name.SAV" "$work/$name.SAV"'
        case $want in
          damaged) text="is damaged" ;;
          notsave) text="is not a saved game" ;;
          old)     text="out of date" ;;
          screen)  text="played on a screen with" ;;
        esac
        check "$b $name: does not say '$text': $(tr -d '\r' < "$dir/O$name.TXT" | tail -1)" \
          'said "$dir/O$name.TXT" "$text"' ;;
    esac
  done
done < "$cases"

st=$(status "$d" FULL)
check "dos full disk: status $st, not 0" '[ "$st" = 0 ]'
check "dos full disk: no message" \
  'said "$d/LFULL.TXT" "Could not save the game in A:\\ROGUE.SAV"'
check "dos full disk: the old save on A: changed" 'cmp -s "$d/AOLD.SAV" "$good"'
check "dos full disk: a file of its own left on A:" \
  '! tr -d "\r" < "$d/DIRA.TXT" | grep -q "^ROGUE[0-9]"'
check "dos full disk: a file of its own left on C:" \
  '! tr -d "\r" < "$d/DIRC.TXT" | grep -q "^ROGUE[0-9]"'
check "dos full disk: the disk did not fill (the test is wrong)" \
  'tr -d "\r" < "$d/DIRA.TXT" | grep -q "FILLER"'
check "dos full disk: no save made over C:'s after" \
  '[ -f "$d/SFULL.SAV" ] && ! cmp -s "$d/SFULL.SAV" "$good"'
st=$(status "$d" REST)
check "dos full disk: restore, status $st, not 0" '[ "$st" = 0 ]'
check "dos full disk: restored, the save was not deleted" '[ ! -f "$d/ROGUE.SAV" ]'

st=$(status "$h" FULL)
check "host size limit: status $st, not 0" '[ "$st" = 0 ]'
check "host size limit: no message" \
  'said "$h/LFULL.TXT" "Could not save the game in X.SAV"'
check "host size limit: the old save changed" 'cmp -s "$h/X.SAV" "$good"'
check "host size limit: a file of its own left" \
  '! ls "$h" | grep -q "^ROGUE[0-9]"'
check "host size limit: the game did not go on to quit" \
  'said "$h/LFULL.TXT" "Really quit?"'

st=$(status "$h" OVER)
check "host overwrite: status $st, not 0" '[ "$st" = 0 ]'
check "host overwrite: the old save is still there" \
  '[ -f "$h/Y.SAV" ] && ! cmp -s "$h/Y.SAV" "$good"'
check "host overwrite: the new save is not read-only" \
  '[ ! -w "$h/Y.SAV" ] || [ "$(id -u)" = 0 ]'
check "host overwrite: a file of its own left" '! ls "$h" | grep -q "^ROGUE[0-9]"'
host "$h" QUIT.TXT Y.SAV > "$h/OOVER2.TXT" 2>&1
echo $? > "$h/ROVER2.TXT"
st=$(status "$h" OVER2)
check "host overwrite: restore, status $st, not 0" '[ "$st" = 0 ]'

echo "badsave ($MACHINE): $pass passed, $fail failed"
if [ "$fail" -ne 0 ] || [ "${KEEP:-0}" = 1 ]; then
  echo "work directory: $work"
else
  rm -rf "$work"
fi
[ "$fail" -eq 0 ]
