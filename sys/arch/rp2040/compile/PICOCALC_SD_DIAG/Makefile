PARAM = -DPICOCALC_SD_DIAG
PARAM += -DRP2040
PARAM += -DPICOCALC_ENABLED
PARAM += -DPSRAM_ENABLED
PARAM += -DSD_ENABLED
PARAM += -DSDROOT_ENABLED
PARAM += -DSDSWAP_ENABLED
PARAM += -DUART_ENABLED
PARAM += -DUARTUSB_ENABLED
PARAM += -DDEV_PCM
PARAM += -DDEV_LCDGFX
PARAM += -DDEV_GPIO_PWM
PARAM += -DDEV_GPIO
PARAM += -DDEV_ADC
PARAM += -DEXEC_HSAOUT
PARAM += -DSWAPRAM_KB=16
PARAM += -DSWAPRAM
PARAM += -DUSB_TXRING=4096
PARAM += -DNUART=1
PARAM += -DUART_BAUD=115200
PARAM += -DCONS_MINOR=0
PARAM += -DCONS_MAJOR=LCDCONS_MAJOR
PARAM += -DROOT_MOUNT_FLAGS=MNT_NOATIME
PARAM += -DCORE_DEFAULT=0
PARAM += -DLINEAR_NAME_CACHE
PARAM += -DLINEAR_BUFFER_CACHE
PARAM += -DCOMPACT_SWAPMAP
PARAM += -DCOMPACT_INODE_FIELDS
PARAM += -DLINEAR_INODE_CACHE
PARAM += -DNMOUNT=3
PARAM += -DNFL=2
PARAM += -DSMAPSIZ=36
PARAM += -DMAXUPRC=25
PARAM += -DNPROC=32
PARAM += -DLCD_BLANK
PARAM += -DLCD_VT
PARAM += -DLCD_GFX_EXT
PARAM += -DLCD_PANELTEST
PARAM += -DCONSOLE_MIRROR_UART
PARAM += -DDIAG_STATS
PARAM += -DSTORAGE_STATS
PARAM += -DGLOBAL_DEBUG=9
PARAM += -DDIAGNOSTIC
PARAM += -DPICOCALC_SD
PARAM += -DCAPACITY_STATS
PARAM += -DSYSTRACE
PARAM += -DHALTREBOOT
PARAM += -DBUS_KHZ=125000
PARAM += -DCPU_KHZ=125000
LDSCRIPT = "RP2040-sd.ld"
COPTS = -Og
DEBUG = -g
CONFIG_CKSUM = 1561836128 4150
#
# Makefile for GizmoBSD/rp2040
#
# DEBUG is set to -g by config if debugging is requested (config -g).
#

# GNU objdump and Clang agree on DWARF 4 line tables for source disassembly.
DEBUG+=		-gdwarf-4

# sources are located via $S relative to the compilation directory
S=		../../../..
TOPSRC!=	cd ${S}/.. && pwd
MACHINE_DEFAULT=	rp2040
include		${TOPSRC}/share/mk/architecture.mk

.if ${MACHINE} != "rp2040"
.error rp2040 kernel Makefiles require MACHINE=rp2040
.endif

_mach=		${MACHINE}
_arch=		${MACHINE_ARCH}
_machdir?=	$S/arch/${_mach}
_archdir?=	$S/arch/${_arch}
_confdir?=	${_machdir}/conf

include		${_confdir}/compiler.mk

# arch/rp2040/dhara/compat supplies the three standard headers the vendored
# Dhara sources name and a -nostdinc kernel does not have.
INCLUDES=	-nostdinc -I. -I$S -I$S/arch -I${_archdir}/include
INCLUDES+=	-I${_machdir}/dhara/compat
# arch/rp2040/heatshrink holds the codec the SWAPRAM tier calls, and its
# compat directory the two standard headers dhara/compat does not carry.
INCLUDES+=	-I${_machdir}/heatshrink -I${_machdir}/heatshrink/compat
DEPFLAGS=	-MT $@ -MP -MD -MF .deps/$*.dep
DEFS=		${INCLUDES} ${PARAM} -DKERNEL ${DEPFLAGS}
CWARNFLAGS=	-Wall -Wextra -Werror -Wshadow -Wundef -Wformat=2

# GizmoBSD predates C23, where an empty parameter list means (void) rather
# than an unspecified one. GCC 15 and later default to C23 and reject the
# indirect syscall dispatch in sysctl.c, which reproduces on the untouched
# STM32 tree too. Pin the standard the sources were written against.
CSTDFLAGS=	-std=gnu17

# The kernel carries 2.11BSD type punning: system call handlers read the
# argument words of u.u_arg through a per-call struct, and buffer cache pages
# are viewed as on-disk structures (struct dinode over b_addr). -Os, unlike
# -O, enables -fstrict-aliasing, so the kernel opts out of it.
# Match the ARM EABI enum layout of the selected GCC runtime with either compiler.
CMACHFLAGS=	-ffreestanding -fno-builtin -fno-common -fno-strict-aliasing -fshort-enums
CMACHFLAGS+=	${MACHINE_ARCH_FLAGS}
# The kernel runs privileged and address 0 is readable boot ROM, so a null
# dereference returns data instead of faulting. GCC and Clang otherwise treat
# the dereference as proof that the pointer is non-null and delete a later
# test of it; the kernel keeps every such test.
CMACHFLAGS+=	-fno-delete-null-pointer-checks
# Each function and object gets its own input section so that --gc-sections
# in LDFLAGS discards the ones no configuration root reaches. The roots are
# ENTRY(Reset_Handler) and the KEEP() inputs of kern.ldscript; a function
# table (cdevsw, execsw, the system call table) roots every entry it names.
CMACHFLAGS+=	-ffunction-sections -fdata-sections
# Compiler stages exchange data through pipes; the output is unchanged.
CMACHFLAGS+=	-pipe

# The FLASH region of RP2040.ld bounds the kernel image, so the kernel is
# compiled for size.
COPTS?=		-Os
# Three passes that -Os leaves on grow Thumb-1 text in this kernel:
# loop-invariant motion (RTL -fmove-loop-invariants, GIMPLE -ftree-loop-im)
# and the dominator pass (-ftree-dominator-opts). CSIZEFLAGS names their
# negations and CSIZEFLAGS_MI expands to them for a C source outside
# sys/arch only. Machine-dependent sources keep the plain COPTS command
# line, so drivers, the .ramfunc flash routines and every polling or delay
# loop compile to the same instructions with or without CSIZEFLAGS. Clang
# rejects all three as unknown arguments, under any name it is invoked by,
# so one preprocessor run decides: a compiler that refuses the flags leaves
# CSIZEFLAGS empty. The probe runs the effective CC with the C17 capture
# wrapper of compiler.mk, which ends at its " -- " argument, taken off, so
# a capture records nothing for it. The flags ride with the size level: COMPILE_C takes them through
# CSIZEFLAGS_COPTS only when COPTS selects -Os, and COMPILE_SIZE_C, whose
# -Os is fixed, takes them whatever COPTS says.
CSIZEFLAGS_WANT= -fno-move-loop-invariants -fno-tree-loop-im \
		-fno-tree-dominator-opts
CSIZEFLAGS_CC=	${CC:[*]:C/^.* -- //}
CSIZEFLAGS_OK!=	if ${CSIZEFLAGS_CC} ${CSIZEFLAGS_WANT} -E -x c /dev/null \
		    >/dev/null 2>&1; then echo yes; else echo no; fi
.if ${CSIZEFLAGS_OK} == "yes"
CSIZEFLAGS=	${CSIZEFLAGS_WANT}
.else
CSIZEFLAGS=
.endif
CSIZEFLAGS_MI=	${.ALLSRC:M*.c:N*/../arch/*:C/.+/${CSIZEFLAGS}/}
.if !empty(COPTS:M-Os)
CSIZEFLAGS_COPTS= ${CSIZEFLAGS_MI}
.else
CSIZEFLAGS_COPTS=
.endif
# Debug data names each source relative to the checkout, so the image's
# debug sections are the same wherever the tree sits. The mapping changes
# no instruction; tools/check_debug_paths.py checks both properties.
DEBUG_PATH_MAP?=	-fdebug-prefix-map=${TOPSRC:Q}=.
CFLAGS=		${DEBUG} ${DEBUG_PATH_MAP} ${CWARNFLAGS} ${CSTDFLAGS} \
		${CMACHFLAGS} ${COPTS}
AFLAGS=		-x assembler-with-cpp ${DEBUG_PATH_MAP} ${CWARNFLAGS} ${CMACHFLAGS}
LDFLAGS=	-T ${_confdir}/${LDSCRIPT} -T ${_confdir}/kern.ldscript
LDFLAGS+=	-nostdlib -Map=$@.map -z noexecstack
LDFLAGS+=	--warn-rwx-segments --fatal-warnings
# The map file lists each discarded input section. kern.ldscript asserts
# that a defined scratch or SwapRAM owner still contributes its storage.
LDFLAGS+=	--gc-sections
# Cortex-M0+ has no divide instruction, so the compiler emits calls to the
# libgcc helpers __aeabi_idiv and friends.
LIBGCC!=	${CC} ${CMACHFLAGS} -print-libgcc-file-name
LDADD=		${LIBGCC}

.if ${STORAGE_STATS:Uno} == "yes"
PARAM+= -DSTORAGE_STATS
.endif

# compile rules: rules are named COMPILE_${SUFFIX}
# SUFFIX is the file suffix, capitalized (e.g. C for a .c file).

COMPILE_C=	${CC} ${CFLAGS} ${CSIZEFLAGS_COPTS} ${DEFS} -c $<
# The PicoCalc console, keyboard, graphics and bell drivers each keep
# related state in one translation unit. A common data section lets Thumb
# code address neighboring fields from one base.
DEVICE_STATE_FLAGS= -fno-data-sections
C17_PROTO_FLAGS=	-Werror=strict-prototypes -Werror=old-style-definition
# kern/subr_prf.c takes this rule in conf/files.rp2040: at -Og the console
# formatter is 748 bytes larger under arm-none-eabi-gcc 13.2.1, the room
# PICOCALC_SD_DIAG has above its flash margin. A kernel whose COPTS is -Os
# compiles the file to the same instructions under either rule.
COMPILE_SIZE_C=	${CC} ${DEBUG} ${DEBUG_PATH_MAP} ${CWARNFLAGS} ${CSTDFLAGS} \
		${CMACHFLAGS} -Os ${CSIZEFLAGS_MI} ${DEFS} -c $<
# Code whose instruction count is a design input compiles at -O whatever
# COPTS says: psram_xfer.c drains a four-word PIO receive FIFO from a polling
# loop that must outrun the state machine's fill rate.
COMPILE_CYCLE_C=${CC} ${DEBUG} ${DEBUG_PATH_MAP} ${CWARNFLAGS} ${CSTDFLAGS} \
		${CMACHFLAGS} -O ${DEFS} -c $<
COMPILE_S=	${AS} ${AFLAGS} ${DEFS} -c $<

# The stamp binds configuration, compiler, assembler and link options to the
# objects. Parsing only compares the recorded values, so -n and -V
# change nothing. When they differ the stamp is a .PHONY target that every
# object waits on: its recipe removes every object and the boot2 intermediates
# before recording the new text, so changed options rebuild both chains, and a
# failed removal fails the build before the stamp moves. bmake compares
# whole-second mtimes, so an object compiled in the stamp's second would
# otherwise read as current. Unchanged options reuse their objects.
.MAIN: unix

PARAMSTAMP=	.params
PARAMSTAMP_VALUES:= ${PARAM:Q} ${CC:Q} ${CFLAGS:Q} ${CSIZEFLAGS:Q} ${CSIZEFLAGS_COPTS:Q} ${AS:Q} ${AFLAGS:Q} \
		${LD:Q} ${LDFLAGS:Q} ${LDADD:Q} ${C17_PROTO_FLAGS:Q} ${DEVICE_STATE_FLAGS:Q}
_paramchanged!=	printf '%s\n' ${PARAMSTAMP_VALUES} | cmp -s - ${PARAMSTAMP} 2>/dev/null || echo yes
.if ${_paramchanged} == "yes"
.PHONY: ${PARAMSTAMP}
${PARAMSTAMP}:
	rm -f -- *.o *.su boot2.elf boot2.bin boot2.S && printf '%s\n' ${PARAMSTAMP_VALUES} > ${PARAMSTAMP}
.endif

OBJS = exec_aout.o exec_conf.o exec_elf.o exec_script.o exec_subr.o \
	errlist.o init_main.o init_sysent.o kern_clock.o kern_descrip.o \
	kern_exec.o kern_exit.o kern_fork.o kern_mman.o kern_proc.o \
	kern_prot.o kern_prot2.o kern_resource.o kern_sig.o kern_sig2.o \
	kern_subr.o kern_synch.o kern_sysctl.o kern_time.o \
	subr_capacity.o subr_diag.o subr_prf.o subr_rmap.o sys_generic.o \
	sys_inode.o sys_pipe.o sys_process.o syscalls.o tty.o tty_subr.o \
	tty_tty.o ufs_alloc.o ufs_bio.o ufs_bmap.o ufs_dsort.o ufs_fio.o \
	ufs_inode.o ufs_mount.o ufs_namei.o ufs_subr.o ufs_syscalls.o \
	ufs_syscalls2.o vfs_vnops.o vm_sched.o vm_swap.o vm_swp.o cons.o \
	mem.o swap.o clock.o board.o conf.o fault.o machdep.o \
	shutdown_sync.o mpu.o panic.o sig_machdep.o syscall.o sysctl.o \
	systick.o adc.o gpio.o uart.o usb.o lcdcons.o lcdgfx.o \
	lcdrender.o lcdterm.o lcdfont.o st7365p.o picokbd.o \
	picokbd_map.o picokbd_evq.o picokbd_req.o picoaudio.o picopcm.o \
	sd.o sdspi.o dump.o subr_crc32.o psram.o psram_xfer.o flash.o \
	flash_swap.o error.o journal.o map.o swapram.o swapram_pool.o \
	heatshrink_encoder.o hsx_decoder.o exec_hsaout.o hsx_stream.o

CFILES = $S/kern/exec_aout.c $S/kern/exec_conf.c $S/kern/exec_elf.c \
	$S/kern/exec_script.c $S/kern/exec_subr.c $S/kern/errlist.c \
	$S/kern/init_main.c $S/kern/init_sysent.c $S/kern/kern_clock.c \
	$S/kern/kern_descrip.c $S/kern/kern_exec.c $S/kern/kern_exit.c \
	$S/kern/kern_fork.c $S/kern/kern_mman.c $S/kern/kern_proc.c \
	$S/kern/kern_prot.c $S/kern/kern_prot2.c $S/kern/kern_resource.c \
	$S/kern/kern_sig.c $S/kern/kern_sig2.c $S/kern/kern_subr.c \
	$S/kern/kern_synch.c $S/kern/kern_sysctl.c $S/kern/kern_time.c \
	$S/kern/subr_capacity.c $S/kern/subr_diag.c $S/kern/subr_prf.c \
	$S/kern/subr_rmap.c $S/kern/sys_generic.c $S/kern/sys_inode.c \
	$S/kern/sys_pipe.c $S/kern/sys_process.c $S/kern/syscalls.c \
	$S/kern/tty.c $S/kern/tty_subr.c $S/kern/tty_tty.c \
	$S/kern/ufs_alloc.c $S/kern/ufs_bio.c $S/kern/ufs_bmap.c \
	$S/kern/ufs_dsort.c $S/kern/ufs_fio.c $S/kern/ufs_inode.c \
	$S/kern/ufs_mount.c $S/kern/ufs_namei.c $S/kern/ufs_subr.c \
	$S/kern/ufs_syscalls.c $S/kern/ufs_syscalls2.c \
	$S/kern/vfs_vnops.c $S/kern/vm_sched.c $S/kern/vm_swap.c \
	$S/kern/vm_swp.c $S/dev/cons.c $S/dev/mem.c $S/dev/swap.c \
	$S/arch/rp2040/rp2040/clock.c $S/arch/rp2040/rp2040/board.c \
	$S/arch/rp2040/rp2040/conf.c $S/arch/rp2040/rp2040/fault.c \
	$S/arch/rp2040/rp2040/machdep.c \
	$S/arch/rp2040/rp2040/shutdown_sync.c \
	$S/arch/rp2040/rp2040/mpu.c $S/arch/rp2040/rp2040/panic.c \
	$S/arch/rp2040/rp2040/sig_machdep.c \
	$S/arch/rp2040/rp2040/syscall.c $S/arch/rp2040/rp2040/sysctl.c \
	$S/arch/rp2040/rp2040/systick.c $S/arch/rp2040/dev/adc.c \
	$S/arch/rp2040/dev/gpio.c $S/arch/rp2040/dev/uart.c \
	$S/arch/rp2040/dev/usb.c $S/arch/rp2040/dev/lcdcons.c \
	$S/arch/rp2040/dev/lcdgfx.c $S/arch/rp2040/dev/lcdterm.c \
	$S/arch/rp2040/dev/lcdfont.c $S/arch/rp2040/dev/st7365p.c \
	$S/arch/rp2040/dev/picokbd.c $S/arch/rp2040/dev/picokbd_map.c \
	$S/arch/rp2040/dev/picokbd_evq.c \
	$S/arch/rp2040/dev/picokbd_req.c $S/arch/rp2040/dev/picoaudio.c \
	$S/arch/rp2040/dev/picopcm.c $S/arch/rp2040/dev/sd.c \
	$S/arch/rp2040/dev/sdspi.c $S/arch/rp2040/rp2040/dump.c \
	$S/kern/subr_crc32.c $S/arch/rp2040/dev/psram.c \
	$S/arch/rp2040/dev/psram_xfer.c $S/arch/rp2040/dev/flash.c \
	$S/arch/rp2040/dev/flash_swap.c $S/arch/rp2040/dhara/error.c \
	$S/arch/rp2040/dhara/journal.c $S/arch/rp2040/dhara/map.c \
	$S/arch/rp2040/rp2040/swapram.c \
	$S/arch/rp2040/rp2040/swapram_pool.c \
	$S/arch/rp2040/heatshrink/heatshrink_encoder.c \
	$S/arch/rp2040/rp2040/hsx_decoder.c \
	$S/arch/rp2040/rp2040/exec_hsaout.c \
	$S/arch/rp2040/rp2040/hsx_stream.c swapunix.c

# load lines for config "xxx" will be emitted as:
# xxx: ${SYSTEM_DEP} swapxxx.o
#	${SYSTEM_LD_HEAD}
#	${SYSTEM_LD} swapxxx.o
#	${SYSTEM_LD_TAIL}
SYSTEM_OBJ=	boot2.o locore0.o locore.o ${OBJS} ioconf.o
${SYSTEM_OBJ} swapunix.o: ${PARAMSTAMP}
# machine, sys and .deps sit between two .WAIT barriers. The first orders them
# after ioconf.c, whose config run ends in "make clean" and removes all three.
# The second holds every object behind them: an object sharing their parallel
# group reaches <machine/types.h> on -I. before ln -s has created machine, and
# the compile stops at that include. Delaying the ln -s by one second turns
# the gap into a failure on every run, which is how the barrier was measured.
SYSTEM_DEP=	Makefile ioconf.c .WAIT machine sys .deps .WAIT ${SYSTEM_OBJ} \
		${_confdir}/${LDSCRIPT:S/"//g} ${_confdir}/kern.ldscript ${KERNSUM}
# The link is one recipe of three lines, and each line is one && chain, so
# the status a step returns is the status of the line and a failed step
# stops the ones after it: a failed newvers.sh compiles no vers.c, a failed
# vers.o compile links nothing, and a failed conversion writes no later
# artifact. The chain starts by removing the kernel, vers.o and every
# derived image, so a failed invocation leaves no output of an older link
# in the place a new one was asked for. Every converter writes to a .tmp
# name that mv publishes on success, so a partial file is never found
# under a finished artifact's name. tests/build_failure injects a failure
# into each step and asserts the ones after it never run.
#
# kernsum stamps the image length and CRC32 into the linked kernel before
# any image is derived from it, so unix.elf, unix.bin, unix.hex and
# unix.uf2 carry the same identity words (tools/kernsum/kernsum.c). The sum
# reads the alignment gaps between sections as zero, the bytes unix.bin and
# unix.uf2 hold there, so the hex image fills them with zero as well.
#
# picotool is the one optional tool, with three outcomes that the recipe
# keeps apart: absent, which "all" reports and tolerates because a host
# without it still builds a kernel to inspect; present and successful,
# which publishes $@.uf2; and present but failed, which fails the build.
# The .elf.uf2 rule below is the explicit request, and it admits no skip.
# picotool types a file by its extension, so the .tmp output names its
# type with -t uf2; picotool 2.3.1 rejects the name without it.
PICOTOOL?=	picotool
KERNSUM?=	${TOOLBINDIR}/kernsum
SYSTEM_LD_HEAD=	rm -f $@ $@.elf $@.hex $@.bin $@.dis $@.uf2 vers.o vers.su && \
		sh $S/conf/newvers.sh > vers.c.tmp && mv vers.c.tmp vers.c && \
		${CC} ${CFLAGS} -c vers.c
SYSTEM_LD=	@echo ${LD} ${LDFLAGS} '$${SYSTEM_OBJ}' vers.o -o $@ ${LDADD}; \
		${LD} ${LDFLAGS} ${SYSTEM_OBJ} vers.o -o $@ ${LDADD}
SYSTEM_LD_TAIL=	${SIZE} $@ && ${C17_CAPTURE_PREFIX} ${KERNSUM} $@ && cp $@ $@.elf && \
		${OBJCOPY} --gap-fill=0 -O ihex $@ $@.hex.tmp && mv $@.hex.tmp $@.hex && \
		${OBJCOPY} -O binary $@ $@.bin.tmp && mv $@.bin.tmp $@.bin && \
		${OBJDUMP} -d -S $@ > $@.dis.tmp && mv $@.dis.tmp $@.dis && \
		if command -v ${PICOTOOL} >/dev/null 2>&1; then \
		    ${PICOTOOL} uf2 convert --quiet $@.elf $@.uf2.tmp -t uf2 && \
		    mv $@.uf2.tmp $@.uf2; \
		else \
		    echo "${PICOTOOL} absent: $@.uf2 not written" >&2; \
		fi

.SUFFIXES:	.elf .uf2
.elf.uf2:
	${PICOTOOL} uf2 convert --quiet $< $@.tmp -t uf2 && mv $@.tmp $@

unix: ${SYSTEM_DEP} swapunix.o
	${SYSTEM_LD_HEAD}
	${SYSTEM_LD} swapunix.o
	${SYSTEM_LD_TAIL}

swapunix.o: swapunix.c
	${COMPILE_C}

all: unix

clean:
	rm -rf .deps unix *.elf *.o *.su *.map *.dis *.bin *.hex *.uf2 *.tmp boot2.S machine sys \
	    vers.c .compileversion .oldversion ${PARAMSTAMP}

clean-all: clean
	rm -f *.h ioconf.c swap*.c vers.c

CONFIG_TOOL=	${TOOLBINDIR}/config

# config writes CONFIG_CKSUM, above: the POSIX cksum of the Config it read.
# The make that runs config has already read this Makefile, so a build that
# reconfigured here would compile with the PARAM and object lists of the old
# Config. A Makefile whose CONFIG_CKSUM differs from Config's stops at once,
# before any recipe runs, unless every goal is clean, clean-all or reconfig;
# "make reconfig" runs alone. A Config touched but unchanged, as after a
# checkout, passes, and the rule below regenerates identical files.
.if make(reconfig) && ${.TARGETS:[#]} != 1
.error "make reconfig" rewrites this Makefile; run it alone, then the build
.endif
.if empty(.TARGETS) || !empty(.TARGETS:Nclean:Nclean-all:Nreconfig)
_CONFIG_CKSUM!=	cksum < Config
.if "${_CONFIG_CKSUM}" != "${CONFIG_CKSUM}"
.error ${.CURDIR}/Config changed since config wrote this Makefile; run "make reconfig", then the build
.endif
.endif

reconfig ioconf.c: Config ${CONFIG_TOOL}
	${CONFIG_TOOL} Config
	${MAKE} clean

machine:
	ln -s ${_machdir}/include $@

sys:
	ln -s $S/sys $@

.deps:
	mkdir .deps

locore.o: ${_machdir}/${_mach}/locore.S
	${COMPILE_S}

locore0.o: ${_machdir}/${_mach}/locore0.S
	${COMPILE_S}

# The second stage the boot ROM runs from SRAM to bring up execute-in-place.
# It is linked on its own at the SRAM address the ROM copies it to, reduced
# to raw bytes, then padded to 256 bytes with the CRC32 trailer the ROM
# checks and assembled into the .boot2 section, which kern.ldscript places
# at flash offset 0. See boot2/boot2.ld and tools/boot2sum.
BOOT2SRC=	${_machdir}/boot2/boot2_w25q080.S
BOOT2LD=	${_machdir}/boot2/boot2.ld
BOOT2SUM=	${TOOLBINDIR}/boot2sum

# The stamp recipe removes the boot2 intermediates, so the head of their
# chain waits on it; a parallel build otherwise regenerates boot2.S before
# the removal and compiles boot2.o after it.
boot2.elf: ${BOOT2SRC} ${BOOT2LD} ${PARAMSTAMP}
	${CC} ${AFLAGS} ${INCLUDES} -nostdlib -nostartfiles \
	    -Wl,-T,${BOOT2LD} -o $@ ${BOOT2SRC}

boot2.bin: boot2.elf
	${OBJCOPY} -O binary boot2.elf $@

boot2.S: boot2.bin ${BOOT2SUM}
	${C17_CAPTURE_PREFIX} ${BOOT2SUM} boot2.bin $@

boot2.o: boot2.S
	${COMPILE_S}

ioconf.o: ioconf.c
	${COMPILE_C}

exec_aout.o: $S/kern/exec_aout.c
	${COMPILE_C}

exec_conf.o: $S/kern/exec_conf.c
	${COMPILE_C}

exec_elf.o: $S/kern/exec_elf.c
	${COMPILE_C}

exec_script.o: $S/kern/exec_script.c
	${COMPILE_C}

exec_subr.o: $S/kern/exec_subr.c
	${COMPILE_C}

errlist.o: $S/kern/errlist.c
	${COMPILE_C}

init_main.o: $S/kern/init_main.c
	${COMPILE_C}

init_sysent.o: $S/kern/init_sysent.c
	${COMPILE_C}

kern_clock.o: $S/kern/kern_clock.c
	${COMPILE_C}

kern_descrip.o: $S/kern/kern_descrip.c
	${COMPILE_C}

kern_exec.o: $S/kern/kern_exec.c
	${COMPILE_C}

kern_exit.o: $S/kern/kern_exit.c
	${COMPILE_C}

kern_fork.o: $S/kern/kern_fork.c
	${COMPILE_C}

kern_mman.o: $S/kern/kern_mman.c
	${COMPILE_C}

kern_proc.o: $S/kern/kern_proc.c
	${COMPILE_C} ${C17_PROTO_FLAGS}

kern_prot.o: $S/kern/kern_prot.c
	${COMPILE_C}

kern_prot2.o: $S/kern/kern_prot2.c
	${COMPILE_C}

kern_resource.o: $S/kern/kern_resource.c
	${COMPILE_C} ${C17_PROTO_FLAGS}

kern_sig.o: $S/kern/kern_sig.c
	${COMPILE_C}

kern_sig2.o: $S/kern/kern_sig2.c
	${COMPILE_C}

kern_subr.o: $S/kern/kern_subr.c
	${COMPILE_C}

kern_synch.o: $S/kern/kern_synch.c
	${COMPILE_C}

kern_sysctl.o: $S/kern/kern_sysctl.c
	${COMPILE_C}

kern_time.o: $S/kern/kern_time.c
	${COMPILE_SIZE_C} ${C17_PROTO_FLAGS}

subr_capacity.o: $S/kern/subr_capacity.c
	${COMPILE_C}

subr_diag.o: $S/kern/subr_diag.c
	${COMPILE_C}

subr_prf.o: $S/kern/subr_prf.c
	${COMPILE_SIZE_C}

subr_rmap.o: $S/kern/subr_rmap.c
	${COMPILE_C}

sys_generic.o: $S/kern/sys_generic.c
	${COMPILE_C}

sys_inode.o: $S/kern/sys_inode.c
	${COMPILE_C}

sys_pipe.o: $S/kern/sys_pipe.c
	${COMPILE_C}

sys_process.o: $S/kern/sys_process.c
	${COMPILE_C}

syscalls.o: $S/kern/syscalls.c
	${COMPILE_C}

tty.o: $S/kern/tty.c
	${COMPILE_C}

tty_subr.o: $S/kern/tty_subr.c
	${COMPILE_C} ${C17_PROTO_FLAGS}

tty_tty.o: $S/kern/tty_tty.c
	${COMPILE_C}

ufs_alloc.o: $S/kern/ufs_alloc.c
	${COMPILE_C}

ufs_bio.o: $S/kern/ufs_bio.c
	${COMPILE_C}

ufs_bmap.o: $S/kern/ufs_bmap.c
	${COMPILE_C}

ufs_dsort.o: $S/kern/ufs_dsort.c
	${COMPILE_C}

ufs_fio.o: $S/kern/ufs_fio.c
	${COMPILE_C}

ufs_inode.o: $S/kern/ufs_inode.c
	${COMPILE_C}

ufs_mount.o: $S/kern/ufs_mount.c
	${COMPILE_C}

ufs_namei.o: $S/kern/ufs_namei.c
	${COMPILE_C}

ufs_subr.o: $S/kern/ufs_subr.c
	${COMPILE_C}

ufs_syscalls.o: $S/kern/ufs_syscalls.c
	${COMPILE_C}

ufs_syscalls2.o: $S/kern/ufs_syscalls2.c
	${COMPILE_C}

vfs_vnops.o: $S/kern/vfs_vnops.c
	${COMPILE_C}

vm_sched.o: $S/kern/vm_sched.c
	${COMPILE_C} ${C17_PROTO_FLAGS}

vm_swap.o: $S/kern/vm_swap.c
	${COMPILE_C}

vm_swp.o: $S/kern/vm_swp.c
	${COMPILE_C}

cons.o: $S/dev/cons.c
	${COMPILE_C}

mem.o: $S/dev/mem.c
	${COMPILE_C}

swap.o: $S/dev/swap.c
	${COMPILE_C}

clock.o: $S/arch/rp2040/rp2040/clock.c
	${COMPILE_C}

board.o: $S/arch/rp2040/rp2040/board.c
	${COMPILE_C}

conf.o: $S/arch/rp2040/rp2040/conf.c
	${COMPILE_C}

fault.o: $S/arch/rp2040/rp2040/fault.c
	${COMPILE_C}

machdep.o: $S/arch/rp2040/rp2040/machdep.c
	${COMPILE_C}

shutdown_sync.o: $S/arch/rp2040/rp2040/shutdown_sync.c
	${COMPILE_C}

mpu.o: $S/arch/rp2040/rp2040/mpu.c
	${COMPILE_C}

panic.o: $S/arch/rp2040/rp2040/panic.c
	${COMPILE_C}

sig_machdep.o: $S/arch/rp2040/rp2040/sig_machdep.c
	${COMPILE_C}

syscall.o: $S/arch/rp2040/rp2040/syscall.c
	${COMPILE_C}

sysctl.o: $S/arch/rp2040/rp2040/sysctl.c
	${COMPILE_C}

systick.o: $S/arch/rp2040/rp2040/systick.c
	${COMPILE_C}

adc.o: $S/arch/rp2040/dev/adc.c
	${COMPILE_C}

gpio.o: $S/arch/rp2040/dev/gpio.c
	${COMPILE_C}

uart.o: $S/arch/rp2040/dev/uart.c
	${COMPILE_C}

usb.o: $S/arch/rp2040/dev/usb.c
	${COMPILE_C}

lcdcons.o: $S/arch/rp2040/dev/lcdcons.c
	${COMPILE_C} ${DEVICE_STATE_FLAGS} ${C17_PROTO_FLAGS}

lcdgfx.o: $S/arch/rp2040/dev/lcdgfx.c
	${COMPILE_C} ${DEVICE_STATE_FLAGS} ${C17_PROTO_FLAGS}

lcdrender.o: $S/arch/rp2040/dev/lcdrender.S
	${COMPILE_S}

lcdterm.o: $S/arch/rp2040/dev/lcdterm.c
	${COMPILE_C} ${DEVICE_STATE_FLAGS} ${C17_PROTO_FLAGS}

lcdfont.o: $S/arch/rp2040/dev/lcdfont.c
	${COMPILE_C}

st7365p.o: $S/arch/rp2040/dev/st7365p.c
	${COMPILE_C}

picokbd.o: $S/arch/rp2040/dev/picokbd.c
	${COMPILE_C} ${DEVICE_STATE_FLAGS} ${C17_PROTO_FLAGS}

picokbd_map.o: $S/arch/rp2040/dev/picokbd_map.c
	${COMPILE_C}

picokbd_evq.o: $S/arch/rp2040/dev/picokbd_evq.c
	${COMPILE_C} ${DEVICE_STATE_FLAGS} ${C17_PROTO_FLAGS}

picokbd_req.o: $S/arch/rp2040/dev/picokbd_req.c
	${COMPILE_C}

picoaudio.o: $S/arch/rp2040/dev/picoaudio.c
	${COMPILE_C} ${DEVICE_STATE_FLAGS} ${C17_PROTO_FLAGS}

picopcm.o: $S/arch/rp2040/dev/picopcm.c
	${COMPILE_C}

sd.o: $S/arch/rp2040/dev/sd.c
	${COMPILE_C}

sdspi.o: $S/arch/rp2040/dev/sdspi.c
	${COMPILE_C}

dump.o: $S/arch/rp2040/rp2040/dump.c
	${COMPILE_C}

subr_crc32.o: $S/kern/subr_crc32.c
	${COMPILE_C}

psram.o: $S/arch/rp2040/dev/psram.c
	${COMPILE_C}

psram_xfer.o: $S/arch/rp2040/dev/psram_xfer.c
	${COMPILE_CYCLE_C}

flash.o: $S/arch/rp2040/dev/flash.c
	${COMPILE_C}

flash_swap.o: $S/arch/rp2040/dev/flash_swap.c
	${COMPILE_C}

error.o: $S/arch/rp2040/dhara/error.c
	${COMPILE_C}

journal.o: $S/arch/rp2040/dhara/journal.c
	${COMPILE_C}

map.o: $S/arch/rp2040/dhara/map.c
	${COMPILE_C}

swapram.o: $S/arch/rp2040/rp2040/swapram.c
	${COMPILE_C}

swapram_pool.o: $S/arch/rp2040/rp2040/swapram_pool.c
	${COMPILE_C}

heatshrink_encoder.o: $S/arch/rp2040/heatshrink/heatshrink_encoder.c
	${COMPILE_C}

hsx_decoder.o: $S/arch/rp2040/rp2040/hsx_decoder.c
	${COMPILE_C}

exec_hsaout.o: $S/arch/rp2040/rp2040/exec_hsaout.c
	${COMPILE_C}

hsx_stream.o: $S/arch/rp2040/rp2040/hsx_stream.c
	${COMPILE_C}


-include .deps/*.dep
