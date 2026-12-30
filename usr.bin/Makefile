#
# Copyright (c) 1980 Regents of the University of California.
# All rights reserved.  The Berkeley software License Agreement
# specifies the terms and conditions for redistribution.
#
TOPSRC!=cd ..; pwd
include ${TOPSRC}/share/mk/sys.mk

# Both maintained machines build the Thumb native toolchain. RP2040 also
# carries the MPU diagnostic, the PicoCalc panel register test, the panel
# capture scrshot, the lexeme word processor of the PicoCalc SD root and, in
# picofetch and picotop, readers of its machdep sysctl nodes, with backlight
# their one writer; STM32 has no matching sysctl interface. ulisp draws on
# the PicoCalc's pixel device and sizes its workspace from the RP2040 process
# window, as the PC emulator i86 sizes its page frames; cliffordt is the
# exact two-qubit Clifford+T simulator, an opt-in image closure.
MDSUBDIR!=if [ x"${MACHINE}" = x"rp2040" ] ; then \
		echo "lex smlrc as ld mputest paneltest scrshot boardinfo matezinho picofetch picotop backlight lexeme ulisp i86 cliffordt" ; \
	else \
		echo "lex smlrc as ld" ; \
	fi

# picoc pays 67 KB of root for a C interpreter rp2040 does not need: the
# native chain (smlrc, as, ld, distrib/rp2040/cc) compiles and runs a
# program instead of interpreting its source.
_PICOC!=if [ x"${MACHINE}" = x"rp2040" ] ; then \
		echo "" ; \
	else \
		echo "picoc" ; \
	fi

SUBDIR		= ar arch awk basic calendar chflags chpass dc diff emg env \
		  column find fmt fold forth fstat id kilo la login m4 make man med menu more nm passwd \
		  pdc ${_PICOC} printf readlink realpath ranlib re renice retroforth scm sed setty sl \
		  stevie \
		  timeout uname xargs xinstall zmodem msec compress tip tclsh uucp virus \
		  whereis yacc ${MDSUBDIR} basename cal cb cmp col colrm comm diskspeed du \
		  fgrep file grep head hostid join last mesg nice od pagesize pr \
		  printenv rev size sort split sum tail tee time touch tr tsort tty \
		  uniq unifdef w wc who bc calc egrep mail su vmstat wall write strip false nohup \
		  true cut paste seq dirname nl cksum expand unexpand mkfifo \
		uuencode uudecode cpio getopt getconf yes strings users unixbench

# TODO: pforth sre adc-demo lorder mkdep

all:		$(SUBDIR)

$(SUBDIR):	FRC
		$(MAKE) -C $@ $(MFLAGS)
# A subdirectory is a directory that exists, so without this bmake judges
# it by mtime against FRC, which is stamped with the second the make began:
# a directory the preceding clean touched in that same second compares as
# up to date and is skipped, which is how lib/crt0.o went missing from a
# clean-then-build with lib/startup-arm never entered.
.PHONY:	$(SUBDIR)

FRC:

install:
		for i in $(SUBDIR); do \
			$(MAKE) -C $$i $(MFLAGS) DESTDIR=$(DESTDIR) install || exit 1; done

clean:
		status=0; /bin/rm -f a.out core *.s *.o *.dis *.elf *~ \
		    y.tab.[ch] errs || status=1; \
		for i in ${SUBDIR} md resize; do \
			(cd $$i && ${MAKE} ${MFLAGS} clean) || status=1; \
		done; exit $$status
