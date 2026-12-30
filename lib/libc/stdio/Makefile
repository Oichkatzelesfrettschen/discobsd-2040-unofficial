#
# Copyright (c) 1980 Regents of the University of California.
# All rights reserved.  The Berkeley software License Agreement
# specifies the terms and conditions for redistribution.
#
TOPSRC!=cd ../../..; pwd
include ${TOPSRC}/share/mk/sys.mk

CFLAGS		+= ${DEFS} -Os

SRCS		= ${STDSRC} fgetc.c fgets.c fputc.c fputs.c puts.c \
		  feof.c ferror.c fileno.c getdelim.c getline.c
OBJS		= ${STDOBJ} fgetc.o fgets.o fputc.o fputs.o puts.o \
		  feof.o ferror.o fileno.o getdelim.o getline.o

STDSRC		= atexit.c clrerr.c doscan.c exit.c clnup.c fdopen.c fgetpos.c filbuf.c \
		  findiop.c flags.c flsbuf.c fopen.c fprintf.c fread.c freopen.c fseek.c \
		  ftell.c fwrite.c getchar.c getw.c printf.c putchar.c putw.c \
		  rew.c scanf.c setbuf.c setbuffer.c setvbuf.c snprintf.c sprintf.c \
		  strout.c ungetc.c vfprintf.c vprintf.c vsprintf.c vsnprintf.c \
		  doprnt.c doprnt_float.c doprnt_llong.c doscan_float.c doscan_llong.c \
		  remove.c flockfile.c fseeko.c ftello.c ftrylockfile.c funlockfile.c getc_unlocked.c \
		  getchar_unlocked.c putc_unlocked.c putchar_unlocked.c \
		  asprintf.c vasprintf.c dprintf.c vdprintf.c
STDOBJ		= atexit.o clrerr.o doscan.o exit.o fdopen.o fgetpos.o filbuf.o \
		  findiop.o flags.o flsbuf.o fopen.o fprintf.o fread.o freopen.o fseek.o \
		  ftell.o fwrite.o getchar.o getw.o printf.o putchar.o putw.o \
		  rew.o scanf.o setbuf.o setbuffer.o setvbuf.o snprintf.o sprintf.o \
		  strout.o ungetc.o vfprintf.o vprintf.o vsprintf.o vsnprintf.o \
		  doprnt.o doprnt_float.o doprnt_llong.o doscan_float.o doscan_llong.o \
		  remove.o flockfile.o fseeko.o ftello.o ftrylockfile.o funlockfile.o getc_unlocked.o \
		  getchar_unlocked.o putc_unlocked.o putchar_unlocked.o \
		  asprintf.o vasprintf.o dprintf.o vdprintf.o

TAGSFILE	= tags

stdio.a:	${OBJS}
		@echo "building stdio.a"
		@${AR} cr stdio.a ${OBJS}

vfprintf.o fputs.o: output.h
atexit.o exit.o: atexit.h

tags:
		cwd=`pwd`; \
		for i in ${SRCS}; do \
			ctags -a -f ${TAGSFILE} $$cwd/$$i; \
		done

clean:
		rm -f stdio.a *.o *~ profiled/*.o tags Makefile.bak

depend:
		for i in ${SRCS}; do \
		    cc -M ${CFLAGS} $$i | awk ' { if ($$1 != prev) \
			{ if (rec != "") print rec; rec = $$0; prev = $$1; } \
			else { if (length(rec $$2) > 78) { print rec; rec = $$0; } \
			else rec = rec " " $$2 } } \
			END { print rec } ' >> makedep; done
		echo '/^# DO NOT DELETE THIS LINE/+2,$$d' >eddep
		echo '$$r makedep' >>eddep
		echo 'w' >>eddep
		cp Makefile Makefile.bak
		ed - Makefile < eddep
		rm eddep makedep
		echo '# DEPENDENCIES MUST END AT END OF FILE' >> Makefile
		echo '# IF YOU PUT STUFF HERE IT WILL GO AWAY' >> Makefile
		echo '# see make depend above' >> Makefile

# DO NOT DELETE THIS LINE -- make depend uses it
