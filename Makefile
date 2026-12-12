.POSIX:
include config.mk

.SUFFIXES:
.SUFFIXES: .y .o .c

CPPFLAGS =\
	-DPREFIX=\"$(PREFIX)\" \
	-D_DEFAULT_SOURCE \
	-D_NETBSD_SOURCE \
	-D_BSD_SOURCE \
	-D_XOPEN_SOURCE=700 \
	-D_POSIX_C_SOURCE=200809L \
	-D_FILE_OFFSET_BITS=64

HDR =\
	arg.h\
	compat.h\
	crypt.h\
	fs.h\
	md5.h\
	queue.h\
	sha1.h\
	sha224.h\
	sha256.h\
	sha384.h\
	sha512.h\
	sha512-224.h\
	sha512-256.h\
	text.h\
	utf.h\
	util.h

LIBUTFOBJ =\
	libutf/fgetrune.o\
	libutf/fputrune.o\
	libutf/isalnumrune.o\
	libutf/isalpharune.o\
	libutf/isblankrune.o\
	libutf/iscntrlrune.o\
	libutf/isdigitrune.o\
	libutf/isgraphrune.o\
	libutf/isprintrune.o\
	libutf/ispunctrune.o\
	libutf/isspacerune.o\
	libutf/istitlerune.o\
	libutf/isxdigitrune.o\
	libutf/lowerrune.o\
	libutf/rune.o\
	libutf/runetype.o\
	libutf/upperrune.o\
	libutf/utf.o\
	libutf/utftorunestr.o

LIBUTILOBJ =\
	libutil/compat.o\
	libutil/concat.o\
	libutil/crypt.o\
	libutil/confirm.o\
	libutil/ealloc.o\
	libutil/eprintf.o\
	libutil/eregcomp.o\
	libutil/estrtod.o\
	libutil/fshut.o\
	libutil/getlines.o\
	libutil/human.o\
	libutil/linecmp.o\
	libutil/md5.o\
	libutil/memmem.o\
	libutil/mode.o\
	libutil/parseoffset.o\
	libutil/putword.o\
	libutil/reallocarray.o\
	libutil/sha1.o\
	libutil/sha224.o\
	libutil/sha256.o\
	libutil/sha384.o\
	libutil/sha512.o\
	libutil/sha512-224.o\
	libutil/sha512-256.o\
	libutil/strcasestr.o\
	libutil/strlcat.o\
	libutil/strlcpy.o\
	libutil/strsep.o\
	libutil/strnsubst.o\
	libutil/strtonum.o\
	libutil/tmpdir.o\
	libutil/unescape.o\
	libutil/writeall.o

#NO BUILD UTIL
LIBUTILNOBUILDOBJ =\
	libutil/cp.o\
	libutil/enmasse.o\
	libutil/fnck.o\
	libutil/mkdirp.o\
	libutil/recurse.o\
	libutil/rm.o\
	dummy.o

LIB = libutf.a libutil.a libspawn.a libonig.a

BIN =\
	bc\
	basename\
	cal\
	cksum\
	cmp\
	dc\
	dirname\
	echo\
	env\
	expr\
	false\
	grep\
	md5sum\
	mktemp\
	nl\
	od\
	pathchk\
	printenv\
	printf\
	pwd\
	seq\
	sha1sum\
	sha224sum\
	sha256sum\
	sha384sum\
	sha512sum\
	sha512-224sum\
	sha512-256sum\
	sort\
	sponge\
	test\
	time\
	true\
	tsort\
	uudecode\
	uuencode\
	which\
	xargs

# 浮動小数点printfが必要なコマンド（従来通りのLDFLAGSを使用）
FLOAT_BIN =\
	printf\
	seq\
	time

# それ以外のコマンド（-specs=nano.specs を追加して軽量ライブラリをリンク）
NANO_BIN = $(filter-out $(FLOAT_BIN), $(BIN))
$(NANO_BIN): LDFLAGS += -specs=nano.specs

# 後回し(put off)
PUTOFF_BIN =\
	ed\
	find\
	make/make\
	sed\
	tar\
	dummy

#NO BUILD BIN
NO_BUILD_BIN = \
	cat\
	chmod\
	comm\
	cp\
	cut\
	date\
	dd\
	du\
	expand\
	head\
	join\
	ln\
	ls\
	mkdir\
	mv\
	paste\
	rev\
	rm\
	rmdir\
	split\
	strings\
	tail\
	tee\
	touch\
	tr\
	unexpand\
	uniq\
	wc\
	dummy

NONEED_BIN = \
	chgrp\
	chown\
	chroot\
	cols\
	cron\
	flock\
	getconf\
	hostname\
	kill\
	link\
	logger\
	logname\
	mkfifo\
	mknod\
	nice\
	nohup\
	readlink\
	renice\
	setsid\
	sleep\
	sync\
	tty\
	uname\
	unlink\
	whoami\
	xinstall\
	yes\
	dummy

MAKEOBJ =\
	make/defaults.o\
	make/main.o\
	make/parser.o\
	make/posix.o\
	make/rules.o\

OBJ = $(LIBUTFOBJ) $(LIBUTILOBJ) $(MAKEOBJ)

#all: scripts/make
#	+@$(SMAKE) $(BIN)
all: $(BIN)

scripts/make:
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ make/*.c

$(BIN): $(LIB)

$(OBJ) $(BIN): $(HDR)

.o:
	$(CC) $(LDFLAGS) -o $@ $< $(LIB)

.c.o:
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ -c $<

.c:
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $< $(LIB)

# bc: dc engine is embedded via dc_embed.c (no pipe/fork on Human68k).
# bc is kept out of BIN for now so that sbase-box is not affected;
# nano.specs is applied to this target explicitly instead.
bc: bc.o dc_embed.o $(LIB)
	$(CC) $(LDFLAGS) -o $@ bc.o dc_embed.o $(LIB)

bc.o: bc.c bc_library.h $(HDR)
dc_embed.o: dc_embed.c dc.c $(HDR)

bc.c: bc.y
	yacc $(YFLAGS) bc.y
	mv y.tab.c bc.c

bc_library.h: bc.library
	{ echo 'static const char bc_library[] ='; \
	  od -An -v -tx1 bc.library | \
	    sed 's/ \([0-9a-f][0-9a-f]\)/\\x\1/g; s/^/"/; s/$$/"/'; \
	  echo ';'; } > $@

$(MAKEOBJ): make/make.h

make/make: $(MAKEOBJ)
	$(CC) $(LDFLAGS) -o $@ $(MAKEOBJ) $(LIB)

libutf.a: $(LIBUTFOBJ)
	$(AR) $(ARFLAGS) $@ $?
	$(RANLIB) $@

libutil.a: $(LIBUTILOBJ)
	$(AR) $(ARFLAGS) $@ $?
	$(RANLIB) $@

getconf: getconf.h

getconf.h:
	scripts/getconf.sh > $@

proto: $(BIN)
	scripts/mkproto $(DESTDIR)$(PREFIX) $(DESTDIR)$(MANPREFIX) proto

install uninstall: proto
	scripts/$@ proto

sbase-box-install: sbase-box proto
	scripts/install proto
	$(DESTDIR)$(PREFIX)/bin/sbase-box -i $(DESTDIR)$(PREFIX)/bin/

sbase-box-uninstall: sbase-box proto
	$(DESTDIR)$(PREFIX)/bin/sbase-box -d $(DESTDIR)$(PREFIX)/bin/
	scripts/uninstall proto

tests: all
	@cd $@ && $(MAKE)

dist: clean
	mkdir -p sbase
	cp LICENSE Makefile README TODO config.mk *.c *.1 *.h bc.y dc_embed.c bc.library  sbase
	cp -R libutf libutil make scripts tests sbase
	mv sbase sbase-$(VERSION)
	tar -cf sbase-$(VERSION).tar sbase-$(VERSION)
	gzip sbase-$(VERSION).tar
	rm -rf sbase-$(VERSION)

sbase-box: $(BIN)
	scripts/mkbox
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o $@ build/*.c $(LIB)

clean:
	@cd tests && $(MAKE) clean
	rm -f *.o
	rm -f libutil/*.o
	rm -f $(BIN) libutf.a libutil.a sbase-box sbase-$(VERSION).tar.gz
	rm -f scripts/make
	rm -f getconf.h bc bc.c bc_library.h
	rm -f proto
	rm -rf build

.PHONY: all install uninstall dist sbase-box-install sbase-box-uninstall clean
