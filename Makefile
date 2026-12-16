# rogue16: Rogue 5.4.4 for 16-bit real-mode DOS (README.md).
#
#   make              build/ROGUE.EXE
#   make test         the tests (tests/README.md): 8086 instructions only,
#                     and every game played the same by the test build
#                     under DOSBox-X's 8086 as by the host builds
#   make dist         build/dist/rogue16-VERSION-dos.zip and its .sha256
#   make test-dist    make dist, then check the package, that it builds
#                     the same, and play it from C:\GAMES\ROGUE16 under
#                     DOSBox-X on each display adapter
#   make measure      sizes and memory (docs/MEMORY.md)
#   make check-vendor vendor/rogue5.4.4 against its manifest
#   make clean
#
# Rogue 5.4.4 is vendored, unmodified, in vendor/rogue5.4.4
# (docs/PROVENANCE.md). build/src is its C sources with patches/*.patch
# applied in order; src/ holds rogue16's own code: the curses subset,
# the DOS screen and keyboard, and the md_ functions in place of
# upstream's mdport.c (docs/DESIGN.md).
#
# ROGUE.EXE is a large-model, 8086-only DOS .EXE linked with libc16 and
# libkitchen16 and no other runtime, with the Open Watcom snapshot libc16
# pins; make fetches all three (scripts/fetch-libc16,
# scripts/fetch-libkitchen16). Needs make, curl, unzip, xz, patch,
# sha256sum and zip; the tests need dosbox-x, gcc with -m32, and
# dosfstools and mtools (tests/badsave.sh's floppy image).

VERSION     := $(shell cat VERSION)

VENDOR      := vendor/rogue5.4.4
SRC         := build/src
OBJ         := build/obj

LIBC16_ROOT ?= build/libc16
LIBC16_DIR  := $(if $(wildcard $(LIBC16_ROOT)/build/stage/VERSION),$(LIBC16_ROOT)/build/stage,$(LIBC16_ROOT))
LIBC16L     := $(LIBC16_DIR)/lib/LIBC16L.LIB
LIBK16_ROOT ?= build/libkitchen16
LIBK16_DIR  := $(if $(wildcard $(LIBK16_ROOT)/build/stage/VERSION),$(LIBK16_ROOT)/build/stage,$(LIBK16_ROOT))
LIBK16L     := $(LIBK16_DIR)/lib/LIBK16L.LIB
TOOLS_ENV   := build/tools.env
WATCOM_ENV   = . ./$(TOOLS_ENV) && PATH=$$WATCOM/binl64:$$PATH

# Rogue's modules, as upstream's Makefile.std lists them, less mdport.c
# (replaced by src/mddos.c) and xcrypt.c (the wizard's password: there
# is no wizard mode, as upstream's default build has none).
ROGUE_NAMES = vers extern armor chase command daemon daemons fight init io \
              list mach_dep main misc monsters move new_level options pack \
              passages potions rings rip rooms save scrolls state sticks \
              things weapons wizard
# rogue16's: the curses subset, the md_ functions (mdkey.c: the keys),
# the program's directory, GRSAVE's, and the DOS screen and keyboard.
R16_NAMES   = curses present cmdline alloc mddos mdkey progdir savedir dosscr
KEY_NAME    = doskey

# Large model, 8086 instructions, as a consumer of libc16 and
# libkitchen16 builds (their docs/ABI.md, "Consumer build"): only their
# headers (libkitchen16's first; -DLIBC16_KITCHEN16 makes <stdio.h>
# declare printf), no default libraries, no stack checks. -j makes char
# signed, as upstream's compilers (gcc on x86, MSVC) have it. -zc puts
# string literals in the code segment, out of DGROUP. -fr: no .err files.
CC          = wcc
OPT        ?= -os
STACK      ?= 8192
CFLAGS      = -q -zq -zl -zld -x -ml -0 -j -zc -s $(OPT) -bt=dos -fr -wx -we \
              -DHAVE_CONFIG_H -DLIBC16_KITCHEN16 '-DROGUE16_VERSION="$(VERSION)"' \
              -Isrc -I$(SRC) -I$(LIBK16_DIR)/include -I$(LIBC16_DIR)/include
# Upstream's own warnings, which its sources have with any compiler, are
# not errors (docs/DESIGN.md, "Warnings").
UP_CFLAGS   = $(filter-out -wx -we,$(CFLAGS)) -w1
LDOPTS      = option quiet, nodefaultlibs, stack=$(STACK)
LIBS        = library $(LIBK16L) library $(LIBC16L)

ROGUE_OBJS  = $(ROGUE_NAMES:%=$(OBJ)/%.obj) $(R16_NAMES:%=$(OBJ)/%.obj)
PATCHES     = $(sort $(wildcard patches/*.patch))
R16_HDRS    = src/curses.h src/config.h src/plat.h src/progdir.h src/alloc.h \
              src/present.h src/cmdline.h src/savedir.h

all: build/ROGUE.EXE

build/ROGUE.EXE: $(ROGUE_OBJS) $(OBJ)/$(KEY_NAME).obj $(LIBK16L) $(TOOLS_ENV)
	$(WATCOM_ENV) && wlink $(LDOPTS), map=build/rogue.map \
	  format dos name $@ $(ROGUE_OBJS:%=file %) file $(OBJ)/$(KEY_NAME).obj $(LIBS)

$(OBJ)/%.obj: $(SRC)/%.c $(SRC)/.stamp $(R16_HDRS) $(LIBK16L) $(TOOLS_ENV)
	@mkdir -p $(OBJ)
	$(WATCOM_ENV) && $(CC) $(UP_CFLAGS) -fo=$@ $<

$(OBJ)/%.obj: src/%.c $(SRC)/.stamp $(R16_HDRS) VERSION $(LIBK16L) $(TOOLS_ENV)
	@mkdir -p $(OBJ)
	$(WATCOM_ENV) && $(CC) $(CFLAGS) -fo=$@ $<

$(ROGUE_NAMES:%=$(SRC)/%.c): $(SRC)/.stamp ;

# The patched source tree: upstream's C sources and headers, then the
# patches, with no fuzz.
$(SRC)/.stamp: $(VENDOR)/main.c $(PATCHES)
	rm -rf $(SRC) $(SRC).tmp
	mkdir -p $(SRC).tmp
	cp $(VENDOR)/*.c $(VENDOR)/*.h $(SRC).tmp/
	for p in $(PATCHES); do \
	  patch -s -p1 -F0 -d $(SRC).tmp < $$p || exit 1; done
	mv $(SRC).tmp $(SRC)
	touch $@

# The pinned libc16 and libkitchen16 releases. A LIBC16_ROOT or
# LIBK16_ROOT given on the command line must already be built.
ifeq ($(LIBC16_ROOT),build/libc16)
$(LIBC16L): scripts/fetch-libc16
	sh scripts/fetch-libc16 $(LIBC16_ROOT)
endif
ifeq ($(LIBK16_ROOT),build/libkitchen16)
$(LIBK16L): scripts/fetch-libkitchen16 $(LIBC16L)
	sh scripts/fetch-libkitchen16 $(LIBK16_ROOT)
endif

# The Open Watcom snapshot libc16 names, as shell assignments.
$(TOOLS_ENV): $(LIBC16L)
	mkdir -p build
	watcom=$$(sh $(LIBC16_DIR)/tools/fetch-watcom $(CURDIR)/build/tools) \
	  && printf 'WATCOM=%s\nexport WATCOM\n' "$$watcom" > $@

# The test build, ROGUET.EXE: ROGUE.EXE's objects with the key-script
# keyboard (tests/dos/feedkey.c) in place of src/doskey.c, and the time
# and process id the test sets (tests/dos/fixtime.c) in place of
# libc16's (tests/README.md).
TEST        := build/test
TEST_CFLAGS  = $(CFLAGS) -Itests/common -DROGUE16_STACK=$(STACK)
TEST_NAMES   = feedkey fixtime keyscript setstate alloc

# tests/dos/stuff.c: keys for the release's ROGUE.EXE (make test-dist).
$(TEST)/STUFF.EXE: $(TEST)/stuff.obj $(LIBK16L) $(TOOLS_ENV)
	$(WATCOM_ENV) && wlink option quiet, nodefaultlibs \
	  format dos name $@ file $(TEST)/stuff.obj $(LIBS)
TEST_OBJS    = $(TEST_NAMES:%=$(TEST)/%.obj)

# tests/dos/video.c: sets and reports the screen's state (tests/video.sh).
$(TEST)/VIDEO.EXE: $(TEST)/video.obj $(LIBK16L) $(TOOLS_ENV)
	$(WATCOM_ENV) && wlink option quiet, nodefaultlibs \
	  format dos name $@ file $(TEST)/video.obj $(LIBS)

# tests/common/curstest.c: a unit test of src/curses.c on its own.
$(TEST)/CURSTEST.EXE: $(TEST)/curstest.obj $(OBJ)/curses.obj $(OBJ)/present.obj $(OBJ)/alloc.obj $(OBJ)/savedir.obj $(LIBK16L) $(TOOLS_ENV)
	$(WATCOM_ENV) && wlink option quiet, nodefaultlibs, stack=8192 \
	  format dos name $@ file $(TEST)/curstest.obj file $(OBJ)/curses.obj \
	  file $(OBJ)/present.obj file $(OBJ)/alloc.obj file $(OBJ)/savedir.obj $(LIBS)

# ROGUET.EXE has the test's alloc.obj, which can fail on purpose
# (ROGUE16_ALLOC_TEST), in place of ROGUE.EXE's.
TEST_ROGUE   = $(filter-out $(OBJ)/alloc.obj,$(ROGUE_OBJS))

$(TEST)/ROGUET.EXE: $(TEST_ROGUE) $(TEST_OBJS) $(LIBK16L) $(TOOLS_ENV)
	$(WATCOM_ENV) && wlink $(LDOPTS), map=$(TEST)/roguet.map \
	  format dos name $@ $(TEST_ROGUE:%=file %) $(TEST_OBJS:%=file %) $(LIBS)

$(TEST)/alloc.obj: src/alloc.c $(R16_HDRS) $(LIBK16L) $(TOOLS_ENV)
	@mkdir -p $(TEST)
	$(WATCOM_ENV) && $(CC) $(CFLAGS) -DROGUE16_ALLOC_TEST -fo=$@ $<

$(TEST)/%.obj: tests/dos/%.c tests/common/keyscript.h src/plat.h $(LIBK16L) $(TOOLS_ENV)
	@mkdir -p $(TEST)
	$(WATCOM_ENV) && $(CC) $(TEST_CFLAGS) -fo=$@ $<

$(TEST)/%.obj: tests/common/%.c tests/common/keyscript.h src/plat.h $(LIBK16L) $(TOOLS_ENV)
	@mkdir -p $(TEST)
	$(WATCOM_ENV) && $(CC) $(TEST_CFLAGS) -fo=$@ $<

# The host builds (tests/README.md): Rogue for Linux, 32-bit like
# upstream's own builds, with rogue16's curses and keys and the test's
# screen, keys, time and process id (tests/host). rogue-port is
# build/src, the patched sources ROGUE.EXE has; rogue-upstream is
# vendor/rogue5.4.4 as it is.
HOST        := build/host
HOSTCC      ?= gcc
HOST_CFLAGS  = -m32 -std=gnu17 -O1 -fwrapv -w -DROGUE16_HOST -DROGUE16_ALLOC_TEST \
               -Isrc -Itests/common
HOST_R16    = src/curses.c src/present.c src/cmdline.c src/alloc.c src/mdkey.c tests/host/hostplat.c \
              tests/host/mdhost.c tests/common/keyscript.c tests/common/setstate.c
HOST_DEPS   = $(HOST_R16) $(R16_HDRS) tests/common/keyscript.h

$(HOST)/rogue-port: $(ROGUE_NAMES:%=$(SRC)/%.c) $(SRC)/.stamp $(HOST_DEPS)
	@mkdir -p $(HOST)
	$(HOSTCC) $(HOST_CFLAGS) -DHAVE_CONFIG_H -I$(SRC) -o $@ \
	  $(ROGUE_NAMES:%=$(SRC)/%.c) $(HOST_R16)

# Upstream's save file name is rogue.save, ROGUE.SAV in rogue16
# (patches/0001-dos-files.patch); rogue-upstream is built from a copy of
# vendor/rogue5.4.4 with that one string changed, so that the two builds
# show the same prompts.
UPSRC       := $(HOST)/upstream-src

$(UPSRC)/.stamp: $(ROGUE_NAMES:%=$(VENDOR)/%.c)
	rm -rf $(UPSRC) && mkdir -p $(UPSRC)
	cp $(VENDOR)/*.c $(VENDOR)/*.h $(UPSRC)/
	sed 's/"rogue\.save"/"ROGUE.SAV"/' $(VENDOR)/main.c > $(UPSRC)/main.c
	! cmp -s $(VENDOR)/main.c $(UPSRC)/main.c
	touch $@

$(HOST)/rogue-upstream: $(UPSRC)/.stamp $(HOST_DEPS)
	$(HOSTCC) $(HOST_CFLAGS) -DALLSCORES '-DSCOREFILE="ROGUE.SCR"' \
	  -DPRESENT_DEFAULT=PRESENT_UNIX \
	  -I$(UPSRC) -o $@ $(ROGUE_NAMES:%=$(UPSRC)/%.c) $(HOST_R16)

# tests/host/scores.c: a score file's used entries, decoded.
$(HOST)/scores: tests/host/scores.c $(SRC)/.stamp
	@mkdir -p $(HOST)
	$(HOSTCC) $(HOST_CFLAGS) -o $@ tests/host/scores.c $(SRC)/vers.c

# tests/common/curstest.c, for the host, with its memory checked.
$(HOST)/curstest: tests/common/curstest.c src/curses.c src/present.c src/alloc.c src/savedir.c $(R16_HDRS)
	@mkdir -p $(HOST)
	$(HOSTCC) $(HOST_CFLAGS) -fsanitize=address,undefined -o $@ \
	  tests/common/curstest.c src/curses.c src/present.c src/alloc.c src/savedir.c

host: $(HOST)/rogue-port $(HOST)/rogue-upstream $(HOST)/scores $(HOST)/curstest

# make test (tests/README.md): rogue16's objects hold only 8086
# instructions; every game in tests/games plays the same on DOS (an 8086
# with a CGA) as the host builds, and the same in the patched host build
# as in upstream's; the shorter games on each other display adapter; and
# every game on a PC of 256 KB. Also the unit test of curses and the
# presentations (tests/unit.sh), damaged saves and failed saves
# (tests/badsave.sh), the screen Rogue leaves (tests/video.sh), and the
# bytes and attributes of each presentation on each adapter
# (tests/present.sh).
COMPARE      = sh tests/compare.sh $(TEST)/ROGUET.EXE $(HOST)/rogue-port \
               $(HOST)/rogue-upstream

test: check-8086 $(TEST)/ROGUET.EXE $(TEST)/VIDEO.EXE $(TEST)/CURSTEST.EXE host
	sh tests/unit.sh $(TEST)/CURSTEST.EXE $(HOST)/curstest
	$(COMPARE)
	for m in mda hercules ega vgaonly; do \
	  MACHINE=$$m $(COMPARE) walk save doswalk dossave || exit 1; done
	MEMKB=256 $(COMPARE)
	sh tests/badsave.sh $(TEST)/ROGUET.EXE $(HOST)/rogue-port
	sh tests/video.sh $(TEST)/ROGUET.EXE $(TEST)/VIDEO.EXE
	sh tests/present.sh $(TEST)/ROGUET.EXE $(TEST)/VIDEO.EXE

check-8086: build/ROGUE.EXE
	$(WATCOM_ENV) && perl scripts/check-8086 $(ROGUE_OBJS) $(OBJ)/$(KEY_NAME).obj

# The DOS package (scripts/dist), checked (tests/check-dist), built a
# second time to see it is the same bytes, and played from C:\GAMES
# under DOSBox-X (tests/test-dist.sh).
ZIP          = build/dist/rogue16-$(VERSION)-dos.zip

dist: build/ROGUE.EXE
	sh scripts/dist build/ROGUE.EXE $(LIBC16_DIR) $(LIBK16_DIR)

check-dist: dist
	sh tests/check-dist build/ROGUE.EXE $(LIBC16_DIR) $(LIBK16_DIR)

test-dist: check-dist $(TEST)/STUFF.EXE
	cp $(ZIP) build/first.zip
	sh scripts/dist build/ROGUE.EXE $(LIBC16_DIR) $(LIBK16_DIR) > /dev/null
	cmp build/first.zip $(ZIP) && rm build/first.zip
	sh tests/test-dist.sh $(ZIP) $(TEST)/STUFF.EXE

measure: build/ROGUE.EXE $(TEST)/ROGUET.EXE host
	sh scripts/measure build/ROGUE.EXE build/rogue.map $(TEST)/ROGUET.EXE \
	  $(HOST)/rogue-port $(HOST)/rogue-upstream

check-vendor:
	sh scripts/check-vendor

clean:
	rm -rf $(SRC) $(OBJ) build/ROGUE.EXE build/rogue.map build/test \
	  build/host build/dist build/run

.PHONY: all clean check-vendor host test check-8086 dist check-dist \
        test-dist measure
