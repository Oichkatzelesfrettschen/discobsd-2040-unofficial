TOPSRC!=cd ../../..; pwd
include ${TOPSRC}/share/mk/sys.mk

# Favor assembler source files over their C source equivalent.
.SUFFIXES:
.SUFFIXES: .o .S .c

LIBCDIR          = $(TOPSRC)/lib/libc

.PATH:	${LIBCDIR}/${MACHINE_ARCH}/sys ${LIBCDIR}/${MACHINE_ARCH}/string \
	${LIBCDIR}/${MACHINE_ARCH}/gen ${LIBCDIR}/gen ${LIBCDIR}/stdio \
	${LIBCDIR}/stdlib ${LIBCDIR}/string ${LIBCDIR}/inet \
	${LIBCDIR}/compat ${LIBCDIR}/runtime

VPATH=	${LIBCDIR}/${MACHINE_ARCH}/sys ${LIBCDIR}/${MACHINE_ARCH}/string \
	${LIBCDIR}/${MACHINE_ARCH}/gen ${LIBCDIR}/gen ${LIBCDIR}/stdio \
	${LIBCDIR}/stdlib ${LIBCDIR}/string ${LIBCDIR}/inet \
	${LIBCDIR}/compat ${LIBCDIR}/runtime

# The RP2040 assembles its own objects with the tree's Thumb assembler,
# which -B puts ahead of the cross toolchain's own as. An a.out object has
# one text segment and the target ld keeps whole members, so the
# -ffunction-sections of share/mk/sys.mk has nothing to collect here; it
# only moves each function to its own alignment boundary, where the ELF
# layout usr.bin/as/tests/thumb-link.sh compares against places it
# differently. -fno-function-sections keeps one .text per unit.
COPTS!=if [ x"${MACHINE}" = x"rp2040" ] ; then \
		echo "-Wa,-x -B${TOOLBINDIR}/ -fno-function-sections" ; \
	else \
		echo "" ; \
	fi

ASOPTS!=if [ x"${MACHINE}" = x"rp2040" ] ; then \
		echo "-Wa,-x -B${TOOLBINDIR}/" ; \
	else \
		echo "" ; \
	fi

# The 32-bit view of time for every member but the 64-bit ones, as in
# lib/libc/Makefile, whose comment gives the reason.
DEFS		= -Wall -ffreestanding -D_TIME_BITS=32
CFLAGS		= ${DEFS} -Os -Wno-attributes -Wno-attribute-alias ${COPTS}
ASFLAGS		= ${DEFS} -I${LIBCDIR}/${MACHINE_ARCH}/sys ${ASOPTS}

# modules which can not use SYSCALL and must be assembled from sources.  The
# rest of the system calls are generated with printf(1) and do not have
# source files associated with them.

# libc/$(MACHINE_ARCH)/sys
SYSOBJS		= __sysctl.o accept.o access.o adjtime.o bind.o chdir.o \
		  chflags.o chmod.o chown.o chroot.o close.o connect.o dup.o \
		  dup2.o execve.o fchdir.o fchflags.o fchmod.o fchown.o \
		  fcntl.o flock.o fork.o fstat.o fsync.o ftruncate.o \
		  getdtablesize.o getgroups.o getitimer.o getsockname.o \
		  getpeername.o getpriority.o getrlimit.o getrusage.o \
                  getsockopt.o gettimeofday.o ioctl.o kill.o killpg.o link.o \
                  linkat_beneath.o listen.o lstat.o mkdir.o mkdirat_beneath.o mknod.o mount.o \
                  open.o openat.o openat_beneath.o pselect.o \
                  quota.o read.o readlink.o readv.o reboot.o recv.o \
                  recvfrom.o recvmsg.o rename.o rmdir.o select.o send.o \
                  sendmsg.o sendto.o setgroups.o setitimer.o setpgrp.o \
                  setpriority.o setquota.o setuid.o seteuid.o setgid.o \
                  setegid.o setrlimit.o setsockopt.o settimeofday.o \
                  shutdown.o sigaltstack.o socket.o socketpair.o stat.o \
                  symlink.o sigprocmask.o sigstack.o sigwait.o statfs.o \
                  fstatfs.o getfsstat.o truncate.o umount.o unlink.o \
                  unlinkat_beneath.o publishat_beneath.o utimes.o futimes.o \
                  wait4.o write.o writev.o \
		  lseek.o sigsuspend.o \
		  getgid.o getegid.o getpgrp.o getpid.o getppid.o getuid.o \
                  geteuid.o profil.o sigpending.o sync.o ufetch.o ustore.o \
                  ucall.o umask.o vfork.o vhangup.o rdglob.o wrglob.o

OBJS		= $(SYSOBJS) sbrk.o execl.o execle.o execv.o \
		  _exit.o _brk.o pipe.o ptrace.o sigaction.o

# libc/$(MACHINE_ARCH)/string
OBJS            += bcopy.o bzero.o ffs.o memcpy.o memmove.o memset.o \
                   strlen.o bcmp.o index.o rindex.o strcmp.o

# libc/$(MACHINE_ARCH)/gen
OBJS            += _setjmp.o htonl.o htons.o
.if ${MACHINE} == "rp2040"
OBJS            += aeabi_div.o
.else
OBJS            += aeabi_div_idiv.o
.endif

# libc/gen, the system calls of the 64-bit view of time
OBJS            += time64_widen_stat.o time64_widen_rusage.o time64_stat.o time64_lstat.o \
                   time64_fstat.o time64_gettimeofday.o time64_settimeofday.o time64_adjtime.o \
                   time64_select.o time64_pselect.o time64_utimes.o time64_futimes.o \
                   time64_getitimer.o time64_setitimer.o time64_getrusage.o time64_wait4.o

# libc/gen and libc/compat, the members of the 64-bit view of time that
# are a second build of a narrow source: NAME64.o is NAME.c compiled with
# _TIME_BITS defined as 64, as in lib/libc/gen/Makefile and
# lib/libc/compat/Makefile. This archive carries no mktime.o, so no
# mktime64.o.
WIDEGENOBJS     = ctime64.o time64.o difftime64.o wait364.o
WIDECOMPATOBJS  = utime64.o ftime64.o
OBJS            += ${WIDEGENOBJS} ${WIDECOMPATOBJS}

# libc/gen
OBJS            += abort.o alarm.o asctime.o atof.o atoi.o atol.o basename.o \
                   calloc.o cfmakeraw.o cfspeed.o closedir.o confstr.o crypt.o ctime.o ctype_.o \
                   ctermid.o daemon.o devname.o difftime.o dirname.o ecvt.o err.o \
                   execvp.o fakcu.o frexp.o fstab.o gcvt.o getenv.o getgrent.o \
                   getgrgid.o getgrnam.o getlogin.o \
                   getgrouplist.o gethostname.o getpagesize.o \
                   getpass.o getpwent.o getloadavg.o getmntinfo.o \
                   getttyent.o getttynam.o getusershell.o getwd.o \
                   initgroups.o isatty.o isinff.o isnanf.o ldexp.o malloc.o mkdtemp.o mktemp.o \
                   modff.o ndbm.o nlist.o knlist.o opendir.o perror.o popen.o \
                   psignal.o qsort.o qsort_r.o raise.o random.o readdir.o regex.o scandir.o \
                   seekdir.o setmode.o sethostname.o setenv.o setpgid.o siglist.o \
                   signal.o siginterrupt.o sigsetops.o \
                   sleep.o strcasecmp.o strftime.o swab.o sysconf.o sysctl.o syslog.o system.o \
                   stpcpy.o stpncpy.o strndup.o strnlen.o strsignal.o \
                   strcat.o strncat.o strcpy.o strncpy.o strncmp.o \
                   tcattr.o tcdrain.o tcflow.o tcflush.o tcgetpgrp.o tcgetwinsize.o tcsendbreak.o tcsetpgrp.o tcsetwinsize.o telldir.o time.o timezone.o tzset.o ttyname.o ttyslot.o ualarm.o usleep.o \
                   strdup.o uname.o vis.o wait.o wait3.o waitpid.o

# libc/stdio
OBJS            += fgetc.o fgets.o fputc.o fputs.o puts.o \
                   atexit.o clrerr.o doscan.o exit.o fdopen.o fgetpos.o filbuf.o \
                   findiop.o flags.o flsbuf.o fopen.o fprintf.o fread.o freopen.o fseek.o \
                   ftell.o fwrite.o getchar.o getw.o printf.o putchar.o putw.o \
                   rew.o scanf.o setbuf.o setbuffer.o setvbuf.o snprintf.o sprintf.o \
                   strout.o ungetc.o vfprintf.o vprintf.o vsprintf.o vsnprintf.o doprnt.o \
                   remove.o feof.o ferror.o fileno.o flockfile.o \
                   fseeko.o ftello.o ftrylockfile.o funlockfile.o \
                   getc_unlocked.o getchar_unlocked.o putc_unlocked.o \
                   putchar_unlocked.o asprintf.o dprintf.o vasprintf.o vdprintf.o

# libc/stdlib
OBJS            += abs.o labs.o div.o ldiv.o iso_exit.o at_quick_exit.o quick_exit.o \
                   getopt.o getsubopt.o strtol.o strtoul.o strtod.o

# libc/string
OBJS            += explicit_bzero.o memmem.o strcspn.o strerror.o strlcat.o strlcpy.o \
		   strpbrk.o strsep.o strspn.o strstr.o strtok.o strtok_r.o \
		   timingsafe_bcmp.o

# libc/inet
OBJS            += inet_addr.o inet_network.o inet_netof.o \
                   inet_ntoa.o inet_lnaof.o inet_maddr.o

# libc/compat
OBJS            += creat.o ftime.o gethostid.o memccpy.o memchr.o \
                   memcmp.o memcpy.o memset.o nice.o pause.o rand.o \
                   sethostid.o setregid.o setreuid.o setrgid.o setruid.o \
                   sigcompat.o strchr.o strrchr.o times.o tmpnam.o \
                   utime.o

# libc/runtime supplies software floating point on targets without the RP2040
# Boot ROM. RP2040 uses the exact native provider inventory from arm/gen.
SOFT_FLOAT_OBJS!=if [ x"${MACHINE}" != x"rp2040" ] ; then \
			echo "addsf3.o comparesf2.o divsf3.o fixsfsi.o" \
			     "fixunssfsi.o floatsisf.o floatunsisf.o mulsf3.o" \
			     "negsf2.o subsf3.o adddf3.o comparedf2.o divdf3.o" \
			     "fixdfsi.o fixunsdfsi.o floatsidf.o floatunsidf.o" \
			     "muldf3.o negdf2.o subdf3.o" ; \
		fi
ROM_FLOAT_OBJS!=if [ x"${MACHINE}" = x"rp2040" ] ; then \
			awk 'NF { print $$1 ".o" }' \
			    ${LIBCDIR}/arm/gen/rom_float_members ; \
		fi
OBJS+=		${SOFT_FLOAT_OBJS} ${ROM_FLOAT_OBJS} \
		ashldi3.o lshrdi3.o

all:            ../libc.a

../libc.a:	${OBJS}
		rm -f $@
		${AOUT_AR} rc $@ ${OBJS}
		${AOUT_RANLIB} $@

qsort_r.o: ${LIBCDIR}/gen/qsort.c

# The retained gen/abs.c belongs to the historical implementation; native
# archives use the maintained typed provider from stdlib. An explicit local
# output keeps .PATH lookup from replacing the cross-library ELF object.
abs.o: ${LIBCDIR}/stdlib/abs.c
		${CC} ${CFLAGS} -c -o abs.o ${LIBCDIR}/stdlib/abs.c

# Each output is named here rather than by $@, which .PATH would resolve to
# the ELF member of the same name in ${LIBCDIR}/gen or ${LIBCDIR}/compat,
# as for abs.o above.
.for member in ${WIDEGENOBJS:S/64.o$//}
${member}64.o: ${LIBCDIR}/gen/${member}.c
		${CC} ${CFLAGS} -U_TIME_BITS -D_TIME_BITS=64 -c -o ${member}64.o \
		    ${LIBCDIR}/gen/${member}.c
.endfor
.for member in ${WIDECOMPATOBJS:S/64.o$//}
${member}64.o: ${LIBCDIR}/compat/${member}.c
		${CC} ${CFLAGS} -U_TIME_BITS -D_TIME_BITS=64 -c -o ${member}64.o \
		    ${LIBCDIR}/compat/${member}.c
.endfor

# syslog.o at the 64-bit view, as lib/libc/gen/Makefile builds it.
syslog.o: ${LIBCDIR}/gen/syslog.c
		${CC} ${CFLAGS} -U_TIME_BITS -D_TIME_BITS=64 -c -o syslog.o \
		    ${LIBCDIR}/gen/syslog.c

vfprintf.o fputs.o: ${LIBCDIR}/stdio/output.h
atexit.o exit.o: ${LIBCDIR}/stdio/atexit.h
at_quick_exit.o quick_exit.o: ${LIBCDIR}/stdlib/quick_exit.h

${OBJS}:	FRC

FRC:

$(SYSOBJS):	$(LIBCDIR)/$(MACHINE_ARCH)/sys/SYS.h
#		@echo creating $*.o
		@printf '#include "SYS.h"\nSYS($*)\n' | $(AS) $(ASFLAGS) - -c -o $*.o

${ROM_FLOAT_OBJS}: ${LIBCDIR}/arm/gen/rom_float.inc \
		    ${LIBCDIR}/arm/gen/rom_float_members

# The search path supplies source files. An ELF object beside its source
# cannot satisfy the native archive's a.out target.
.NOPATH: ${OBJS}
.OBJDIR:	${.CURDIR}

install:	../libc.a
		${INSTALL} -d ${DESTDIR}/usr/lib
		${INSTALL} ../libc.a ${DESTDIR}/usr/lib/libc.a
		${AOUT_RANLIB} -t ${DESTDIR}/usr/lib/libc.a

clean:
		rm -f *~ *.o a.out *.a ../libc.a
