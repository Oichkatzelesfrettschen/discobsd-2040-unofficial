TOPSRC!=cd ../..; pwd
include ${TOPSRC}/share/mk/sys.mk

HOST_CC?= cc

PORT_INCLUDE=	${TOPSRC}/sys/arch/${MACHINE}/include
USERCOPY_HEADER=	${PORT_INCLUDE}/usercopy.h
USER_CONTEXT_HEADER=	${PORT_INCLUDE}/user_context.h

# sys/param.h reaches a port's headers as <machine/*.h>. config(8) spells that
# name as a symlink in the kernel build directory, which a gate that has to
# run in an unconfigured tree cannot rely on; this tier generates one
# forwarding header per port header instead, so it needs neither a cross build
# nor a name outside the tree.
MACHINE_STAMP=	machine/.stamp

# Kernel sources reach libc's namespace when they link into a host binary.
# printf() would take over every libc call to that name, and sys/kern's
# malloc() and mfree() take a resource map where libc's take a byte count, so
# the four names move aside. hostkern_kern.c compiles with this same set and
# includes both the harness header and the kernel's, which is what holds the
# harness to the signatures the kernel declares.
KERNEL_RENAMES=	-Dprintf=hk_kprintf \
		-Dmalloc=rmap_malloc -Dmfree=rmap_mfree \
		-Dmalloc3=rmap_malloc3 \
		-Dmalloc3_contiguous=rmap_malloc3_contiguous \
		-Dmalloc3_contiguous_next=rmap_malloc3_contiguous_next

# -ffreestanding and -fno-builtin are what sys/arch/${MACHINE}/conf builds the
# kernel with, and they are also what keeps the compiler from holding
# sys/systm.h's declarations of printf, log and strncmp against its own.
# clang checks the operand widths of an asm statement it never emits, so the
# port's PRIMASK inlines have to be excused even though hostintr.h redefines
# every macro that would call them. tests/rp2040/exec_spool and cache_footprint
# excuse the same header the same way.
KERN_COMMON=	-std=gnu17 -ffreestanding -fno-builtin \
		-Wno-asm-operand-widths \
		-DKERNEL -I. -I${TOPSRC}/sys -I${TOPSRC}/sys/arch
KERN_BASE=	${KERN_COMMON} ${KERNEL_RENAMES}

# A kernel source is held to the warning set the kernel is built with, and no
# more: a gate that rejected code the production build accepts would fail for
# something that ships. The gate's own sources take the stricter set.
#
# sys/kern still defines functions the old way, and clang rejects that by
# default while the arm-none-eabi gcc the kernel is built with does not. The
# gate excuses it rather than rewriting kernel sources a host compiler is the
# only thing to complain about; bin/sh/tests and usr.bin/sort's runner excuse
# it for the same reason.
KERN_WARN=	-Wall -Wextra -Werror -Wno-deprecated-non-prototype
GATE_WARN=	-Wall -Wextra -Werror

KERN_CFLAGS=	${KERN_BASE} ${KERN_WARN}
GATE_CFLAGS=	${KERN_BASE} ${GATE_WARN}
HARNESS_CFLAGS=	-std=gnu17 ${GATE_WARN}
SYSCALL_GATE_CFLAGS=	-std=c17 -pedantic-errors ${GATE_WARN}
CRED_KERN_CFLAGS=	${KERN_CFLAGS} -Wstrict-prototypes \
			-Wold-style-definition
KERNEL_SANITIZER_FLAGS=	-fsanitize=address,undefined \
			-fno-sanitize-recover=all -fno-omit-frame-pointer
KERNEL_SANITIZER_OK!=	sh ${TOPSRC}/tools/compiler-probe.sh native \
			${HOST_CC} ${KERNEL_SANITIZER_FLAGS}

# The surrounding ELF fixture includes the exact production swaptext()
# definition.  That inherited definition uses K&R parameter syntax, so Clang
# needs the same narrow exception as other exact kernel-source gates.
ELF_SURROUNDING_CFLAGS=	${SYSCALL_GATE_CFLAGS} \
			-Wno-deprecated-non-prototype

# The formatter gate uses target-width integers and pointers. An x86-64 host
# running a 32-bit userspace binary provides those widths; a host without
# 32-bit support builds the rest of the tier and reports the skip.
ILP32=		-m32
ILP32_CC= ${HOST_CC}
include ${TOPSRC}/tools/test-execution.mk
SIGRETURN_SANITIZER_OK!= sh ${TOPSRC}/tools/compiler-probe.sh native \
			${HOST_CC} ${ILP32} ${KERNEL_SANITIZER_FLAGS}
TTY_LOCAL_MODE_ILP32_UBSAN_OK!= sh ${TOPSRC}/tools/compiler-probe.sh native \
			${HOST_CC} ${ILP32} -fsanitize=undefined \
			-fno-sanitize-recover=all

# printf and panic are both defined by subr_prf.c and both owned by libc in a
# host binary, so they move aside the way malloc does elsewhere in this tier.
#
# subr_prf.c defines printf and panic itself, so this gate cannot carry the
# tier's printf rename as well; it takes KERN_COMMON with its own pair.
PRF_RENAMES=	-Dprintf=kern_printf -Dpanic=kern_panic
PRF_KERN_CFLAGS=	${KERN_COMMON} ${PRF_RENAMES} ${KERN_WARN} ${ILP32}
PRF_GATE_CFLAGS=	${KERN_COMMON} ${PRF_RENAMES} ${GATE_WARN} ${ILP32}
PRF_SRC=	${TOPSRC}/sys/kern/subr_prf.c

# The sysctl(2) tree. vm_sysctl()'s extents are pointer differences held in
# an int, and fill_from_u() reads a process u area through an int-valued
# p_addr, so kern_sysctl.c compiles at the target's width alone.
SYSCTL_SRC=	${TOPSRC}/sys/kern/kern_sysctl.c

# The inode allocator. struct dinode is an on-disk layout and INOPB is
# MAXBSIZE divided by its size, so one block holds exactly INOPB inodes only
# where off_t and time_t are four bytes; ufs_alloc.c compiles at the target's
# width alone.
IALLOC_SRC=	${TOPSRC}/sys/kern/ufs_alloc.c

# sys/arch/rp2040/compile/PICO reaches the superblock through mount[0] and
# packs the in-core inode's flag words, so the gate runs in that shape beside
# the portable one, as rmap_test runs in both descriptor shapes. A DIAGNOSTIC
# kernel adds ialloc()'s itoo() assertion on fs_lasti.
IALLOC_PICO_DEFS=	-DSINGLE_UFS_ROOT -DNMOUNT=1 -DLINEAR_INODE_CACHE \
			-DCOMPACT_INODE_FIELDS -DLINEAR_BUFFER_CACHE
IALLOC_DIAG_DEFS=	-DDIAGNOSTIC

# The block allocator, from the same translation unit. struct fs is an
# on-disk layout that fills exactly one DEV_BSIZE block, so balloc()'s
# "*fps = *fs" writes one block only at the target's width, as ialloc_test
# needs it for struct dinode.
#
# ufs_alloc.c's free() takes an inode and a block number where libc's takes a
# pointer, and a definition in the executable interposes on every libc call to
# that name, so it moves aside the way malloc() and mfree() do above. Both the
# kernel object and the gate compile with the rename, which is what keeps the
# gate calling the allocator's free() and libc calling its own.
BALLOC_SRC=	${TOPSRC}/sys/kern/ufs_alloc.c
BALLOC_RENAMES=	-Dfree=ufs_free
BALLOC_PICO_DEFS=	${IALLOC_PICO_DEFS}

# ufs_setattr() carries explicit utimes(2) through MNT_NOATIME. Function
# sections let the gate link that routine from ufs_fio.c without inventing
# stubs for the unrelated access and mount helpers in the same source file.
UFS_EXPLICIT_TIME_SRC=	${TOPSRC}/sys/kern/ufs_fio.c
UFS_EXPLICIT_TIME_CRED_SRC=	${TOPSRC}/sys/kern/kern_prot2.c
UFS_EXPLICIT_TIME_DEFS=	${IALLOC_PICO_DEFS}
UFS_EXPLICIT_TIME_CFLAGS=	-ffunction-sections
UFS_EXPLICIT_TIME_LDFLAGS=	-Wl,--gc-sections

# futimes(2) stages the complete timeval pair before descriptor lookup, then
# publishes timestamps to the locked inode owned by that descriptor. Function
# sections isolate the caller-complete syscall from unrelated UFS entry points.
FUTIMES_SRC=	${TOPSRC}/sys/kern/ufs_syscalls2.c
FUTIMES_CFLAGS=	-ffunction-sections -fdata-sections
FUTIMES_RENAMES=	-Dstatfs=futimes_gate_statfs \
	-Dfstatfs=futimes_gate_fstatfs -Dgetfsstat=futimes_gate_getfsstat \
	-Dumask=futimes_gate_umask -Dlseek=futimes_gate_lseek \
	-Dfsync=futimes_gate_fsync -Dutimes=futimes_gate_utimes \
	-Dfutimes=kernel_futimes
FUTIMES_MUTANTS=	short-copy descriptor-before-copy
.if ${_HOST_OSNAME} == "Darwin"
OPENAT_LDFLAGS=	-Wl,-dead_strip
.else
OPENAT_LDFLAGS=	-Wl,--gc-sections
.endif
OPENAT_NAMEI_SRC=	${TOPSRC}/sys/kern/ufs_namei.c
OPENAT_VNOPS_SRC=	${TOPSRC}/sys/kern/vfs_vnops.c
OPENAT_SYSCALL_SRC=	${TOPSRC}/sys/kern/ufs_syscalls.c
OPENAT_DEFS=	-DSINGLE_UFS_ROOT -DNMOUNT=1 -DLINEAR_NAME_CACHE \
		-DNNAMECACHE=4
OPENAT_CFLAGS=	-ffunction-sections -fdata-sections ${OPENAT_DEFS}
OPENAT_MULTIFS_DEFS=	-DNMOUNT=2 -DLINEAR_NAME_CACHE -DNNAMECACHE=4
OPENAT_MULTIFS_CFLAGS=	-ffunction-sections -fdata-sections \
			${OPENAT_MULTIFS_DEFS}
OPENAT_RENAMES=	-Dopen=kernel_open -Dopenat=kernel_openat \
		-Dopenat_beneath=kernel_openat_beneath \
		-Dmkdir=kernel_mkdir \
		-Dmkdirat_beneath=kernel_mkdirat_beneath \
		-Dsetjmp=openat_setjmp -Diput=iput_openat
OPENAT_SYSCALL_RENAMES=	${OPENAT_RENAMES} -Dmaknode=openat_syscalls_maknode
OPENAT_NAMEI_MUTANTS=	cwd-instead-of-dirfd absolute-consults-dirfd \
			accept-empty-beneath follow-beneath-symlink \
			cross-beneath-mount follow-unchecked-link-block
OPENAT_VNOPS_MUTANTS=	follow-final-symlink \
			hold-namespace-during-open-provider \
			open-identity-provider
OPENAT_SYSCALL_MUTANTS=	omit-rooted-open-policy release-before-open \
			omit-rooted-open-release release-competing-open-owner \
			omit-rooted-mkdir-policy \
			release-before-mkdir-publication \
			omit-rooted-mkdir-release omit-mkdir-parent-rollback \
			omit-mkdir-parent-iput
OPENAT_MUTANTS=	${OPENAT_NAMEI_MUTANTS} ${OPENAT_VNOPS_MUTANTS} \
		${OPENAT_SYSCALL_MUTANTS}
UNLINKAT_BENEATH_NAMEI_SRC=	${TOPSRC}/sys/kern/ufs_namei.c
UNLINKAT_BENEATH_SYSCALL_SRC=	${TOPSRC}/sys/kern/ufs_syscalls.c
UNLINKAT_BENEATH_CFLAGS=	-ffunction-sections -fdata-sections \
				${OPENAT_MULTIFS_DEFS}
UNLINKAT_BENEATH_RENAMES=	-Dlink=conditional_unlink_link \
				-Dunlink=conditional_unlink_legacy \
				-Drename=conditional_unlink_rename
UNLINKAT_BENEATH_MUTANTS=	omit-namespace-acquisition \
				release-before-removal skip-identity-comparison \
				drop-expected-reference decrement-on-write-error
PUBLISHAT_BENEATH_SYSCALL_SRC=	${TOPSRC}/sys/kern/ufs_syscalls.c
PUBLISHAT_BENEATH_CFLAGS=	-ffunction-sections -fdata-sections \
				${OPENAT_MULTIFS_DEFS}
PUBLISHAT_BENEATH_MUTANTS=	discard-reserve-write-error \
				skip-staged-identity skip-staged-sticky \
				skip-target-identity use-at-fdcwd \
				release-before-publication skip-same-parent \
				publish-after-remove-error
PUBLISHAT_NAMEI_MUTANTS=	discard-enter-write-error
LINKAT_BENEATH_SYSCALL_SRC=	${TOPSRC}/sys/kern/ufs_syscalls.c
LINKAT_BENEATH_CFLAGS=	-ffunction-sections -fdata-sections \
				${OPENAT_MULTIFS_DEFS}
LINKAT_BENEATH_MUTANTS=	skip-source-identity use-at-fdcwd \
				follow-source-symlink release-before-publication \
				discard-reserve-write-error skip-rollback-decrement \
				skip-target-exists skip-link-count-limit \
				reject-append-parent
DIRREMOVE_SRC=	${TOPSRC}/sys/kern/ufs_namei.c
DIRREMOVE_CFLAGS=	-ffunction-sections -fdata-sections ${OPENAT_DEFS}
DIRREMOVE_MUTANTS=	discard-first-write-error discard-coalesced-write-error
UFS_NAMESPACE_SRC=	${TOPSRC}/sys/kern/ufs_namei.c
UFS_NAMESPACE_CFLAGS=	-ffunction-sections -fdata-sections -DDIAGNOSTIC \
			${OPENAT_DEFS}
UFS_NAMESPACE_RENAMES=	-Dcheckpath=namespace_checkpath \
			-Dnamei=namespace_namei -Dnamei_at=namespace_namei_at \
			-Ddirempty=namespace_dirempty \
			-Dcacheinval=namespace_cacheinval \
			-Ddirrewrite=namespace_dirrewrite \
			-Ddirenter=namespace_direnter \
			-Ddirremove=namespace_dirremove
UFS_NAMESPACE_MUTANTS=	omit-acquisition omit-wakeup clear-on-interrupt
UFS_TOPOLOGY_SRC=	${TOPSRC}/sys/kern/ufs_syscalls.c
UFS_TOPOLOGY_CFLAGS=	-ffunction-sections -fdata-sections ${OPENAT_DEFS}
UFS_TOPOLOGY_RENAMES=	-Dlink=kernel_link -Dunlink=kernel_unlink \
			-Drename=kernel_rename -Dnamei=topology_namei
UFS_TOPOLOGY_MUTANTS=	omit-rename-acquisition \
			release-before-source-lookup \
			release-before-directory-checkpath allow-directory-link \
			allow-directory-unlink

# The block-device lifecycle of a mounted filesystem. The gate links the
# kernel's mount, buffer-cache, inode and open/close sources at the target's
# width in the PICOCALC configuration (two mounts, linear caches, an SD card)
# and extracts the routing code of conf.c and the partition state of flash.c,
# which cannot link whole; ufs_disk_extract.py states why. Function sections
# let the gate link the entry points it drives without stubbing the rest of
# each source. free() takes an inode and a block number in ufs_alloc.c and
# would interpose on libc's, so every object compiles with the same rename.
UFS_DISK_SOURCES=	ufs_mount ufs_fio ufs_bio ufs_inode ufs_subr ufs_bmap \
			ufs_syscalls2 ufs_alloc sys_inode vfs_vnops kern_subr kern_descrip
UFS_DISK_DEFS=		-DNMOUNT=2 -DNFL=2 -DSD_ENABLED -DFLASH_ROOT_FTL \
			-DLINEAR_INODE_CACHE \
			-DCOMPACT_INODE_FIELDS -DLINEAR_BUFFER_CACHE \
			-Dfree=ufs_free -Os \
			-include ${.CURDIR}/ufs_disk_checkpoint.h
UFS_DISK_CFLAGS=	-ffunction-sections -fdata-sections ${UFS_DISK_DEFS}
UFS_DISK_FLAGS_vfs_vnops=	-Wno-clobbered
UFS_DISK_FLAGS_sys_inode= -Dbdev_write_error=ufs_disk_error_query
UFS_DISK_FLAGS_kern_descrip= -Dgetf=ufs_disk_getf -Dgetinode=ufs_disk_getinode \
	-Dgetdtablesize=ufs_disk_getdtablesize -Ddup=ufs_disk_dup -Ddup2=ufs_disk_dup2 \
	-Dclose=ufs_disk_close -Dfcntl=ufs_disk_fcntl -Dfstat=ufs_disk_fstat \
	-Dflock=ufs_disk_flock
UFS_DISK_OBJECTS=	${UFS_DISK_SOURCES:@s@ufs_disk_${s}.o@}
UFS_DISK_DIAG_OBJECTS=	${UFS_DISK_SOURCES:@s@ufs_disk_diagnostic_${s}.o@}
# Each mutant names its source and the assertion it must fail first.
UFS_DISK_DIAG_MUTANTS=	holder-unrecorded ufs_inode ilock_macro_tags \
	holder-igrab-untagged ufs_inode igrab_tags \
	holder-iget-hit-untagged ufs_inode iget_hit_tags \
	holder-irele-untagged ufs_inode irele_tags \
	holder-iget-miss-untagged ufs_inode iget_miss_tags \
	holder-syncinodes-untagged ufs_syscalls2 syncinodes_tags \
	iget-error-slot-unlinked ufs_inode failed_iget_kept_free_inodes
UFS_DISK_CONF_SRC=	${TOPSRC}/sys/arch/rp2040/rp2040/conf.c
UFS_DISK_FLASH_SRC=	${TOPSRC}/sys/arch/rp2040/dev/flash.c
UFS_DISK_FLASH_HDR=	${TOPSRC}/sys/arch/rp2040/dev/flash.h
UFS_DISK_STM32_SRC=	${TOPSRC}/sys/arch/stm32/stm32/conf.c
UFS_DISK_MOUNT_MUTANTS=	close-always mount-close-always gone-ignored \
			gone-assumed gone-keeps-error gone-no-close \
			gone-no-invalidate gone-inverted
UFS_DISK_MOUNT_MUTANTS+= device-mount-lock-omitted device-mount-inheritance-omitted
UFS_DISK_MOUNT_MUTANTS+= device-mount-guard-transfer-omitted \
	device-node-reference-leaked device-unmount-close-error-hidden
UFS_DISK_FIO_MUTANTS=	exact-compare
UFS_DISK_SUBR_MUTANTS=	cooked-device-flush-omitted cooked-device-error-hidden
UFS_DISK_EXTRA_MUTANTS= cooked-device-latch-ignored ufs_bio \
	device-error-replica-omitted ufs_bio device-first-error-overwritten ufs_bio \
	device-busy-drain-omitted ufs_bio device-lock-ignored ufs_bio \
	device-inherit-omitted sys_inode device-open-count-on-failure sys_inode \
	device-close-error-hidden sys_inode device-error-lifetime-reset-omitted sys_inode \
	device-driver-checkpoint-lost ufs_bio \
	device-unlock-wakeup-omitted ufs_bio device-inode-released-early vfs_vnops \
	device-mount-guard-invisible ufs_bio
UFS_DISK_EXTRA_MUTANTS+= device-inheritance-unmasked sys_inode \
	device-block-admission-before-lock sys_inode \
	device-raw-admission-before-lock sys_inode \
	device-block-policy-raise-ignored sys_inode \
	device-raw-policy-raise-ignored sys_inode \
	device-reuse-state-kept ufs_inode
UFS_DISK_EXTRA_MUTANTS+= device-swapdev-write-admitted sys_inode \
	device-swapdev-level-one-ignored sys_inode \
	device-swapdev-held-descriptor-writes sys_inode
UFS_DISK_EXTRA_MUTANTS+= device-checkpoint-omitted ufs_syscalls2 \
	device-checkpoint-error-hidden ufs_syscalls2 \
	device-checkpoint-unsupported-fatal ufs_syscalls2 \
	device-checkpoint-skipped-on-error ufs_syscalls2 \
	device-fsync-represented-checkpoint-omitted ufs_syscalls2 \
	device-sync-write-checkpoint-omitted sys_inode \
	device-sync-write-checkpoint-error-hidden sys_inode \
	device-async-write-checkpoints sys_inode
UFS_DISK_CONF_MUTANTS=	ignore-unit ignore-major touching start-only \
			whole-device-disjoint failed-query-disjoint device-unit-guard-exact-only
UFS_DISK_FLASH_MUTANTS=	reinit-unguarded reinit-counts-whole-device \
			reinit-first-partition-only checkpoint-ioctl-omitted
.if ${_HOST_OSNAME} == "Darwin"
FUTIMES_LDFLAGS=	-Wl,-dead_strip
.else
FUTIMES_LDFLAGS=	-Wl,--gc-sections
.endif

# The RP2040 shutdown path. The production helper uses bounded flags, counts
# and kernel structure fields, so the host-width gate can exercise its
# sequencing and output; both production configurations compile it separately
# for Cortex-M0+.
SHUTDOWN_SYNC_SRC=	${TOPSRC}/sys/arch/rp2040/rp2040/shutdown_sync.c
MACHDEP_SRC=		${TOPSRC}/sys/arch/rp2040/rp2040/machdep.c
USERCOPY_SRC=		${MACHDEP_SRC}
SYSCALL_SRC=		${TOPSRC}/sys/arch/rp2040/rp2040/syscall.c
SIGRETURN_SRC=		${TOPSRC}/sys/arch/rp2040/rp2040/sig_machdep.c
SIGRETURN_HEADER_DEPS=	${TOPSRC}/sys/arch/rp2040/include/frame.h \
			${TOPSRC}/sys/arch/rp2040/include/scb.h \
			${TOPSRC}/sys/arch/rp2040/include/signal.h \
			${TOPSRC}/sys/arch/rp2040/include/user_context.h
SIGRETURN_MUTANTS=	direct-user reread-user pc-admission sp-alignment \
			frame-width padding-width psr-policy early-publication \
			tail-omitted
EXEC_ELF_SRC=		${TOPSRC}/sys/kern/exec_elf.c
KERN_EXEC_SRC=		${TOPSRC}/sys/kern/kern_exec.c
EXEC_SUBR_SRC=		${TOPSRC}/sys/kern/exec_subr.c
VM_SWAP_SRC=		${TOPSRC}/sys/kern/vm_swap.c
EXEC_AOUT_SRC=		${TOPSRC}/sys/kern/exec_aout.c

# kill() and the cansignal() it decides with, over seteuid() and the
# process lookups. kern_sig.c casts pointers to int in issignal() and
# core(), so it compiles at the target's width alone, beside subr_prf.c.
SIGAUTH_SRC=	${TOPSRC}/sys/kern/kern_sig.c ${TOPSRC}/sys/kern/kern_prot2.c \
		${TOPSRC}/sys/kern/kern_proc.c

RMAP_SRC=	${TOPSRC}/sys/kern/subr_rmap.c
SWAP_IOCTL_SRC=	${TOPSRC}/sys/dev/swap.c
SWAP_IOCTL_FUNCTION=	swap_ioctl_function.c
SWAP_IOCTL_DEFS=	${COMPACT_DEFS}
# swstrategy() hands a buffer address to swap() as the kernel's 32-bit
# size_t, so the 64-bit host build excuses that cast, as swap_ring_io_test
# does.
SWAP_IOCTL_C17_CFLAGS=	${GATE_CFLAGS} -std=c17 -pedantic-errors \
			-Wstrict-prototypes -Wold-style-definition \
			-Wno-pointer-to-int-cast
SWAP_IOCTL_MUTANTS=	release-fallthrough media-size-fallthrough \
	shortage-output-suppression unrounded-free stale-released-size \
	ignore-descriptor-mode omit-root-check open-writes-live-swap \
	transfer-writes-live-swap open-forwards-live-swap close-forwards-live-swap \
	missing-unit-uncompleted unallocated-uncompleted past-end-uncompleted \
	refused-residual-omitted
SWAP_IOCTL_HEADER_DEPS=	hostkern.h hostintr.h \
	${TOPSRC}/sys/sys/buf.h ${TOPSRC}/sys/sys/cdefs.h \
	${TOPSRC}/sys/sys/conf.h ${TOPSRC}/sys/sys/disk.h \
	${TOPSRC}/sys/sys/errno.h ${TOPSRC}/sys/sys/fcntl.h \
	${TOPSRC}/sys/sys/ioctl.h ${TOPSRC}/sys/sys/map.h \
	${TOPSRC}/sys/sys/param.h ${TOPSRC}/sys/sys/swap.h \
	${TOPSRC}/sys/sys/select.h ${TOPSRC}/sys/sys/signal.h \
	${TOPSRC}/sys/sys/stdint.h ${TOPSRC}/sys/sys/syscall_dispatch.h \
	${TOPSRC}/sys/sys/syslimits.h ${TOPSRC}/sys/sys/systm.h \
	${TOPSRC}/sys/sys/ttychars.h ${TOPSRC}/sys/sys/ttydev.h \
	${TOPSRC}/sys/sys/types.h ${TOPSRC}/sys/sys/user.h \
	${TOPSRC}/sys/sys/vm.h ${TOPSRC}/sys/sys/vmparam.h ${TOPSRC}/sys/sys/vmmac.h \
	${TOPSRC}/sys/sys/vmmeter.h ${TOPSRC}/sys/sys/vmsystm.h \
	${PORT_INCLUDE}/intr.h ${PORT_INCLUDE}/limits.h \
	${PORT_INCLUDE}/machparam.h ${PORT_INCLUDE}/scb.h \
	${PORT_INCLUDE}/signal.h ${PORT_INCLUDE}/types.h ${MACHINE_STAMP}
SWAP_IOCTL_BUILD_TARGETS=	swap_ioctl_function.o swap_ioctl_rmap.o \
	swap_ioctl_test swap_ioctl_function32.o swap_ioctl_rmap32.o \
	swap_ioctl_test32 swap_ioctl_test_sanitized \
	${SWAP_IOCTL_MUTANTS:@mutation@swap_ioctl_${mutation}.mutant.test@}
UIO_SRC=	${TOPSRC}/sys/kern/kern_subr.c
CLIST_SRC=	${TOPSRC}/sys/kern/tty_subr.c
CAPACITY_SRC=	${TOPSRC}/sys/kern/subr_capacity.c
CAPACITY_DEFS=	-DCAPACITY_STATS -DSWAPRAM ${IALLOC_PICO_DEFS}
CAPACITY_MUTANTS=	process-state inode-references clist-object-size \
		buffer-any-flag peak-follows-down saturation-inverted invalid-kind

# Buffer-cache pressure: the production ufs_bio.c and subr_capacity.c in the
# rp2040 configuration (four buffers, linear cache, capacity statistics). The
# storage counters come from a counting stand-in in the gate, because their
# production definition sits in the flash driver.
BUFFER_BUSY_SRC=	${TOPSRC}/sys/kern/ufs_bio.c
BUFFER_BUSY_DEFS=	-DCAPACITY_STATS -DSTORAGE_STATS -DNBUF=4 \
			-DSWAPRAM ${IALLOC_PICO_DEFS}
# Function sections retain the buffer paths; ufs_disk_test owns device admission.
BUFFER_BUSY_CFLAGS=	-ffunction-sections -fdata-sections
.if ${_HOST_OSNAME} == "Darwin"
BUFFER_BUSY_LDFLAGS=	-Wl,-dead_strip
.else
BUFFER_BUSY_LDFLAGS=	-Wl,--gc-sections
.endif
BUFFER_BUSY_MUTANTS=	no-capacity-note eviction-capacity-note \
			no-freelist-wakeup eviction-drops-write
# The same gate over a DIAGNOSTIC ufs_bio.c, whose buf_hold() records the
# process that takes a buffer.
BUFFER_BUSY_DIAG_MUTANTS= holder-unrecorded

# The protection syscalls and the process lookups they decide with.
CRED_SRC=	${TOPSRC}/sys/kern/kern_prot.c ${TOPSRC}/sys/kern/kern_prot2.c \
		${TOPSRC}/sys/kern/kern_proc.c

# File-owner conversion and the fcntl/ioctl entry points that publish it.
# Function sections retain only the caller-complete unit from the two kernel
# translation units and avoid linking unrelated descriptor/syscall services.
FILE_OWNER_DESCRIP_SRC=	${TOPSRC}/sys/kern/kern_descrip.c
FILE_OWNER_GENERIC_SRC=	${TOPSRC}/sys/kern/sys_generic.c
FILE_OWNER_CFLAGS=	-ffunction-sections -fdata-sections
.if ${_HOST_OSNAME} == "Darwin"
FILE_OWNER_LDFLAGS=	-Wl,-dead_strip
.else
FILE_OWNER_LDFLAGS=	-Wl,--gc-sections
.endif
FILE_OWNER_DESCRIP_MUTANTS=	unconditional-publication
FILE_OWNER_GENERIC_MUTANTS=	direct-user-pointer
FILE_OWNER_UBSAN_MUTANTS=	unchecked-negation
FILE_OWNER_NATIVE_MUTANTS=	${FILE_OWNER_DESCRIP_MUTANTS} \
	${FILE_OWNER_GENERIC_MUTANTS}
FILE_STATUS_DESCRIP_MUTANTS=	early-fset-publication \
		early-setfl-publication zero-setfl-rollback
FILE_STATUS_GENERIC_MUTANTS=	direct-status-pointer
FILE_STATUS_MUTANTS=	${FILE_STATUS_DESCRIP_MUTANTS} \
	${FILE_STATUS_GENERIC_MUTANTS}
FIONREAD_GENERIC_SRC=	${TOPSRC}/sys/kern/sys_generic.c
FIONREAD_INODE_SRC=	${TOPSRC}/sys/kern/sys_inode.c
FIONREAD_IOCTL_FUNCTION=	fionread_ioctl_function.c
FIONREAD_INODE_FUNCTION=	fionread_inode_function.c
FIONREAD_CFLAGS=	-ffunction-sections -fdata-sections
# sys_generic.c classifies LCDIOC_SETGLYPH only where PICOCALC_ENABLED is
# defined, as in the PICOCALC kernels; the PICO kernels
# forward the command to the provider like any unknown one.
FIONREAD_DEFS=	-DPICOCALC_ENABLED
FIONREAD_C17_CFLAGS=	${GATE_CFLAGS} -std=c17 ${FIONREAD_DEFS} \
	-Wstrict-prototypes -Wold-style-definition
FIONREAD_LDFLAGS=	${FILE_OWNER_LDFLAGS}
FIONREAD_GENERIC_RENAMES=	-Dioctl=fionread_ioctl
FIONREAD_INODE_RENAMES=	-Dsetjmp=fionread_setjmp
FIONREAD_MUTANTS=	direct-user-pointer unconditional-publication wrong-width \
			unmasked-size endpoint-span direct-input-pointer \
			short-input-copy masked-input-command \
				unconditional-inout-publication omitted-inout-publication \
				direct-output-pointer unconditional-output-publication \
				short-output-copy omitted-output-publication \
				corrupt-output-initialization omitted-media-gone-case \
				omitted-glyph-case omitted-lcdg-draw-cases \
				omitted-lcdg-window-case omitted-lcdg-control-cases \
				omitted-lcdg-info-case omitted-lcdg-tile-cases \
				omitted-getkey-case omitted-keyevs-case \
				omitted-lcdg-memory-cases omitted-waitline-case \
				omitted-waitline-publication
FIONREAD_HEADER_DEPS=	hostkern.h hostintr.h \
	${TOPSRC}/sys/sys/buf.h ${TOPSRC}/sys/sys/capacity.h \
	${TOPSRC}/sys/sys/cdefs.h ${TOPSRC}/sys/sys/conf.h \
		${TOPSRC}/sys/sys/dir.h ${TOPSRC}/sys/sys/disk.h \
		${TOPSRC}/sys/sys/errno.h \
	${TOPSRC}/sys/sys/exec.h ${TOPSRC}/sys/sys/exec_aout.h \
	${TOPSRC}/sys/sys/exec_elf.h ${TOPSRC}/sys/sys/fcntl.h \
	${TOPSRC}/sys/sys/file.h ${TOPSRC}/sys/sys/fs.h \
	${TOPSRC}/sys/sys/inode.h ${TOPSRC}/sys/sys/ioctl.h \
	${TOPSRC}/sys/sys/kernel.h ${TOPSRC}/sys/sys/lcdcons.h \
	${TOPSRC}/sys/sys/lcdgfx.h \
	${TOPSRC}/sys/sys/mount.h \
	${TOPSRC}/sys/sys/param.h ${TOPSRC}/sys/sys/proc.h \
	${TOPSRC}/sys/sys/resource.h ${TOPSRC}/sys/sys/select.h \
	${TOPSRC}/sys/sys/signal.h ${TOPSRC}/sys/sys/stat.h \
	${TOPSRC}/sys/sys/swap.h \
	${TOPSRC}/sys/sys/stdint.h ${TOPSRC}/sys/sys/syscall_dispatch.h \
	${TOPSRC}/sys/sys/syslimits.h ${TOPSRC}/sys/sys/systm.h \
	${TOPSRC}/sys/sys/time.h ${TOPSRC}/sys/sys/tty.h \
	${TOPSRC}/sys/sys/_timespec.h ${TOPSRC}/sys/sys/_timeval.h \
	${TOPSRC}/sys/sys/_sigset_t.h ${TOPSRC}/sys/sys/_suseconds_t.h \
	${TOPSRC}/sys/sys/ttychars.h ${TOPSRC}/sys/sys/ttydev.h \
	${TOPSRC}/sys/sys/types.h ${TOPSRC}/sys/sys/uio.h \
	${PORT_INCLUDE}/elf_machdep.h ${PORT_INCLUDE}/intr.h \
	${PORT_INCLUDE}/limits.h ${PORT_INCLUDE}/machparam.h \
	${PORT_INCLUDE}/scb.h ${PORT_INCLUDE}/signal.h \
	${PORT_INCLUDE}/types.h ${MACHINE_STAMP}
FIONREAD_BUILD_TARGETS=	fionread_generic.o fionread_inode.o fionread_test \
	fionread_generic32.o fionread_inode32.o fionread_test32 \
	fionread_test_sanitized \
	${FIONREAD_MUTANTS:@mutation@fionread_${mutation}.mutant.test@}
TTY_SRC=		${TOPSRC}/sys/kern/tty.c
TTY_LOCAL_MODE_FUNCTIONS=	tty_local_mode_functions.c
TTY_LOCAL_MODE_CFLAGS=	-std=c17 -pedantic-errors ${GATE_WARN}
TTY_LOCAL_MODE_MUTANTS=	lost-local-high-bit bis-and bic-or set-retains-high \
			signed-get
TTY_LOCAL_MODE_UBSAN_MUTANT=	signed-shift
TTY_LAYOUT_CFLAGS=	-std=c17 -pedantic-errors -mcpu=cortex-m0plus \
			-mthumb -ffreestanding -fno-builtin -fno-common \
			-nostdinc -DKERNEL -I. -I${TOPSRC}/sys \
			-I${TOPSRC}/sys/arch -I${PORT_INCLUDE} ${GATE_WARN}
TTY_LAYOUT_BAD_OUTPUT=	tty_layout_contract_bad.out
# The PicoCalc console files compile as strict ISO C17 under the PICOCALC
# kernel's own definitions. exec_layout_contract.c holds the layout of
# struct exec_params, which sys/sys/user.h pulls into every kernel object.
#
# The gate resolves <machine/*.h> through its own forwarding directory, which
# carries the port's headers verbatim, so spltty(), splhigh() and splx() are
# the PRIMASK operations of sys/arch/rp2040/include/intr.h. The host tier's
# machine/ directory ends in hostintr.h, which redefines those macros as
# counting shims, and a strict C17 compile through it would leave the real
# interrupt operations in picokbd.c and lcdcons.c unchecked.
CONSOLE_C17_SOURCES=	picokbd lcdcons picokbd_evq
CONSOLE_C17_DIR=	${TOPSRC}/sys/arch/rp2040/dev
CONSOLE_C17_MACHINE=	c17-machine
CONSOLE_C17_STAMP=	${CONSOLE_C17_MACHINE}/machine/.stamp
CONSOLE_C17_BASE_CFLAGS=	${TTY_LAYOUT_CFLAGS:N-I.} -I${CONSOLE_C17_MACHINE}
.if ${MACHINE:U} == "rp2040"
CONSOLE_C17_PARAM!=	${MAKE} -C ${TOPSRC}/sys/arch/rp2040/compile/PICOCALC -v PARAM
.else
CONSOLE_C17_PARAM=
.endif
CONSOLE_C17_CFLAGS=	${CONSOLE_C17_BASE_CFLAGS} ${CONSOLE_C17_PARAM}
MEM_SPAN_SRC=		${TOPSRC}/sys/dev/mem.c
MEM_SPAN_MACHDEP_SRC=	${TOPSRC}/sys/arch/rp2040/rp2040/machdep.c
MEM_SPAN_FUNCTIONS=	mem_kernel_span_functions.c
MEM_SPAN_DRIVER_MUTANTS=	endpoint-admission user-rejected kernel-rejected \
			write-unbound
MEM_SPAN_FUNCTION_MUTANTS=	kernel-first-byte
MEM_SPAN_MUTANTS=	${MEM_SPAN_DRIVER_MUTANTS} ${MEM_SPAN_FUNCTION_MUTANTS}
MEM_SPAN_CFLAGS=	-ffunction-sections -fdata-sections
MEM_SPAN_GATE_CFLAGS=	${GATE_CFLAGS} -Wno-pointer-to-int-cast
MEM_SPAN_LDFLAGS=	${FILE_OWNER_LDFLAGS}
MEM_SPAN_HEADER_DEPS=	${FIONREAD_HEADER_DEPS} ${USERCOPY_HEADER} \
			${TOPSRC}/sys/sys/user.h
PTRACE_SRC=		${TOPSRC}/sys/kern/sys_process.c
PTRACE_FUNCTIONS=	ptrace_functions.c
PTRACE_HEADER_DEPS=	${TOPSRC}/sys/sys/param.h \
			${TOPSRC}/sys/sys/systm.h ${TOPSRC}/sys/sys/user.h \
			${TOPSRC}/sys/sys/proc.h ${TOPSRC}/sys/sys/ptrace.h \
			${PORT_INCLUDE}/frame.h ${USER_CONTEXT_HEADER}
PTRACE_MUTANTS=		negative-trace short-read partial-read-publication \
			misaligned-u-offset u-upper-endpoint arbitrary-u-write \
			kernel-u-read \
			pc-misalignment sp-misalignment psr-control-overwrite \
			continue-early-pc signal-upper-endpoint step-fallthrough \
			kill-direct-exit text-write-unmarked text-end-inclusive \
			text-start-straddle
PTRACE_ASM_SRC=	${TOPSRC}/lib/libc/arm/sys/ptrace.S
PTRACE_ASM_HEADER_DEPS=	${TOPSRC}/lib/libc/arm/sys/SYS.h \
			${TOPSRC}/include/syscall.h
PTRACE_ASM_FLAGS=	-mcpu=cortex-m0plus -mthumb -mfloat-abi=soft \
			-I${TOPSRC}/include -I${TOPSRC}/lib/libc/arm/sys
# Prevent host libc and sanitizer calls from selecting same-named syscall
# handlers out of the production objects. The fixture compiles with the same
# names and calls the renamed handlers directly.
FILE_OWNER_RENAMES=	-Dclose=owner_close -Ddup=owner_dup \
	-Ddup2=owner_dup2 -Dfcntl=owner_fcntl -Dfstat=owner_fstat \
	-Dflock=owner_flock -Dioctl=owner_ioctl -Dlog=owner_log \
	-Dpselect=owner_pselect -Dselect=owner_select \
	-Dread=owner_read -Dreadv=owner_readv \
	-Dwrite=owner_write -Dwritev=owner_writev

# The resource map allocator runs in three shapes across the maintained ports:
# the sixteen-bit descriptors sys/arch/rp2040/compile/PICO configures, the
# wide descriptors STM32 uses, and a DIAGNOSTIC kernel, where
# mfree()'s three overlap panics compile in.
COMPACT_DEFS=		-DCOMPACT_SWAPMAP
WIDE_DEFS=
DIAGNOSTIC_DEFS=	-DCOMPACT_SWAPMAP -DDIAGNOSTIC

PROGS=	rmap_test_compact rmap_test_wide rmap_test_diagnostic uio_test \
	clist_test cred_test resource_test rwuio_test file_owner_test \
	fionread_test swap_ioctl_test tty_local_mode_test mem_span_test \
	ptrace_test

SHUTDOWN_CHECKS=
.if ${MACHINE:U} == "rp2040"
PROGS+=	shutdown_sync_test
SHUTDOWN_CHECKS=	check-shutdown-mutants check-shutdown-order
.endif

SHUTDOWN_MUTANTS=	unconditional_success missing_recount ignored_errors \
		cleared_latch bypassed_guards checkpoint_omitted \
		checkpoint_before_sync checkpoint_error_dropped

# The read, write, readv and writev entry points. rwuio() calls the port's
# setjmp on u_qsave and sleep() longjmps back to it, so rwuio_setjmp.h maps
# the call onto the host's setjmp over a jmp_buf rwuio_jump.c owns, and the
# gate's file operation stub answers through the host's longjmp.
RWUIO_SRC=	${TOPSRC}/sys/kern/sys_generic.c
RWUIO_DEFS=	-include rwuio_setjmp.h
RWUIO_JUMP=	rwuio_jump.c rwuio_jump.h
RWUIO_MUTANTS=	removed_admission first_byte_only read_target_readonly

all: ${PROGS}

${MACHINE_STAMP}: hostintr.h ${PORT_INCLUDE}
	@mkdir -p machine
	@rm -f machine/*.h
	@for header in ${PORT_INCLUDE}/*.h; do \
		name=`basename $$header`; \
		echo "#include <${MACHINE}/include/$$name>" > machine/$$name; \
	done
	@echo '#include "../hostintr.h"' >> machine/intr.h
	@touch $@

${CONSOLE_C17_STAMP}: ${PORT_INCLUDE}
	@mkdir -p ${CONSOLE_C17_MACHINE}/machine
	@rm -f ${CONSOLE_C17_MACHINE}/machine/*.h
	@for header in ${PORT_INCLUDE}/*.h; do \
		name=`basename $$header`; \
		echo "#include <${MACHINE}/include/$$name>" \
		    > ${CONSOLE_C17_MACHINE}/machine/$$name; \
	done
	@touch $@

${MEM_SPAN_FUNCTIONS}: mem_span_extract.py ${MEM_SPAN_MACHDEP_SRC}
	${PYTHON} mem_span_extract.py --source ${MEM_SPAN_MACHDEP_SRC} \
	    --output $@

${PTRACE_FUNCTIONS}: ptrace_extract.py ${PTRACE_SRC}
	${PYTHON} ptrace_extract.py --source ${PTRACE_SRC} --output $@

ptrace_test: ptrace_test.c ${PTRACE_FUNCTIONS} ${PTRACE_HEADER_DEPS} \
    hostkern_kern.c hostkern.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${GATE_CFLAGS} -o $@ ptrace_test.c hostkern_kern.c \
	    hostkern.o

ptrace_test32: ptrace_test.c ${PTRACE_FUNCTIONS} ${PTRACE_HEADER_DEPS} \
    hostkern_kern.c hostkern32.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${GATE_CFLAGS} ${ILP32} -DHK_ILP32 -o $@ \
	    ptrace_test.c hostkern_kern.c hostkern32.o

ptrace_test_sanitized: ptrace_test.c ${PTRACE_FUNCTIONS} \
    ${PTRACE_HEADER_DEPS} hostkern_kern.c hostkern.c hostkern.h \
    ${MACHINE_STAMP}
	${HOST_CC} ${HARNESS_CFLAGS} ${KERNEL_SANITIZER_FLAGS} \
	    -c -o ptrace_hostkern_sanitized.o hostkern.c
	${HOST_CC} ${GATE_CFLAGS} ${KERNEL_SANITIZER_FLAGS} -o $@ \
	    ptrace_test.c hostkern_kern.c ptrace_hostkern_sanitized.o

check-ptrace-sanitizer:
.if ${KERNEL_SANITIZER_OK} == "yes"
check-ptrace-sanitizer: ptrace_test_sanitized
	ASAN_OPTIONS=detect_leaks=0:abort_on_error=1 UBSAN_OPTIONS=halt_on_error=1 \
	    ${TEST_EXECUTION} run kernel.ptrace.sanitized -- \
	    ./ptrace_test_sanitized
.else
	${TEST_EXECUTION} skip kernel.ptrace.sanitized \
	    "ptrace contracts: sanitizer runtime unavailable"
.endif

.for mutation in ${PTRACE_MUTANTS}
ptrace_${mutation}.mutant.c: ptrace_mutate.py ${PTRACE_FUNCTIONS}
	${PYTHON} ptrace_mutate.py --source ${PTRACE_FUNCTIONS} --output $@ \
	    --mutation ${mutation}

ptrace_${mutation}.mutant.test: ptrace_${mutation}.mutant.c ptrace_test.c \
    ${PTRACE_HEADER_DEPS} hostkern_kern.c hostkern.o hostkern.h \
    ${MACHINE_STAMP}
	${HOST_CC} ${GATE_CFLAGS} \
	    -DPTRACE_FUNCTIONS='"ptrace_${mutation}.mutant.c"' -o $@ \
	    ptrace_test.c hostkern_kern.c hostkern.o
.endfor

check-ptrace-mutants: \
    ${PTRACE_MUTANTS:@mutation@ptrace_${mutation}.mutant.test@}
	@set -eu; for mutation in ${PTRACE_MUTANTS}; do \
		output=ptrace_$$mutation.mutant.out; \
		if ./ptrace_$$mutation.mutant.test >$$output 2>&1; then \
			status=0; \
		else \
			status=$$?; \
		fi; \
		case $$mutation in \
		negative-trace) expected='(parent.p_flag & P_TRACED) == 0' ;; \
		short-read) expected='ipc.ip_data == 0x12345678' ;; \
		partial-read-publication) expected='ipc.ip_data == 0x55667788' ;; \
		misaligned-u-offset) expected='ptrace_user_word_offset_valid(1) == 0' ;; \
		u-upper-endpoint) expected='ptrace_user_word_offset_valid(USIZE) == 0' ;; \
		arbitrary-u-write) expected='u.u_uid == 17' ;; \
		kernel-u-read) expected='ipc.ip_req == -1' ;; \
		pc-misalignment) expected='ipc.ip_req == -1' ;; \
		sp-misalignment) expected='ipc.ip_req == -1' ;; \
		psr-control-overwrite) expected='frame->tf_psr == UINT32_C(0xa100023f)' ;; \
		continue-early-pc) expected='frame->tf_pc == USER_LOWER + 2' ;; \
		signal-upper-endpoint) expected='ipc.ip_req == -1' ;; \
		step-fallthrough) expected='ipc.ip_req == -1' ;; \
		kill-direct-exit) expected='exit_calls == 0' ;; \
		text-write-unmarked) expected='USER_LOWER, 16, USER_LOWER + 3)' ;; \
		text-end-inclusive) expected='!text_write_marks(PT_WRITE_I, USER_LOWER, 16, USER_LOWER + 16)' ;; \
		text-start-straddle) expected='USER_LOWER + 8, 16, USER_LOWER + 5)' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F "$$expected" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL ptrace $$mutation mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS ptrace $$mutation mutation rejected"; \
	done

ptrace_syscall.o: ${PTRACE_ASM_SRC} ${PTRACE_ASM_HEADER_DEPS}
	${GCCPREFIX}-gcc ${PTRACE_ASM_FLAGS} -c -o $@ ${PTRACE_ASM_SRC}

ptrace_syscall_clobber.S: ptrace_abi_mutate.py ${PTRACE_ASM_SRC}
	${PYTHON} ptrace_abi_mutate.py --source ${PTRACE_ASM_SRC} --output $@ \
	    --mutation drop-save-restore

ptrace_syscall_clobber.o: ptrace_syscall_clobber.S \
    ${PTRACE_ASM_HEADER_DEPS}
	${GCCPREFIX}-gcc ${PTRACE_ASM_FLAGS} -c -o $@ ptrace_syscall_clobber.S

ptrace_syscall_postrestore_clobber.S: ptrace_abi_mutate.py ${PTRACE_ASM_SRC}
	${PYTHON} ptrace_abi_mutate.py --source ${PTRACE_ASM_SRC} --output $@ \
	    --mutation postrestore-clobber

ptrace_syscall_postrestore_clobber.o: ptrace_syscall_postrestore_clobber.S \
    ${PTRACE_ASM_HEADER_DEPS}
	${GCCPREFIX}-gcc ${PTRACE_ASM_FLAGS} -c -o $@ \
	    ptrace_syscall_postrestore_clobber.S

check-ptrace-libc-abi: ptrace_syscall.o ptrace_syscall_clobber.o \
    ptrace_syscall_postrestore_clobber.o
	${PYTHON} ptrace_abi_check.py --objdump ${GCCPREFIX}-objdump \
	    --object ptrace_syscall.o
	@set -eu; for mutation in clobber postrestore_clobber; do \
		output=ptrace_syscall_$$mutation.out; \
		if ${PYTHON} ptrace_abi_check.py --objdump ${GCCPREFIX}-objdump \
		    --object ptrace_syscall_$$mutation.o \
		    >$$output 2>&1; then status=0; else status=$$?; fi; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F 'missing ordered instruction pattern' \
		    $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL ptrace libc $$mutation mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS ptrace libc $$mutation mutation rejected"; \
	done

mem_span_kernel.o: ${MEM_SPAN_SRC} ${MEM_SPAN_HEADER_DEPS}
	${HOST_CC} ${KERN_CFLAGS} ${MEM_SPAN_CFLAGS} -c -o $@ ${MEM_SPAN_SRC}

mem_span_test: mem_span_test.c ${MEM_SPAN_FUNCTIONS} mem_span_kernel.o \
    hostkern.o ${MEM_SPAN_HEADER_DEPS}
	${HOST_CC} ${MEM_SPAN_GATE_CFLAGS} ${MEM_SPAN_LDFLAGS} -o $@ \
	    mem_span_test.c mem_span_kernel.o hostkern.o

mem_span_kernel32.o: ${MEM_SPAN_SRC} ${MEM_SPAN_HEADER_DEPS}
	${HOST_CC} ${KERN_CFLAGS} ${MEM_SPAN_CFLAGS} ${ILP32} \
	    -c -o $@ ${MEM_SPAN_SRC}

mem_span_test32: mem_span_test.c ${MEM_SPAN_FUNCTIONS} \
    mem_span_kernel32.o hostkern32.o ${MEM_SPAN_HEADER_DEPS}
	${HOST_CC} ${MEM_SPAN_GATE_CFLAGS} ${ILP32} ${MEM_SPAN_LDFLAGS} -o $@ \
	    mem_span_test.c mem_span_kernel32.o hostkern32.o

.for mutation in ${MEM_SPAN_DRIVER_MUTANTS}
mem_span_${mutation}.mutant.c: mem_span_mutate.py ${MEM_SPAN_SRC}
	${PYTHON} mem_span_mutate.py --source ${MEM_SPAN_SRC} --output $@ \
	    --mutation ${mutation}

mem_span_${mutation}.mutant.o: mem_span_${mutation}.mutant.c \
    ${MEM_SPAN_HEADER_DEPS}
	${HOST_CC} ${KERN_CFLAGS} ${MEM_SPAN_CFLAGS} -c -o $@ \
	    mem_span_${mutation}.mutant.c

mem_span_${mutation}.mutant.test: mem_span_test.c ${MEM_SPAN_FUNCTIONS} \
    mem_span_${mutation}.mutant.o hostkern.o ${MEM_SPAN_HEADER_DEPS}
	${HOST_CC} ${MEM_SPAN_GATE_CFLAGS} ${MEM_SPAN_LDFLAGS} -o $@ \
	    mem_span_test.c mem_span_${mutation}.mutant.o hostkern.o
.endfor

mem_span_kernel-first-byte.mutant.c: mem_span_mutate.py ${MEM_SPAN_FUNCTIONS}
	${PYTHON} mem_span_mutate.py --source ${MEM_SPAN_FUNCTIONS} --output $@ \
	    --mutation kernel-first-byte

mem_span_kernel-first-byte.mutant.test: mem_span_test.c \
    mem_span_kernel-first-byte.mutant.c mem_span_kernel.o hostkern.o \
    ${MEM_SPAN_HEADER_DEPS}
	${HOST_CC} ${MEM_SPAN_GATE_CFLAGS} ${MEM_SPAN_LDFLAGS} \
	    -DMEM_KERNEL_SPAN_FUNCTIONS='"mem_span_kernel-first-byte.mutant.c"' \
	    -o $@ mem_span_test.c mem_span_kernel.o hostkern.o

mem_span_endpoint-admission.mutant32.o: \
    mem_span_endpoint-admission.mutant.c ${MEM_SPAN_HEADER_DEPS}
	${HOST_CC} ${KERN_CFLAGS} ${MEM_SPAN_CFLAGS} ${ILP32} -c -o $@ \
	    mem_span_endpoint-admission.mutant.c

mem_span_endpoint-admission.mutant32.test: mem_span_test.c \
    ${MEM_SPAN_FUNCTIONS} mem_span_endpoint-admission.mutant32.o \
    hostkern32.o ${MEM_SPAN_HEADER_DEPS}
	${HOST_CC} ${MEM_SPAN_GATE_CFLAGS} ${ILP32} ${MEM_SPAN_LDFLAGS} -o $@ \
	    mem_span_test.c mem_span_endpoint-admission.mutant32.o hostkern32.o

check-mem-span-mutants: \
    ${MEM_SPAN_MUTANTS:@mutation@mem_span_${mutation}.mutant.test@}
	@set -eu; for mutation in ${MEM_SPAN_MUTANTS}; do \
		output=mem_span_$$mutation.mutant.out; \
		if ./mem_span_$$mutation.mutant.test >$$output 2>&1; then \
			status=0; \
		else \
			status=$$?; \
		fi; \
		if [ "$$status" -ne 1 ]; then \
			cat $$output >&2; \
			echo "FAIL memory-device $$mutation mutation returned $$status" >&2; \
			exit 1; \
		fi; \
		echo "PASS memory-device $$mutation mutation rejected"; \
	done

mem_span_kernel_sanitized.o: ${MEM_SPAN_SRC} ${MEM_SPAN_HEADER_DEPS}
	${HOST_CC} ${KERN_CFLAGS} ${MEM_SPAN_CFLAGS} \
	    ${KERNEL_SANITIZER_FLAGS} -c -o $@ ${MEM_SPAN_SRC}

mem_span_hostkern_sanitized.o: hostkern.c hostkern.h
	${HOST_CC} ${HARNESS_CFLAGS} ${KERNEL_SANITIZER_FLAGS} \
	    -c -o $@ hostkern.c

mem_span_test_sanitized: mem_span_test.c ${MEM_SPAN_FUNCTIONS} \
    mem_span_kernel_sanitized.o mem_span_hostkern_sanitized.o \
    ${MEM_SPAN_HEADER_DEPS}
	${HOST_CC} ${MEM_SPAN_GATE_CFLAGS} ${KERNEL_SANITIZER_FLAGS} \
	    ${MEM_SPAN_LDFLAGS} -o $@ mem_span_test.c \
	    mem_span_kernel_sanitized.o mem_span_hostkern_sanitized.o

check-mem-span-sanitizer:
.if ${KERNEL_SANITIZER_OK} == "yes"
check-mem-span-sanitizer: mem_span_test_sanitized
	ASAN_OPTIONS=detect_leaks=0:abort_on_error=1 UBSAN_OPTIONS=halt_on_error=1 \
	    ${TEST_EXECUTION} run kernel.mem-span.sanitized -- \
	    ./mem_span_test_sanitized
.else
	${TEST_EXECUTION} skip kernel.mem-span.sanitized \
	    "memory-device span contracts: sanitizer runtime unavailable"
.endif

${TTY_LOCAL_MODE_FUNCTIONS}: tty_local_mode_extract.py ${TTY_SRC}
	${PYTHON} tty_local_mode_extract.py --source ${TTY_SRC} --output $@

tty_local_mode_test: tty_local_mode_test.c ${TTY_LOCAL_MODE_FUNCTIONS}
	${HOST_CC} ${TTY_LOCAL_MODE_CFLAGS} -o $@ tty_local_mode_test.c

tty_local_mode_test32: tty_local_mode_test.c ${TTY_LOCAL_MODE_FUNCTIONS}
	${HOST_CC} ${TTY_LOCAL_MODE_CFLAGS} ${ILP32} -o $@ tty_local_mode_test.c

tty_local_mode_test_sanitized: tty_local_mode_test.c \
    ${TTY_LOCAL_MODE_FUNCTIONS}
	${HOST_CC} ${TTY_LOCAL_MODE_CFLAGS} ${KERNEL_SANITIZER_FLAGS} \
	    -o $@ tty_local_mode_test.c

.for mutation in ${TTY_LOCAL_MODE_MUTANTS} ${TTY_LOCAL_MODE_UBSAN_MUTANT}
tty_local_mode_${mutation}.mutant.c: tty_local_mode_mutate.py \
    ${TTY_LOCAL_MODE_FUNCTIONS}
	${PYTHON} tty_local_mode_mutate.py --source ${TTY_LOCAL_MODE_FUNCTIONS} \
	    --output $@ --mutation ${mutation}
.endfor

.for mutation in ${TTY_LOCAL_MODE_MUTANTS}
tty_local_mode_${mutation}.mutant.test: tty_local_mode_test.c \
    tty_local_mode_${mutation}.mutant.c
	${HOST_CC} ${TTY_LOCAL_MODE_CFLAGS} \
	    -DTTY_LOCAL_MODE_FUNCTIONS='"tty_local_mode_${mutation}.mutant.c"' \
	    -o $@ tty_local_mode_test.c
.endfor

tty_local_mode_${TTY_LOCAL_MODE_UBSAN_MUTANT}.mutant.test: \
    tty_local_mode_test.c \
    tty_local_mode_${TTY_LOCAL_MODE_UBSAN_MUTANT}.mutant.c
	${HOST_CC} ${TTY_LOCAL_MODE_CFLAGS} ${ILP32} -fsanitize=undefined \
	    -fno-sanitize-recover=all \
	    -DTTY_LOCAL_MODE_FUNCTIONS='"tty_local_mode_${TTY_LOCAL_MODE_UBSAN_MUTANT}.mutant.c"' \
	    -o $@ tty_local_mode_test.c

check-tty-local-mode-mutants: check-tty-local-mode-ubsan-oracle \
    ${TTY_LOCAL_MODE_MUTANTS:@mutation@tty_local_mode_${mutation}.mutant.test@}
	@set -eu; for mutation in ${TTY_LOCAL_MODE_MUTANTS}; do \
		output=tty_local_mode_$$mutation.mutant.out; \
		if ./tty_local_mode_$$mutation.mutant.test >$$output 2>&1; then \
			status=0; \
		else \
			status=$$?; \
		fi; \
		if [ "$$status" -ne 1 ]; then \
			cat $$output >&2; \
			echo "FAIL tty local-mode $$mutation mutation returned $$status" >&2; \
			exit 1; \
		fi; \
		echo "PASS tty local-mode $$mutation mutation rejected"; \
	done

check-tty-local-mode-ubsan-oracle: tty_local_mode_ubsan_mutant_check.sh \
    tty_local_mode_ubsan_mutant_check_test.sh
	sh ./tty_local_mode_ubsan_mutant_check_test.sh \
	    ${.CURDIR}/tty_local_mode_ubsan_mutant_check.sh

check-tty-local-mode-ilp32-mutant: check-tty-local-mode-ubsan-oracle
.if ${TTY_LOCAL_MODE_ILP32_UBSAN_OK} == "yes"
check-tty-local-mode-ilp32-mutant: \
    tty_local_mode_${TTY_LOCAL_MODE_UBSAN_MUTANT}.mutant.test \
    tty_local_mode_ubsan_mutant_check.sh
	${TEST_EXECUTION} run kernel.tty-local-mode.signed-shift-negative -- \
	    sh ./tty_local_mode_ubsan_mutant_check.sh \
	    ./tty_local_mode_${TTY_LOCAL_MODE_UBSAN_MUTANT}.mutant.test
.else
	${TEST_EXECUTION} skip kernel.tty-local-mode.signed-shift-negative \
	    "tty local-mode signed-shift mutation: ILP32 sanitizer runtime unavailable"
.endif

check-tty-local-mode-sanitizer:
.if ${KERNEL_SANITIZER_OK} == "yes"
check-tty-local-mode-sanitizer: tty_local_mode_test_sanitized
	ASAN_OPTIONS=detect_leaks=0:abort_on_error=1 UBSAN_OPTIONS=halt_on_error=1 \
	    ${TEST_EXECUTION} run kernel.tty-local-mode.sanitized -- \
	    ./tty_local_mode_test_sanitized
.else
	${TEST_EXECUTION} skip kernel.tty-local-mode.sanitized \
	    "tty local-mode contracts: sanitizer runtime unavailable"
.endif

tty-layout-contract-force:

tty_layout_contract.o: tty-layout-contract-force tty_layout_contract.c \
    ${MACHINE_STAMP}
	${GCCPREFIX}-gcc ${TTY_LAYOUT_CFLAGS} -MMD -MP \
	    -MF tty_layout_contract.d -c -o $@ tty_layout_contract.c

.sinclude "tty_layout_contract.d"

check-tty-layout-cross: tty_layout_contract.o
	@set -eu; \
	if ${GCCPREFIX}-gcc ${TTY_LAYOUT_CFLAGS} \
	    -DTTY_LAYOUT_EXPECTED_SIZE=121 -fsyntax-only \
	    tty_layout_contract.c >${TTY_LAYOUT_BAD_OUTPUT} 2>&1; then \
		cat ${TTY_LAYOUT_BAD_OUTPUT} >&2; \
		echo "FAIL tty layout accepted a 121-byte structure contract" >&2; \
		exit 1; \
	fi; \
	if ! grep -F "struct tty size changed" \
	    ${TTY_LAYOUT_BAD_OUTPUT} >/dev/null; then \
		cat ${TTY_LAYOUT_BAD_OUTPUT} >&2; \
		echo "FAIL tty layout rejection missed the size assertion" >&2; \
		exit 1; \
	fi; \
	echo "PASS tty layout rejects a 121-byte structure contract"

# The interrupt probe preprocesses a console source and reads the final
# definition of spltty(): the port's header defines it as arm_intr_disable(),
# the host tier's hostintr.h as hk_intr_disable(). The calibration runs the
# same probe through the host tier's include setup, which must report the
# shim, so a probe that cannot tell the two apart fails the gate.
check-console-c17-cross: ${CONSOLE_C17_STAMP} ${MACHINE_STAMP}
	@set -eu; \
	probe() { \
		${GCCPREFIX}-gcc "$$@" -E -dM \
		    ${CONSOLE_C17_DIR}/picokbd.c | \
		    sed -n 's/^#define spltty() //p'; \
	}; \
	real=`probe ${CONSOLE_C17_CFLAGS}`; \
	if [ "$$real" != "arm_intr_disable()" ]; then \
		echo "FAIL console C17 gate sees spltty() as '$$real'," \
		    "not the port's arm_intr_disable()" >&2; \
		exit 1; \
	fi; \
	echo "PASS console C17 gate compiles against the port's own spltty()"; \
	shim=`probe ${TTY_LAYOUT_CFLAGS} ${CONSOLE_C17_PARAM}`; \
	if [ "$$shim" != "hk_intr_disable()" ]; then \
		echo "FAIL interrupt probe misses the host shim ('$$shim')" >&2; \
		exit 1; \
	fi; \
	echo "PASS interrupt probe tells the host shim from the port's spltty()"; \
	for source in ${CONSOLE_C17_SOURCES}; do \
		${GCCPREFIX}-gcc ${CONSOLE_C17_CFLAGS} -O -c -o /dev/null \
		    ${CONSOLE_C17_DIR}/$$source.c; \
		echo "PASS $$source.c compiles as strict C17"; \
	done; \
	${GCCPREFIX}-gcc ${CONSOLE_C17_BASE_CFLAGS} -fsyntax-only \
	    exec_layout_contract.c; \
	echo "PASS struct exec_params layout contract under strict C17"; \
	output=console_c17_bad.out; \
	trap 'rm -f $$output' EXIT; \
	if ${GCCPREFIX}-gcc ${CONSOLE_C17_BASE_CFLAGS} \
	    -DEXEC_LAYOUT_EXPECTED_SIZE=283 -fsyntax-only \
	    exec_layout_contract.c >$$output 2>&1; then \
		cat $$output >&2; \
		echo "FAIL exec layout accepted a 283-byte structure contract" >&2; \
		exit 1; \
	fi; \
	if ! grep -F "struct exec_params size changed" $$output >/dev/null; then \
		cat $$output >&2; \
		echo "FAIL exec layout rejection missed the size assertion" >&2; \
		exit 1; \
	fi; \
	echo "PASS exec layout rejects a 283-byte structure contract"; \
	if printf 'struct bad { struct { } empty; };\n' | \
	    ${GCCPREFIX}-gcc ${CONSOLE_C17_CFLAGS} -fsyntax-only -x c - \
	    >$$output 2>&1; then \
		cat $$output >&2; \
		echo "FAIL strict C17 flags accepted an empty struct" >&2; \
		exit 1; \
	fi; \
	if ! grep -F "struct has no members" $$output >/dev/null; then \
		cat $$output >&2; \
		echo "FAIL empty struct rejection missed the diagnostic" >&2; \
		exit 1; \
	fi; \
	echo "PASS strict C17 flags reject an empty struct"

# The harness leaves out every kernel header, so it compiles without the renames
# and reaches <setjmp.h>, <stdio.h> and <string.h> the way any host program
# does. hostkern_kern.c is the opposite case and builds once per shape,
# because the kernel's own headers decide its types.
hostkern.o: hostkern.c hostkern.h
	${HOST_CC} ${HARNESS_CFLAGS} -c -o $@ hostkern.c

rmap_test_compact: rmap_test.c ${RMAP_SRC} hostkern_kern.c hostkern.o \
    hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${COMPACT_DEFS} -c -o rmap_kernel_compact.o \
	    ${RMAP_SRC}
	${HOST_CC} ${GATE_CFLAGS} ${COMPACT_DEFS} -o $@ \
	    rmap_test.c hostkern_kern.c rmap_kernel_compact.o hostkern.o

rmap_test_wide: rmap_test.c ${RMAP_SRC} hostkern_kern.c hostkern.o \
    hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${WIDE_DEFS} -c -o rmap_kernel_wide.o \
	    ${RMAP_SRC}
	${HOST_CC} ${GATE_CFLAGS} ${WIDE_DEFS} -o $@ \
	    rmap_test.c hostkern_kern.c rmap_kernel_wide.o hostkern.o

rmap_test_diagnostic: rmap_test.c ${RMAP_SRC} hostkern_kern.c hostkern.o \
    hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${DIAGNOSTIC_DEFS} \
	    -c -o rmap_kernel_diagnostic.o ${RMAP_SRC}
	${HOST_CC} ${GATE_CFLAGS} ${DIAGNOSTIC_DEFS} -o $@ \
	    rmap_test.c hostkern_kern.c rmap_kernel_diagnostic.o hostkern.o

# swap_ring_io_test includes sys/kern/vm_swp.c for swap_with_buf_result() and
# lets the linker drop the raw I/O routines beside it. The kernel's size_t is
# 32 bits wide, so the block-address casts are excused on a 64-bit host, as
# tests/rp2040/exec_spool excuses them.
SWAP_RING_IO_LDFLAGS!=	if [ "$$(uname -s)" = Darwin ] ; then echo -Wl,-dead_strip ; else echo -Wl,--gc-sections ; fi
SWAP_RING_IO_CFLAGS=	${GATE_CFLAGS} ${COMPACT_DEFS} -ffunction-sections \
			-fdata-sections -Wno-pointer-to-int-cast \
			-Wno-int-to-pointer-cast -Wno-deprecated-non-prototype

swap_ring_io_test: swap_ring_io_test.c ${TOPSRC}/sys/kern/vm_swp.c \
    hostkern_kern.c hostkern.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${SWAP_RING_IO_CFLAGS} ${SWAP_RING_IO_LDFLAGS} -o $@ \
	    swap_ring_io_test.c hostkern_kern.c hostkern.o

# The mutant drops the fold of a block above the ring end.
check-swap-ring-io: swap_ring_io_test
	./swap_ring_io_test
	@sed 's/blkno -= swapmap->m_ring_end - swapmap->m_ring_first;/blkno -= 0;/' \
	    ${TOPSRC}/sys/kern/vm_swp.c > swap_ring_io_vm_swp.mutant.c; \
	if cmp -s ${TOPSRC}/sys/kern/vm_swp.c swap_ring_io_vm_swp.mutant.c; then \
		echo "swap ring io mutant: no source change" >&2; exit 1; fi; \
	sed 's|"../../sys/kern/vm_swp.c"|"swap_ring_io_vm_swp.mutant.c"|' \
	    swap_ring_io_test.c > swap_ring_io_test.mutant.c; \
	${HOST_CC} ${SWAP_RING_IO_CFLAGS} ${SWAP_RING_IO_LDFLAGS} \
	    -o swap_ring_io.mutant.test \
	    swap_ring_io_test.mutant.c hostkern_kern.c hostkern.o || exit 1; \
	if ./swap_ring_io.mutant.test > swap_ring_io.mutant.out 2>&1; then \
		echo "swap ring io mutant: SURVIVED" >&2; exit 1; fi; \
	echo "swap ring io mutant: rejected"

# The same gate for a kernel whose swap device can leave (SDSWAP_ENABLED):
# the ring cases again, then a failed transfer on a fixed and on a removable
# device. Each mutant removes one rule of swap_lost from a copy of vm_swp.c:
# fixed-survives sets it for any device, never-set keeps the panic for a
# removable one, retried sends a transfer to a lost device, and
# panic-when-lost panics in swap_with_buf() after the device left.
SWAP_LOST_IO_MUTANTS=	fixed-survives never-set retried panic-when-lost
SWAP_LOST_IO_SED_fixed-survives=	s/if (swap_removable \&\& ! swap_lost) {/if (! swap_lost) {/
SWAP_LOST_IO_SED_never-set=	s/if (swap_removable \&\& ! swap_lost) {/if (0) {/
SWAP_LOST_IO_SED_retried=	s/^    if (swap_lost)$$/    if (0)/
SWAP_LOST_IO_SED_panic-when-lost=	s/^        ! swap_lost)$$/        1)/

swap_lost_io_test: swap_ring_io_test.c ${TOPSRC}/sys/kern/vm_swp.c \
    hostkern_kern.c hostkern.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${SWAP_RING_IO_CFLAGS} -DSDSWAP_ENABLED \
	    ${SWAP_RING_IO_LDFLAGS} -o $@ \
	    swap_ring_io_test.c hostkern_kern.c hostkern.o

# The /dev/tempN transfers on a swap device that can leave: the device fails
# at every transfer of a read or write and the bytes consumed must be those
# that moved (swap_temp_lost_test.c). Each mutant drops part of the rollback
# of a write whose block did not reach the device.
SWAP_TEMP_FUNCTION=	swap_temp_function.c
SWAP_TEMP_LOST_MUTANTS=	write-loss-consumes write-loss-offset-kept
SWAP_TEMP_SED_write-loss-consumes=	/uio->uio_iov->iov_base -= rsize;/,/uio->uio_offset -= rsize;/d
SWAP_TEMP_SED_write-loss-offset-kept=	/uio->uio_offset -= rsize;/d
${SWAP_TEMP_FUNCTION}: swap_ioctl_extract.py ${SWAP_IOCTL_SRC}
	${PYTHON} swap_ioctl_extract.py --source ${SWAP_IOCTL_SRC} --output $@ \
	    --transfers

swap_temp_uio.o: ${UIO_SRC} hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} -c -o $@ ${UIO_SRC}

swap_temp_lost_test: swap_temp_lost_test.c ${SWAP_TEMP_FUNCTION} swap_temp_uio.o \
    hostkern_kern.c hostkern.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${GATE_CFLAGS} -Wno-pointer-to-int-cast -DSDSWAP_ENABLED -o $@ swap_temp_lost_test.c \
	    hostkern_kern.c swap_temp_uio.o hostkern.o

.for mutation in ${SWAP_TEMP_LOST_MUTANTS}
swap_temp_${mutation}.mutant.test: swap_temp_lost_test.c ${SWAP_TEMP_FUNCTION} \
    swap_temp_uio.o hostkern_kern.c hostkern.o hostkern.h ${MACHINE_STAMP}
	sed '${SWAP_TEMP_SED_${mutation}}' ${SWAP_TEMP_FUNCTION} \
	    > swap_temp_${mutation}.mutant.c
	@if cmp -s ${SWAP_TEMP_FUNCTION} swap_temp_${mutation}.mutant.c; then \
		echo "FAIL swap temp mutant ${mutation} changed nothing" >&2; \
		exit 1; \
	fi
	${HOST_CC} ${GATE_CFLAGS} -Wno-pointer-to-int-cast -DSDSWAP_ENABLED \
	    -DSWAP_TEMP_FUNCTION='"swap_temp_${mutation}.mutant.c"' -o $@ \
	    swap_temp_lost_test.c hostkern_kern.c swap_temp_uio.o hostkern.o
.endfor

check-swap-temp-lost: swap_temp_lost_test \
    ${SWAP_TEMP_LOST_MUTANTS:@mutation@swap_temp_${mutation}.mutant.test@}
	./swap_temp_lost_test
	@set -eu; for mutation in ${SWAP_TEMP_LOST_MUTANTS}; do \
		output=swap_temp_$$mutation.mutant.out; \
		if ./swap_temp_$$mutation.mutant.test >$$output 2>&1; then \
			status=0; else status=$$?; fi; \
		if [ "$$status" -ne 1 ] || ! grep -F "FAIL" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL swap temp $$mutation rejection" >&2; exit 1; \
		fi; \
		echo "PASS swap temp $$mutation rejected: $$(grep -F FAIL $$output | head -1)"; \
	done

check-swap-lost-io: swap_lost_io_test
	./swap_lost_io_test
.for mutant in ${SWAP_LOST_IO_MUTANTS}
	@sed '${SWAP_LOST_IO_SED_${mutant}}' \
	    ${TOPSRC}/sys/kern/vm_swp.c > swap_lost_io_${mutant}.mutant.c; \
	if cmp -s ${TOPSRC}/sys/kern/vm_swp.c swap_lost_io_${mutant}.mutant.c; then \
		echo "swap lost io ${mutant}: no source change" >&2; exit 1; fi; \
	sed 's|"../../sys/kern/vm_swp.c"|"swap_lost_io_${mutant}.mutant.c"|' \
	    swap_ring_io_test.c > swap_lost_io_test_${mutant}.mutant.c; \
	${HOST_CC} ${SWAP_RING_IO_CFLAGS} -DSDSWAP_ENABLED \
	    ${SWAP_RING_IO_LDFLAGS} -o swap_lost_io_${mutant}.mutant.test \
	    swap_lost_io_test_${mutant}.mutant.c hostkern_kern.c hostkern.o \
	    || exit 1; \
	if ./swap_lost_io_${mutant}.mutant.test \
	    > swap_lost_io_${mutant}.mutant.out 2>&1; then \
		echo "swap lost io ${mutant}: SURVIVED" >&2; exit 1; fi; \
	echo "swap lost io ${mutant}: rejected"
.endfor

# Each mutant removes one ring rule from a copy of subr_rmap.c; the compact
# gate has to fail on it. no_join stops a run from passing the ring end,
# no_guard takes the first fitting position, no_fold stops mfree() from
# folding an address above the ring end.
RMAP_RING_MUTANTS=	no_join no_guard no_fold
RMAP_RING_SED_no_join=	s/run += first == bp ? addr - first->m_addr : first->m_size;/run += 0;/
RMAP_RING_SED_no_guard=	s/if (after >= target) {/if (1) {/
RMAP_RING_SED_no_fold=	s/addr -= mp->m_ring_end - mp->m_ring_first;/addr -= 0;/

check-rmap-ring-mutants: rmap_test_compact
.for mutation in ${RMAP_RING_MUTANTS}
	@sed '${RMAP_RING_SED_${mutation}}' ${RMAP_SRC} \
	    > rmap_ring_${mutation}.mutant.c; \
	if cmp -s ${RMAP_SRC} rmap_ring_${mutation}.mutant.c; then \
		echo "rmap ring mutant ${mutation}: no source change" >&2; \
		exit 1; fi; \
	${HOST_CC} ${KERN_CFLAGS} ${COMPACT_DEFS} -c \
	    -o rmap_ring_${mutation}.mutant.o rmap_ring_${mutation}.mutant.c && \
	${HOST_CC} ${GATE_CFLAGS} ${COMPACT_DEFS} \
	    -o rmap_ring_${mutation}.mutant.test rmap_test.c hostkern_kern.c \
	    rmap_ring_${mutation}.mutant.o hostkern.o || exit 1; \
	if ./rmap_ring_${mutation}.mutant.test \
	    > rmap_ring_${mutation}.mutant.out 2>&1; then \
		echo "rmap ring mutant ${mutation}: SURVIVED" >&2; exit 1; fi; \
	echo "rmap ring mutant ${mutation}: rejected"
.endfor

${SWAP_IOCTL_FUNCTION}: swap_ioctl_extract.py ${SWAP_IOCTL_SRC}
	${PYTHON} swap_ioctl_extract.py --source ${SWAP_IOCTL_SRC} --output $@

${SWAP_IOCTL_BUILD_TARGETS}: ${SWAP_IOCTL_HEADER_DEPS}

swap_ioctl_rmap.o: ${RMAP_SRC} hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${SWAP_IOCTL_DEFS} -c -o $@ \
	    ${RMAP_SRC}

swap_ioctl_function.o: ${SWAP_IOCTL_FUNCTION} hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${SWAP_IOCTL_C17_CFLAGS} ${SWAP_IOCTL_DEFS} -c -o $@ \
	    ${SWAP_IOCTL_FUNCTION}

swap_ioctl_test: swap_ioctl_test.c swap_ioctl_function.o swap_ioctl_rmap.o \
    hostkern_kern.c hostkern.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${GATE_CFLAGS} ${SWAP_IOCTL_DEFS} -o $@ \
	    swap_ioctl_test.c hostkern_kern.c swap_ioctl_function.o \
	    swap_ioctl_rmap.o hostkern.o

swap_ioctl_function32.o: ${SWAP_IOCTL_FUNCTION} hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${SWAP_IOCTL_C17_CFLAGS} ${SWAP_IOCTL_DEFS} ${ILP32} \
	    -c -o $@ ${SWAP_IOCTL_FUNCTION}

swap_ioctl_rmap32.o: ${RMAP_SRC} hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${SWAP_IOCTL_DEFS} ${ILP32} \
	    -c -o $@ ${RMAP_SRC}

swap_ioctl_test32: swap_ioctl_test.c swap_ioctl_function32.o \
    swap_ioctl_rmap32.o hostkern_kern.c hostkern32.o hostkern.h \
    ${MACHINE_STAMP}
	${HOST_CC} ${GATE_CFLAGS} ${SWAP_IOCTL_DEFS} ${ILP32} -DHK_ILP32 \
	    -o $@ swap_ioctl_test.c hostkern_kern.c swap_ioctl_function32.o \
	    swap_ioctl_rmap32.o hostkern32.o

swap_ioctl_test_sanitized: swap_ioctl_test.c ${SWAP_IOCTL_FUNCTION} \
    ${RMAP_SRC} hostkern_kern.c hostkern.c hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${SWAP_IOCTL_C17_CFLAGS} ${SWAP_IOCTL_DEFS} \
	    ${KERNEL_SANITIZER_FLAGS} -c -o swap_ioctl_function_sanitized.o \
	    ${SWAP_IOCTL_FUNCTION}
	${HOST_CC} ${KERN_CFLAGS} ${SWAP_IOCTL_DEFS} \
	    ${KERNEL_SANITIZER_FLAGS} -c -o swap_ioctl_rmap_sanitized.o \
	    ${RMAP_SRC}
	${HOST_CC} ${HARNESS_CFLAGS} ${KERNEL_SANITIZER_FLAGS} \
	    -c -o swap_ioctl_hostkern_sanitized.o hostkern.c
	${HOST_CC} ${GATE_CFLAGS} ${SWAP_IOCTL_DEFS} \
	    ${KERNEL_SANITIZER_FLAGS} -o $@ swap_ioctl_test.c hostkern_kern.c \
	    swap_ioctl_function_sanitized.o swap_ioctl_rmap_sanitized.o \
	    swap_ioctl_hostkern_sanitized.o

check-swap-ioctl-sanitizer:
.if ${KERNEL_SANITIZER_OK} == "yes"
check-swap-ioctl-sanitizer: swap_ioctl_test_sanitized
	ASAN_OPTIONS=detect_leaks=0:abort_on_error=1 UBSAN_OPTIONS=halt_on_error=1 \
	    ${TEST_EXECUTION} run kernel.swap-ioctl.sanitized -- \
	    ./swap_ioctl_test_sanitized
.else
	${TEST_EXECUTION} skip kernel.swap-ioctl.sanitized \
	    "swap ioctl contracts: sanitizer runtime unavailable"
.endif

.for mutation in ${SWAP_IOCTL_MUTANTS}
swap_ioctl_${mutation}.mutant.c: swap_ioctl_mutate.py \
    ${SWAP_IOCTL_FUNCTION}
	${PYTHON} swap_ioctl_mutate.py --source ${SWAP_IOCTL_FUNCTION} \
	    --output $@ --mutation ${mutation}

swap_ioctl_${mutation}.mutant.test: swap_ioctl_${mutation}.mutant.c \
    swap_ioctl_test.c swap_ioctl_rmap.o hostkern_kern.c hostkern.o \
    hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${SWAP_IOCTL_C17_CFLAGS} ${SWAP_IOCTL_DEFS} -c \
	    -o swap_ioctl_${mutation}.mutant.o \
	    swap_ioctl_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${SWAP_IOCTL_DEFS} -o $@ \
	    swap_ioctl_test.c hostkern_kern.c \
	    swap_ioctl_${mutation}.mutant.o swap_ioctl_rmap.o hostkern.o
.endfor

check-swap-ioctl-mutants: \
    ${SWAP_IOCTL_MUTANTS:@mutation@swap_ioctl_${mutation}.mutant.test@}
	@set -eu; for mutation in ${SWAP_IOCTL_MUTANTS}; do \
		output=swap_ioctl_$$mutation.mutant.out; \
		if ./swap_ioctl_$$mutation.mutant.test >$$output 2>&1; then \
			status=0; \
		else \
			status=$$?; \
		fi; \
		case $$mutation in \
		release-fallthrough) expected='call_ioctl(0, TFALLOC, &blocks, FREAD | FWRITE) == 0' ;; \
		media-size-fallthrough) expected='call_ioctl(1, DIOCGETMEDIASIZE, &media_size, FREAD) == 0' ;; \
		shortage-output-suppression) expected='blocks == 0' ;; \
		unrounded-free) expected='free_total() == MAP_BLOCKS' ;; \
		stale-released-size) expected='swap_ioctl_test_size(0) == 0' ;; \
		ignore-descriptor-mode) expected='call_ioctl(0, TFALLOC, &request, FREAD) == EBADF' ;; \
		omit-root-check) expected='call_ioctl(2, TFALLOC, &request, FREAD | FWRITE) == EPERM' ;; \
		open-writes-live-swap) expected='swopen(live, FWRITE, 0) == (level ? EPERM : 0)' ;; \
		transfer-writes-live-swap) expected='live_transfers == (level ? 0U : 1U)' ;; \
		open-forwards-live-swap) expected='live_opens == 0' ;; \
		close-forwards-live-swap) expected='live_closes == 0' ;; \
		missing-unit-uncompleted) expected='missing_unit_completes' ;; \
		unallocated-uncompleted) expected='unallocated_unit_completes' ;; \
		past-end-uncompleted) expected='start_past_end_completes' ;; \
		refused-residual-omitted) expected='missing_unit_completes' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || \
		    ! grep '^FAIL' $$output | head -1 | grep -F "$$expected" >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL swap ioctl $$mutation mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS swap ioctl $$mutation mutation rejected"; \
	done

uio_test: uio_test.c ${UIO_SRC} hostkern_kern.c hostkern.o hostkern.h \
    ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} -Wold-style-definition -c -o uio_kernel.o ${UIO_SRC}
	${HOST_CC} ${GATE_CFLAGS} -o $@ \
	    uio_test.c hostkern_kern.c uio_kernel.o hostkern.o

shutdown_sync_kernel.o: ${SHUTDOWN_SYNC_SRC} hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} -c -o $@ ${SHUTDOWN_SYNC_SRC}

shutdown_sync_test: shutdown_sync_test.c shutdown_sync_kernel.o \
    hostkern_kern.c hostkern.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${GATE_CFLAGS} -o $@ shutdown_sync_test.c \
	    shutdown_sync_kernel.o hostkern_kern.c hostkern.o

check-shutdown-mutants: shutdown_sync_test shutdown_sync_mutate.py
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for check-shutdown-mutants" >&2; \
		exit 2; \
	fi
	${PYTHON} shutdown_sync_mutate.py ${SHUTDOWN_SYNC_SRC} ${.CURDIR}
	@set -eu; for mutation in ${SHUTDOWN_MUTANTS}; do \
		${HOST_CC} ${KERN_CFLAGS} -c \
		    -o shutdown_sync_$$mutation.mutant.o \
		    shutdown_sync_$$mutation.mutant.c; \
		${HOST_CC} ${GATE_CFLAGS} \
		    -o shutdown_sync_$$mutation.mutant.test \
		    shutdown_sync_test.c shutdown_sync_$$mutation.mutant.o \
		    hostkern_kern.c hostkern.o; \
		if ./shutdown_sync_$$mutation.mutant.test; then status=0; \
		else status=$$?; fi; \
		if [ "$$status" -ne 1 ]; then \
			echo "FAIL $$mutation returned $$status, expected 1" >&2; \
			exit 1; \
		fi; \
		echo "PASS shutdown-sync mutation $$mutation rejected"; \
	done

check-shutdown-order: shutdown_sync_order_test.py ${MACHDEP_SRC}
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for check-shutdown-order" >&2; \
		exit 2; \
	fi
	${PYTHON} shutdown_sync_order_test.py ${MACHDEP_SRC}

check-shutdown: shutdown_sync_test check-shutdown-mutants check-shutdown-order
	./shutdown_sync_test

# The shared C function extractor finds a definition with or without a space
# before its parameter list and names the function it failed to find.
check-extract-function: extract_function_test.py exec_elf_admission_extract.py
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for check-extract-function" >&2; \
		exit 2; \
	fi
	${PYTHON} extract_function_test.py

clist_test: clist_test.c ${CLIST_SRC} hostkern_kern.c hostkern.o hostkern.h \
    ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} -DHK_INTR_WINDOW -c -o clist_kernel.o ${CLIST_SRC}
	${HOST_CC} ${GATE_CFLAGS} -o $@ \
	    clist_test.c hostkern_kern.c clist_kernel.o hostkern.o

# A catq() that makes one pass through its buffer leaves the rest of a long
# source behind; the gate rejects it by verdict.
clist_catq_one_pass.mutant.c: ${CLIST_SRC}
	sed 's/while (from->c_cc > 0) {/if (from->c_cc > 0) {/' ${CLIST_SRC} > $@
	! cmp -s ${CLIST_SRC} $@

clist_catq_one_pass.mutant.test: clist_catq_one_pass.mutant.c clist_test.c \
    hostkern_kern.c hostkern.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} -DHK_INTR_WINDOW -c -o clist_catq_one_pass.mutant.o \
	    clist_catq_one_pass.mutant.c
	${HOST_CC} ${GATE_CFLAGS} -o $@ clist_test.c hostkern_kern.c \
	    clist_catq_one_pass.mutant.o hostkern.o

# A catq() that lowers the level before its copy loop lets a second catq()
# in between the halves of a move; the interrupted case rejects it.
clist_catq_early_unmask.mutant.c: ${CLIST_SRC}
	sed 's/^    while (from->c_cc > 0) {/    splx(s); while (from->c_cc > 0) {/' \
	    ${CLIST_SRC} > $@
	! cmp -s ${CLIST_SRC} $@

clist_catq_early_unmask.mutant.test: clist_catq_early_unmask.mutant.c \
    clist_test.c hostkern_kern.c hostkern.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} -DHK_INTR_WINDOW -c -o clist_catq_early_unmask.mutant.o \
	    clist_catq_early_unmask.mutant.c
	${HOST_CC} ${GATE_CFLAGS} -o $@ clist_test.c hostkern_kern.c \
	    clist_catq_early_unmask.mutant.o hostkern.o

check-clist-mutants: clist_catq_one_pass.mutant.test \
    clist_catq_early_unmask.mutant.test
	@set -eu; output=clist_catq_early_unmask.mutant.out; \
	if ./clist_catq_early_unmask.mutant.test >$$output 2>&1; then \
		status=0; \
	else \
		status=$$?; \
	fi; \
	if [ "$$status" -ne 1 ] || \
	    ! grep -F "interrupted_order_kept" $$output >/dev/null; then \
		cat $$output >&2; \
		echo "FAIL catq early-unmask mutation rejection" >&2; \
		exit 1; \
	fi; \
	echo "PASS catq early-unmask mutation rejected"
	@set -eu; output=clist_catq_one_pass.mutant.out; \
	if ./clist_catq_one_pass.mutant.test >$$output 2>&1; then \
		status=0; \
	else \
		status=$$?; \
	fi; \
	if [ "$$status" -ne 1 ] || \
	    ! grep -F "checks failed" $$output >/dev/null; then \
		cat $$output >&2; \
		echo "FAIL catq one-pass mutation rejection" >&2; \
		exit 1; \
	fi; \
	echo "PASS catq one-pass mutation rejected"

cred_test: cred_test.c ${CRED_SRC} hostkern_kern.c hostkern.o hostkern.h \
    ${MACHINE_STAMP}
	${HOST_CC} ${CRED_KERN_CFLAGS} -c -o cred_prot.o \
	    ${TOPSRC}/sys/kern/kern_prot.c
	${HOST_CC} ${CRED_KERN_CFLAGS} -c -o cred_prot2.o \
	    ${TOPSRC}/sys/kern/kern_prot2.c
	${HOST_CC} ${KERN_CFLAGS} -c -o cred_proc.o ${TOPSRC}/sys/kern/kern_proc.c
	${HOST_CC} ${GATE_CFLAGS} -o $@ cred_test.c hostkern_kern.c \
	    cred_prot.o cred_prot2.o cred_proc.o hostkern.o

cred_test_sanitized: cred_test.c ${CRED_SRC} hostkern_kern.c hostkern.c \
    hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${CRED_KERN_CFLAGS} ${KERNEL_SANITIZER_FLAGS} \
	    -c -o cred_prot_sanitized.o ${TOPSRC}/sys/kern/kern_prot.c
	${HOST_CC} ${CRED_KERN_CFLAGS} ${KERNEL_SANITIZER_FLAGS} \
	    -c -o cred_prot2_sanitized.o ${TOPSRC}/sys/kern/kern_prot2.c
	${HOST_CC} ${KERN_CFLAGS} ${KERNEL_SANITIZER_FLAGS} \
	    -c -o cred_proc_sanitized.o ${TOPSRC}/sys/kern/kern_proc.c
	${HOST_CC} ${HARNESS_CFLAGS} ${KERNEL_SANITIZER_FLAGS} \
	    -c -o hostkern_sanitized.o hostkern.c
	${HOST_CC} ${GATE_CFLAGS} ${KERNEL_SANITIZER_FLAGS} -o $@ \
	    cred_test.c hostkern_kern.c cred_prot_sanitized.o \
	    cred_prot2_sanitized.o cred_proc_sanitized.o hostkern_sanitized.o

check-credential-sanitizer:
.if ${KERNEL_SANITIZER_OK} == "yes"
	@${MAKE} cred_test_sanitized
	ASAN_OPTIONS=detect_leaks=0:abort_on_error=1 UBSAN_OPTIONS=halt_on_error=1 \
	    ${TEST_EXECUTION} run kernel.credentials.sanitized -- \
	    ./cred_test_sanitized
.else
	${TEST_EXECUTION} skip kernel.credentials.sanitized \
	    "credential contracts: sanitizer runtime unavailable"
.endif

resource_test: resource_test.c ${TOPSRC}/sys/kern/kern_resource.c \
    ${TOPSRC}/sys/kern/kern_proc.c hostkern_kern.c hostkern.o hostkern.h \
    ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} -c -o resource_kernel.o \
	    ${TOPSRC}/sys/kern/kern_resource.c
	${HOST_CC} ${KERN_CFLAGS} -c -o resource_proc.o \
	    ${TOPSRC}/sys/kern/kern_proc.c
	${HOST_CC} ${GATE_CFLAGS} -o $@ resource_test.c hostkern_kern.c \
	    resource_kernel.o resource_proc.o hostkern.o

rwuio_jump.o: ${RWUIO_JUMP}
	${HOST_CC} ${HARNESS_CFLAGS} -c -o $@ rwuio_jump.c

rwuio_test: rwuio_test.c rwuio_setjmp.h rwuio_jump.o ${RWUIO_SRC} \
    hostkern_kern.c hostkern.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${RWUIO_DEFS} -c -o rwuio_kernel.o ${RWUIO_SRC}
	${HOST_CC} ${GATE_CFLAGS} -o $@ \
	    rwuio_test.c hostkern_kern.c rwuio_kernel.o rwuio_jump.o hostkern.o

.for mutation in ${RWUIO_MUTANTS}
rwuio_${mutation}.mutant.c: rwuio_mutate.py ${RWUIO_SRC}
	${PYTHON} rwuio_mutate.py --source ${RWUIO_SRC} --output $@ \
	    --mutation ${mutation}

rwuio_${mutation}.mutant.test: rwuio_${mutation}.mutant.c rwuio_test.c \
    rwuio_setjmp.h rwuio_jump.o hostkern_kern.c hostkern.o hostkern.h \
    ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${RWUIO_DEFS} -c \
	    -o rwuio_${mutation}.mutant.o rwuio_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} -o $@ rwuio_test.c hostkern_kern.c \
	    rwuio_${mutation}.mutant.o rwuio_jump.o hostkern.o
.endfor

check-rwuio-mutants: ${RWUIO_MUTANTS:@mutation@rwuio_${mutation}.mutant.test@}
	@set -eu; for mutation in ${RWUIO_MUTANTS}; do \
		output=rwuio_$$mutation.mutant.out; \
		if ./rwuio_$$mutation.mutant.test >$$output 2>&1; then status=0; \
		else status=$$?; fi; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F "u.u_error == EFAULT && rw_calls == 0" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL rwuio $$mutation mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS rwuio $$mutation mutation rejected"; \
	done

rwuio_test_sanitized: rwuio_test.c rwuio_setjmp.h ${RWUIO_JUMP} \
    ${RWUIO_SRC} hostkern_kern.c hostkern.c hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${RWUIO_DEFS} ${KERNEL_SANITIZER_FLAGS} \
	    -c -o rwuio_kernel_sanitized.o ${RWUIO_SRC}
	${HOST_CC} ${HARNESS_CFLAGS} ${KERNEL_SANITIZER_FLAGS} \
	    -c -o rwuio_jump_sanitized.o rwuio_jump.c
	${HOST_CC} ${HARNESS_CFLAGS} ${KERNEL_SANITIZER_FLAGS} \
	    -c -o rwuio_hostkern_sanitized.o hostkern.c
	${HOST_CC} ${GATE_CFLAGS} ${KERNEL_SANITIZER_FLAGS} -o $@ \
	    rwuio_test.c hostkern_kern.c rwuio_kernel_sanitized.o \
	    rwuio_jump_sanitized.o rwuio_hostkern_sanitized.o

check-rwuio-sanitizer:
.if ${KERNEL_SANITIZER_OK} == "yes"
	@${MAKE} rwuio_test_sanitized
	ASAN_OPTIONS=detect_leaks=0:abort_on_error=1 UBSAN_OPTIONS=halt_on_error=1 \
	    ${TEST_EXECUTION} run kernel.rwuio.sanitized -- \
	    ./rwuio_test_sanitized
.else
	${TEST_EXECUTION} skip kernel.rwuio.sanitized \
	    "rwuio contracts: sanitizer runtime unavailable"
.endif

file_owner_descrip.o: ${FILE_OWNER_DESCRIP_SRC} ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${FILE_OWNER_CFLAGS} ${FILE_OWNER_RENAMES} -c -o $@ \
	    ${FILE_OWNER_DESCRIP_SRC}

file_owner_generic.o: ${FILE_OWNER_GENERIC_SRC} ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${FILE_OWNER_CFLAGS} ${FILE_OWNER_RENAMES} -c -o $@ \
	    ${FILE_OWNER_GENERIC_SRC}

file_owner_test: file_owner_test.c file_owner_descrip.o file_owner_generic.o \
    hostkern_kern.c hostkern.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${GATE_CFLAGS} ${FILE_OWNER_RENAMES} ${FILE_OWNER_LDFLAGS} -o $@ \
	    file_owner_test.c hostkern_kern.c file_owner_descrip.o \
	    file_owner_generic.o hostkern.o

file_owner_descrip32.o: ${FILE_OWNER_DESCRIP_SRC} ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${FILE_OWNER_CFLAGS} \
	    ${FILE_OWNER_RENAMES} ${ILP32} -c -o $@ \
	    ${FILE_OWNER_DESCRIP_SRC}

file_owner_generic32.o: ${FILE_OWNER_GENERIC_SRC} ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${FILE_OWNER_CFLAGS} \
	    ${FILE_OWNER_RENAMES} ${ILP32} -c -o $@ \
	    ${FILE_OWNER_GENERIC_SRC}

file_owner_test32: file_owner_test.c file_owner_descrip32.o \
    file_owner_generic32.o hostkern_kern.c hostkern32.o hostkern.h \
    ${MACHINE_STAMP}
	${HOST_CC} ${GATE_CFLAGS} ${FILE_OWNER_RENAMES} ${ILP32} \
	    -DHK_ILP32 ${FILE_OWNER_LDFLAGS} -o $@ file_owner_test.c \
	    hostkern_kern.c file_owner_descrip32.o file_owner_generic32.o \
	    hostkern32.o

# fdcloseexec() lives in kern_descrip.c; the fixture links that file alone.
# The mutant closes each descriptor before it empties the slot, the order
# exec_clear() once used.
exec_close_descrip32.o: ${FILE_OWNER_DESCRIP_SRC} ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${FILE_OWNER_CFLAGS} \
	    ${FILE_OWNER_RENAMES} ${ILP32} -c -o $@ ${FILE_OWNER_DESCRIP_SRC}

exec_close_test32: exec_close_test.c exec_close_descrip32.o \
    hostkern_kern.c hostkern32.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${GATE_CFLAGS} ${FILE_OWNER_RENAMES} ${ILP32} \
	    -DHK_ILP32 ${FILE_OWNER_LDFLAGS} -o $@ exec_close_test.c \
	    hostkern_kern.c exec_close_descrip32.o hostkern32.o

exec_close_detach.mutant.c: ${FILE_OWNER_DESCRIP_SRC}
	awk '/^        u\.u_(o|po)file\[cc\] = (NULL|0);$$/ { held = held $$0 "\n"; next } \
	    /^        \(void\) closef\(fp\);$$/ { print; printf "%s", held; next } \
	    { print }' ${FILE_OWNER_DESCRIP_SRC} >$@
	@if cmp -s ${FILE_OWNER_DESCRIP_SRC} $@; then \
		echo 'FAIL exec close mutation changed nothing' >&2; exit 1; \
	fi

exec_close_detach.mutant.test: exec_close_detach.mutant.c exec_close_test.c \
    hostkern_kern.c hostkern32.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${FILE_OWNER_CFLAGS} \
	    ${FILE_OWNER_RENAMES} ${ILP32} \
	    -c -o exec_close_detach.mutant.o exec_close_detach.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${FILE_OWNER_RENAMES} ${ILP32} \
	    -DHK_ILP32 ${FILE_OWNER_LDFLAGS} -o $@ exec_close_test.c \
	    hostkern_kern.c exec_close_detach.mutant.o hostkern32.o

check-exec-close-mutant: exec_close_detach.mutant.test
	@if ./exec_close_detach.mutant.test >exec_close_detach.mutant.out 2>&1; then \
		echo 'FAIL exec close mutant accepted' >&2; exit 1; \
	else status=$$?; fi; \
	if [ "$$status" -ne 1 ] || ! grep -F 'slot_still_held[slot] == 0' exec_close_detach.mutant.out >/dev/null; then \
		cat exec_close_detach.mutant.out >&2; exit 1; \
	fi; echo 'PASS exec close detach mutant rejected'

file_owner_test_sanitized: file_owner_test.c ${FILE_OWNER_DESCRIP_SRC} \
    ${FILE_OWNER_GENERIC_SRC} hostkern_kern.c hostkern.c hostkern.h \
    ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${FILE_OWNER_CFLAGS} ${FILE_OWNER_RENAMES} \
	    ${KERNEL_SANITIZER_FLAGS} -c -o file_owner_descrip_sanitized.o \
	    ${FILE_OWNER_DESCRIP_SRC}
	${HOST_CC} ${KERN_CFLAGS} ${FILE_OWNER_CFLAGS} ${FILE_OWNER_RENAMES} \
	    ${KERNEL_SANITIZER_FLAGS} -c -o file_owner_generic_sanitized.o \
	    ${FILE_OWNER_GENERIC_SRC}
	${HOST_CC} ${HARNESS_CFLAGS} ${KERNEL_SANITIZER_FLAGS} \
	    -c -o file_owner_hostkern_sanitized.o hostkern.c
	${HOST_CC} ${GATE_CFLAGS} ${FILE_OWNER_RENAMES} \
	    ${KERNEL_SANITIZER_FLAGS} ${FILE_OWNER_LDFLAGS} -o $@ \
	    file_owner_test.c hostkern_kern.c \
	    file_owner_descrip_sanitized.o file_owner_generic_sanitized.o \
	    file_owner_hostkern_sanitized.o

${FIONREAD_IOCTL_FUNCTION}: fionread_extract.py ${FIONREAD_GENERIC_SRC}
	${PYTHON} fionread_extract.py --function ioctl \
	    --source ${FIONREAD_GENERIC_SRC} --output $@

fionread_generic.o: ${FIONREAD_IOCTL_FUNCTION} ${MACHINE_STAMP}
	${HOST_CC} ${FIONREAD_C17_CFLAGS} ${FIONREAD_CFLAGS} \
	    ${FIONREAD_GENERIC_RENAMES} -c -o $@ ${FIONREAD_IOCTL_FUNCTION}

${FIONREAD_INODE_FUNCTION}: fionread_extract.py ${FIONREAD_INODE_SRC}
	${PYTHON} fionread_extract.py --function ino_ioctl \
	    --source ${FIONREAD_INODE_SRC} --output $@

${FIONREAD_BUILD_TARGETS}: ${FIONREAD_HEADER_DEPS}

fionread_inode.o: ${FIONREAD_INODE_FUNCTION} ${MACHINE_STAMP}
	${HOST_CC} ${FIONREAD_C17_CFLAGS} ${FIONREAD_CFLAGS} \
	    ${FIONREAD_INODE_RENAMES} -c -o $@ ${FIONREAD_INODE_FUNCTION}

fionread_test: fionread_test.c fionread_generic.o fionread_inode.o \
    hostkern_kern.c hostkern.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${GATE_CFLAGS} ${FIONREAD_DEFS} -Dioctl=fionread_ioctl \
	    ${FIONREAD_LDFLAGS} -o $@ fionread_test.c hostkern_kern.c \
	    fionread_generic.o fionread_inode.o hostkern.o

fionread_generic32.o: ${FIONREAD_IOCTL_FUNCTION} ${MACHINE_STAMP}
	${HOST_CC} ${FIONREAD_C17_CFLAGS} ${FIONREAD_CFLAGS} ${ILP32} \
	    ${FIONREAD_GENERIC_RENAMES} -c -o $@ ${FIONREAD_IOCTL_FUNCTION}

fionread_inode32.o: ${FIONREAD_INODE_FUNCTION} ${MACHINE_STAMP}
	${HOST_CC} ${FIONREAD_C17_CFLAGS} ${FIONREAD_CFLAGS} ${ILP32} \
	    ${FIONREAD_INODE_RENAMES} -c -o $@ ${FIONREAD_INODE_FUNCTION}

fionread_test32: fionread_test.c fionread_generic32.o fionread_inode32.o \
    hostkern_kern.c hostkern32.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${GATE_CFLAGS} ${ILP32} -DHK_ILP32 \
	    ${FIONREAD_DEFS} -Dioctl=fionread_ioctl ${FIONREAD_LDFLAGS} -o $@ \
	    fionread_test.c hostkern_kern.c fionread_generic32.o \
	    fionread_inode32.o hostkern32.o

fionread_test_sanitized: fionread_test.c ${FIONREAD_IOCTL_FUNCTION} \
    ${FIONREAD_INODE_FUNCTION} hostkern_kern.c hostkern.c hostkern.h \
    ${MACHINE_STAMP}
	${HOST_CC} ${FIONREAD_C17_CFLAGS} ${FIONREAD_CFLAGS} \
	    ${FIONREAD_GENERIC_RENAMES} ${KERNEL_SANITIZER_FLAGS} \
	    -c -o fionread_generic_sanitized.o ${FIONREAD_IOCTL_FUNCTION}
	${HOST_CC} ${FIONREAD_C17_CFLAGS} ${FIONREAD_CFLAGS} \
	    ${FIONREAD_INODE_RENAMES} ${KERNEL_SANITIZER_FLAGS} \
	    -c -o fionread_inode_sanitized.o ${FIONREAD_INODE_FUNCTION}
	${HOST_CC} ${HARNESS_CFLAGS} ${KERNEL_SANITIZER_FLAGS} \
	    -c -o fionread_hostkern_sanitized.o hostkern.c
	${HOST_CC} ${GATE_CFLAGS} ${FIONREAD_DEFS} -Dioctl=fionread_ioctl \
	    ${KERNEL_SANITIZER_FLAGS} ${FIONREAD_LDFLAGS} -o $@ \
	    fionread_test.c hostkern_kern.c fionread_generic_sanitized.o \
	    fionread_inode_sanitized.o fionread_hostkern_sanitized.o

check-fionread-sanitizer:
.if ${KERNEL_SANITIZER_OK} == "yes"
check-fionread-sanitizer: fionread_test_sanitized
	ASAN_OPTIONS=detect_leaks=0:abort_on_error=1 UBSAN_OPTIONS=halt_on_error=1 \
	    ${TEST_EXECUTION} run kernel.fionread.sanitized -- \
	    ./fionread_test_sanitized
.else
	${TEST_EXECUTION} skip kernel.fionread.sanitized \
	    "FIONREAD contracts: sanitizer runtime unavailable"
.endif

.for mutation in ${FIONREAD_MUTANTS}
fionread_${mutation}.mutant.c: fionread_mutate.py \
    ${FIONREAD_IOCTL_FUNCTION}
	${PYTHON} fionread_mutate.py --source ${FIONREAD_IOCTL_FUNCTION} \
	    --output $@ --mutation ${mutation}

fionread_${mutation}.mutant.test: fionread_${mutation}.mutant.c \
    fionread_test.c fionread_inode.o hostkern_kern.c hostkern.o hostkern.h \
    ${MACHINE_STAMP}
	${HOST_CC} ${FIONREAD_C17_CFLAGS} ${FIONREAD_CFLAGS} \
	    ${FIONREAD_GENERIC_RENAMES} -c \
	    -o fionread_${mutation}.mutant.o fionread_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${FIONREAD_DEFS} -Dioctl=fionread_ioctl \
	    ${FIONREAD_LDFLAGS} -o $@ fionread_test.c hostkern_kern.c \
	    fionread_${mutation}.mutant.o fionread_inode.o hostkern.o
.endfor

check-fionread-mutants: \
    ${FIONREAD_MUTANTS:@mutation@fionread_${mutation}.mutant.test@}
	@set -eu; for mutation in ${FIONREAD_MUTANTS}; do \
		output=fionread_$$mutation.mutant.out; \
		if ./fionread_$$mutation.mutant.test >$$output 2>&1; then \
			status=0; \
		else \
			status=$$?; \
		fi; \
		case $$mutation in \
		direct-user-pointer) expected='provider_data != unaligned' ;; \
		unconditional-publication) expected='u.u_error == EIO && provider_calls == 1' ;; \
		wrong-width) expected='copyout_bytes == sizeof(off_t)' ;; \
		unmasked-size) expected='provider_calls == 1 && provider_command == command' ;; \
		endpoint-span) expected='u.u_error == ENOTTY && provider_calls == 1' ;; \
		direct-input-pointer) expected='provider_data != unaligned' ;; \
		short-input-copy) expected='copyin_calls == 1 && copyin_bytes == cases[index].nbytes' ;; \
		masked-input-command) expected='provider_command == command && provider_data == argument' ;; \
		unconditional-inout-publication) expected='u.u_error == EINVAL && provider_calls == 1' ;; \
		omitted-inout-publication) expected='copyout_calls == 1 && copyout_bytes == sizeof requested' ;; \
			direct-output-pointer) expected='provider_data != unaligned' ;; \
			unconditional-output-publication) expected='u.u_error == EIO && provider_calls == 1' ;; \
			short-output-copy) expected='copyout_bytes == cases[index].nbytes' ;; \
			omitted-output-publication) expected='copyin_calls == 0 && copyout_calls == 1' ;; \
			corrupt-output-initialization) expected='(unsigned char)unaligned[byte_index] == 0' ;; \
			omitted-media-gone-case) expected='provider_data != unaligned' ;; \
			omitted-glyph-case) expected='provider_data != unaligned' ;; \
			omitted-lcdg-draw-cases) expected='provider_data != unaligned' ;; \
			omitted-lcdg-window-case) expected='provider_data != unaligned' ;; \
			omitted-lcdg-control-cases) expected='provider_data != unaligned' ;; \
			omitted-lcdg-info-case) expected='provider_data != unaligned' ;; \
			omitted-lcdg-tile-cases) expected='provider_data != unaligned' ;; \
			omitted-getkey-case) expected='provider_data != unaligned' ;; \
			omitted-keyevs-case) expected='provider_data != unaligned' ;; \
			omitted-lcdg-memory-cases) expected='provider_data != unaligned' ;; \
			omitted-waitline-case) expected='provider_data != unaligned' ;; \
			omitted-waitline-publication) expected='copyout_calls == 1 && copyout_bytes == sizeof answer' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || ! grep -F "$$expected" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL FIONREAD $$mutation mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS FIONREAD $$mutation mutation rejected"; \
	done

.for mutation in ${FILE_OWNER_UBSAN_MUTANTS}
file_owner_${mutation}.mutant.c: file_owner_mutate.py \
    ${FILE_OWNER_DESCRIP_SRC} ${FILE_OWNER_GENERIC_SRC}
	${PYTHON} file_owner_mutate.py \
	    --descriptor-source ${FILE_OWNER_DESCRIP_SRC} \
	    --generic-source ${FILE_OWNER_GENERIC_SRC} \
	    --output $@ --mutation ${mutation}

file_owner_${mutation}.mutant.test: file_owner_${mutation}.mutant.c \
    file_owner_test.c file_owner_test_sanitized hostkern_kern.c \
    hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${FILE_OWNER_CFLAGS} \
	    ${FILE_OWNER_RENAMES} ${KERNEL_SANITIZER_FLAGS} \
	    -c -o file_owner_${mutation}.mutant.o \
	    file_owner_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${FILE_OWNER_RENAMES} \
	    ${KERNEL_SANITIZER_FLAGS} ${FILE_OWNER_LDFLAGS} -o $@ \
	    file_owner_test.c hostkern_kern.c \
	    file_owner_${mutation}.mutant.o file_owner_generic_sanitized.o \
	    file_owner_hostkern_sanitized.o
.endfor

.for mutation in ${FILE_OWNER_DESCRIP_MUTANTS}
file_owner_${mutation}.mutant.c: file_owner_mutate.py \
    ${FILE_OWNER_DESCRIP_SRC} ${FILE_OWNER_GENERIC_SRC}
	${PYTHON} file_owner_mutate.py \
	    --descriptor-source ${FILE_OWNER_DESCRIP_SRC} \
	    --generic-source ${FILE_OWNER_GENERIC_SRC} \
	    --output $@ --mutation ${mutation}

file_owner_${mutation}.mutant.test: file_owner_${mutation}.mutant.c \
    file_owner_test.c file_owner_generic.o hostkern_kern.c hostkern.o \
    hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${FILE_OWNER_CFLAGS} \
	    ${FILE_OWNER_RENAMES} -c -o file_owner_${mutation}.mutant.o \
	    file_owner_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${FILE_OWNER_RENAMES} \
	    ${FILE_OWNER_LDFLAGS} -o $@ file_owner_test.c hostkern_kern.c \
	    file_owner_${mutation}.mutant.o file_owner_generic.o hostkern.o
.endfor

.for mutation in ${FILE_OWNER_GENERIC_MUTANTS}
file_owner_${mutation}.mutant.c: file_owner_mutate.py \
    ${FILE_OWNER_DESCRIP_SRC} ${FILE_OWNER_GENERIC_SRC}
	${PYTHON} file_owner_mutate.py \
	    --descriptor-source ${FILE_OWNER_DESCRIP_SRC} \
	    --generic-source ${FILE_OWNER_GENERIC_SRC} \
	    --output $@ --mutation ${mutation}

file_owner_${mutation}.mutant.test: file_owner_${mutation}.mutant.c \
    file_owner_test.c file_owner_descrip.o hostkern_kern.c hostkern.o \
    hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${FILE_OWNER_CFLAGS} \
	    ${FILE_OWNER_RENAMES} -c -o file_owner_${mutation}.mutant.o \
	    file_owner_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${FILE_OWNER_RENAMES} \
	    ${FILE_OWNER_LDFLAGS} -o $@ file_owner_test.c hostkern_kern.c \
	    file_owner_descrip.o file_owner_${mutation}.mutant.o hostkern.o
.endfor

check-file-owner-native-mutants: \
    ${FILE_OWNER_NATIVE_MUTANTS:@mutation@file_owner_${mutation}.mutant.test@}
	@set -eu; for mutation in ${FILE_OWNER_NATIVE_MUTANTS}; do \
		output=file_owner_$$mutation.mutant.out; \
		if ./file_owner_$$mutation.mutant.test >$$output 2>&1; then \
			status=0; \
		else \
			status=$$?; \
		fi; \
		case $$mutation in \
		unconditional-publication) expected='error == ENOTTY && result == 91 && driver_calls == 1' ;; \
		direct-user-pointer) expected='copyin_calls == 1 && copyout_calls == 0' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || ! grep -F "$$expected" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL file-owner $$mutation mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS file-owner $$mutation mutation rejected"; \
	done

check-file-owner-ubsan-mutant: check-file-owner-ubsan-oracle

check-file-owner-ubsan-oracle: file_owner_ubsan_mutant_check.sh \
    file_owner_ubsan_mutant_check_test.sh
	sh ./file_owner_ubsan_mutant_check_test.sh \
	    ${.CURDIR}/file_owner_ubsan_mutant_check.sh

check-file-owner-ubsan-mutant:
.if ${KERNEL_SANITIZER_OK} == "yes"
check-file-owner-ubsan-mutant: file_owner_unchecked-negation.mutant.test \
    file_owner_ubsan_mutant_check.sh
	${TEST_EXECUTION} run kernel.file-owner.ubsan-mutant -- \
	    sh ./file_owner_ubsan_mutant_check.sh \
	    ./file_owner_unchecked-negation.mutant.test
.else
	${TEST_EXECUTION} skip kernel.file-owner.ubsan-mutant \
	    "file-owner unchecked-negation mutation: sanitizer runtime unavailable"
.endif

check-file-owner-mutants: check-file-owner-native-mutants \
    check-file-owner-ubsan-mutant check-file-owner-linker-flags

check-file-owner-linker-flags: file_owner_linker_flags_test.sh
	@set -eu; \
	if sh ./file_owner_linker_flags_test.sh Darwin -Wl,--gc-sections \
	    >/dev/null 2>&1; then \
		echo "file-owner linker flags: accepted the Darwin negative control" >&2; \
		exit 1; \
	fi; \
	sh ./file_owner_linker_flags_test.sh Darwin -Wl,-dead_strip; \
	sh ./file_owner_linker_flags_test.sh Linux -Wl,--gc-sections; \
	darwin_flags=`env MAKEFLAGS= MFLAGS= ${MAKE:T} -V FILE_OWNER_LDFLAGS \
	    _HOST_OSNAME=Darwin MACHINE=${MACHINE:Q}`; \
	elf_flags=`env MAKEFLAGS= MFLAGS= ${MAKE:T} -V FILE_OWNER_LDFLAGS \
	    _HOST_OSNAME=Linux MACHINE=${MACHINE:Q}`; \
	sh ./file_owner_linker_flags_test.sh Darwin "$$darwin_flags"; \
	sh ./file_owner_linker_flags_test.sh Linux "$$elf_flags"; \
	echo "file-owner linker flag selection passed"

check-file-owner-sanitizer:
.if ${KERNEL_SANITIZER_OK} == "yes"
check-file-owner-sanitizer: file_owner_test_sanitized
	ASAN_OPTIONS=detect_leaks=0:abort_on_error=1 UBSAN_OPTIONS=halt_on_error=1 \
	    ${TEST_EXECUTION} run kernel.file-owner.sanitized -- \
	    ./file_owner_test_sanitized
.else
	${TEST_EXECUTION} skip kernel.file-owner.sanitized \
	    "file-owner contracts: sanitizer runtime unavailable"
.endif

.for mutation in ${FILE_STATUS_DESCRIP_MUTANTS}
file_status_${mutation}.mutant.c: file_status_mutate.py \
    ${FILE_OWNER_DESCRIP_SRC} ${FILE_OWNER_GENERIC_SRC}
	${PYTHON} file_status_mutate.py \
	    --descriptor-source ${FILE_OWNER_DESCRIP_SRC} \
	    --generic-source ${FILE_OWNER_GENERIC_SRC} \
	    --output $@ --mutation ${mutation}

file_status_${mutation}.mutant.test: file_status_${mutation}.mutant.c \
    file_owner_test.c file_owner_generic.o hostkern_kern.c hostkern.o \
    hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${FILE_OWNER_CFLAGS} \
	    ${FILE_OWNER_RENAMES} -c -o file_status_${mutation}.mutant.o \
	    file_status_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${FILE_OWNER_RENAMES} \
	    ${FILE_OWNER_LDFLAGS} -o $@ file_owner_test.c hostkern_kern.c \
	    file_status_${mutation}.mutant.o file_owner_generic.o hostkern.o
.endfor

.for mutation in ${FILE_STATUS_GENERIC_MUTANTS}
file_status_${mutation}.mutant.c: file_status_mutate.py \
    ${FILE_OWNER_DESCRIP_SRC} ${FILE_OWNER_GENERIC_SRC}
	${PYTHON} file_status_mutate.py \
	    --descriptor-source ${FILE_OWNER_DESCRIP_SRC} \
	    --generic-source ${FILE_OWNER_GENERIC_SRC} \
	    --output $@ --mutation ${mutation}

file_status_${mutation}.mutant.test: file_status_${mutation}.mutant.c \
    file_owner_test.c file_owner_descrip.o hostkern_kern.c hostkern.o \
    hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${FILE_OWNER_CFLAGS} \
	    ${FILE_OWNER_RENAMES} -c -o file_status_${mutation}.mutant.o \
	    file_status_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${FILE_OWNER_RENAMES} \
	    ${FILE_OWNER_LDFLAGS} -o $@ file_owner_test.c hostkern_kern.c \
	    file_owner_descrip.o file_status_${mutation}.mutant.o hostkern.o
.endfor

check-file-status-mutants: \
    ${FILE_STATUS_MUTANTS:@mutation@file_status_${mutation}.mutant.test@}
	@set -eu; for mutation in ${FILE_STATUS_MUTANTS}; do \
		output=file_status_$$mutation.mutant.out; \
		if ./file_status_$$mutation.mutant.test >$$output 2>&1; then \
			status=0; \
		else \
			status=$$?; \
		fi; \
		case $$mutation in \
		early-fset-publication) expected='driver_flags[0] == (FREAD | FWRITE)' ;; \
		early-setfl-publication) expected='driver_flags[0] == old_flags' ;; \
		zero-setfl-rollback) expected='driver_inputs[2] != 0' ;; \
		direct-status-pointer) expected='copyin_calls == 1 && driver_calls == 1' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || ! grep -F "$$expected" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL file-status $$mutation mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS file-status $$mutation mutation rejected"; \
	done

# The harness again at the narrower width, since every object in one binary
# has to agree.
hostkern32.o: hostkern.c hostkern.h
	${HOST_CC} ${HARNESS_CFLAGS} ${ILP32} -c -o $@ hostkern.c

# The reported hang and scheduling claims: sleep(), wakeup(), swtch(),
# sched(), the script exec, the text restore and release of swap and the audio
# write, extracted together and run against a modeled context switch and
# block device. Each mutant fails first at the check named here.
HANG_CLAIMS_MUTANTS=	script-locked interpreted-ignored band-guard \
    band-guard-moved moved-priorities restore-keeps-error nice-weight \
    release-unlocked floor-unweighted rank-ignores-nice nice-unsigned \
    body-read-ignored
HANG_CLAIMS_SRC=	${TOPSRC}/sys/kern/kern_synch.c \
    ${TOPSRC}/sys/kern/vm_sched.c ${TOPSRC}/sys/kern/ufs_bio.c \
    ${TOPSRC}/sys/kern/sys_inode.c ${TOPSRC}/sys/kern/exec_aout.c \
    ${TOPSRC}/sys/kern/kern_exec.c ${TOPSRC}/sys/kern/exec_script.c \
    ${TOPSRC}/sys/kern/exec_conf.c ${TOPSRC}/sys/kern/kern_sysctl.c \
    ${TOPSRC}/sys/arch/rp2040/dev/picopcm.c \
    ${TOPSRC}/sys/arch/rp2040/dev/picokbd.c ${TOPSRC}/sys/sys/proc.h
# Plain char is unsigned, as the ARM EABI has it.
HANG_CLAIMS_CFLAGS=	${KERN_CFLAGS} -funsigned-char -Wno-unused-parameter \
    -Wno-int-to-pointer-cast -Wno-pointer-to-int-cast
HANG_CLAIMS_DEPS=	hang_claims_test.c hang_claims_types.h hostkern.h \
    hostkern_kern.c hostkern32.o ${MACHINE_STAMP} \
    ${TOPSRC}/sys/arch/rp2040/dev/picopcm.h

hang_claims_functions.c: hang_claims_extract.py swap_ioctl_extract.py \
    ${HANG_CLAIMS_SRC}
	${PYTHON} hang_claims_extract.py --root ${TOPSRC} --output $@

hang_claims_test32: hang_claims_functions.c ${HANG_CLAIMS_DEPS}
	${HOST_CC} ${HANG_CLAIMS_CFLAGS} ${ILP32} -DHK_ILP32 \
	    -DHANG_CLAIMS_FUNCTIONS='"hang_claims_functions.c"' \
	    -o $@ hang_claims_test.c hostkern_kern.c hostkern32.o

.for mutation in ${HANG_CLAIMS_MUTANTS}
hang_claims_${mutation}.mutant.c: hang_claims_extract.py swap_ioctl_extract.py \
    ${HANG_CLAIMS_SRC}
	${PYTHON} hang_claims_extract.py --root ${TOPSRC} --output $@ \
	    --mutation ${mutation}

# The variable release-unlocked leaves unused stays declared.
hang_claims_${mutation}.mutant.test: hang_claims_${mutation}.mutant.c \
    ${HANG_CLAIMS_DEPS}
	${HOST_CC} -Ihang_claims_${mutation}.mutant.include \
	    ${HANG_CLAIMS_CFLAGS} -Wno-unused-variable ${ILP32} -DHK_ILP32 \
	    -DHANG_CLAIMS_FUNCTIONS='"hang_claims_${mutation}.mutant.c"' \
	    -o $@ hang_claims_test.c hostkern_kern.c hostkern32.o
.endfor

check-hang-claims-mutants: \
    ${HANG_CLAIMS_MUTANTS:@mutation@hang_claims_${mutation}.mutant.test@}
	@set -eu; for mutation in ${HANG_CLAIMS_MUTANTS}; do \
		output=hang_claims_$$mutation.mutant.out; \
		if ./hang_claims_$$mutation.mutant.test >$$output 2>&1; then \
			status=0; else status=$$?; fi; \
		case $$mutation in \
		script-locked) expected='a self-naming script sleeps on nothing' ;; \
		interpreted-ignored) expected='a script gets one interpreter level' ;; \
		band-guard) expected='sched swaps a napping audio writer out' ;; \
		band-guard-moved|moved-priorities) expected='the audio writer is dispatched before a buffer free-list waiter' ;; \
		restore-keeps-error) expected='a restore after a failed restore succeeds with no sleep between' ;; \
		nice-weight) expected='a p_nice 16 process comes in once p_time saturates' ;; \
		floor-unweighted) expected='a p_nice 4 process keeps its smaller share of the window' ;; \
		rank-ignores-nice) expected='the lower p_nice of two swapped-out candidates comes in' ;; \
		nice-unsigned) expected='a p_nice -20 process has a priority below PUSER' ;; \
		body-read-ignored) expected='a failed read of the text body fails the restore' ;; \
		release-unlocked) expected='two cross execs that both hold the new image sleep on each other' ;; \
		esac; \
		case $$mutation in \
		restore-keeps-error) also='sched spares a second process whose text read was good' ;; \
		nice-weight) also='a p_nice 20 process comes in once p_time saturates' ;; \
		*) also=$$expected ;; \
		esac; \
		first=$$(grep -m 1 'FAIL ' $$output || true); \
		case $$first in \
		*": $$expected") matched=1 ;; \
		*) matched=0 ;; \
		esac; \
		if [ "$$status" -ne 1 ] || [ "$$matched" -ne 1 ] || \
		    ! grep -qF -- ": $$also" $$output; then \
			cat $$output >&2; \
			echo "FAIL hang claims $$mutation mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS hang claims $$mutation mutation rejected"; \
	done

.PHONY: check-hang-claims-mutants

# prf_test.c includes ttycheckoutq() as sys/kern/tty.c defines it.
prf_ttycheckoutq.c: ${TTY_SRC}
	{ sed -n '/^enum .*TTMAXHIWAT/p' ${TTY_SRC}; echo int; \
	    sed -n '/^ttycheckoutq (/,/^}/p' ${TTY_SRC}; } > $@

prf_test: prf_test.c prf_ttycheckoutq.c ${PRF_SRC} hostkern_kern.c \
    hostkern32.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${PRF_KERN_CFLAGS} -c -o prf_kernel.o ${PRF_SRC}
	${HOST_CC} ${PRF_KERN_CFLAGS} -c -o prf_shim.o hostkern_kern.c
	${HOST_CC} ${PRF_GATE_CFLAGS} -o $@ \
	    prf_test.c prf_kernel.o prf_shim.o hostkern32.o

prf_log_test: prf_test.c prf_ttycheckoutq.c ${PRF_SRC} hostkern_kern.c \
    hostkern32.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${PRF_KERN_CFLAGS} -DLOG_ENABLED -c -o prf_log_kernel.o ${PRF_SRC}
	${HOST_CC} ${PRF_KERN_CFLAGS} -DLOG_ENABLED -c -o prf_log_shim.o hostkern_kern.c
	${HOST_CC} ${PRF_GATE_CFLAGS} -DLOG_ENABLED -o $@ \
	    prf_test.c prf_log_kernel.o prf_log_shim.o hostkern32.o

readlink_functions.c: readlink_extract.py ufs_topology_extract.py ${OPENAT_SYSCALL_SRC}
	${PYTHON} readlink_extract.py ${OPENAT_SYSCALL_SRC} $@

readlink_test: readlink_test.c readlink_functions.c hostkern32.o ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${OPENAT_CFLAGS} ${ILP32} \
	    -Dreadlink=kernel_readlink -Dnamei=readlink_namei -Diput=readlink_iput \
	    -c -o readlink_kernel.o readlink_functions.c
	${HOST_CC} ${GATE_CFLAGS} ${OPENAT_DEFS} ${ILP32} ${OPENAT_LDFLAGS} \
	    -o $@ readlink_test.c readlink_kernel.o hostkern32.o

check-readlink-mutant: readlink_test readlink_extract.py
	@set -eu; for mutation in type-result span-check; do \
		${PYTHON} readlink_extract.py ${OPENAT_SYSCALL_SRC} \
		    readlink.$$mutation.mutant.c --mutant $$mutation; \
		${HOST_CC} ${KERN_CFLAGS} ${OPENAT_CFLAGS} ${ILP32} \
		    -Dreadlink=kernel_readlink -Dnamei=readlink_namei \
		    -Diput=readlink_iput -c -o readlink.$$mutation.mutant.o \
		    readlink.$$mutation.mutant.c; \
		${HOST_CC} ${GATE_CFLAGS} ${OPENAT_DEFS} ${ILP32} \
		    ${OPENAT_LDFLAGS} -o readlink.$$mutation.mutant.test \
		    readlink_test.c readlink.$$mutation.mutant.o hostkern32.o; \
		if ./readlink.$$mutation.mutant.test \
		    >readlink.$$mutation.mutant.out 2>&1; then status=0; \
		else status=$$?; fi; \
		case $$mutation in \
		    type-result) expected='u.u_rval == 123' ;; \
		    span-check) expected='io_calls == 0' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F "$$expected" readlink.$$mutation.mutant.out >/dev/null; then \
			cat readlink.$$mutation.mutant.out >&2; \
			echo "FAIL readlink $$mutation mutant accepted" >&2; exit 1; \
		fi; \
		echo "PASS readlink $$mutation mutant rejected"; \
	done

check-prf-log-mutant: prf_log_test prf_mutate.py
	@set -eu; for mutation in log-replay-dropped uprintf-waits; do \
		${PYTHON} prf_mutate.py ${PRF_SRC} prf_$$mutation.mutant.c \
		    --mutation $$mutation; \
		${HOST_CC} ${PRF_KERN_CFLAGS} -DLOG_ENABLED -c \
		    -o prf_$$mutation.mutant.o prf_$$mutation.mutant.c; \
		${HOST_CC} ${PRF_GATE_CFLAGS} -DLOG_ENABLED \
		    -o prf_$$mutation.mutant.test prf_test.c \
		    prf_$$mutation.mutant.o prf_log_shim.o hostkern32.o; \
		case $$mutation in \
		log-replay-dropped) expected='hk_streq(console, "7 event")' ;; \
		uprintf-waits) expected='returned_without_sleep' ;; \
		esac; \
		output=prf_$$mutation.mutant.out; \
		if ./prf_$$mutation.mutant.test >$$output 2>&1; then status=0; \
		else status=$$?; fi; \
		first=$$(grep '^FAIL' $$output | head -1); \
		case $$first in *": $$expected") ;; *) status=0 ;; esac; \
		if [ "$$status" -ne 1 ]; then \
			cat $$output >&2; \
			echo "FAIL formatter $$mutation mutant: first failure '$$first'" >&2; \
			exit 1; \
		fi; \
		echo "PASS formatter $$mutation mutant rejected: $$expected"; \
	done

sigauth_test: sigauth_test.c ${SIGAUTH_SRC} hostkern_kern.c hostkern32.o \
    hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${ILP32} -Dexit=sigauth_exit -c -o sigauth_sig.o \
	    ${TOPSRC}/sys/kern/kern_sig.c
	${HOST_CC} ${CRED_KERN_CFLAGS} ${ILP32} -c -o sigauth_prot2.o \
	    ${TOPSRC}/sys/kern/kern_prot2.c
	${HOST_CC} ${KERN_CFLAGS} ${ILP32} -c -o sigauth_proc.o \
	    ${TOPSRC}/sys/kern/kern_proc.c
	${HOST_CC} ${KERN_CFLAGS} ${ILP32} -c -o sigauth_shim.o hostkern_kern.c
	${HOST_CC} ${GATE_CFLAGS} ${ILP32} -Dexit=sigauth_exit -o $@ sigauth_test.c \
	    sigauth_sig.o sigauth_prot2.o sigauth_proc.o sigauth_shim.o hostkern32.o

# The node's extent is a count of mapents, so the gate runs in both
# descriptor shapes: the sixteen-bit entries PICO configures and the wide
# entries STM32 uses, as rmap_test does.
sysctl_shim.o: hostkern_kern.c hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${ILP32} -c -o $@ hostkern_kern.c

#
# A process's user area is read through swap_with_buf_result(), so the gate
# links the real sys/kern/vm_swp.c and the linker drops the raw I/O routines
# beside it. The compact gate also builds the SwapRAM branch, as the PICO and
# PicoCalc kernels do; the wide gate reads every nonresident user area from
# the ring swap device, as PICO_UART does.
SYSCTL_COMPACT_DEFS=	${COMPACT_DEFS} -DSWAPRAM -DSINGLE_UFS_ROOT -DNMOUNT=1
SYSCTL_VMSWP_SRC=	${TOPSRC}/sys/kern/vm_swp.c
SYSCTL_VMSWP_CFLAGS=	${KERN_CFLAGS} ${ILP32} -ffunction-sections \
			-fdata-sections

sysctl_vmswp_compact.o: ${SYSCTL_VMSWP_SRC} hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${SYSCTL_VMSWP_CFLAGS} ${SYSCTL_COMPACT_DEFS} -c -o $@ \
	    ${SYSCTL_VMSWP_SRC}

sysctl_vmswp_wide.o: ${SYSCTL_VMSWP_SRC} hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${SYSCTL_VMSWP_CFLAGS} ${WIDE_DEFS} -c -o $@ \
	    ${SYSCTL_VMSWP_SRC}

sysctl_test_compact: sysctl_test.c ${SYSCTL_SRC} sysctl_shim.o hostkern32.o \
    sysctl_vmswp_compact.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${SYSCTL_COMPACT_DEFS} ${ILP32} \
	    -c -o sysctl_kernel_compact.o ${SYSCTL_SRC}
	${HOST_CC} ${GATE_CFLAGS} ${SYSCTL_COMPACT_DEFS} ${ILP32} \
	    ${SWAP_RING_IO_LDFLAGS} -o $@ sysctl_test.c \
	    sysctl_kernel_compact.o sysctl_vmswp_compact.o sysctl_shim.o \
	    hostkern32.o

sysctl_test_wide: sysctl_test.c ${SYSCTL_SRC} sysctl_shim.o hostkern32.o \
    sysctl_vmswp_wide.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${WIDE_DEFS} ${ILP32} \
	    -c -o sysctl_kernel_wide.o ${SYSCTL_SRC}
	${HOST_CC} ${GATE_CFLAGS} ${WIDE_DEFS} ${ILP32} \
	    ${SWAP_RING_IO_LDFLAGS} -o $@ sysctl_test.c \
	    sysctl_kernel_wide.o sysctl_vmswp_wide.o sysctl_shim.o hostkern32.o

# Each mutant removes one rule of the process path from a copy of
# kern_sysctl.c, and the compact gate has to fail on it. no_identity accepts
# a user-area block whatever image its u_procp names; no_recheck accepts a
# block after the process exited or its slot changed during the read;
# open_args gives every caller the argument prefix; drop_marked leaves out
# a process whose user area could not be read, as the raw-memory ps did;
# open_files gives every caller another user's descriptors; no_cwd drops
# the working-directory record; bare_pipe leaves a pipe without its inode;
# sum_from_rate fills VM_STATS's since-boot events from the last second's;
# unended_disk copies a disk name to the end of its field with no NUL;
# open_tables gives every caller the inode table, the file table and the
# console terminal; pipe_locks reads a pipe's lock counts from its select
# union; special_size reports a special file's size for its device.
SYSCTL_PROC_MUTANTS=	no_identity no_recheck open_args drop_marked \
			open_files no_cwd bare_pipe sum_from_rate unended_disk \
			open_tables pipe_locks special_size
SYSCTL_PROC_SED_no_identity=	s/if (up->u_procp != p)/if (0)/
SYSCTL_PROC_SED_no_recheck=	s/if (proc_changed(p, pid))/if (proc_changed(p, pid) < 0)/
SYSCTL_PROC_SED_open_args=	s/caller == kp->kp_ruid)/caller == kp->kp_ruid || kp->kp_size != 0)/
SYSCTL_PROC_SED_drop_marked=	s/kinfo_fill(p, &kp);/kinfo_fill(p, \&kp); if (kp.kp_error) continue;/
SYSCTL_PROC_SED_open_files=	s/caller != 0 && caller != p->p_uid/caller == (uid_t)-1 \&\& caller != p->p_uid/
SYSCTL_PROC_SED_no_cwd=	s/fd = KF_FD_CWD; fd < NOFILE/fd = 0; fd < NOFILE/
SYSCTL_PROC_SED_bare_pipe=	s/fp->f_type == DTYPE_PIPE)/0)/
SYSCTL_PROC_SED_sum_from_rate=	s/KINFO_VMEVENTS(vs.vs_sum, sum);/KINFO_VMEVENTS(vs.vs_sum, rate);/
SYSCTL_PROC_SED_unended_disk=	s/i < KI_DISKNAMESZ - 1 \&\& dk_name/i < KI_DISKNAMESZ \&\& dk_name/
SYSCTL_PROC_SED_open_tables=	s/if (u.u_procp->p_uid != 0)/if (u.u_procp->p_uid == (uid_t)-1)/
SYSCTL_PROC_SED_pipe_locks=	s/if (!(ip->i_flag \& IPIPE)) {/if (1) {/
SYSCTL_PROC_SED_special_size=	s/ki.ki_isize = ip->i_rdev;/ki.ki_isize = ip->i_size;/

check-sysctl-proc-mutants: sysctl_test_compact
.for mutation in ${SYSCTL_PROC_MUTANTS}
	@sed '${SYSCTL_PROC_SED_${mutation}}' ${SYSCTL_SRC} \
	    > sysctl_proc_${mutation}.mutant.c; \
	if cmp -s ${SYSCTL_SRC} sysctl_proc_${mutation}.mutant.c; then \
		echo "sysctl proc mutant ${mutation}: no source change" >&2; \
		exit 1; fi; \
	${HOST_CC} ${KERN_CFLAGS} ${SYSCTL_COMPACT_DEFS} ${ILP32} -c \
	    -o sysctl_proc_${mutation}.mutant.o \
	    sysctl_proc_${mutation}.mutant.c && \
	${HOST_CC} ${GATE_CFLAGS} ${SYSCTL_COMPACT_DEFS} ${ILP32} \
	    ${SWAP_RING_IO_LDFLAGS} -o sysctl_proc_${mutation}.mutant.test \
	    sysctl_test.c sysctl_proc_${mutation}.mutant.o \
	    sysctl_vmswp_compact.o sysctl_shim.o hostkern32.o || exit 1; \
	if ./sysctl_proc_${mutation}.mutant.test \
	    > sysctl_proc_${mutation}.mutant.out 2>&1; then \
		echo "sysctl proc mutant ${mutation}: SURVIVED" >&2; exit 1; fi; \
	echo "sysctl proc mutant ${mutation}: rejected"
.endfor

# The inode allocator in the three shapes the tree configures it in: the
# portable one, sys/arch/rp2040/compile/PICO's, and a DIAGNOSTIC kernel.
ialloc_test: ialloc_test.c ${IALLOC_SRC} hostkern_kern.c hostkern32.o \
    hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${ILP32} -c -o ialloc_kernel.o ${IALLOC_SRC}
	${HOST_CC} ${KERN_CFLAGS} ${ILP32} -c -o ialloc_shim.o hostkern_kern.c
	${HOST_CC} ${GATE_CFLAGS} ${ILP32} -o $@ ialloc_test.c \
	    ialloc_kernel.o ialloc_shim.o hostkern32.o

ialloc_test_pico: ialloc_test.c ${IALLOC_SRC} hostkern_kern.c hostkern32.o \
    hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${IALLOC_PICO_DEFS} ${ILP32} \
	    -c -o ialloc_kernel_pico.o ${IALLOC_SRC}
	${HOST_CC} ${KERN_CFLAGS} ${IALLOC_PICO_DEFS} ${ILP32} \
	    -c -o ialloc_shim_pico.o hostkern_kern.c
	${HOST_CC} ${GATE_CFLAGS} ${IALLOC_PICO_DEFS} ${ILP32} -o $@ \
	    ialloc_test.c ialloc_kernel_pico.o ialloc_shim_pico.o hostkern32.o

ialloc_test_diagnostic: ialloc_test.c ${IALLOC_SRC} hostkern_kern.c \
    hostkern32.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${IALLOC_DIAG_DEFS} ${ILP32} \
	    -c -o ialloc_kernel_diagnostic.o ${IALLOC_SRC}
	${HOST_CC} ${KERN_CFLAGS} ${ILP32} -c -o ialloc_shim.o hostkern_kern.c
	${HOST_CC} ${GATE_CFLAGS} ${IALLOC_DIAG_DEFS} ${ILP32} -o $@ \
	    ialloc_test.c ialloc_kernel_diagnostic.o ialloc_shim.o hostkern32.o

# The block allocator in the portable shape and in PICO's, which reaches the
# superblock through mount[0].
balloc_test: balloc_test.c ${BALLOC_SRC} hostkern_kern.c hostkern32.o \
    hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${BALLOC_RENAMES} ${ILP32} \
	    -c -o balloc_kernel.o ${BALLOC_SRC}
	${HOST_CC} ${KERN_CFLAGS} ${ILP32} -c -o balloc_shim.o hostkern_kern.c
	${HOST_CC} ${GATE_CFLAGS} ${BALLOC_RENAMES} ${ILP32} -o $@ \
	    balloc_test.c balloc_kernel.o balloc_shim.o hostkern32.o

balloc_test_pico: balloc_test.c ${BALLOC_SRC} hostkern_kern.c hostkern32.o \
    hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${BALLOC_PICO_DEFS} ${BALLOC_RENAMES} \
	    ${ILP32} -c -o balloc_kernel_pico.o ${BALLOC_SRC}
	${HOST_CC} ${KERN_CFLAGS} ${BALLOC_PICO_DEFS} ${ILP32} \
	    -c -o balloc_shim_pico.o hostkern_kern.c
	${HOST_CC} ${GATE_CFLAGS} ${BALLOC_PICO_DEFS} ${BALLOC_RENAMES} \
	    ${ILP32} -o $@ balloc_test.c balloc_kernel_pico.o \
	    balloc_shim_pico.o hostkern32.o

# Each mutant is one edit of ufs_alloc.c and must fail first at the assertion
# that names its property: a refusal that sleeps, a report for every refusal
# and one that misses the second after a report.
BALLOC_MUTANTS=	refusal-sleeps report-unthrottled report-skips-a-second
BALLOC_SED_refusal-sleeps= \
	s/^    u.u_error = ENOSPC;$$/    sleep((caddr_t)\&full_reported, PRIBIO);&/
BALLOC_SED_report-unthrottled=	s/if (full_reported != time.tv_sec)/if (1)/
BALLOC_SED_report-skips-a-second= \
	s/if (full_reported != time.tv_sec)/if (full_reported + 1 < time.tv_sec)/
BALLOC_FIRST_refusal-sleeps=	refused_without_sleep
BALLOC_FIRST_report-unthrottled=	one_report_inside_a_second
BALLOC_FIRST_report-skips-a-second=	next_second_reports_again

check-balloc-mutants: balloc_test
.for mutation in ${BALLOC_MUTANTS}
	@sed '${BALLOC_SED_${mutation}}' ${BALLOC_SRC} \
	    > balloc_${mutation}.mutant.c; \
	if cmp -s ${BALLOC_SRC} balloc_${mutation}.mutant.c; then \
		echo "balloc mutant ${mutation}: no source change" >&2; \
		exit 1; fi; \
	${HOST_CC} ${KERN_CFLAGS} ${BALLOC_RENAMES} ${ILP32} -c \
	    -o balloc_${mutation}.mutant.o balloc_${mutation}.mutant.c && \
	${HOST_CC} ${GATE_CFLAGS} ${BALLOC_RENAMES} ${ILP32} \
	    -o balloc_${mutation}.mutant.test balloc_test.c \
	    balloc_${mutation}.mutant.o balloc_shim.o hostkern32.o || exit 1; \
	if ./balloc_${mutation}.mutant.test \
	    > balloc_${mutation}.mutant.out 2>&1; then status=0; \
	else status=$$?; fi; \
	first=$$(grep '^FAIL' balloc_${mutation}.mutant.out | head -1); \
	case $$first in *": ${BALLOC_FIRST_${mutation}}") ;; *) status=0 ;; esac; \
	if [ "$$status" -ne 1 ]; then \
		cat balloc_${mutation}.mutant.out >&2; \
		echo "FAIL balloc ${mutation} mutant: first failure '$$first'" >&2; \
		exit 1; fi; \
	echo "PASS balloc ${mutation} mutant rejected: ${BALLOC_FIRST_${mutation}}"
.endfor

ufs_explicit_time_cred.o: ${UFS_EXPLICIT_TIME_CRED_SRC} ${MACHINE_STAMP}
	${HOST_CC} ${CRED_KERN_CFLAGS} ${UFS_EXPLICIT_TIME_DEFS} ${ILP32} \
	    ${UFS_EXPLICIT_TIME_CFLAGS} -c -o $@ ${UFS_EXPLICIT_TIME_CRED_SRC}

# itrunc() of ufs_inode.c writes the shortened inode before it frees a block.
# The kernel source compiles at the target's width in the PICO configuration
# with free() of ufs_alloc.c renamed, so the gate's event log sees each release;
# function sections let it link itrunc, indirtrunc and iupdat without the rest.
ITRUNC_ORDER_SRC=	${TOPSRC}/sys/kern/ufs_inode.c
ITRUNC_ORDER_DEFS=	${IALLOC_PICO_DEFS} -Dfree=itrunc_order_free
ITRUNC_ORDER_CFLAGS=	-ffunction-sections -fdata-sections
ITRUNC_ORDER_LDFLAGS=	-Wl,--gc-sections
ITRUNC_ORDER_MUTANTS=	inode-after-frees flags-not-marked inode-write-delayed \
			second-write-kept write-error-ignored \
			indirect-write-async indirect-error-ignored \
			indirect-not-requeued empty-returns-early \
			device-released

itrunc_order_test: itrunc_order_test.c ${ITRUNC_ORDER_SRC} hostkern32.o \
    hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${ITRUNC_ORDER_DEFS} ${ILP32} \
	    ${ITRUNC_ORDER_CFLAGS} -c -o itrunc_order_kernel.o ${ITRUNC_ORDER_SRC}
	${HOST_CC} ${GATE_CFLAGS} ${ITRUNC_ORDER_DEFS} ${ILP32} \
	    ${ITRUNC_ORDER_LDFLAGS} -o $@ itrunc_order_test.c \
	    itrunc_order_kernel.o hostkern32.o

.for mutation in ${ITRUNC_ORDER_MUTANTS}
itrunc_order_${mutation}.mutant.c: itrunc_order_mutate.py ${ITRUNC_ORDER_SRC}
	${PYTHON} itrunc_order_mutate.py --source ${ITRUNC_ORDER_SRC} \
	    --output $@ --mutation ${mutation}

itrunc_order_${mutation}.mutant.test: itrunc_order_${mutation}.mutant.c \
    itrunc_order_test.c hostkern32.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${ITRUNC_ORDER_DEFS} ${ILP32} \
	    ${ITRUNC_ORDER_CFLAGS} -c -o itrunc_order_${mutation}.mutant.o \
	    itrunc_order_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${ITRUNC_ORDER_DEFS} ${ILP32} \
	    ${ITRUNC_ORDER_LDFLAGS} -o $@ itrunc_order_test.c \
	    itrunc_order_${mutation}.mutant.o hostkern32.o
.endfor

# A mutant must fail through the gate's own verdict, not by a crash or a
# build error.
check-itrunc-order-mutants: \
    ${ITRUNC_ORDER_MUTANTS:@mutation@itrunc_order_${mutation}.mutant.test@}
	@set -eu; for mutation in ${ITRUNC_ORDER_MUTANTS}; do \
		output=itrunc_order_$$mutation.mutant.out; \
		if ./itrunc_order_$$mutation.mutant.test >$$output 2>&1; then \
			status=0; \
		else \
			status=$$?; \
		fi; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F "checks failed" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL itrunc order $$mutation mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS itrunc order $$mutation rejected"; \
	done

# The order in which a truncate releases and trims blocks, against the flash
# root's reset semantics: the production ufs_inode.c, ufs_alloc.c, ufs_bmap.c,
# ufs_bio.c, ufs_mount.c, ufs_subr.c and ufs_syscalls2.c at the target's width
# in the PICO configuration, over the production flash driver text and the vendored Dhara
# map (trim_flash.c), on an image the tree's fsutil makes. trim_order_test.c
# states the claims. FSUTIL names the fsutil binary; the root Makefile's
# check-trim-order passes it.
FSUTIL?=
TRIM_ORDER_SOURCES=	ufs_bio ufs_inode ufs_alloc ufs_bmap ufs_mount ufs_subr \
			ufs_syscalls2
TRIM_ORDER_DEFS=	${IALLOC_PICO_DEFS} -DTRIM_ON_FREE -Dfree=ufs_free \
			-include ${.CURDIR}/ufs_disk_checkpoint.h
TRIM_ORDER_CFLAGS=	-ffunction-sections -fdata-sections ${TRIM_ORDER_DEFS}
TRIM_ORDER_OBJECTS=	${TRIM_ORDER_SOURCES:@s@trim_order_${s}.o@}
TRIM_FLASH_MODEL=	${TOPSRC}/tests/rp2040/flash_checkpoint
TRIM_FLASH_SRC=		${TOPSRC}/sys/arch/rp2040/dev/flash.c
TRIM_FLASH_DHARA=	${TOPSRC}/sys/arch/rp2040/dhara
TRIM_FLASH_SHIM=	trim_flash_shim/sys
TRIM_FLASH_CFLAGS=	-std=c17 -O1 -g -Wall -Wextra -Werror ${ILP32} \
			-DFLASH_ROOT_FTL -DTRIM_ON_FREE -Itrim_flash_shim \
			-iquote ${TRIM_FLASH_MODEL} -iquote ${TOPSRC}/sys/sys \
			-I${TOPSRC}/sys/arch
TRIM_DHARA_OBJECTS=	trim_dhara_error.o trim_dhara_journal.o trim_dhara_map.o
TRIM_ORDER_LINK=	${TRIM_DHARA_OBJECTS} hostkern_kern.c hostkern32.o
TRIM_ORDER_KERNEL_MUTANTS=	inode-after-frees ufs_inode \
				inode-write-delayed ufs_inode \
				trim-after-chain ufs_alloc trim-skipped ufs_alloc \
				trim-error-dropped ufs_alloc async-trimmed ufs_alloc \
				trim-refusal-latched ufs_alloc \
				leave-async-unflushed ufs_mount \
				sync-clears-async ufs_subr unmount-clears-async ufs_mount
TRIM_ORDER_MUTANTS=	inode-after-frees inode-write-delayed \
			trim-after-chain trim-skipped trim-error-dropped \
			async-trimmed trim-refusal-latched \
			leave-async-unflushed sync-clears-async \
			unmount-clears-async map-trim-skipped

.for source in ${TRIM_ORDER_SOURCES}
trim_order_${source}.o: ${TOPSRC}/sys/kern/${source}.c ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${TRIM_ORDER_CFLAGS} ${ILP32} -c -o $@ \
	    ${TOPSRC}/sys/kern/${source}.c
.endfor

# The driver model takes the C library's <stdint.h> for the kernel's
# <sys/stdint.h> and the ioctl command encoding alone for <sys/ioctl.h>, as
# tests/rp2040/flash_checkpoint/check.sh arranges for its own build.
${TRIM_FLASH_SHIM}/ioctl.h: Makefile
	mkdir -p ${TRIM_FLASH_SHIM}
	echo '#include <stdint.h>' >${TRIM_FLASH_SHIM}/stdint.h
	{ echo '#define _IOC_(d, g, n, t) ((d) | ((sizeof(t) & 0xffffu) << 16) | ((g) << 8) | (n))'; \
	  echo '#define _IO(g, n) (0x20000000u | ((g) << 8) | (n))'; \
	  echo '#define _IOR(g, n, t) _IOC_(0x40000000u, g, n, t)'; \
	  echo '#define _IOW(g, n, t) _IOC_(0x80000000u, g, n, t)'; } >$@

trim_flash_driver.c: ${TRIM_FLASH_MODEL}/extract.py ${TRIM_FLASH_SRC}
	${PYTHON} ${TRIM_FLASH_MODEL}/extract.py --source ${TRIM_FLASH_SRC} \
	    --output $@

trim_flash.o: trim_flash.c trim_flash.h trim_flash_driver.c \
    ${TRIM_FLASH_MODEL}/flash_checkpoint_test.c ${TRIM_FLASH_SHIM}/ioctl.h
	${HOST_CC} ${TRIM_FLASH_CFLAGS} \
	    -DFLASH_CHECKPOINT_DRIVER='"${.OBJDIR}/trim_flash_driver.c"' \
	    -c -o $@ trim_flash.c

.for part in error journal map
trim_dhara_${part}.o: ${TRIM_FLASH_DHARA}/${part}.c
	${HOST_CC} ${TRIM_FLASH_CFLAGS} -c -o $@ ${TRIM_FLASH_DHARA}/${part}.c
.endfor

trim_order_test: trim_order_test.c trim_flash.h trim_flash.o \
    ${TRIM_ORDER_OBJECTS} ${TRIM_ORDER_LINK} hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${GATE_CFLAGS} ${TRIM_ORDER_DEFS} ${ILP32} -Wl,--gc-sections \
	    -o $@ trim_order_test.c ${TRIM_ORDER_OBJECTS} trim_flash.o \
	    ${TRIM_ORDER_LINK}

trim_order.img: Makefile
	@[ -n "${FSUTIL}" ] || { echo "FSUTIL is not set" >&2; exit 2; }
	rm -f $@
	FSUTIL_CLOCK=1700000000 ${FSUTIL} --new --size=988 $@ >/dev/null

# Each mutant replaces one object of one build of the gate.
.for mutation source in ${TRIM_ORDER_KERNEL_MUTANTS}
trim_order_${mutation}.mutant.c: trim_order_mutate.py itrunc_order_mutate.py \
    ${TOPSRC}/sys/kern/${source}.c
	${PYTHON} trim_order_mutate.py --root ${TOPSRC} --mutation ${mutation} \
	    --output $@

trim_order_${mutation}.mutant.test: trim_order_${mutation}.mutant.c \
    trim_order_test.c trim_flash.h trim_flash.o ${TRIM_ORDER_OBJECTS} \
    ${TRIM_ORDER_LINK} hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${TRIM_ORDER_CFLAGS} ${ILP32} -c -o \
	    trim_order_${mutation}.mutant.o trim_order_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${TRIM_ORDER_DEFS} ${ILP32} -Wl,--gc-sections \
	    -o $@ trim_order_test.c trim_order_${mutation}.mutant.o \
	    ${TRIM_ORDER_OBJECTS:Ntrim_order_${source}.o} trim_flash.o \
	    ${TRIM_ORDER_LINK}
.endfor

trim_order_map-trim-skipped.mutant.test: trim_order_mutate.py \
    itrunc_order_mutate.py ${TRIM_FLASH_SRC} trim_order_test.c \
    trim_flash.c trim_flash.o ${TRIM_ORDER_OBJECTS} ${TRIM_ORDER_LINK} \
    hostkern.h ${MACHINE_STAMP}
	${PYTHON} trim_order_mutate.py --root ${TOPSRC} \
	    --mutation map-trim-skipped --output trim_order_map-trim-skipped.mutant.c
	${PYTHON} ${TRIM_FLASH_MODEL}/extract.py \
	    --source trim_order_map-trim-skipped.mutant.c \
	    --output trim_order_map-trim-skipped.mutant.driver.c
	${HOST_CC} ${TRIM_FLASH_CFLAGS} -c -o trim_order_map-trim-skipped.mutant.o \
	    -DFLASH_CHECKPOINT_DRIVER='"${.OBJDIR}/trim_order_map-trim-skipped.mutant.driver.c"' \
	    trim_flash.c
	${HOST_CC} ${GATE_CFLAGS} ${TRIM_ORDER_DEFS} ${ILP32} -Wl,--gc-sections \
	    -o $@ trim_order_test.c ${TRIM_ORDER_OBJECTS} \
	    trim_order_map-trim-skipped.mutant.o ${TRIM_ORDER_LINK}

.if ${ILP32_OK} == "yes"
check-trim-order: trim_order_test trim_order.img \
    ${TRIM_ORDER_MUTANTS:@m@trim_order_${m}.mutant.test@}
	${TEST_EXECUTION} run kernel.trim-order.ilp32 -- ./trim_order_test trim_order.img
	@set -eu; for mutation in ${TRIM_ORDER_MUTANTS}; do \
		output=trim_order_$$mutation.mutant.out; \
		if ./trim_order_$$mutation.mutant.test trim_order.img \
		    >$$output 2>&1; then status=0; else status=$$?; fi; \
		${PYTHON} trim_order_mutate.py --mutation $$mutation \
		    --status $$status --judge $$output || \
		    { cat $$output >&2; exit 1; }; \
	done
.else
check-trim-order:
	${TEST_EXECUTION} skip kernel.trim-order.ilp32 "check-trim-order: ${HOST_CC} cannot compile and execute ILP32 binaries"
.endif

.PHONY: check-trim-order

ufs_explicit_time_test: ufs_explicit_time_test.c ${UFS_EXPLICIT_TIME_SRC} \
    ufs_explicit_time_cred.o hostkern32.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${UFS_EXPLICIT_TIME_DEFS} ${ILP32} \
	    ${UFS_EXPLICIT_TIME_CFLAGS} -c -o ufs_explicit_time_kernel.o \
	    ${UFS_EXPLICIT_TIME_SRC}
	${HOST_CC} ${GATE_CFLAGS} ${UFS_EXPLICIT_TIME_DEFS} ${ILP32} \
	    ${UFS_EXPLICIT_TIME_LDFLAGS} -o $@ ufs_explicit_time_test.c \
	    ufs_explicit_time_kernel.o ufs_explicit_time_cred.o hostkern32.o

futimes_kernel32.o: ${FUTIMES_SRC} ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${ILP32} ${FUTIMES_CFLAGS} \
	    ${FUTIMES_RENAMES} -c -o $@ \
	    ${FUTIMES_SRC}

futimes_test32: futimes_test.c futimes_kernel32.o hostkern32.o hostkern.h \
    ${MACHINE_STAMP}
	${HOST_CC} ${GATE_CFLAGS} ${ILP32} ${FUTIMES_RENAMES} \
	    ${FUTIMES_LDFLAGS} -o $@ \
	    futimes_test.c futimes_kernel32.o hostkern32.o

.for mutation in ${FUTIMES_MUTANTS}
futimes_${mutation}.mutant.c: futimes_mutate.py ${FUTIMES_SRC}
	${PYTHON} futimes_mutate.py --source ${FUTIMES_SRC} --output $@ \
	    --mutation ${mutation}

futimes_${mutation}.mutant.test: futimes_${mutation}.mutant.c \
    futimes_test.c hostkern32.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${ILP32} ${FUTIMES_CFLAGS} \
	    ${FUTIMES_RENAMES} -c -o futimes_${mutation}.mutant.o \
	    futimes_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${ILP32} ${FUTIMES_RENAMES} \
	    ${FUTIMES_LDFLAGS} -o $@ futimes_test.c \
	    futimes_${mutation}.mutant.o hostkern32.o
.endfor

openat_namei32.o: ${OPENAT_NAMEI_SRC} ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${OPENAT_CFLAGS} ${ILP32} -c -o $@ \
	    ${OPENAT_NAMEI_SRC}

openat_namei_multifs32.o: ${OPENAT_NAMEI_SRC} ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${OPENAT_MULTIFS_CFLAGS} ${ILP32} -c -o $@ \
	    ${OPENAT_NAMEI_SRC}

# The namei lookup gates take a symbolic link's block from the production
# bmap(), under a name of its own beside the gate's stub.
OPENAT_BMAP_SRC=	${TOPSRC}/sys/kern/ufs_bmap.c
OPENAT_BMAP_RENAMES=	-Dbmap=ufs_bmap_real -Dfree=ufs_free

openat_bmap32.o: ${OPENAT_BMAP_SRC} ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${OPENAT_CFLAGS} ${OPENAT_BMAP_RENAMES} \
	    ${ILP32} -c -o $@ ${OPENAT_BMAP_SRC}

openat_bmap_multifs32.o: ${OPENAT_BMAP_SRC} ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${OPENAT_MULTIFS_CFLAGS} \
	    ${OPENAT_BMAP_RENAMES} ${ILP32} -c -o $@ ${OPENAT_BMAP_SRC}

openat_vnops32.o: ${OPENAT_VNOPS_SRC} ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${OPENAT_CFLAGS} ${OPENAT_RENAMES} ${ILP32} \
	    -c -o $@ ${OPENAT_VNOPS_SRC}

openat_syscalls32.o: ${OPENAT_SYSCALL_SRC} ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${OPENAT_CFLAGS} ${OPENAT_SYSCALL_RENAMES} ${ILP32} \
	    -c -o $@ ${OPENAT_SYSCALL_SRC}

openat_namei_test32: openat_test.c openat_namei32.o openat_bmap32.o \
    hostkern32.o
	${HOST_CC} ${GATE_CFLAGS} ${OPENAT_DEFS} ${ILP32} \
	    -DOPENAT_NAMEI_CONTRACT ${OPENAT_LDFLAGS} -o $@ openat_test.c \
	    openat_namei32.o openat_bmap32.o hostkern32.o

openat_namei_multifs_test32: openat_test.c openat_namei_multifs32.o \
    openat_bmap_multifs32.o hostkern32.o
	${HOST_CC} ${GATE_CFLAGS} ${OPENAT_MULTIFS_DEFS} ${ILP32} \
	    -DOPENAT_NAMEI_CONTRACT ${OPENAT_LDFLAGS} -o $@ openat_test.c \
	    openat_namei_multifs32.o openat_bmap_multifs32.o hostkern32.o

openat_test32: openat_test.c openat_vnops32.o openat_syscalls32.o \
    ufs_namespace_kernel32.o hostkern32.o
	${HOST_CC} ${GATE_CFLAGS} ${OPENAT_DEFS} ${ILP32} \
	    ${OPENAT_LDFLAGS} -o $@ openat_test.c openat_vnops32.o \
	    openat_syscalls32.o ufs_namespace_kernel32.o hostkern32.o

check-openat-ilp32: openat_namei_test32 openat_namei_multifs_test32 \
    openat_test32
	${TEST_EXECUTION} run kernel.openat-namei.ilp32 -- ./openat_namei_test32
	${TEST_EXECUTION} run kernel.openat-namei-multifs.ilp32 -- \
	    ./openat_namei_multifs_test32
	${TEST_EXECUTION} run kernel.openat.ilp32 -- ./openat_test32

unlinkat_beneath_namei32.o: ${UNLINKAT_BENEATH_NAMEI_SRC} ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${UNLINKAT_BENEATH_CFLAGS} ${ILP32} \
	    -c -o $@ ${UNLINKAT_BENEATH_NAMEI_SRC}

unlinkat_beneath_functions.c: unlinkat_beneath_extract.py \
    ${UNLINKAT_BENEATH_SYSCALL_SRC}
	${PYTHON} unlinkat_beneath_extract.py \
	    --source ${UNLINKAT_BENEATH_SYSCALL_SRC} --output $@

unlinkat_beneath_syscalls32.o: unlinkat_beneath_functions.c ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${UNLINKAT_BENEATH_CFLAGS} ${ILP32} \
	    ${UNLINKAT_BENEATH_RENAMES} -c -o $@ \
	    unlinkat_beneath_functions.c

unlinkat_beneath_test32: unlinkat_beneath_test.c \
    unlinkat_beneath_namei32.o unlinkat_beneath_syscalls32.o hostkern32.o
	${HOST_CC} ${GATE_CFLAGS} ${OPENAT_MULTIFS_DEFS} ${ILP32} \
	    ${UNLINKAT_BENEATH_RENAMES} ${OPENAT_LDFLAGS} -o $@ \
	    unlinkat_beneath_test.c unlinkat_beneath_namei32.o \
	    unlinkat_beneath_syscalls32.o hostkern32.o

check-unlinkat-beneath-ilp32: unlinkat_beneath_test32
	${TEST_EXECUTION} run kernel.unlinkat-beneath.ilp32 -- \
	    ./unlinkat_beneath_test32

.for mutation in ${UNLINKAT_BENEATH_MUTANTS}
unlinkat_beneath_${mutation}.mutant.c: unlinkat_beneath_mutate.py \
    unlinkat_beneath_extract.py ${UNLINKAT_BENEATH_SYSCALL_SRC}
	${PYTHON} unlinkat_beneath_mutate.py \
	    --source ${UNLINKAT_BENEATH_SYSCALL_SRC} --output $@ \
	    --mutation ${mutation}

unlinkat_beneath_${mutation}.mutant.test: \
    unlinkat_beneath_${mutation}.mutant.c unlinkat_beneath_test.c \
    unlinkat_beneath_namei32.o hostkern32.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${UNLINKAT_BENEATH_CFLAGS} ${ILP32} \
	    ${UNLINKAT_BENEATH_RENAMES} -c -o \
	    unlinkat_beneath_${mutation}.mutant.o \
	    unlinkat_beneath_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${OPENAT_MULTIFS_DEFS} ${ILP32} \
	    ${UNLINKAT_BENEATH_RENAMES} ${OPENAT_LDFLAGS} -o $@ \
	    unlinkat_beneath_test.c unlinkat_beneath_namei32.o \
	    unlinkat_beneath_${mutation}.mutant.o hostkern32.o
.endfor

check-unlinkat-beneath-mutants: \
    ${UNLINKAT_BENEATH_MUTANTS:@mutation@unlinkat_beneath_${mutation}.mutant.test@}
	@set -eu; for mutation in ${UNLINKAT_BENEATH_MUTANTS}; do \
		output=unlinkat_beneath_$$mutation.mutant.out; \
		if ./unlinkat_beneath_$$mutation.mutant.test \
		    >$$output 2>&1; then \
			status=0; \
		else \
			status=$$?; \
		fi; \
		case $$mutation in \
		omit-namespace-acquisition) expected='namespace_is_owned()' ;; \
		release-before-removal) expected='namespace_is_owned()' ;; \
		skip-identity-comparison) expected='u.u_error == ESTALE' ;; \
		drop-expected-reference) expected='expected_inode.i_count == 1' ;; \
		decrement-on-write-error) expected='expected_inode.i_nlink == 2' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F "$$expected" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL unlinkat_beneath $$mutation mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS unlinkat_beneath $$mutation mutation rejected"; \
	done

publishat_beneath_functions.c: publishat_beneath_extract.py \
    unlinkat_beneath_extract.py ${PUBLISHAT_BENEATH_SYSCALL_SRC}
	${PYTHON} publishat_beneath_extract.py \
	    --source ${PUBLISHAT_BENEATH_SYSCALL_SRC} --output $@

publishat_beneath_syscalls32.o: publishat_beneath_functions.c \
    ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${PUBLISHAT_BENEATH_CFLAGS} ${ILP32} \
	    -c -o $@ publishat_beneath_functions.c

publishat_beneath_test32: publishat_beneath_test.c \
    publishat_beneath_syscalls32.o hostkern32.o
	${HOST_CC} ${GATE_CFLAGS} ${OPENAT_MULTIFS_DEFS} ${ILP32} \
	    ${OPENAT_LDFLAGS} -o $@ publishat_beneath_test.c \
	    publishat_beneath_syscalls32.o hostkern32.o

publishat_beneath_namei_test32: publishat_beneath_namei_test.c \
    unlinkat_beneath_namei32.o publishat_beneath_syscalls32.o hostkern32.o
	${HOST_CC} ${GATE_CFLAGS} ${OPENAT_MULTIFS_DEFS} ${ILP32} \
	    ${OPENAT_LDFLAGS} -o $@ publishat_beneath_namei_test.c \
	    unlinkat_beneath_namei32.o publishat_beneath_syscalls32.o \
	    hostkern32.o

check-publishat-beneath-ilp32: publishat_beneath_test32 \
    publishat_beneath_namei_test32
	${TEST_EXECUTION} run kernel.publishat-beneath.ilp32 -- \
	    ./publishat_beneath_test32
	${TEST_EXECUTION} run kernel.publishat-beneath-namei.ilp32 -- \
	    ./publishat_beneath_namei_test32

.for mutation in ${PUBLISHAT_BENEATH_MUTANTS}
publishat_beneath_${mutation}.mutant.c: publishat_beneath_mutate.py \
    publishat_beneath_extract.py unlinkat_beneath_extract.py \
    ${PUBLISHAT_BENEATH_SYSCALL_SRC}
	${PYTHON} publishat_beneath_mutate.py \
	    --source ${PUBLISHAT_BENEATH_SYSCALL_SRC} --output $@ \
	    --mutation ${mutation}

publishat_beneath_${mutation}.mutant.test: \
    publishat_beneath_${mutation}.mutant.c publishat_beneath_test.c \
    hostkern32.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${PUBLISHAT_BENEATH_CFLAGS} ${ILP32} \
	    -c -o publishat_beneath_${mutation}.mutant.o \
	    publishat_beneath_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${OPENAT_MULTIFS_DEFS} ${ILP32} \
	    ${OPENAT_LDFLAGS} -o $@ publishat_beneath_test.c \
	    publishat_beneath_${mutation}.mutant.o hostkern32.o
.endfor

.for mutation in ${PUBLISHAT_NAMEI_MUTANTS}
publishat_beneath_${mutation}.mutant.c: dirremove_mutate.py \
    ${UNLINKAT_BENEATH_NAMEI_SRC}
	${PYTHON} dirremove_mutate.py --source ${UNLINKAT_BENEATH_NAMEI_SRC} \
	    --output $@ --mutation ${mutation}

publishat_beneath_${mutation}.mutant.test: \
    publishat_beneath_${mutation}.mutant.c \
    publishat_beneath_namei_test.c publishat_beneath_syscalls32.o \
    hostkern32.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${PUBLISHAT_BENEATH_CFLAGS} ${ILP32} \
	    -c -o publishat_beneath_${mutation}.mutant.o \
	    publishat_beneath_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${OPENAT_MULTIFS_DEFS} ${ILP32} \
	    ${OPENAT_LDFLAGS} -o $@ publishat_beneath_namei_test.c \
	    publishat_beneath_${mutation}.mutant.o \
	    publishat_beneath_syscalls32.o hostkern32.o
.endfor

check-publishat-beneath-mutants: \
    ${PUBLISHAT_BENEATH_MUTANTS:@mutation@publishat_beneath_${mutation}.mutant.test@} \
    ${PUBLISHAT_NAMEI_MUTANTS:@mutation@publishat_beneath_${mutation}.mutant.test@}
	@set -eu; for mutation in ${PUBLISHAT_BENEATH_MUTANTS}; do \
		output=publishat_beneath_$$mutation.mutant.out; \
		if ./publishat_beneath_$$mutation.mutant.test \
		    >$$output 2>&1; then \
			status=0; \
		else \
			status=$$?; \
		fi; \
		case $$mutation in \
		discard-reserve-write-error) expected='u.u_error == EIO' ;; \
		skip-staged-identity) expected='u.u_error == ESTALE' ;; \
		skip-staged-sticky) expected='u.u_error == EPERM' ;; \
		skip-target-identity) expected='u.u_error == ESTALE' ;; \
		use-at-fdcwd) expected='root_descriptor == ROOT_DESCRIPTOR' ;; \
		release-before-publication) expected='namespace_owned == 1' ;; \
		skip-same-parent) expected='name_data->ni_pdir == &root_inode' ;; \
		publish-after-remove-error) expected='enter_calls == 0' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F "$$expected" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL publishat_beneath $$mutation mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS publishat_beneath $$mutation mutation rejected"; \
	done
	@set -eu; for mutation in ${PUBLISHAT_NAMEI_MUTANTS}; do \
		output=publishat_beneath_$$mutation.mutant.out; \
		if ./publishat_beneath_$$mutation.mutant.test \
		    >$$output 2>&1; then \
			status=0; \
		else \
			status=$$?; \
		fi; \
		case $$mutation in \
		discard-enter-write-error) expected='u.u_error == EIO' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F "$$expected" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL publishat_beneath $$mutation mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS publishat_beneath $$mutation mutation rejected"; \
	done

linkat_beneath_functions.c: linkat_beneath_extract.py \
    unlinkat_beneath_extract.py ${LINKAT_BENEATH_SYSCALL_SRC}
	${PYTHON} linkat_beneath_extract.py \
	    --source ${LINKAT_BENEATH_SYSCALL_SRC} --output $@

linkat_beneath_syscalls32.o: linkat_beneath_functions.c ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${LINKAT_BENEATH_CFLAGS} ${ILP32} \
	    -c -o $@ linkat_beneath_functions.c

linkat_beneath_test32: linkat_beneath_test.c linkat_beneath_syscalls32.o \
    hostkern32.o
	${HOST_CC} ${GATE_CFLAGS} ${OPENAT_MULTIFS_DEFS} ${ILP32} \
	    ${OPENAT_LDFLAGS} -o $@ linkat_beneath_test.c \
	    linkat_beneath_syscalls32.o hostkern32.o

check-linkat-beneath-ilp32: linkat_beneath_test32
	${TEST_EXECUTION} run kernel.linkat-beneath.ilp32 -- \
	    ./linkat_beneath_test32

.for mutation in ${LINKAT_BENEATH_MUTANTS}
linkat_beneath_${mutation}.mutant.c: linkat_beneath_mutate.py \
    linkat_beneath_extract.py unlinkat_beneath_extract.py \
    ${LINKAT_BENEATH_SYSCALL_SRC}
	${PYTHON} linkat_beneath_mutate.py \
	    --source ${LINKAT_BENEATH_SYSCALL_SRC} --output $@ \
	    --mutation ${mutation}

linkat_beneath_${mutation}.mutant.test: \
    linkat_beneath_${mutation}.mutant.c linkat_beneath_test.c \
    hostkern32.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${LINKAT_BENEATH_CFLAGS} ${ILP32} \
	    -c -o linkat_beneath_${mutation}.mutant.o \
	    linkat_beneath_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${OPENAT_MULTIFS_DEFS} ${ILP32} \
	    ${OPENAT_LDFLAGS} -o $@ linkat_beneath_test.c \
	    linkat_beneath_${mutation}.mutant.o hostkern32.o
.endfor

check-linkat-beneath-mutants: \
    ${LINKAT_BENEATH_MUTANTS:@mutation@linkat_beneath_${mutation}.mutant.test@}
	@set -eu; for mutation in ${LINKAT_BENEATH_MUTANTS}; do \
		output=linkat_beneath_$$mutation.mutant.out; \
		if ./linkat_beneath_$$mutation.mutant.test \
		    >$$output 2>&1; then \
			status=0; \
		else \
			status=$$?; \
		fi; \
		case $$mutation in \
		skip-source-identity) expected='u.u_error == ESTALE' ;; \
		use-at-fdcwd) expected='root_descriptor == ROOT_DESCRIPTOR' ;; \
		follow-source-symlink) expected='(name_data->ni_nameiop & FOLLOW) == 0' ;; \
		release-before-publication) expected='namespace_owned == 1' ;; \
		discard-reserve-write-error) expected='u.u_error == EIO' ;; \
		skip-rollback-decrement) expected='source_inode.i_nlink == 1' ;; \
		skip-target-exists) expected='u.u_error == EEXIST' ;; \
		skip-link-count-limit) expected='u.u_error == EMLINK' ;; \
		reject-append-parent) expected='u.u_error == 0' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F "$$expected" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL linkat_beneath $$mutation mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS linkat_beneath $$mutation mutation rejected"; \
	done

dirremove_kernel32.o: ${DIRREMOVE_SRC} ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${DIRREMOVE_CFLAGS} ${ILP32} -c -o $@ \
	    ${DIRREMOVE_SRC}

dirremove_test32: dirremove_test.c dirremove_kernel32.o hostkern32.o
	${HOST_CC} ${GATE_CFLAGS} ${OPENAT_DEFS} ${ILP32} \
	    ${OPENAT_LDFLAGS} -o $@ dirremove_test.c dirremove_kernel32.o \
	    hostkern32.o

check-dirremove-ilp32: dirremove_test32
	${TEST_EXECUTION} run kernel.dirremove.ilp32 -- ./dirremove_test32

.for mutation in ${DIRREMOVE_MUTANTS}
dirremove_${mutation}.mutant.c: dirremove_mutate.py ${DIRREMOVE_SRC}
	${PYTHON} dirremove_mutate.py --source ${DIRREMOVE_SRC} --output $@ \
	    --mutation ${mutation}

dirremove_${mutation}.mutant.test: dirremove_${mutation}.mutant.c \
    dirremove_test.c hostkern32.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${DIRREMOVE_CFLAGS} ${ILP32} -c -o \
	    dirremove_${mutation}.mutant.o dirremove_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${OPENAT_DEFS} ${ILP32} \
	    ${OPENAT_LDFLAGS} -o $@ dirremove_test.c \
	    dirremove_${mutation}.mutant.o hostkern32.o
.endfor

check-dirremove-mutants: \
    ${DIRREMOVE_MUTANTS:@mutation@dirremove_${mutation}.mutant.test@}
	@set -eu; for mutation in ${DIRREMOVE_MUTANTS}; do \
		output=dirremove_$$mutation.mutant.out; \
		if ./dirremove_$$mutation.mutant.test >$$output 2>&1; then \
			status=0; \
		else \
			status=$$?; \
		fi; \
		case $$mutation in \
		discard-first-write-error) expected='dirremove(&name) == 0' ;; \
		discard-coalesced-write-error) expected='u.u_error == EIO' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F "$$expected" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL dirremove $$mutation mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS dirremove $$mutation mutation rejected"; \
	done

ufs_namespace_kernel32.o: ${UFS_NAMESPACE_SRC} ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${UFS_NAMESPACE_CFLAGS} ${ILP32} -c -o $@ \
	    ${UFS_NAMESPACE_RENAMES} ${UFS_NAMESPACE_SRC}

ufs_namespace_test32: ufs_namespace_test.c ufs_namespace_kernel32.o \
    hostkern32.o
	${HOST_CC} ${GATE_CFLAGS} ${OPENAT_DEFS} ${ILP32} \
	    ${OPENAT_LDFLAGS} -o $@ ufs_namespace_test.c \
	    ufs_namespace_kernel32.o hostkern32.o

check-ufs-namespace-ilp32: ufs_namespace_test32
	${TEST_EXECUTION} run kernel.ufs-namespace.ilp32 -- \
	    ./ufs_namespace_test32

.for mutation in ${UFS_NAMESPACE_MUTANTS}
ufs_namespace_${mutation}.mutant.c: ufs_namespace_mutate.py \
    ${UFS_NAMESPACE_SRC}
	${PYTHON} ufs_namespace_mutate.py --source ${UFS_NAMESPACE_SRC} \
	    --output $@ --mutation ${mutation}

ufs_namespace_${mutation}.mutant.test: \
    ufs_namespace_${mutation}.mutant.c ufs_namespace_test.c hostkern32.o \
    hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${UFS_NAMESPACE_CFLAGS} \
	    ${UFS_NAMESPACE_RENAMES} ${ILP32} -c -o \
	    ufs_namespace_${mutation}.mutant.o \
	    ufs_namespace_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${OPENAT_DEFS} ${ILP32} \
	    ${OPENAT_LDFLAGS} -o $@ ufs_namespace_test.c \
	    ufs_namespace_${mutation}.mutant.o hostkern32.o
.endfor

check-ufs-namespace-mutants: \
    ${UFS_NAMESPACE_MUTANTS:@mutation@ufs_namespace_${mutation}.mutant.test@}
	@set -eu; for mutation in ${UFS_NAMESPACE_MUTANTS}; do \
		output=ufs_namespace_$$mutation.mutant.out; \
		if ./ufs_namespace_$$mutation.mutant.test >$$output 2>&1; then \
			status=0; \
		else \
			status=$$?; \
		fi; \
		case $$mutation in \
		omit-acquisition) expected='FAIL unexpected panic: K48' ;; \
		omit-wakeup) expected='wakeup_calls == 1' ;; \
		clear-on-interrupt) expected='sleep_calls == 2' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F "$$expected" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL UFS namespace $$mutation mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS UFS namespace $$mutation mutation rejected"; \
	done

ufs_topology_functions.c: ufs_topology_extract.py ${UFS_TOPOLOGY_SRC}
	${PYTHON} ufs_topology_extract.py --source ${UFS_TOPOLOGY_SRC} \
	    --output $@

ufs_topology_syscalls32.o: ufs_topology_functions.c ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${UFS_TOPOLOGY_CFLAGS} \
	    ${UFS_TOPOLOGY_RENAMES} ${ILP32} -c -o $@ \
	    ufs_topology_functions.c

ufs_topology_test32: ufs_topology_test.c ufs_topology_syscalls32.o \
    ufs_namespace_kernel32.o hostkern32.o
	${HOST_CC} ${GATE_CFLAGS} ${OPENAT_DEFS} ${ILP32} \
	    ${OPENAT_LDFLAGS} -o $@ ufs_topology_test.c \
	    ufs_topology_syscalls32.o ufs_namespace_kernel32.o hostkern32.o

check-ufs-topology-ilp32: ufs_topology_test32
	${TEST_EXECUTION} run kernel.ufs-topology.ilp32 -- ./ufs_topology_test32

.for mutation in ${UFS_TOPOLOGY_MUTANTS}
ufs_topology_${mutation}.mutant.c: ufs_topology_mutate.py \
    ufs_topology_extract.py ${UFS_TOPOLOGY_SRC}
	${PYTHON} ufs_topology_mutate.py --source ${UFS_TOPOLOGY_SRC} \
	    --output $@ --mutation ${mutation}

ufs_topology_${mutation}.mutant.test: \
    ufs_topology_${mutation}.mutant.c ufs_topology_test.c \
    ufs_namespace_kernel32.o hostkern32.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${UFS_TOPOLOGY_CFLAGS} \
	    ${UFS_TOPOLOGY_RENAMES} ${ILP32} -c -o \
	    ufs_topology_${mutation}.mutant.o \
	    ufs_topology_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${OPENAT_DEFS} ${ILP32} \
	    ${OPENAT_LDFLAGS} -o $@ ufs_topology_test.c \
	    ufs_topology_${mutation}.mutant.o ufs_namespace_kernel32.o \
	    hostkern32.o
.endfor

check-ufs-topology-mutants: \
    ${UFS_TOPOLOGY_MUTANTS:@mutation@ufs_topology_${mutation}.mutant.test@}
	@set -eu; for mutation in ${UFS_TOPOLOGY_MUTANTS}; do \
		output=ufs_topology_$$mutation.mutant.out; \
		if ./ufs_topology_$$mutation.mutant.test >$$output 2>&1; then \
			status=0; \
		else \
			status=$$?; \
		fi; \
		case $$mutation in \
		omit-rename-acquisition|release-before-source-lookup|\
		release-before-directory-checkpath) \
			expected='error == EINTR' ;; \
		allow-directory-link|allow-directory-unlink) \
			expected='u.u_error == EPERM' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F "$$expected" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL UFS topology $$mutation mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS UFS topology $$mutation mutation rejected"; \
	done

# Extracted routing code, then the sources and the gate. A mutated source
# replaces the production one for one build of the gate: a kernel source as
# its object, the extracted pieces through the include names the gate takes
# from the command line.
ufs_disk_conf_functions.c: ufs_disk_extract.py ${UFS_DISK_CONF_SRC}
	${PYTHON} ufs_disk_extract.py conf --source ${UFS_DISK_CONF_SRC} \
	    --output $@

ufs_disk_stm32_unit_functions.c: ufs_disk_extract.py ${UFS_DISK_STM32_SRC}
	${PYTHON} ufs_disk_extract.py unit --source ${UFS_DISK_STM32_SRC} \
	    --output $@

ufs_disk_flash_functions.c: ufs_disk_extract.py ${UFS_DISK_FLASH_SRC} \
    ${UFS_DISK_FLASH_HDR}
	${PYTHON} ufs_disk_extract.py flash --source ${UFS_DISK_FLASH_SRC} \
	    --header ${UFS_DISK_FLASH_HDR} --output $@

.for source in ${UFS_DISK_SOURCES}
ufs_disk_${source}.o: ${TOPSRC}/sys/kern/${source}.c ${MACHINE_STAMP} \
    ${TOPSRC}/sys/sys/inode.h ${TOPSRC}/sys/sys/buf.h \
    ${TOPSRC}/sys/sys/mount.h ufs_disk_checkpoint.h Makefile
	${HOST_CC} ${KERN_CFLAGS} ${UFS_DISK_CFLAGS} \
	    ${UFS_DISK_FLAGS_${source}} ${ILP32} -c -o $@ \
	    ${TOPSRC}/sys/kern/${source}.c
.endfor

# The same sources under DIAGNOSTIC, where inode_hold() records the process
# that locks an inode.
.for source in ${UFS_DISK_SOURCES}
ufs_disk_diagnostic_${source}.o: ${TOPSRC}/sys/kern/${source}.c ${MACHINE_STAMP} \
    ${TOPSRC}/sys/sys/inode.h ${TOPSRC}/sys/sys/buf.h \
    ${TOPSRC}/sys/sys/mount.h ufs_disk_checkpoint.h Makefile
	${HOST_CC} ${KERN_CFLAGS} ${UFS_DISK_CFLAGS} -DDIAGNOSTIC \
	    ${UFS_DISK_FLAGS_${source}} ${ILP32} -c -o $@ \
	    ${TOPSRC}/sys/kern/${source}.c
.endfor

ufs_disk_schedule.o: ufs_disk_schedule.c ufs_disk_schedule.h
	${HOST_CC} -std=c17 -Wall -Wextra -Werror ${ILP32} -c -o $@ \
	    ufs_disk_schedule.c

UFS_DISK_LINK=	hostkern_kern.c hostkern32.o ufs_disk_schedule.o

ufs_disk_scheduler-budget-failure-hidden.mutant.c: ufs_disk_mutate.py \
    ufs_disk_schedule.c
	${PYTHON} ufs_disk_mutate.py --source ufs_disk_schedule.c \
	    --output $@ --mutation scheduler-budget-failure-hidden

ufs_disk_scheduler-budget-failure-hidden.mutant.test: \
    ufs_disk_scheduler-budget-failure-hidden.mutant.c ufs_disk_test.c \
    ${UFS_DISK_OBJECTS} ufs_disk_conf_functions.c ufs_disk_flash_functions.c \
    ${UFS_DISK_LINK} ufs_disk_schedule.h ufs_disk_checkpoint.h
	${HOST_CC} -std=c17 -Wall -Wextra -Werror ${ILP32} -c -o \
	    ufs_disk_scheduler-budget-failure-hidden.mutant.o \
	    ufs_disk_scheduler-budget-failure-hidden.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${UFS_DISK_DEFS} ${ILP32} \
	    ${OPENAT_LDFLAGS} -o $@ ufs_disk_test.c \
	    ${UFS_DISK_OBJECTS} ufs_disk_scheduler-budget-failure-hidden.mutant.o \
	    ${UFS_DISK_LINK:Nufs_disk_schedule.o}

ufs_disk_test: ufs_disk_test.c ${UFS_DISK_OBJECTS} \
    ufs_disk_conf_functions.c ufs_disk_flash_functions.c \
    ${UFS_DISK_LINK} hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${GATE_CFLAGS} ${UFS_DISK_DEFS} ${ILP32} \
	    ${OPENAT_LDFLAGS} -o $@ ufs_disk_test.c ${UFS_DISK_OBJECTS} \
	    ${UFS_DISK_LINK}

ufs_disk_test_diagnostic: ufs_disk_test.c ${UFS_DISK_DIAG_OBJECTS} \
    ufs_disk_conf_functions.c ufs_disk_flash_functions.c \
    ${UFS_DISK_LINK} hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${GATE_CFLAGS} ${UFS_DISK_DEFS} -DDIAGNOSTIC ${ILP32} \
	    ${OPENAT_LDFLAGS} -o $@ ufs_disk_test.c ${UFS_DISK_DIAG_OBJECTS} \
	    ${UFS_DISK_LINK}

check-ufs-disk-ilp32: ufs_disk_test ufs_disk_test_diagnostic
	${TEST_EXECUTION} run kernel.ufs-disk.ilp32 -- ./ufs_disk_test
	${TEST_EXECUTION} run kernel.ufs-disk-diagnostic.ilp32 -- ./ufs_disk_test_diagnostic

.for mutation in ${UFS_DISK_MOUNT_MUTANTS}
ufs_disk_mount_${mutation}.mutant.c: ufs_disk_mutate.py \
    ${TOPSRC}/sys/kern/ufs_mount.c
	${PYTHON} ufs_disk_mutate.py --source ${TOPSRC}/sys/kern/ufs_mount.c \
	    --output $@ --mutation ${mutation}

ufs_disk_mount_${mutation}.mutant.test: ufs_disk_mount_${mutation}.mutant.c \
    ufs_disk_test.c ${UFS_DISK_OBJECTS} ufs_disk_conf_functions.c \
    ufs_disk_flash_functions.c ${UFS_DISK_LINK} hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${UFS_DISK_CFLAGS} ${ILP32} -c -o \
	    ufs_disk_mount_${mutation}.mutant.o \
	    ufs_disk_mount_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${UFS_DISK_DEFS} ${ILP32} \
	    ${OPENAT_LDFLAGS} -o $@ ufs_disk_test.c \
	    ufs_disk_mount_${mutation}.mutant.o \
	    ${UFS_DISK_OBJECTS:Nufs_disk_ufs_mount.o} ${UFS_DISK_LINK}
.endfor

.for mutation in ${UFS_DISK_SUBR_MUTANTS}
ufs_disk_subr_${mutation}.mutant.c: ufs_disk_mutate.py \
    ${TOPSRC}/sys/kern/ufs_subr.c
	${PYTHON} ufs_disk_mutate.py --source ${TOPSRC}/sys/kern/ufs_subr.c \
	    --output $@ --mutation ${mutation}

ufs_disk_subr_${mutation}.mutant.test: ufs_disk_subr_${mutation}.mutant.c \
    ufs_disk_test.c ${UFS_DISK_OBJECTS} ufs_disk_conf_functions.c \
    ufs_disk_flash_functions.c ${UFS_DISK_LINK} hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${UFS_DISK_CFLAGS} ${ILP32} -c -o \
	    ufs_disk_subr_${mutation}.mutant.o ufs_disk_subr_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${UFS_DISK_DEFS} ${ILP32} \
	    ${OPENAT_LDFLAGS} -o $@ ufs_disk_test.c \
	    ufs_disk_subr_${mutation}.mutant.o \
	    ${UFS_DISK_OBJECTS:Nufs_disk_ufs_subr.o} ${UFS_DISK_LINK}
.endfor

.for mutation source in ${UFS_DISK_EXTRA_MUTANTS}
ufs_disk_${source}_${mutation}.mutant.c: ufs_disk_mutate.py \
    ${TOPSRC}/sys/kern/${source}.c
	${PYTHON} ufs_disk_mutate.py --source ${TOPSRC}/sys/kern/${source}.c \
	    --output $@ --mutation ${mutation}

ufs_disk_${source}_${mutation}.mutant.test: ufs_disk_${source}_${mutation}.mutant.c \
    ufs_disk_test.c ${UFS_DISK_OBJECTS} ufs_disk_conf_functions.c \
    ufs_disk_flash_functions.c ${UFS_DISK_LINK} hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${UFS_DISK_CFLAGS} \
	    ${UFS_DISK_FLAGS_${source}} ${ILP32} -c -o \
	    ufs_disk_${source}_${mutation}.mutant.o ufs_disk_${source}_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${UFS_DISK_DEFS} ${ILP32} \
	    ${OPENAT_LDFLAGS} -o $@ ufs_disk_test.c \
	    ufs_disk_${source}_${mutation}.mutant.o \
	    ${UFS_DISK_OBJECTS:Nufs_disk_${source}.o} ${UFS_DISK_LINK}
UFS_DISK_EXTRA_TESTS+= ufs_disk_${source}_${mutation}.mutant.test
.endfor

.for mutation in ${UFS_DISK_FIO_MUTANTS}
ufs_disk_fio_${mutation}.mutant.c: ufs_disk_mutate.py \
    ${TOPSRC}/sys/kern/ufs_fio.c
	${PYTHON} ufs_disk_mutate.py --source ${TOPSRC}/sys/kern/ufs_fio.c \
	    --output $@ --mutation ${mutation}

ufs_disk_fio_${mutation}.mutant.test: ufs_disk_fio_${mutation}.mutant.c \
    ufs_disk_test.c ${UFS_DISK_OBJECTS} ufs_disk_conf_functions.c \
    ufs_disk_flash_functions.c ${UFS_DISK_LINK} hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${UFS_DISK_CFLAGS} ${ILP32} -c -o \
	    ufs_disk_fio_${mutation}.mutant.o \
	    ufs_disk_fio_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${UFS_DISK_DEFS} ${ILP32} \
	    ${OPENAT_LDFLAGS} -o $@ ufs_disk_test.c \
	    ufs_disk_fio_${mutation}.mutant.o \
	    ${UFS_DISK_OBJECTS:Nufs_disk_ufs_fio.o} ${UFS_DISK_LINK}
.endfor

.for mutation in ${UFS_DISK_CONF_MUTANTS}
ufs_disk_conf_${mutation}.mutant.c: ufs_disk_mutate.py ${UFS_DISK_CONF_SRC}
	${PYTHON} ufs_disk_mutate.py --source ${UFS_DISK_CONF_SRC} \
	    --output $@ --mutation ${mutation}

ufs_disk_conf_${mutation}.mutant.functions.c: ufs_disk_extract.py \
    ufs_disk_conf_${mutation}.mutant.c
	${PYTHON} ufs_disk_extract.py conf \
	    --source ufs_disk_conf_${mutation}.mutant.c --output $@

ufs_disk_conf_${mutation}.mutant.test: \
    ufs_disk_conf_${mutation}.mutant.functions.c \
    ufs_disk_test.c ${UFS_DISK_OBJECTS} ufs_disk_flash_functions.c \
    ${UFS_DISK_LINK} hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${GATE_CFLAGS} ${UFS_DISK_DEFS} ${ILP32} \
	    -DUFS_DISK_CONF_INCLUDE='"ufs_disk_conf_${mutation}.mutant.functions.c"' \
	    ${OPENAT_LDFLAGS} -o $@ ufs_disk_test.c ${UFS_DISK_OBJECTS} \
	    ${UFS_DISK_LINK}
.endfor

.for mutation in ${UFS_DISK_FLASH_MUTANTS}
ufs_disk_flash_${mutation}.mutant.c: ufs_disk_mutate.py ${UFS_DISK_FLASH_SRC}
	${PYTHON} ufs_disk_mutate.py --source ${UFS_DISK_FLASH_SRC} \
	    --output $@ --mutation ${mutation}

ufs_disk_flash_${mutation}.mutant.functions.c: ufs_disk_extract.py \
    ufs_disk_flash_${mutation}.mutant.c ${UFS_DISK_FLASH_HDR}
	${PYTHON} ufs_disk_extract.py flash \
	    --source ufs_disk_flash_${mutation}.mutant.c \
	    --header ${UFS_DISK_FLASH_HDR} --output $@

ufs_disk_flash_${mutation}.mutant.test: \
    ufs_disk_flash_${mutation}.mutant.functions.c \
    ufs_disk_test.c ${UFS_DISK_OBJECTS} ufs_disk_conf_functions.c \
    ${UFS_DISK_LINK} hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${GATE_CFLAGS} ${UFS_DISK_DEFS} ${ILP32} \
	    -DUFS_DISK_FLASH_INCLUDE='"ufs_disk_flash_${mutation}.mutant.functions.c"' \
	    ${OPENAT_LDFLAGS} -o $@ ufs_disk_test.c ${UFS_DISK_OBJECTS} \
	    ${UFS_DISK_LINK}
.endfor

ufs_disk_stm32_unit.mutant.c: ufs_disk_mutate.py ${UFS_DISK_STM32_SRC}
	${PYTHON} ufs_disk_mutate.py --source ${UFS_DISK_STM32_SRC} \
	    --output $@ --mutation device-stm32-unit-guard-exact-only

ufs_disk_stm32_unit.mutant.functions.c: ufs_disk_extract.py \
    ufs_disk_stm32_unit.mutant.c
	${PYTHON} ufs_disk_extract.py unit --source ufs_disk_stm32_unit.mutant.c \
	    --output $@

ufs_disk_stm32_unit.mutant.test: ufs_disk_stm32_unit.mutant.functions.c \
    ufs_disk_test.c ${UFS_DISK_OBJECTS} ufs_disk_conf_functions.c \
    ufs_disk_flash_functions.c ${UFS_DISK_LINK} hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${GATE_CFLAGS} ${UFS_DISK_DEFS} ${ILP32} \
	    -DUFS_DISK_STM32_INCLUDE='"ufs_disk_stm32_unit.mutant.functions.c"' \
	    ${OPENAT_LDFLAGS} -o $@ ufs_disk_test.c ${UFS_DISK_OBJECTS} \
	    ${UFS_DISK_LINK}

UFS_DISK_MUTANT_TESTS=	\
    ufs_disk_scheduler-budget-failure-hidden.mutant.test \
    ufs_disk_stm32_unit.mutant.test \
    ${UFS_DISK_MOUNT_MUTANTS:@m@ufs_disk_mount_${m}.mutant.test@} \
    ${UFS_DISK_FIO_MUTANTS:@m@ufs_disk_fio_${m}.mutant.test@} \
    ${UFS_DISK_SUBR_MUTANTS:@m@ufs_disk_subr_${m}.mutant.test@} \
    ${UFS_DISK_EXTRA_TESTS} \
    ${UFS_DISK_CONF_MUTANTS:@m@ufs_disk_conf_${m}.mutant.test@} \
    ${UFS_DISK_FLASH_MUTANTS:@m@ufs_disk_flash_${m}.mutant.test@}

.for mutation source expected in ${UFS_DISK_DIAG_MUTANTS}
ufs_disk_${mutation}.mutant.c: ufs_disk_mutate.py ${TOPSRC}/sys/kern/${source}.c
	${PYTHON} ufs_disk_mutate.py --source ${TOPSRC}/sys/kern/${source}.c \
	    --output $@ --mutation ${mutation}

ufs_disk_${mutation}.mutant.test: ufs_disk_${mutation}.mutant.c \
    ufs_disk_test.c ${UFS_DISK_DIAG_OBJECTS} ufs_disk_conf_functions.c \
    ufs_disk_flash_functions.c ${UFS_DISK_LINK} hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${UFS_DISK_CFLAGS} -DDIAGNOSTIC \
	    ${UFS_DISK_FLAGS_${source}} ${ILP32} -c -o \
	    ufs_disk_${mutation}.mutant.o ufs_disk_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${UFS_DISK_DEFS} -DDIAGNOSTIC ${ILP32} \
	    ${OPENAT_LDFLAGS} -o $@ ufs_disk_test.c \
	    ufs_disk_${mutation}.mutant.o \
	    ${UFS_DISK_DIAG_OBJECTS:Nufs_disk_diagnostic_${source}.o} ${UFS_DISK_LINK}

UFS_DISK_DIAG_TESTS+= ufs_disk_${mutation}.mutant.test
UFS_DISK_DIAG_FIRST+= ufs_disk_${mutation}.mutant:${expected}
.endfor

ufs_disk_test ufs_disk_test_diagnostic ${UFS_DISK_MUTANT_TESTS} \
    ${UFS_DISK_DIAG_TESTS}: ufs_disk_stm32_unit_functions.c

# A mutant must fail through the gate's own verdict, not by a crash, a hang
# or a build error: the gate exits 1 after naming the failed checks.
check-ufs-disk-mutants: ${UFS_DISK_MUTANT_TESTS} ${UFS_DISK_DIAG_TESTS}
	@set -eu; for test in ${UFS_DISK_MUTANT_TESTS}; do \
		output=$${test%.test}.out; \
		if ./$$test >$$output 2>&1; then status=0; \
		else status=$$?; fi; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F "checks failed" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL ufs disk $$test mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS ufs disk $$test rejected"; \
	done
	@set -eu; for entry in ${UFS_DISK_DIAG_FIRST}; do \
		name=$${entry%:*}; expected=$${entry##*:}; \
		if ./$$name.test >$$name.out 2>&1; then status=0; \
		else status=$$?; fi; \
		if [ "$$status" -ne 1 ] || ! grep '^FAIL' $$name.out | head -1 | \
		    grep ": $$expected$$" >/dev/null; then \
			cat $$name.out >&2; \
			echo "FAIL ufs disk $$name first failure is not $$expected" >&2; \
			exit 1; \
		fi; \
		echo "PASS ufs disk $$name rejected: $$expected"; \
	done

.for mutation in ${OPENAT_NAMEI_MUTANTS}
openat_${mutation}.mutant.c: openat_mutate.py ${OPENAT_NAMEI_SRC}
	${PYTHON} openat_mutate.py --source ${OPENAT_NAMEI_SRC} --output $@ \
	    --mutation ${mutation}

openat_${mutation}.mutant.test: openat_${mutation}.mutant.c \
    openat_test.c openat_bmap_multifs32.o hostkern32.o hostkern.h \
    ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${OPENAT_MULTIFS_CFLAGS} ${ILP32} \
	    -c -o openat_${mutation}.mutant.o openat_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${OPENAT_MULTIFS_DEFS} ${ILP32} \
	    -DOPENAT_NAMEI_CONTRACT ${OPENAT_LDFLAGS} -o $@ openat_test.c \
	    openat_${mutation}.mutant.o openat_bmap_multifs32.o hostkern32.o
.endfor

.for mutation in ${OPENAT_VNOPS_MUTANTS}
openat_${mutation}.mutant.c: openat_mutate.py ${OPENAT_VNOPS_SRC}
	${PYTHON} openat_mutate.py --source ${OPENAT_VNOPS_SRC} --output $@ \
	    --mutation ${mutation}

openat_${mutation}.mutant.test: openat_${mutation}.mutant.c \
    openat_test.c openat_syscalls32.o ufs_namespace_kernel32.o hostkern32.o \
    hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${OPENAT_CFLAGS} ${OPENAT_RENAMES} ${ILP32} \
	    -c -o openat_${mutation}.mutant.o openat_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${OPENAT_DEFS} ${ILP32} \
	    ${OPENAT_LDFLAGS} -o $@ openat_test.c \
	    openat_${mutation}.mutant.o openat_syscalls32.o \
	    ufs_namespace_kernel32.o hostkern32.o
.endfor

.for mutation in ${OPENAT_SYSCALL_MUTANTS}
openat_${mutation}.mutant.c: openat_syscall_mutate.py ${OPENAT_SYSCALL_SRC}
	${PYTHON} openat_syscall_mutate.py --source ${OPENAT_SYSCALL_SRC} \
	    --output $@ --mutation ${mutation}

openat_${mutation}.mutant.test: openat_${mutation}.mutant.c \
    openat_test.c openat_vnops32.o ufs_namespace_kernel32.o hostkern32.o \
    hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${OPENAT_CFLAGS} \
	    ${OPENAT_SYSCALL_RENAMES} ${ILP32} -c -o \
	    openat_${mutation}.mutant.o openat_${mutation}.mutant.c
	${HOST_CC} ${GATE_CFLAGS} ${OPENAT_DEFS} ${ILP32} \
	    ${OPENAT_LDFLAGS} -o $@ openat_test.c openat_vnops32.o \
	    openat_${mutation}.mutant.o ufs_namespace_kernel32.o hostkern32.o
.endfor

check-openat-mutants: \
    ${OPENAT_MUTANTS:@mutation@openat_${mutation}.mutant.test@}
	@set -eu; for mutation in ${OPENAT_MUTANTS}; do \
		output=openat_$$mutation.mutant.out; \
		if ./openat_$$mutation.mutant.test >$$output 2>&1; then \
			status=0; \
		else \
			status=$$?; \
		fi; \
		case $$mutation in \
		cwd-instead-of-dirfd) expected='result == &descriptor_inode' ;; \
		absolute-consults-dirfd) expected='result == &root_inode' ;; \
		accept-empty-beneath) expected='namei_at(&name, 7) == NULL' ;; \
		follow-beneath-symlink) expected='u.u_error == ELOOP' ;; \
		cross-beneath-mount) expected='u.u_error == EXDEV' ;; \
		follow-unchecked-link-block) \
			expected='out_of_range_reads == 0' ;; \
		follow-final-symlink) expected='u.u_error == ELOOP' ;; \
		hold-namespace-during-open-provider) \
			expected='!namespace_is_owned()' ;; \
		open-identity-provider) expected='open_inode_calls == 0' ;; \
		omit-rooted-open-policy|omit-rooted-mkdir-policy) \
			expected='expected_namei_policy' ;; \
		release-before-open|release-before-mkdir-publication|\
		release-competing-open-owner) expected='namespace_is_owned()' ;; \
		omit-rooted-open-release|omit-rooted-mkdir-release) \
			expected='!namespace_is_owned()' ;; \
		omit-mkdir-parent-rollback) \
			expected='mkdir_parent_inode.i_nlink == 2' ;; \
		omit-mkdir-parent-iput) \
			expected='mkdir_parent_inode.i_count == 0' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F "$$expected" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL openat $$mutation mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS openat $$mutation mutation rejected"; \
	done

check-futimes-mutants: \
    ${FUTIMES_MUTANTS:@mutation@futimes_${mutation}.mutant.test@}
	@set -eu; for mutation in ${FUTIMES_MUTANTS}; do \
		output=futimes_$$mutation.mutant.out; \
		if ./futimes_$$mutation.mutant.test >$$output 2>&1; then \
			status=0; \
		else \
			status=$$?; \
		fi; \
		case $$mutation in \
		short-copy) expected='length == sizeof(struct timeval) * 2' ;; \
		descriptor-before-copy) expected='descriptor_calls == 0' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F "$$expected" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL futimes $$mutation mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS futimes $$mutation mutation rejected"; \
	done

capacity_test: capacity_test.c capacity_uarea.c ${CAPACITY_SRC} hostkern32.o \
    hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${CAPACITY_DEFS} ${ILP32} \
	    -c -o capacity_kernel.o ${CAPACITY_SRC}
	${HOST_CC} ${KERN_CFLAGS} ${CAPACITY_DEFS} ${ILP32} \
	    -c -o capacity_uarea.o capacity_uarea.c
	${HOST_CC} ${GATE_CFLAGS} ${CAPACITY_DEFS} ${ILP32} -o $@ \
	    capacity_test.c capacity_kernel.o capacity_uarea.o hostkern32.o

check-capacity-mutants: capacity_test capacity_mutate.py
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for check-capacity-mutants" >&2; \
		exit 2; \
	fi
	${PYTHON} capacity_mutate.py ${CAPACITY_SRC} ${.CURDIR}
	@set -eu; for mutation in ${CAPACITY_MUTANTS}; do \
		${HOST_CC} ${KERN_CFLAGS} ${CAPACITY_DEFS} ${ILP32} \
		    -c -o capacity_$$mutation.mutant.o \
		    capacity_$$mutation.mutant.c; \
		${HOST_CC} ${GATE_CFLAGS} ${CAPACITY_DEFS} ${ILP32} \
		    -o capacity_$$mutation.mutant.test capacity_test.c \
		    capacity_$$mutation.mutant.o capacity_uarea.o hostkern32.o; \
		if ./capacity_$$mutation.mutant.test; then status=0; \
		else status=$$?; fi; \
		if [ "$$status" -ne 1 ]; then \
			echo "FAIL capacity mutation $$mutation returned $$status, expected 1" >&2; \
			exit 1; \
		fi; \
		echo "PASS capacity mutation $$mutation rejected"; \
	done

# The testing kernels' counter, fault-record and message-ring unit,
# sys/kern/subr_diag.c, against a model of the PSRAM/SD/console callers'
# arithmetic and ring semantics. Four mutants of the source each fail the
# check their change breaks. Standalone: the aggregate check and its ILP32
# inventory do not run it; the root check-diag-stats target does.
DIAG_SRC=	${TOPSRC}/sys/kern/subr_diag.c

diag_stats_test: diag_stats_test.c ${DIAG_SRC} hostkern32.o hostkern.h \
    ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} -DDIAG_STATS ${ILP32} \
	    -c -o diag_stats_kernel.o ${DIAG_SRC}
	${HOST_CC} ${GATE_CFLAGS} -DDIAG_STATS ${ILP32} -o $@ \
	    diag_stats_test.c diag_stats_kernel.o hostkern32.o

check-diag-stats:
.if ${ILP32_OK} == "yes"
check-diag-stats: diag_stats_test
	./diag_stats_test
.else
	@echo "SKIP check-diag-stats: ${HOST_CC} cannot compile and execute ILP32 binaries"
.endif

# Each line: mutant name, sed expression, the check expression that must
# fail first.
check-diag-stats-mutants:
.if ${ILP32_OK} == "yes"
check-diag-stats-mutants: diag_stats_test
	@set -eu; \
	run_mutant() { \
		name=$$1; expression=$$2; expected=$$3; \
		sed "$$expression" ${DIAG_SRC} > diag_stats_$$name.mutant.c; \
		if cmp -s ${DIAG_SRC} diag_stats_$$name.mutant.c; then \
			echo "FAIL diag_stats mutant $$name changed nothing" >&2; \
			exit 1; \
		fi; \
		${HOST_CC} ${KERN_CFLAGS} -DDIAG_STATS ${ILP32} \
		    -c -o diag_stats_$$name.mutant.o diag_stats_$$name.mutant.c; \
		${HOST_CC} ${GATE_CFLAGS} -DDIAG_STATS ${ILP32} \
		    -o diag_stats_$$name.mutant.test diag_stats_test.c \
		    diag_stats_$$name.mutant.o hostkern32.o; \
		if ./diag_stats_$$name.mutant.test \
		    > diag_stats_$$name.mutant.out 2>&1; then status=0; \
		else status=$$?; fi; \
		if [ "$$status" -eq 0 ] || \
		    ! grep -F "$$expected" diag_stats_$$name.mutant.out \
		    >/dev/null; then \
			cat diag_stats_$$name.mutant.out >&2; \
			echo "FAIL diag_stats mutant $$name not rejected for its reason" >&2; \
			exit 1; \
		fi; \
		echo "PASS diag_stats mutant $$name rejected"; \
	}; \
	run_mutant saturation 's/if (amount > UINT32_MAX - diag.value\[metric\])/if (0)/' 'DIAG_PRINT_US_TOTAL] == UINT32_MAX'; \
	run_mutant max-keeps-last 's/if (value > diag.value\[metric\])/if (1)/' 'DIAG_SD_SLOWEST_US] == 90'; \
	run_mutant fault-index 's/diag.fault\[diag.fault_total++ % DIAG_NFAULT\]/diag.fault[0]/' 'stats.fault_total - 1) % DIAG_NFAULT].pid'; \
	run_mutant ring-tail 's/if (n > \*oldlenp - 1)/if (0)/' 'len == 7 && hk_streq'; \
	run_mutant ring-unlocked '/^diag_msgputc/,/^}/s/int s = splhigh();/int s = 0;/' 'hk_ipl_raises == before + 1'; \
	run_mutant ring-clamp 's/if (now - pos > DIAG_MSGBUF_SIZE)/if (0)/' 'hk_streq(out, expected)'; \
	run_mutant ring-enomem 's/if (\*oldlenp == 0) {/if (*oldlenp == 0) { return ENOMEM;/' 'len == 12'
.else
	@echo "SKIP check-diag-stats-mutants: ${HOST_CC} cannot compile and execute ILP32 binaries"
.endif

buffer_busy_test: buffer_busy_test.c capacity_uarea.c ${BUFFER_BUSY_SRC} \
    ${CAPACITY_SRC} hostkern_kern.c hostkern32.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${BUFFER_BUSY_DEFS} ${BUFFER_BUSY_CFLAGS} ${ILP32} \
	    -c -o buffer_busy_kernel.o ${BUFFER_BUSY_SRC}
	${HOST_CC} ${KERN_CFLAGS} ${BUFFER_BUSY_DEFS} ${BUFFER_BUSY_CFLAGS} ${ILP32} \
	    -c -o buffer_busy_capacity.o ${CAPACITY_SRC}
	${HOST_CC} ${KERN_CFLAGS} ${BUFFER_BUSY_DEFS} ${BUFFER_BUSY_CFLAGS} ${ILP32} \
	    -c -o buffer_busy_uarea.o capacity_uarea.c
	${HOST_CC} ${GATE_CFLAGS} ${BUFFER_BUSY_DEFS} ${BUFFER_BUSY_LDFLAGS} ${ILP32} -o $@ \
	    buffer_busy_test.c buffer_busy_kernel.o buffer_busy_capacity.o \
	    buffer_busy_uarea.o hostkern_kern.c hostkern32.o

buffer_busy_test_diagnostic: buffer_busy_test
	${HOST_CC} ${KERN_CFLAGS} ${BUFFER_BUSY_DEFS} -DDIAGNOSTIC \
	    ${BUFFER_BUSY_CFLAGS} ${ILP32} -c -o buffer_busy_kernel_diagnostic.o \
	    ${BUFFER_BUSY_SRC}
	${HOST_CC} ${GATE_CFLAGS} ${BUFFER_BUSY_DEFS} -DDIAGNOSTIC \
	    ${BUFFER_BUSY_LDFLAGS} ${ILP32} -o $@ buffer_busy_test.c \
	    buffer_busy_kernel_diagnostic.o buffer_busy_capacity.o \
	    buffer_busy_uarea.o hostkern_kern.c hostkern32.o

# The USB console's transmit state across bus events. usb_console_extract.py
# routes the production driver's register macros to the gate's controller
# model; tty.c and tty_subr.c compile unchanged at the target's width, since
# the clist pool's static assertion holds for a 32-bit block pointer only.
# Modeled processes sleep on their own ucontext stacks (usb_console_sched.c).
# Each mutant restores one lost wakeup -- a path that clears tx_busy and leaves
# TS_BUSY set, or the low-water test ahead of the drain in usbstart() -- or one
# lost halt-wait key (usbgetc polling an open tty), and must fail the fixed
# sequence that names it. Four more break the transmit ring's accounting (peak,
# drop count, drop saturation, occupancy across the unsigned index wrap) and
# must fail the ring check that names each.
USB_CONSOLE_SRC=	${TOPSRC}/sys/arch/rp2040/dev/usb.c
USB_CONSOLE_DRIVER=	usb_console_driver.c
# The target's char is unsigned; tty.c compares chars with 0377 and clang
# rejects that comparison as tautological for a signed host char.
USB_CONSOLE_KERN=	${KERN_CFLAGS} ${ILP32} -funsigned-char
USB_CONSOLE_CFLAGS=	${USB_CONSOLE_KERN} -nostdinc -DUARTUSB_ENABLED \
			-I${TOPSRC}/sys/arch/rp2040/dhara/compat
USB_CONSOLE_OBJS=	usb_console_tty.o usb_console_clist.o \
			usb_console_sched.o usb_console_hk_kern.o hostkern32.o
USB_CONSOLE_MUTANTS=	recover-kick configure-kick configure-no-requeue setif-kick skip-controller-reset \
			owake-before-drain halt-wait-open halt-wait-sticks \
			pollc-late tx-peak-missing tx-drop-missing tx-drop-wraps tx-peak-wraps
USB_CONSOLE_TTY_MUTANT=	pgrp-first-match

${USB_CONSOLE_DRIVER}: usb_console_extract.py ${USB_CONSOLE_SRC}
	${PYTHON} usb_console_extract.py --source ${USB_CONSOLE_SRC} --output $@

usb_console_tty.o: ${TTY_SRC} ${MACHINE_STAMP}
	${HOST_CC} ${USB_CONSOLE_KERN} -c -o $@ ${TTY_SRC}

usb_console_clist.o: ${CLIST_SRC} ${MACHINE_STAMP}
	${HOST_CC} ${USB_CONSOLE_KERN} -c -o $@ ${CLIST_SRC}

usb_console_hk_kern.o: hostkern_kern.c hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${USB_CONSOLE_KERN} -c -o $@ hostkern_kern.c

usb_console_sched.o: usb_console_sched.c usb_console_sched.h
	${HOST_CC} ${HARNESS_CFLAGS} ${ILP32} -c -o $@ usb_console_sched.c

usb_console_test.o: usb_console_test.c usb_console_sched.h hostkern.h \
    ${USB_CONSOLE_DRIVER} ${MACHINE_STAMP}
	${HOST_CC} ${USB_CONSOLE_CFLAGS} -c -o $@ usb_console_test.c

usb_console_test: usb_console_test.o ${USB_CONSOLE_OBJS}
	${HOST_CC} ${ILP32} -o $@ usb_console_test.o ${USB_CONSOLE_OBJS}

.for mutation in ${USB_CONSOLE_MUTANTS}
usb_console_${mutation}.mutant.c: usb_console_mutate.py ${USB_CONSOLE_DRIVER}
	${PYTHON} usb_console_mutate.py --source ${USB_CONSOLE_DRIVER} \
	    --output $@ --mutation ${mutation}

usb_console_${mutation}.mutant.test: usb_console_test.c \
    usb_console_${mutation}.mutant.c ${USB_CONSOLE_OBJS}
	${HOST_CC} ${USB_CONSOLE_CFLAGS} \
	    -DUSB_CONSOLE_DRIVER='"usb_console_${mutation}.mutant.c"' \
	    -c -o usb_console_${mutation}.mutant.o usb_console_test.c
	${HOST_CC} ${ILP32} -o $@ usb_console_${mutation}.mutant.o \
	    ${USB_CONSOLE_OBJS}
.endfor

usb_console_tty_${USB_CONSOLE_TTY_MUTANT}.mutant.c: usb_console_mutate.py \
    ${TTY_SRC}
	${PYTHON} usb_console_mutate.py --source ${TTY_SRC} --output $@ \
	    --mutation ${USB_CONSOLE_TTY_MUTANT}

usb_console_tty_${USB_CONSOLE_TTY_MUTANT}.mutant.o: \
    usb_console_tty_${USB_CONSOLE_TTY_MUTANT}.mutant.c ${MACHINE_STAMP}
	${HOST_CC} ${USB_CONSOLE_KERN} -c -o $@ \
	    usb_console_tty_${USB_CONSOLE_TTY_MUTANT}.mutant.c

usb_console_tty_${USB_CONSOLE_TTY_MUTANT}.mutant.test: usb_console_test.o \
    usb_console_tty_${USB_CONSOLE_TTY_MUTANT}.mutant.o \
    ${USB_CONSOLE_OBJS:Nusb_console_tty.o}
	${HOST_CC} ${ILP32} -o $@ usb_console_test.o \
	    usb_console_tty_${USB_CONSOLE_TTY_MUTANT}.mutant.o \
	    ${USB_CONSOLE_OBJS:Nusb_console_tty.o}

check-usb-console:
.if ${ILP32_OK} == "yes"
check-usb-console: usb_console_test \
    ${USB_CONSOLE_MUTANTS:@mutation@usb_console_${mutation}.mutant.test@} \
    usb_console_tty_${USB_CONSOLE_TTY_MUTANT}.mutant.test
	./usb_console_test
	@set -eu; for mutation in ${USB_CONSOLE_MUTANTS}; do \
		if ./usb_console_$$mutation.mutant.test \
		    >usb_console_$$mutation.mutant.out 2>&1; then status=0; \
		else status=$$?; fi; \
		case $$mutation in \
		recover-kick) expected='FAIL echo, then its bulk IN returns with no completion' ;; \
		configure-kick) expected='FAIL echo, then bus reset with no enumeration after it' ;; \
		configure-no-requeue) expected='FAIL text queued before enumeration across a second SET_CONFIGURATION' ;; \
		setif-kick) expected='FAIL echo, then SET_INTERFACE' ;; \
		skip-controller-reset) expected='FAIL controller reset' ;; \
		owake-before-drain) expected='FAIL writer above the high-water mark across a bus reset' ;; \
		halt-wait-open) expected='FAIL halt wait with the tty open' ;; \
		pollc-late) expected='FAIL halt wait with a key typed during the halt message' ;; \
		halt-wait-sticks) expected='FAIL key after the halt wait reaches the tty' ;; \
		tx-peak-missing) expected='FAIL ring filled to its size' ;; \
		tx-drop-missing) expected='FAIL ring overrun by two bytes' ;; \
		tx-drop-wraps) expected='FAIL drop count at the signed limit' ;; \
		tx-peak-wraps) expected='FAIL ring indexes across the unsigned wrap' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F "$$expected" usb_console_$$mutation.mutant.out >/dev/null; then \
			cat usb_console_$$mutation.mutant.out >&2; \
			echo "FAIL usb console $$mutation mutation rejection (exit $$status, expected 1 with '$$expected')" >&2; \
			exit 1; \
		fi; \
		echo "PASS usb console $$mutation mutation rejected"; \
	done
	@set -eu; output=usb_console_tty_${USB_CONSOLE_TTY_MUTANT}.mutant.out; \
	if ./usb_console_tty_${USB_CONSOLE_TTY_MUTANT}.mutant.test \
	    >$$output 2>&1; then status=0; else status=$$?; fi; \
	if [ "$$status" -ne 1 ] || \
	    ! grep -F 'FAIL leaderless process group authorization' \
	    $$output >/dev/null; then \
		cat $$output >&2; \
		echo "FAIL usb console ${USB_CONSOLE_TTY_MUTANT} mutation rejection" >&2; \
		exit 1; \
	fi; \
	echo "PASS usb console ${USB_CONSOLE_TTY_MUTANT} mutation rejected"
.else
	@echo "SKIP check-usb-console: ${HOST_CC} cannot compile and execute ILP32 binaries"
.endif

# Each mutant replaces ufs_bio.c for one build of the gate and must fail the
# check that states the property the defect breaks.
check-buffer-busy-mutants:
.if ${ILP32_OK} == "yes"
check-buffer-busy-mutants: buffer_busy_test buffer_busy_test_diagnostic \
    buffer_busy_mutate.py
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for check-buffer-busy-mutants" >&2; \
		exit 2; \
	fi
	${PYTHON} buffer_busy_mutate.py ${BUFFER_BUSY_SRC} ${.CURDIR}
	@set -eu; for mutation in ${BUFFER_BUSY_MUTANTS}; do \
		${HOST_CC} ${KERN_CFLAGS} ${BUFFER_BUSY_DEFS} ${BUFFER_BUSY_CFLAGS} ${ILP32} \
		    -c -o buffer_busy_$$mutation.mutant.o \
		    buffer_busy_$$mutation.mutant.c; \
		${HOST_CC} ${GATE_CFLAGS} ${BUFFER_BUSY_DEFS} ${BUFFER_BUSY_LDFLAGS} ${ILP32} \
		    -o buffer_busy_$$mutation.mutant.test buffer_busy_test.c \
		    buffer_busy_$$mutation.mutant.o buffer_busy_capacity.o \
		    buffer_busy_uarea.o hostkern_kern.c hostkern32.o; \
		if ./buffer_busy_$$mutation.mutant.test \
		    >buffer_busy_$$mutation.mutant.out 2>&1; then status=0; \
		else status=$$?; fi; \
		case $$mutation in \
		no-capacity-note) expected='FAIL all-busy/capacity-failure-raised-by-one-before-sleep' ;; \
		eviction-capacity-note) expected='FAIL all-delayed/no-capacity-failure' ;; \
		no-freelist-wakeup) expected='FAIL all-busy/release-wakes-free-list-waiter' ;; \
		eviction-drops-write) expected='FAIL all-delayed/every-eviction-reaches-the-device' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F "$$expected" buffer_busy_$$mutation.mutant.out >/dev/null; then \
			cat buffer_busy_$$mutation.mutant.out >&2; \
			echo "FAIL buffer busy $$mutation mutation rejection (exit $$status, expected 1 with '$$expected')" >&2; \
			exit 1; \
		fi; \
		echo "PASS buffer busy $$mutation mutation rejected"; \
	done
	@set -eu; for mutation in ${BUFFER_BUSY_DIAG_MUTANTS}; do \
		${HOST_CC} ${KERN_CFLAGS} ${BUFFER_BUSY_DEFS} -DDIAGNOSTIC \
		    ${BUFFER_BUSY_CFLAGS} ${ILP32} \
		    -c -o buffer_busy_$$mutation.mutant.o \
		    buffer_busy_$$mutation.mutant.c; \
		${HOST_CC} ${GATE_CFLAGS} ${BUFFER_BUSY_DEFS} -DDIAGNOSTIC \
		    ${BUFFER_BUSY_LDFLAGS} ${ILP32} \
		    -o buffer_busy_$$mutation.mutant.test buffer_busy_test.c \
		    buffer_busy_$$mutation.mutant.o buffer_busy_capacity.o \
		    buffer_busy_uarea.o hostkern_kern.c hostkern32.o; \
		if ./buffer_busy_$$mutation.mutant.test \
		    >buffer_busy_$$mutation.mutant.out 2>&1; then status=0; \
		else status=$$?; fi; \
		expected='FAIL holder/new-block-records-its-taker'; \
		if [ "$$status" -ne 1 ] || \
		    ! grep 'FAIL' buffer_busy_$$mutation.mutant.out | head -1 | \
		    grep -F "$$expected" >/dev/null; then \
			cat buffer_busy_$$mutation.mutant.out >&2; \
			echo "FAIL buffer busy $$mutation mutation rejection (exit $$status)" >&2; \
			exit 1; \
		fi; \
		echo "PASS buffer busy $$mutation mutation rejected: $$expected"; \
	done
.else
	@echo "SKIP check-buffer-busy-mutants: ${HOST_CC} cannot compile and execute ILP32 binaries"
.endif

# Restore the inherited defect in a generated source copy. The same executable
# must reject a MNT_NOATIME mount that drops an explicit atime request.
ufs_fio_noatime_bad.c: ${UFS_EXPLICIT_TIME_SRC}
	@awk 'BEGIN { changed = 0 } \
	    !changed && $$0 == "            ip->i_flag |= IACC;" { \
	        print "            if ((INODE_FILESYSTEM(ip)->fs_flags & MNT_NOATIME) == 0)"; \
	        print "                ip->i_flag |= IACC;"; changed = 1; next \
	    } \
	    { print } \
	    END { if (!changed) exit 1 }' ${UFS_EXPLICIT_TIME_SRC} > $@

ufs_explicit_time_bad: ufs_explicit_time_test.c ufs_fio_noatime_bad.c \
    ufs_explicit_time_cred.o hostkern32.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${UFS_EXPLICIT_TIME_DEFS} ${ILP32} \
	    ${UFS_EXPLICIT_TIME_CFLAGS} -c -o ufs_explicit_time_bad_kernel.o \
	    ufs_fio_noatime_bad.c
	${HOST_CC} ${GATE_CFLAGS} ${UFS_EXPLICIT_TIME_DEFS} ${ILP32} \
	    ${UFS_EXPLICIT_TIME_LDFLAGS} -o $@ ufs_explicit_time_test.c \
	    ufs_explicit_time_bad_kernel.o ufs_explicit_time_cred.o hostkern32.o

# A signed reading of the "leave this time alone" test treats every count with
# bit 31 set, a time after January 2038, as unset. The same executable must
# reject it, since utimes(2) of 2415919104 has to store that time.
ufs_fio_signed_unset_bad.c: ${UFS_EXPLICIT_TIME_SRC}
	@awk 'BEGIN { changed = 0 } \
	    !changed && $$0 == "#define VATTR_TIME_UNSET(value) ((value) == (utime32_t)VNOVAL)" { \
	        print "#define VATTR_TIME_UNSET(value) ((long)(value) < 0)"; changed = 1; next \
	    } \
	    { print } \
	    END { if (!changed) exit 1 }' ${UFS_EXPLICIT_TIME_SRC} > $@

ufs_explicit_time_signed_bad: ufs_explicit_time_test.c \
    ufs_fio_signed_unset_bad.c ufs_explicit_time_cred.o hostkern32.o \
    hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${UFS_EXPLICIT_TIME_DEFS} ${ILP32} \
	    ${UFS_EXPLICIT_TIME_CFLAGS} -c \
	    -o ufs_explicit_time_signed_bad_kernel.o ufs_fio_signed_unset_bad.c
	${HOST_CC} ${GATE_CFLAGS} ${UFS_EXPLICIT_TIME_DEFS} ${ILP32} \
	    ${UFS_EXPLICIT_TIME_LDFLAGS} -o $@ ufs_explicit_time_test.c \
	    ufs_explicit_time_signed_bad_kernel.o ufs_explicit_time_cred.o \
	    hostkern32.o

# rwuio's bound is a 32-bit fact: off_t, size_t and u_int are all four
# bytes on the target, so the sum that wrapped is reproduced only here.
rwuio_test32: rwuio_test.c rwuio_setjmp.h ${RWUIO_JUMP} ${RWUIO_SRC} \
    hostkern_kern.c hostkern32.o hostkern.h ${MACHINE_STAMP}
	${HOST_CC} ${KERN_CFLAGS} ${RWUIO_DEFS} ${ILP32} -c -o rwuio_kernel32.o \
	    ${RWUIO_SRC}
	${HOST_CC} ${HARNESS_CFLAGS} ${ILP32} -c -o rwuio_jump32.o rwuio_jump.c
	${HOST_CC} ${KERN_CFLAGS} ${ILP32} -c -o rwuio_shim32.o hostkern_kern.c
	${HOST_CC} ${GATE_CFLAGS} ${ILP32} -DHK_ILP32 -o $@ \
	    rwuio_test.c rwuio_kernel32.o rwuio_shim32.o rwuio_jump32.o hostkern32.o

usercopy_functions.c: usercopy_extract.py ${USERCOPY_SRC}
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for usercopy extraction" >&2; \
		exit 2; \
	fi
	${PYTHON} usercopy_extract.py --source ${USERCOPY_SRC} --output $@

usercopy_endpoint_mutant.c: usercopy_extract.py ${USERCOPY_SRC}
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for usercopy extraction" >&2; \
		exit 2; \
	fi
	${PYTHON} usercopy_extract.py --source ${USERCOPY_SRC} --output $@ \
	    --endpoint-mutant

usercopy_span_test32: usercopy_span_test.c usercopy_functions.c \
    ${USERCOPY_HEADER} ${MACHINE_STAMP}
	${HOST_CC} ${HARNESS_CFLAGS} ${ILP32} -I. -I${TOPSRC}/sys \
	    -I${TOPSRC}/sys/arch -o $@ usercopy_span_test.c

usercopy_span_endpoint_mutant: usercopy_span_test.c \
    usercopy_endpoint_mutant.c ${USERCOPY_HEADER} ${MACHINE_STAMP}
	${HOST_CC} ${HARNESS_CFLAGS} ${ILP32} -I. -I${TOPSRC}/sys \
	    -I${TOPSRC}/sys/arch \
	    -DUSERCOPY_FUNCTIONS='"usercopy_endpoint_mutant.c"' \
	    -o $@ usercopy_span_test.c

syscall_args_block.c: syscall_args_extract.py ${SYSCALL_SRC}
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for syscall extraction" >&2; \
		exit 2; \
	fi
	${PYTHON} syscall_args_extract.py --source ${SYSCALL_SRC} --output $@

syscall_args_dispatch_mutant.c: syscall_args_extract.py ${SYSCALL_SRC}
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for syscall extraction" >&2; \
		exit 2; \
	fi
	${PYTHON} syscall_args_extract.py --source ${SYSCALL_SRC} --output $@ \
	    --dispatch-after-failure-mutant

syscall_args_test32: syscall_args_test.c syscall_args_block.c
	${HOST_CC} ${SYSCALL_GATE_CFLAGS} ${ILP32} -o $@ syscall_args_test.c

syscall_args_dispatch_mutant: syscall_args_test.c \
    syscall_args_dispatch_mutant.c
	${HOST_CC} ${SYSCALL_GATE_CFLAGS} ${ILP32} \
	    -DSYSCALL_ARGS_BLOCK='"syscall_args_dispatch_mutant.c"' \
	    -o $@ syscall_args_test.c

sigreturn_context_function.c: sigreturn_context_extract.py ${SIGRETURN_SRC}
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for sigreturn extraction" >&2; \
		exit 2; \
	fi
	${PYTHON} sigreturn_context_extract.py --source ${SIGRETURN_SRC} \
	    --output $@

.for mutation in ${SIGRETURN_MUTANTS}
sigreturn_context_${mutation}.mutant.c: sigreturn_context_extract.py \
    ${SIGRETURN_SRC}
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for sigreturn extraction" >&2; \
		exit 2; \
	fi
	${PYTHON} sigreturn_context_extract.py --source ${SIGRETURN_SRC} \
	    --output $@ --mutation ${mutation}

sigreturn_context_${mutation}.mutant.test: sigreturn_context_test.c \
    sigreturn_context_${mutation}.mutant.c ${SIGRETURN_HEADER_DEPS}
	${HOST_CC} ${SYSCALL_GATE_CFLAGS} ${ILP32} \
	    -DSIGRETURN_CONTEXT_FUNCTION='"sigreturn_context_${mutation}.mutant.c"' \
	    -o $@ sigreturn_context_test.c
.endfor

sigreturn_context_test32: sigreturn_context_test.c \
    sigreturn_context_function.c ${SIGRETURN_HEADER_DEPS}
	${HOST_CC} ${SYSCALL_GATE_CFLAGS} ${ILP32} \
	    -o $@ sigreturn_context_test.c

sigreturn_context_xip_test32: sigreturn_context_test.c \
    sigreturn_context_function.c ${SIGRETURN_HEADER_DEPS}
	${HOST_CC} ${SYSCALL_GATE_CFLAGS} ${ILP32} -DEXEC_XIP_LIBC -no-pie \
	    -Wl,--defsym,__xip_libc_start=0x10020000 \
	    -Wl,--defsym,__xip_libc_end=0x1002c000 -o $@ sigreturn_context_test.c

sigreturn_context_test_sanitized: sigreturn_context_test.c \
    sigreturn_context_function.c ${SIGRETURN_HEADER_DEPS}
	${HOST_CC} ${SYSCALL_GATE_CFLAGS} ${ILP32} \
	    ${KERNEL_SANITIZER_FLAGS} \
	    -o $@ sigreturn_context_test.c

check-sigreturn-mutants: \
    ${SIGRETURN_MUTANTS:@mutation@sigreturn_context_${mutation}.mutant.test@}
	@set -eu; for mutation in ${SIGRETURN_MUTANTS}; do \
		output=sigreturn_context_$$mutation.mutant.out; \
		if ./sigreturn_context_$$mutation.mutant.test \
		    >$$output 2>&1; then status=0; else status=$$?; fi; \
		case $$mutation in \
		direct-user) expected='exact context uses one complete copy' ;; \
		reread-user) expected='sigreturn restores low registers' ;; \
		pc-admission) expected='odd PC reports EINVAL' ;; \
		sp-alignment) expected='misaligned SP reports EINVAL' ;; \
		frame-width) expected='short base frame reports EINVAL' ;; \
		padding-width) expected='missing alignment padding reports EINVAL' ;; \
		psr-policy) expected='missing Thumb bit reports EINVAL' ;; \
		early-publication) expected='rejection preserves signal mask' ;; \
		tail-omitted) expected='sigreturn restores r12 from the frame tail' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F "$$expected" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL sigreturn $$mutation mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS sigreturn $$mutation mutation rejected"; \
	done

check-sigreturn-sanitizer:
.if ${SIGRETURN_SANITIZER_OK} == "yes"
check-sigreturn-sanitizer: sigreturn_context_test_sanitized
	ASAN_OPTIONS=detect_leaks=0:abort_on_error=1 UBSAN_OPTIONS=halt_on_error=1 \
	    ${TEST_EXECUTION} run kernel.sigreturn-context.sanitized -- \
	    ./sigreturn_context_test_sanitized
.else
	${TEST_EXECUTION} skip kernel.sigreturn-context.sanitized \
	    "sigreturn context: ILP32 sanitizer runtime unavailable"
.endif

exec_elf_admission_function.c: exec_elf_admission_extract.py ${EXEC_ELF_SRC}
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for ELF loader extraction" >&2; \
		exit 2; \
	fi
	${PYTHON} exec_elf_admission_extract.py --source ${EXEC_ELF_SRC} \
	    --output $@

exec_elf_segment_span_mutant.c: exec_elf_admission_extract.py ${EXEC_ELF_SRC}
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for ELF loader extraction" >&2; \
		exit 2; \
	fi
	${PYTHON} exec_elf_admission_extract.py --source ${EXEC_ELF_SRC} \
	    --output $@ --segment-span-mutant

exec_elf_read_failure_mutant.c: exec_elf_admission_extract.py ${EXEC_ELF_SRC}
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for ELF loader extraction" >&2; \
		exit 2; \
	fi
	${PYTHON} exec_elf_admission_extract.py --source ${EXEC_ELF_SRC} \
	    --output $@ --read-failure-mutant

exec_finish_function.c: exec_elf_admission_extract.py ${KERN_EXEC_SRC}
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for exec completion extraction" >&2; \
		exit 2; \
	fi
	${PYTHON} exec_elf_admission_extract.py --source ${KERN_EXEC_SRC} \
	    --output $@ --finish

exec_finish_signal_mutant.c: exec_elf_admission_extract.py ${KERN_EXEC_SRC}
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for exec completion extraction" >&2; \
		exit 2; \
	fi
	${PYTHON} exec_elf_admission_extract.py --source ${KERN_EXEC_SRC} \
	    --output $@ --finish-signal-mutant

exec_estab_function.c: exec_elf_admission_extract.py ${EXEC_SUBR_SRC}
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for exec admission extraction" >&2; \
		exit 2; \
	fi
	${PYTHON} exec_elf_admission_extract.py --source ${EXEC_SUBR_SRC} \
	    --output $@ --establish

exec_setupstack_function.c: exec_elf_admission_extract.py ${EXEC_SUBR_SRC}
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for stack publisher extraction" >&2; \
		exit 2; \
	fi
	${PYTHON} exec_elf_admission_extract.py --source ${EXEC_SUBR_SRC} \
	    --output $@ --setupstack

exec_setupstack_geometry_mutant.c: exec_elf_admission_extract.py ${EXEC_SUBR_SRC}
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for stack mutation" >&2; \
		exit 2; \
	fi
	${PYTHON} exec_elf_admission_extract.py --source ${EXEC_SUBR_SRC} \
	    --output $@ --setupstack-geometry-mutant

.for mutation in lost-unmarked
exec_setupstack_${mutation}_mutant.c: exec_elf_admission_extract.py ${EXEC_SUBR_SRC}
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for spool-loss mutation" >&2; \
		exit 2; \
	fi
	${PYTHON} exec_elf_admission_extract.py --source ${EXEC_SUBR_SRC} \
	    --output $@ --setupstack-${mutation}-mutant

exec_spool_${mutation}_mutant: exec_elf_surrounding_contract_test.c \
    exec_elf_admission_function.c exec_estab_function.c \
    exec_setupstack_${mutation}_mutant.c swaptext_function.c \
    exec_text_release_function.c ${MACHINE_STAMP}
	${HOST_CC} ${ELF_SURROUNDING_CFLAGS} ${ILP32} -I. -I${TOPSRC}/sys/arch \
	    -DEXEC_SETUPSTACK_FUNCTION='"exec_setupstack_${mutation}_mutant.c"' \
	    -o $@ exec_elf_surrounding_contract_test.c
.endfor

exec_elf_text_ownership_mutant.c: exec_elf_admission_extract.py ${EXEC_ELF_SRC}
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for ELF ownership mutation" >&2; \
		exit 2; \
	fi
	${PYTHON} exec_elf_admission_extract.py --source ${EXEC_ELF_SRC} \
	    --output $@ --text-ownership-mutant

swaptext_function.c: exec_elf_admission_extract.py ${VM_SWAP_SRC}
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for swap text extraction" >&2; \
		exit 2; \
	fi
	${PYTHON} exec_elf_admission_extract.py --source ${VM_SWAP_SRC} \
	    --output $@ --swaptext

exec_text_release_function.c: exec_elf_admission_extract.py ${EXEC_AOUT_SRC}
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for text-owner extraction" >&2; \
		exit 2; \
	fi
	${PYTHON} exec_elf_admission_extract.py --source ${EXEC_AOUT_SRC} \
	    --output $@ --text-release

exec_elf_surrounding_contract_test32: exec_elf_surrounding_contract_test.c \
    exec_elf_admission_function.c exec_estab_function.c \
    exec_setupstack_function.c swaptext_function.c \
    exec_text_release_function.c ${MACHINE_STAMP}
	${HOST_CC} ${ELF_SURROUNDING_CFLAGS} ${ILP32} -I. -I${TOPSRC}/sys/arch \
	    -o $@ exec_elf_surrounding_contract_test.c

exec_stack_geometry_mutant: exec_elf_surrounding_contract_test.c \
    exec_elf_admission_function.c exec_estab_function.c \
    exec_setupstack_geometry_mutant.c swaptext_function.c \
    exec_text_release_function.c ${MACHINE_STAMP}
	${HOST_CC} ${ELF_SURROUNDING_CFLAGS} ${ILP32} -I. -I${TOPSRC}/sys/arch \
	    -DEXEC_SETUPSTACK_FUNCTION='"exec_setupstack_geometry_mutant.c"' \
	    -o $@ exec_elf_surrounding_contract_test.c

exec_elf_text_ownership_mutant: exec_elf_surrounding_contract_test.c \
    exec_elf_text_ownership_mutant.c exec_estab_function.c \
    exec_setupstack_function.c swaptext_function.c \
    exec_text_release_function.c ${MACHINE_STAMP}
	${HOST_CC} ${ELF_SURROUNDING_CFLAGS} ${ILP32} -I. -I${TOPSRC}/sys/arch \
	    -DEXEC_ELF_FUNCTION='"exec_elf_text_ownership_mutant.c"' \
	    -o $@ exec_elf_surrounding_contract_test.c

exec_elf_admission_test32: exec_elf_admission_test.c \
    exec_elf_admission_function.c exec_finish_function.c ${MACHINE_STAMP}
	${HOST_CC} ${SYSCALL_GATE_CFLAGS} ${ILP32} -I. -I${TOPSRC}/sys/arch \
	    -o $@ exec_elf_admission_test.c

exec_elf_segment_span_mutant: exec_elf_admission_test.c \
    exec_elf_segment_span_mutant.c exec_finish_function.c ${MACHINE_STAMP}
	${HOST_CC} ${SYSCALL_GATE_CFLAGS} ${ILP32} -I. -I${TOPSRC}/sys/arch \
	    -DEXEC_ELF_FUNCTION='"exec_elf_segment_span_mutant.c"' \
	    -o $@ exec_elf_admission_test.c

exec_elf_read_failure_mutant: exec_elf_admission_test.c \
    exec_elf_read_failure_mutant.c exec_finish_function.c ${MACHINE_STAMP}
	${HOST_CC} ${SYSCALL_GATE_CFLAGS} ${ILP32} -I. -I${TOPSRC}/sys/arch \
	    -DEXEC_ELF_FUNCTION='"exec_elf_read_failure_mutant.c"' \
	    -o $@ exec_elf_admission_test.c

exec_finish_signal_mutant: exec_elf_admission_test.c \
    exec_elf_admission_function.c exec_finish_signal_mutant.c ${MACHINE_STAMP}
	${HOST_CC} ${SYSCALL_GATE_CFLAGS} ${ILP32} -I. -I${TOPSRC}/sys/arch \
	    -DEXEC_FINISH_FUNCTION='"exec_finish_signal_mutant.c"' \
	    -o $@ exec_elf_admission_test.c

# The pipe file operation receives exactly two arguments. Exercise the
# production adapter against observers for read/write direction and I/O flags.
PIPE_RW_MUTANTS= nonblock sync mount append exact-fit split-record
pipe_rw_function.c: ${TOPSRC}/sys/kern/sys_pipe.c pipe_rw_extract.py exec_elf_admission_extract.py
	${PYTHON} pipe_rw_extract.py --source ${TOPSRC}/sys/kern/sys_pipe.c --output $@

pipe_rw_contract32: pipe_rw_contract.c pipe_rw_function.c ${MACHINE_STAMP}
	${HOST_CC} ${KERN_BASE} ${GATE_WARN} ${ILP32} -o $@ pipe_rw_contract.c

pipe_rw_contract_single32: pipe_rw_contract.c pipe_rw_function.c ${MACHINE_STAMP}
	${HOST_CC} ${KERN_BASE} ${GATE_WARN} ${ILP32} -DSINGLE_UFS_ROOT -DNMOUNT=1 \
	    -o $@ pipe_rw_contract.c

.for mutation in ${PIPE_RW_MUTANTS}
pipe_rw_${mutation}.mutant.c: ${TOPSRC}/sys/kern/sys_pipe.c pipe_rw_extract.py exec_elf_admission_extract.py
	${PYTHON} pipe_rw_extract.py --source ${TOPSRC}/sys/kern/sys_pipe.c --output $@ --mutant ${mutation}

pipe_rw_${mutation}.mutant32.test: pipe_rw_contract.c pipe_rw_${mutation}.mutant.c ${MACHINE_STAMP}
	${HOST_CC} ${KERN_BASE} ${GATE_WARN} ${ILP32} \
	    -DPIPE_RW_FUNCTION='"pipe_rw_${mutation}.mutant.c"' -o $@ pipe_rw_contract.c
.endfor

check-pipe-rw-mutants: ${PIPE_RW_MUTANTS:@mutation@pipe_rw_${mutation}.mutant32.test@}
	@set -eu; for mutation in ${PIPE_RW_MUTANTS}; do \
		if ./pipe_rw_$$mutation.mutant32.test; then status=0; else status=$$?; fi; \
		case $$mutation in nonblock) expected=3 ;; sync|mount) expected=18 ;; append) expected=17 ;; exact-fit) expected=40 ;; split-record) expected=41 ;; esac; \
		if [ "$$status" -ne "$$expected" ]; then \
			echo "FAIL pipe I/O $$mutation mutation: exit $$status, expected $$expected" >&2; exit 1; \
		fi; \
		echo "PASS pipe I/O $$mutation mutation rejected"; \
	done

# RLIMIT_DATA and RLIMIT_STACK growth admission: the helpers in
# kern_resource.c, brk() and user_entry() compiled verbatim under a 32-bit
# process shim, and one mutant per admission that must fail its named check.
RLIMIT_GROWTH_SRC=	${TOPSRC}/sys/kern/kern_resource.c \
			${TOPSRC}/sys/kern/kern_mman.c \
			${TOPSRC}/sys/arch/rp2040/rp2040/syscall.c
RLIMIT_GROWTH_MUTANTS=	data-unchecked data-counts-text shrink-refused \
			limit-exclusive stack-limit-exclusive stack-unchecked

rlimit_growth_functions.c: rlimit_growth_extract.py swap_ioctl_extract.py \
    ${RLIMIT_GROWTH_SRC}
	${PYTHON} rlimit_growth_extract.py --root ${TOPSRC} --output $@

rlimit_growth_test32: rlimit_growth_test.c rlimit_growth_functions.c
	${HOST_CC} ${SYSCALL_GATE_CFLAGS} ${ILP32} -o $@ rlimit_growth_test.c

.for mutation in ${RLIMIT_GROWTH_MUTANTS}
rlimit_growth_${mutation}.mutant.c: rlimit_growth_extract.py \
    swap_ioctl_extract.py ${RLIMIT_GROWTH_SRC}
	${PYTHON} rlimit_growth_extract.py --root ${TOPSRC} --output $@ \
	    --mutation ${mutation}

rlimit_growth_${mutation}.mutant.test: rlimit_growth_test.c \
    rlimit_growth_${mutation}.mutant.c
	${HOST_CC} ${SYSCALL_GATE_CFLAGS} ${ILP32} \
	    -DRLIMIT_GROWTH_FUNCTIONS='"rlimit_growth_${mutation}.mutant.c"' \
	    -o $@ rlimit_growth_test.c
.endfor

check-rlimit-growth-mutants: \
    ${RLIMIT_GROWTH_MUTANTS:@mutation@rlimit_growth_${mutation}.mutant.test@}
	@set -eu; for mutation in ${RLIMIT_GROWTH_MUTANTS}; do \
		output=rlimit_growth_$$mutation.mutant.out; \
		if ./rlimit_growth_$$mutation.mutant.test >$$output 2>&1; then \
			status=0; else status=$$?; fi; \
		case $$mutation in \
		data-unchecked) expected='growth one byte past the limit is refused' ;; \
		data-counts-text) expected='growth to the limit above the text is admitted' ;; \
		shrink-refused) expected='a process over a lowered limit can shrink' ;; \
		limit-exclusive) expected='growth to the limit above the text is admitted' ;; \
		stack-limit-exclusive) expected='a depth at the limit is recorded' ;; \
		stack-unchecked) expected='a depth past the limit fails and records nothing' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F "FAIL $$expected" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL rlimit growth $$mutation mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS rlimit growth $$mutation mutation rejected"; \
	done

.PHONY: check-rlimit-growth-mutants

# exec_clear() and exec_finish(), extracted from exec_subr.c and kern_exec.c,
# held to the pending-close contract: exec_clear() sets EXEC_CLOSE_PENDING and
# leaves fdcloseexec() to exec_finish(), which runs it after the inode release.
EXEC_CLEAR_MUTANTS=	direct-close flag-omitted

exec_clear_functions.c: exec_clear_extract.py swap_ioctl_extract.py \
    ${EXEC_SUBR_SRC} ${KERN_EXEC_SRC}
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for exec_clear extraction" >&2; \
		exit 2; \
	fi
	${PYTHON} exec_clear_extract.py --root ${TOPSRC} --output $@

exec_clear_test32: exec_clear_test.c exec_clear_functions.c
	${HOST_CC} ${SYSCALL_GATE_CFLAGS} ${ILP32} -o $@ exec_clear_test.c

.for mutation in ${EXEC_CLEAR_MUTANTS}
exec_clear_${mutation}.mutant.c: exec_clear_extract.py swap_ioctl_extract.py \
    ${EXEC_SUBR_SRC} ${KERN_EXEC_SRC}
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for exec_clear extraction" >&2; \
		exit 2; \
	fi
	${PYTHON} exec_clear_extract.py --root ${TOPSRC} --output $@ \
	    --mutation ${mutation}

exec_clear_${mutation}.mutant.test: exec_clear_test.c \
    exec_clear_${mutation}.mutant.c
	${HOST_CC} ${SYSCALL_GATE_CFLAGS} ${ILP32} \
	    -DEXEC_CLEAR_FUNCTIONS='"exec_clear_${mutation}.mutant.c"' \
	    -o $@ exec_clear_test.c
.endfor

check-exec-clear-mutants: \
    ${EXEC_CLEAR_MUTANTS:@mutation@exec_clear_${mutation}.mutant.test@}
	@set -eu; for mutation in ${EXEC_CLEAR_MUTANTS}; do \
		output=exec_clear_$$mutation.mutant.out; \
		if ./exec_clear_$$mutation.mutant.test >$$output 2>&1; then \
			status=0; else status=$$?; fi; \
		case $$mutation in \
		direct-close) expected='exec_clear does not close descriptors itself' ;; \
		flag-omitted) expected='exec_clear marks the closes pending' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F "FAIL $$expected" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL exec_clear $$mutation mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS exec_clear $$mutation mutation rejected"; \
	done

.PHONY: check-exec-clear-mutants

# exec_script_check(), exec_finish() and exec_image_access(), extracted from
# exec_script.c and kern_exec.c, held to two rules of a script exec. The lock
# rule: the interpreter lookup runs with the script's inode unlocked, and
# exec_finish() drops the reference without unlocking. The credential rule:
# the image runs as the caller unless its own file carries set-ID bits on a
# mount that honors them, and for a script the image is the interpreter. Each
# mutant fails first at the assertion named here.
EXEC_SCRIPT_LOCK_MUTANTS=	lookup-locked release-unrecorded finish-unlocks \
    release-error-kept caller-reset-dropped noexec-ignored nosuid-ignored \
    script-bits-kept script-bit-beside-interpreter-bit \
    interpreter-bits-dropped-after-script-bits script-mount-binds-interpreter \
    lookup-nofollow
EXEC_SCRIPT_SRC=	${TOPSRC}/sys/kern/exec_script.c

exec_script_lock_functions.c: exec_script_lock_extract.py \
    swap_ioctl_extract.py ${EXEC_SCRIPT_SRC} ${KERN_EXEC_SRC}
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for exec_script extraction" >&2; \
		exit 2; \
	fi
	${PYTHON} exec_script_lock_extract.py --root ${TOPSRC} --output $@

exec_script_lock_test32: exec_script_lock_test.c exec_script_lock_functions.c
	${HOST_CC} ${SYSCALL_GATE_CFLAGS} ${ILP32} -o $@ exec_script_lock_test.c

.for mutation in ${EXEC_SCRIPT_LOCK_MUTANTS}
exec_script_lock_${mutation}.mutant.c: exec_script_lock_extract.py \
    swap_ioctl_extract.py ${EXEC_SCRIPT_SRC} ${KERN_EXEC_SRC}
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for exec_script extraction" >&2; \
		exit 2; \
	fi
	${PYTHON} exec_script_lock_extract.py --root ${TOPSRC} --output $@ \
	    --mutation ${mutation}

# A mutant leaves a release stub of the fixture uncalled.
exec_script_lock_${mutation}.mutant.test: exec_script_lock_test.c \
    exec_script_lock_${mutation}.mutant.c
	${HOST_CC} ${SYSCALL_GATE_CFLAGS} -Wno-unused-function ${ILP32} \
	    -DEXEC_SCRIPT_LOCK_FUNCTIONS='"exec_script_lock_${mutation}.mutant.c"' \
	    -o $@ exec_script_lock_test.c
.endfor

check-exec-script-lock-mutants: \
    ${EXEC_SCRIPT_LOCK_MUTANTS:@mutation@exec_script_lock_${mutation}.mutant.test@}
	@set -eu; for mutation in ${EXEC_SCRIPT_LOCK_MUTANTS}; do \
		output=exec_script_lock_$$mutation.mutant.out; \
		if ./exec_script_lock_$$mutation.mutant.test >$$output 2>&1; then \
			status=0; else status=$$?; fi; \
		case $$mutation in \
		lookup-locked) expected='the interpreter lookup runs with the script unlocked' ;; \
		release-unrecorded) expected='exec_script_check records the released script lock' ;; \
		finish-unlocks) expected='exec_finish leaves a lock another process took on the script' ;; \
		release-error-kept) expected="exec_finish keeps an error of the release out of the exec's result" ;; \
		caller-reset-dropped) expected='a plain file runs as the caller' ;; \
		noexec-ignored) expected='a file on a noexec mount is refused' ;; \
		nosuid-ignored) expected='a nosuid mount grants no set-ID credentials' ;; \
		script-bits-kept) expected="a set-ID script runs with the caller's credentials" ;; \
		script-bit-beside-interpreter-bit) expected="a set-group-ID interpreter leaves the user the caller's" ;; \
		interpreter-bits-dropped-after-script-bits) expected="a set-group-ID interpreter leaves the user the caller's" ;; \
		script-mount-binds-interpreter) expected="the script's nosuid mount does not bind its interpreter" ;; \
		lookup-nofollow) expected='execve looks up a user path and follows its links' ;; \
		esac; \
		first=$$(grep -m 1 '^FAIL ' $$output || true); \
		if [ "$$status" -ne 1 ] || [ "$$first" != "FAIL $$expected" ]; then \
			cat $$output >&2; \
			echo "FAIL exec script lock $$mutation mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS exec script lock $$mutation mutation rejected"; \
	done
	@set -eu; output=exec_script_lock_execve-call-dropped.mutant.out; \
	if ${PYTHON} exec_script_lock_extract.py --root ${TOPSRC} \
	    --output exec_script_lock_execve-call-dropped.mutant.c \
	    --mutation execve-call-dropped >$$output 2>&1; then \
		status=0; else status=$$?; fi; \
	expected="FAIL execve chooses the named file's credentials before the handlers run"; \
	if [ "$$status" -ne 1 ] || [ "$$(cat $$output)" != "$$expected" ] || \
	    [ -e exec_script_lock_execve-call-dropped.mutant.c ]; then \
		cat $$output >&2; \
		echo "FAIL exec script lock execve-call-dropped mutation rejection" >&2; \
		exit 1; \
	fi; \
	echo "PASS exec script lock execve-call-dropped mutation rejected"

.PHONY: check-exec-script-lock-mutants

# The RLIMIT_STACK call site of sendsig() in sig_machdep.c, extracted with
# rlimit_stack_admits(), driven just inside and just past the limit.
SENDSIG_STACK_MUTANTS=	limit-unchecked base-swapped frame-span-unchecked

sendsig_stack_limit_functions.c: sendsig_stack_limit_extract.py \
    sigreturn_context_extract.py swap_ioctl_extract.py ${SIGRETURN_SRC} \
    ${TOPSRC}/sys/kern/kern_resource.c
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for sendsig extraction" >&2; \
		exit 2; \
	fi
	${PYTHON} sendsig_stack_limit_extract.py --root ${TOPSRC} --output $@

sendsig_stack_limit_test32: sendsig_stack_limit_test.c \
    sendsig_stack_limit_functions.c ${SIGRETURN_HEADER_DEPS}
	${HOST_CC} ${SYSCALL_GATE_CFLAGS} ${ILP32} -o $@ \
	    sendsig_stack_limit_test.c

.for mutation in ${SENDSIG_STACK_MUTANTS}
sendsig_stack_limit_${mutation}.mutant.c: sendsig_stack_limit_extract.py \
    sigreturn_context_extract.py swap_ioctl_extract.py ${SIGRETURN_SRC} \
    ${TOPSRC}/sys/kern/kern_resource.c
	@if [ -z "${PYTHON}" ]; then \
		echo "PYTHON must name the interpreter for sendsig extraction" >&2; \
		exit 2; \
	fi
	${PYTHON} sendsig_stack_limit_extract.py --root ${TOPSRC} --output $@ \
	    --mutation ${mutation}

sendsig_stack_limit_${mutation}.mutant.test: sendsig_stack_limit_test.c \
    sendsig_stack_limit_${mutation}.mutant.c ${SIGRETURN_HEADER_DEPS}
	${HOST_CC} ${SYSCALL_GATE_CFLAGS} ${ILP32} \
	    -DSENDSIG_FUNCTIONS='"sendsig_stack_limit_${mutation}.mutant.c"' \
	    -o $@ sendsig_stack_limit_test.c
.endfor

check-sendsig-stack-limit-mutants: \
    ${SENDSIG_STACK_MUTANTS:@mutation@sendsig_stack_limit_${mutation}.mutant.test@}
	@set -eu; for mutation in ${SENDSIG_STACK_MUTANTS}; do \
		output=sendsig_stack_limit_$$mutation.mutant.out; \
		if ./sendsig_stack_limit_$$mutation.mutant.test >$$output 2>&1; \
		then status=0; else status=$$?; fi; \
		case $$mutation in \
		limit-unchecked) expected='a frame past the limit ends the process' ;; \
		base-swapped) expected='a frame at the limit is delivered' ;; \
		frame-span-unchecked) expected='an invalid alternate-stack frame ends the process' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F "FAIL $$expected" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL sendsig stack limit $$mutation mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS sendsig stack limit $$mutation mutation rejected"; \
	done

.PHONY: check-sendsig-stack-limit-mutants

# The narrow gate, which the root Makefile reaches as check-kernel-ilp32.
check-ilp32:
.if ${ILP32_OK} == "yes"
	@${MAKE} prf_test prf_log_test check-prf-log-mutant readlink_test check-readlink-mutant rwuio_test32 check-extract-function pipe_rw_contract32 pipe_rw_contract_single32 check-pipe-rw-mutants file_owner_test32 fionread_test32 sigauth_test \
	    exec_close_test32 check-exec-close-mutant \
	    swap_ioctl_test32 tty_local_mode_test32 mem_span_test32 \
	    ptrace_test32 rlimit_growth_test32 check-rlimit-growth-mutants \
	    exec_clear_test32 check-exec-clear-mutants \
	    exec_script_lock_test32 check-exec-script-lock-mutants \
	    hang_claims_test32 check-hang-claims-mutants \
	    sendsig_stack_limit_test32 check-sendsig-stack-limit-mutants \
	    mem_span_endpoint-admission.mutant32.test \
	    check-tty-local-mode-ilp32-mutant \
	    usercopy_span_test32 usercopy_span_endpoint_mutant syscall_args_test32 \
	    syscall_args_dispatch_mutant sigreturn_context_test32 sigreturn_context_xip_test32 \
	    check-sigreturn-mutants \
	    exec_elf_admission_test32 exec_elf_segment_span_mutant \
	    exec_elf_read_failure_mutant exec_finish_signal_mutant \
	    exec_elf_surrounding_contract_test32 exec_stack_geometry_mutant \
	    exec_elf_text_ownership_mutant exec_spool_lost-unmarked_mutant \
	    sysctl_test_compact sysctl_test_wide check-sysctl-proc-mutants \
	    ialloc_test ialloc_test_pico ialloc_test_diagnostic \
	    balloc_test balloc_test_pico check-balloc-mutants \
	    itrunc_order_test check-itrunc-order-mutants \
	    ufs_explicit_time_test ufs_explicit_time_bad \
	    ufs_explicit_time_signed_bad futimes_test32 \
	    check-futimes-mutants check-openat-ilp32 check-openat-mutants \
	    check-unlinkat-beneath-ilp32 check-unlinkat-beneath-mutants \
	    check-publishat-beneath-ilp32 check-publishat-beneath-mutants \
	    check-linkat-beneath-ilp32 check-linkat-beneath-mutants \
	    check-dirremove-ilp32 check-dirremove-mutants \
	    check-ufs-namespace-ilp32 check-ufs-namespace-mutants \
	    check-ufs-topology-ilp32 check-ufs-topology-mutants \
	    check-ufs-disk-ilp32 check-ufs-disk-mutants \
	    capacity_test buffer_busy_test buffer_busy_test_diagnostic \
	    check-capacity-mutants check-buffer-busy-mutants
	${TEST_EXECUTION} run kernel.printf.ilp32 -- ./prf_test
	${TEST_EXECUTION} run kernel.pipe-rw.ilp32 -- ./pipe_rw_contract32
	${TEST_EXECUTION} run kernel.pipe-rw-single.ilp32 -- ./pipe_rw_contract_single32
	${TEST_EXECUTION} run kernel.printf-log.ilp32 -- ./prf_log_test
	${TEST_EXECUTION} run kernel.readlink.ilp32 -- ./readlink_test
	${TEST_EXECUTION} run kernel.signal-auth.ilp32 -- ./sigauth_test
	${PYTHON} ${.CURDIR}/sigauth_mutate.py ${TOPSRC} ${HOST_CC:Q} \
	    ${.CURDIR}/sigauth_test.c ${.CURDIR}/sigauth_prot2.o \
	    ${.CURDIR}/sigauth_proc.o ${.CURDIR}/sigauth_shim.o \
	    ${.CURDIR}/hostkern32.o
	${TEST_EXECUTION} run kernel.rwuio.ilp32 -- ./rwuio_test32
	${TEST_EXECUTION} run kernel.file-owner.ilp32 -- ./file_owner_test32
	${TEST_EXECUTION} run kernel.exec-close.ilp32 -- ./exec_close_test32
	${TEST_EXECUTION} run kernel.fionread.ilp32 -- ./fionread_test32
	${TEST_EXECUTION} run kernel.swap-ioctl.ilp32 -- ./swap_ioctl_test32
	${TEST_EXECUTION} run kernel.tty-local-mode.ilp32 -- \
	    ./tty_local_mode_test32
	${TEST_EXECUTION} run kernel.mem-span.ilp32 -- ./mem_span_test32
	${TEST_EXECUTION} run kernel.ptrace.ilp32 -- ./ptrace_test32
	${TEST_EXECUTION} run kernel.rlimit-growth.ilp32 -- ./rlimit_growth_test32
	${TEST_EXECUTION} run kernel.exec-clear.ilp32 -- ./exec_clear_test32
	${TEST_EXECUTION} run kernel.exec-script-lock.ilp32 -- ./exec_script_lock_test32
	${TEST_EXECUTION} run kernel.hang-claims.ilp32 -- ./hang_claims_test32
	${TEST_EXECUTION} run kernel.sendsig-stack-limit.ilp32 -- \
	    ./sendsig_stack_limit_test32
	@if ./mem_span_endpoint-admission.mutant32.test \
	    >mem_span_endpoint-admission.mutant32.out 2>&1; then status=0; \
	else status=$$?; fi; \
	if [ "$$status" -ne 1 ] || \
	    ! grep -F "discontiguous_error == EFAULT" \
	    mem_span_endpoint-admission.mutant32.out >/dev/null || \
	    ! grep -F "wrapped_error == EFAULT" \
	    mem_span_endpoint-admission.mutant32.out >/dev/null; then \
		cat mem_span_endpoint-admission.mutant32.out >&2; \
		echo "FAIL memory-device ILP32 endpoint mutation" >&2; \
		exit 1; \
	fi; \
	echo "PASS memory-device ILP32 endpoint mutation rejected"
	${TEST_EXECUTION} run kernel.usercopy-span.ilp32 -- ./usercopy_span_test32
	${TEST_EXECUTION} run kernel.syscall-arguments.ilp32 -- ./syscall_args_test32
	@if ./syscall_args_dispatch_mutant; then status=0; else status=$$?; fi; \
	if [ "$$status" -ne 1 ]; then \
		echo "FAIL syscall dispatch mutation returned $$status, expected 1" >&2; \
		exit 1; \
	fi; \
	echo "PASS syscall dispatch-after-failure mutation rejected"
	${TEST_EXECUTION} run kernel.sigreturn-context.ilp32 -- \
	    ./sigreturn_context_test32
	${TEST_EXECUTION} run kernel.sigreturn-context-xip.ilp32 -- \
	    ./sigreturn_context_xip_test32
	${TEST_EXECUTION} run kernel.elf-admission.ilp32 -- \
	    ./exec_elf_admission_test32
	@if ./exec_elf_segment_span_mutant; then status=0; else status=$$?; fi; \
	if [ "$$status" -ne 1 ]; then \
		echo "FAIL ELF segment-span mutation returned $$status, expected 1" >&2; \
		exit 1; \
	fi; \
	echo "PASS ELF segment-span mutation rejected"
	@if ./exec_elf_read_failure_mutant; then status=0; else status=$$?; fi; \
	if [ "$$status" -ne 1 ]; then \
		echo "FAIL ELF read-failure mutation returned $$status, expected 1" >&2; \
		exit 1; \
	fi; \
	echo "PASS ELF read-failure mutation rejected"
	@if ./exec_finish_signal_mutant; then status=0; else status=$$?; fi; \
	if [ "$$status" -ne 1 ]; then \
		echo "FAIL exec signal-termination mutation returned $$status, expected 1" >&2; \
		exit 1; \
	fi; \
	echo "PASS exec signal-termination mutation rejected"
	${TEST_EXECUTION} run kernel.elf-surrounding-contract.ilp32 -- \
	    ./exec_elf_surrounding_contract_test32
	@if ./exec_stack_geometry_mutant; then status=0; else status=$$?; fi; \
	if [ "$$status" -ne 1 ]; then \
		echo "FAIL stack geometry mutation returned $$status, expected 1" >&2; \
		exit 1; \
	fi; \
	echo "PASS stack geometry mutation rejected"
	@if ./exec_elf_text_ownership_mutant; then status=0; else status=$$?; fi; \
	if [ "$$status" -ne 1 ]; then \
		echo "FAIL ELF text ownership mutation returned $$status, expected 1" >&2; \
		exit 1; \
	fi; \
	echo "PASS ELF text ownership mutation rejected"
	@for mutation in lost-unmarked; do \
		if ./exec_spool_$${mutation}_mutant; then status=0; else status=$$?; fi; \
		if [ "$$status" -ne 1 ]; then \
			echo "FAIL exec spool-loss $$mutation mutation returned $$status, expected 1" >&2; \
			exit 1; \
		fi; \
		echo "PASS exec spool-loss $$mutation mutation rejected"; \
	done
	@if ./usercopy_span_endpoint_mutant; then status=0; else status=$$?; fi; \
	if [ "$$status" -ne 1 ]; then \
		echo "FAIL user-copy endpoint mutation returned $$status, expected 1" >&2; \
		exit 1; \
	fi; \
	echo "PASS user-copy endpoint mutation rejected"
	${TEST_EXECUTION} run kernel.sysctl-compact.ilp32 -- ./sysctl_test_compact
	${TEST_EXECUTION} run kernel.sysctl-wide.ilp32 -- ./sysctl_test_wide
	${TEST_EXECUTION} run kernel.inode.ilp32 -- ./ialloc_test
	${TEST_EXECUTION} run kernel.inode-pico.ilp32 -- ./ialloc_test_pico
	${TEST_EXECUTION} run kernel.inode-diagnostic.ilp32 -- ./ialloc_test_diagnostic
	${TEST_EXECUTION} run kernel.block.ilp32 -- ./balloc_test
	${TEST_EXECUTION} run kernel.block-pico.ilp32 -- ./balloc_test_pico
	${TEST_EXECUTION} run kernel.itrunc-order.ilp32 -- ./itrunc_order_test
	${TEST_EXECUTION} run kernel.explicit-time.ilp32 -- ./ufs_explicit_time_test
	${TEST_EXECUTION} run kernel.explicit-time-negative.ilp32 -- ./ufs_explicit_time_bad
	${TEST_EXECUTION} run kernel.explicit-time-signed-negative.ilp32 -- ./ufs_explicit_time_signed_bad
	${TEST_EXECUTION} run kernel.futimes.ilp32 -- ./futimes_test32
	${TEST_EXECUTION} run kernel.capacity.ilp32 -- ./capacity_test
	${TEST_EXECUTION} run kernel.buffer-busy.ilp32 -- ./buffer_busy_test
	${TEST_EXECUTION} run kernel.buffer-busy-diagnostic.ilp32 -- ./buffer_busy_test_diagnostic
.else
	${TEST_EXECUTION} skip kernel.printf.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.printf-log.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.readlink.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.signal-auth.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.rwuio.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.pipe-rw.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.pipe-rw-single.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.file-owner.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.exec-close.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.fionread.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.swap-ioctl.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.tty-local-mode.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.tty-local-mode.signed-shift-negative "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.mem-span.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.ptrace.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.rlimit-growth.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.hang-claims.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.exec-clear.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.sendsig-stack-limit.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.usercopy-span.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.syscall-arguments.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.sigreturn-context-xip.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.sigreturn-context.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.elf-admission.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.elf-surrounding-contract.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.sysctl-compact.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.sysctl-wide.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.inode.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.inode-pico.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.inode-diagnostic.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.itrunc-order.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.block.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.block-pico.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.explicit-time.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.explicit-time-negative.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.futimes.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.openat-namei.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.openat-namei-multifs.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.openat.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.unlinkat-beneath.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.linkat-beneath.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.dirremove.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.ufs-namespace.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.ufs-topology.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.ufs-disk.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.ufs-disk-diagnostic.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.capacity.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.buffer-busy.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
	${TEST_EXECUTION} skip kernel.buffer-busy-diagnostic.ilp32 "check-kernel-ilp32: ${HOST_CC} cannot compile and execute ILP32 binaries"
.endif

# The V7 format descriptor: the inode layer built with V7FS, the NetBSD
# core in usr.sbin/v7fs and v7_check.py must agree on one volume, and
# each mutant of the kernel sources must break the agreement.
#
# The inode layer keeps disk addresses and sizes in 32-bit fields, so the
# gate builds it at -m32 under the undefined-behavior sanitizer, the pair
# TTY_LOCAL_MODE_ILP32_UBSAN_OK probes.
V7_FORMAT_WORK=	v7-format-work
check-v7-format:
.if ${ILP32_OK} == "yes" && ${TTY_LOCAL_MODE_ILP32_UBSAN_OK} == "yes"
check-v7-format: ${MACHINE_STAMP} v7_format_check.sh v7_format_test.c \
    v7_format_host.c v7_format_mutate.py v7_check.py hostkern.c
	${MAKE} -C ${TOPSRC}/usr.sbin/v7fs host
	rm -rf ${V7_FORMAT_WORK}
	PYTHON=${PYTHON:Q} HOST_CC=${HOST_CC:Q} \
	    ${TEST_EXECUTION} run kernel.v7-format.ilp32 -- \
	    sh ./v7_format_check.sh ${TOPSRC:Q} ${V7_FORMAT_WORK}
.else
	${TEST_EXECUTION} skip kernel.v7-format.ilp32 \
	    "V7 format descriptor: ILP32 sanitizer runtime unavailable"
.endif

check: ${PROGS} ${SHUTDOWN_CHECKS} check-fork-swap-refusal check-swap-lost \
	check-loadav-precision \
	check-swap-lost-io check-swap-temp-lost \
    check-rmap-ring-mutants check-swap-ring-io \
    check-v7-format \
	check-swap-exchange-headroom check-swap-exchange-inplace \
    check-credential-sanitizer \
    check-rwuio-mutants check-rwuio-sanitizer \
    check-file-owner-mutants check-file-owner-sanitizer \
    check-file-status-mutants check-fionread-mutants \
    check-fionread-sanitizer check-swap-ioctl-mutants \
    check-swap-ioctl-sanitizer check-tty-local-mode-mutants \
    check-tty-local-mode-sanitizer check-mem-span-mutants \
    check-mem-span-sanitizer check-ptrace-mutants check-ptrace-sanitizer \
    check-sigreturn-sanitizer check-usb-console check-clist-mutants
	@for prog in ${PROGS}; do \
		echo "run ./$$prog"; \
		./$$prog || exit 1; \
	done

# The production loadav() of sys/kern/vm_sched.c on held and vanishing loads,
# against the 2.11BSD function it replaced; see loadav_precision.py.
check-loadav-precision:
	${PYTHON} loadav_precision.py

.PHONY: check-loadav-precision

clean:
	rm -rf ${V7_FORMAT_WORK}
	rm -f pipe_rw_function.c pipe_rw_contract32 pipe_rw_contract_single32 \
	    pipe_rw_*.mutant.c pipe_rw_*.mutant32.test
	rm -f ${FORK_SWAP_FUNCTIONS} fork_swap_test fork_swap_test_compact \
	    fork_swap_test_lost \
	    fork_swap_test_wide fork_swap_test_diagnostic fork_swap_test_full \
	    fork_swap_test_unaligned fork_swap_nopool.o fork_swap_rmap*.o \
	    fork_swap_*.mutant.c \
	    fork_swap_*.mutant.test fork_swap_*.mutant.out
	rm -f swap_exchange_inplace_test swap_exchange_inplace_vm_swap.o \
	    swap_exchange_inplace_*.mutant.c \
	    swap_exchange_inplace_*.mutant.o \
	    swap_exchange_inplace_*.mutant.test \
	    swap_exchange_inplace_*.mutant.out
	rm -f ${PROGS} hostkern.o rmap_ring_*.mutant.* swap_ring_io_test \
	    swap_ring_io*.mutant.* swap_lost_io_test swap_lost_io_*.mutant.*
	rm -f ${USB_CONSOLE_DRIVER} usb_console_test usb_console_*.o \
	    usb_console_*.mutant.*
	rm -f rmap_kernel_compact.o rmap_kernel_wide.o rmap_kernel_diagnostic.o
	rm -f ${SWAP_IOCTL_FUNCTION} swap_ioctl_function.o swap_ioctl_rmap.o
	rm -f swap_ioctl_test32 swap_ioctl_function32.o swap_ioctl_rmap32.o
	rm -f swap_ioctl_test_sanitized swap_ioctl_function_sanitized.o \
	    swap_ioctl_rmap_sanitized.o swap_ioctl_hostkern_sanitized.o
	rm -f rlimit_growth_functions.c rlimit_growth_test32 \
	    rlimit_growth_*.mutant.c rlimit_growth_*.mutant.test \
	    rlimit_growth_*.mutant.out
	rm -f exec_clear_functions.c exec_clear_test32 \
	    exec_clear_*.mutant.c exec_clear_*.mutant.test \
	    exec_clear_*.mutant.out
	rm -f exec_script_lock_functions.c exec_script_lock_test32 \
	    exec_script_lock_*.mutant.c exec_script_lock_*.mutant.test \
	    exec_script_lock_*.mutant.out
	rm -f sendsig_stack_limit_functions.c sendsig_stack_limit_test32 \
	    sendsig_stack_limit_*.mutant.c sendsig_stack_limit_*.mutant.test \
	    sendsig_stack_limit_*.mutant.out
	rm -f ${PTRACE_FUNCTIONS} ptrace_test32 ptrace_test_sanitized \
	    ptrace_hostkern_sanitized.o
	rm -f ptrace_*.mutant.c ptrace_*.mutant.test ptrace_*.mutant.out
	rm -f ptrace_syscall.o ptrace_syscall_clobber.S \
	    ptrace_syscall_clobber.o ptrace_syscall_clobber.out \
	    ptrace_syscall_postrestore_clobber.S \
	    ptrace_syscall_postrestore_clobber.o \
	    ptrace_syscall_postrestore_clobber.out
	rm -f ${SWAP_TEMP_FUNCTION} swap_temp_uio.o swap_temp_lost_test \
	    swap_temp_*.mutant.c swap_temp_*.mutant.test swap_temp_*.mutant.out
	rm -f swap_ioctl_*.mutant.c swap_ioctl_*.mutant.o \
	    swap_ioctl_*.mutant.test swap_ioctl_*.mutant.out
	rm -f clist_catq_one_pass.mutant.* clist_catq_early_unmask.mutant.*
	rm -f uio_kernel.o clist_kernel.o
	rm -f shutdown_sync_kernel.o shutdown_sync_test
	rm -f shutdown_sync_*.mutant.c shutdown_sync_*.mutant.o \
	    shutdown_sync_*.mutant.test
	rm -f cred_prot.o cred_prot2.o cred_proc.o
	rm -f cred_test_sanitized cred_prot_sanitized.o cred_prot2_sanitized.o \
	    cred_proc_sanitized.o hostkern_sanitized.o
	rm -f resource_kernel.o resource_proc.o
	rm -f prf_kernel.o prf_shim.o prf_log_kernel.o prf_log_shim.o hostkern32.o prf_test prf_log_test prf_ttycheckoutq.c prf_*.mutant.c prf_*.mutant.o prf_*.mutant.test prf_*.mutant.out
	rm -f readlink_kernel.o readlink_test readlink_functions.c \
	    readlink.*.mutant.c readlink.*.mutant.o \
	    readlink.*.mutant.test readlink.*.mutant.out
	rm -f sigauth_sig.o sigauth_prot2.o sigauth_proc.o sigauth_shim.o sigauth_test
	rm -f rwuio_kernel.o rwuio_kernel32.o rwuio_shim32.o rwuio_test32
	rm -f rwuio_jump.o rwuio_jump32.o
	rm -f rwuio_*.mutant.c rwuio_*.mutant.o rwuio_*.mutant.test \
	    rwuio_*.mutant.out
	rm -f rwuio_test_sanitized rwuio_kernel_sanitized.o \
	    rwuio_jump_sanitized.o rwuio_hostkern_sanitized.o
	rm -f file_owner_test file_owner_descrip.o file_owner_generic.o
	rm -f file_owner_test32 file_owner_descrip32.o file_owner_generic32.o
	rm -f exec_close_test32 exec_close_descrip32.o exec_close_detach.mutant.c \
	    exec_close_detach.mutant.o exec_close_detach.mutant.test \
	    exec_close_detach.mutant.out
	rm -f file_owner_test_sanitized file_owner_descrip_sanitized.o \
	    file_owner_generic_sanitized.o file_owner_hostkern_sanitized.o
	rm -f file_owner_*.mutant.c file_owner_*.mutant.o \
	    file_owner_*.mutant.test file_owner_*.mutant.out
	rm -f file_status_*.mutant.c file_status_*.mutant.o \
	    file_status_*.mutant.test file_status_*.mutant.out
	rm -f fionread_test fionread_generic.o fionread_inode.o
	rm -f fionread_test32 fionread_generic32.o fionread_inode32.o
	rm -f fionread_test_sanitized fionread_generic_sanitized.o \
	    fionread_inode_sanitized.o fionread_hostkern_sanitized.o \
	    ${FIONREAD_IOCTL_FUNCTION} ${FIONREAD_INODE_FUNCTION}
	rm -f fionread_*.mutant.c fionread_*.mutant.o \
	    fionread_*.mutant.test fionread_*.mutant.out
	rm -f tty_local_mode_test tty_local_mode_test32 tty_layout_contract.o \
	    tty_layout_contract.d ${TTY_LAYOUT_BAD_OUTPUT} \
	    tty_local_mode_test_sanitized ${TTY_LOCAL_MODE_FUNCTIONS}
	rm -f tty_local_mode_*.mutant.c tty_local_mode_*.mutant.test \
	    tty_local_mode_*.mutant.out
	rm -f ${MEM_SPAN_FUNCTIONS} mem_span_kernel.o mem_span_kernel32.o \
	    mem_span_test32 mem_span_test_sanitized mem_span_kernel_sanitized.o \
	    mem_span_hostkern_sanitized.o
	rm -f mem_span_*.mutant.c mem_span_*.mutant.o \
	    mem_span_*.mutant.test mem_span_*.mutant.out \
	    mem_span_*.mutant32.o mem_span_*.mutant32.test \
	    mem_span_*.mutant32.out
	rm -f usercopy_functions.c usercopy_endpoint_mutant.c
	rm -f usercopy_span_test32 usercopy_span_endpoint_mutant
	rm -f syscall_args_block.c syscall_args_dispatch_mutant.c
	rm -f syscall_args_test32 syscall_args_dispatch_mutant
	rm -f sigreturn_context_function.c sigreturn_context_test32 sigreturn_context_xip_test32 \
	    sigreturn_context_test_sanitized
	rm -f sigreturn_context_*.mutant.c sigreturn_context_*.mutant.test \
	    sigreturn_context_*.mutant.out
	rm -f exec_elf_admission_function.c exec_elf_segment_span_mutant.c \
	    exec_elf_read_failure_mutant.c exec_finish_function.c \
	    exec_finish_signal_mutant.c exec_estab_function.c \
	    exec_setupstack_function.c exec_setupstack_geometry_mutant.c \
	    exec_elf_text_ownership_mutant.c swaptext_function.c \
	    exec_text_release_function.c exec_setupstack_lost-unmarked_mutant.c
	rm -f exec_elf_admission_test32 exec_elf_segment_span_mutant \
	    exec_elf_read_failure_mutant exec_finish_signal_mutant \
	    exec_elf_surrounding_contract_test32 exec_stack_geometry_mutant \
	    exec_elf_text_ownership_mutant exec_spool_lost-unmarked_mutant
	rm -f sysctl_kernel_compact.o sysctl_kernel_wide.o sysctl_shim.o
	rm -f sysctl_vmswp_compact.o sysctl_vmswp_wide.o sysctl_proc_*.mutant.*
	rm -f sysctl_test_compact sysctl_test_wide
	rm -f ialloc_kernel.o ialloc_kernel_pico.o ialloc_kernel_diagnostic.o
	rm -f ialloc_shim.o ialloc_shim_pico.o
	rm -f ialloc_test ialloc_test_pico ialloc_test_diagnostic
	rm -f balloc_kernel.o balloc_kernel_pico.o
	rm -f balloc_shim.o balloc_shim_pico.o
	rm -f balloc_test balloc_test_pico balloc_*.mutant.c balloc_*.mutant.o \
	    balloc_*.mutant.test balloc_*.mutant.out
	rm -f itrunc_order_kernel.o itrunc_order_test itrunc_order_*.mutant.c \
	    itrunc_order_*.mutant.o itrunc_order_*.mutant.test \
	    itrunc_order_*.mutant.out
	rm -f trim_order_test trim_order.img trim_order_*.o trim_order_*.mutant.* \
	    trim_flash.o trim_flash_driver.c trim_dhara_*.o \
	    ${TRIM_FLASH_SHIM}/ioctl.h ${TRIM_FLASH_SHIM}/stdint.h
	@for directory in trim_flash_shim/sys trim_flash_shim; do \
		if [ -d $$directory ]; then rmdir $$directory; fi; \
	done
	rm -f ufs_explicit_time_kernel.o ufs_explicit_time_bad_kernel.o \
	    ufs_explicit_time_signed_bad_kernel.o ufs_explicit_time_cred.o
	rm -f ufs_explicit_time_test ufs_explicit_time_bad \
	    ufs_explicit_time_signed_bad ufs_fio_noatime_bad.c \
	    ufs_fio_signed_unset_bad.c
	rm -f futimes_kernel32.o futimes_test32
	rm -f futimes_*.mutant.c futimes_*.mutant.o futimes_*.mutant.test \
	    futimes_*.mutant.out
	rm -f openat_namei32.o openat_namei_multifs32.o openat_vnops32.o \
	    openat_syscalls32.o openat_namei_test32 \
	    openat_bmap32.o openat_bmap_multifs32.o \
	    openat_namei_multifs_test32 openat_test32
	rm -f openat_*.mutant.c openat_*.mutant.o openat_*.mutant.test \
	    openat_*.mutant.out
	rm -f unlinkat_beneath_functions.c unlinkat_beneath_namei32.o \
	    unlinkat_beneath_syscalls32.o unlinkat_beneath_test32
	rm -f unlinkat_beneath_*.mutant.c unlinkat_beneath_*.mutant.o \
	    unlinkat_beneath_*.mutant.test unlinkat_beneath_*.mutant.out
	rm -f publishat_beneath_functions.c publishat_beneath_syscalls32.o \
	    publishat_beneath_test32 publishat_beneath_namei_test32
	rm -f publishat_beneath_*.mutant.c publishat_beneath_*.mutant.o \
	    publishat_beneath_*.mutant.test publishat_beneath_*.mutant.out
	rm -f linkat_beneath_functions.c linkat_beneath_syscalls32.o \
	    linkat_beneath_test32
	rm -f linkat_beneath_*.mutant.c linkat_beneath_*.mutant.o \
	    linkat_beneath_*.mutant.test linkat_beneath_*.mutant.out
	rm -f dirremove_kernel32.o dirremove_test32
	rm -f dirremove_*.mutant.c dirremove_*.mutant.o \
	    dirremove_*.mutant.test dirremove_*.mutant.out
	rm -f ufs_namespace_kernel32.o ufs_namespace_test32
	rm -f ufs_namespace_*.mutant.c ufs_namespace_*.mutant.o \
	    ufs_namespace_*.mutant.test ufs_namespace_*.mutant.out
	rm -f ufs_topology_functions.c ufs_topology_syscalls32.o \
	    ufs_topology_test32
	rm -f ufs_topology_*.mutant.c ufs_topology_*.mutant.o \
	    ufs_topology_*.mutant.test ufs_topology_*.mutant.out
	rm -f ufs_disk_*.o ufs_disk_test ufs_disk_test_diagnostic ufs_disk_conf_functions.c \
	    ufs_disk_flash_functions.c ufs_disk_stm32_unit_functions.c ufs_disk_*.mutant.c \
	    ufs_disk_*.mutant.functions.c ufs_disk_*.mutant.o \
	    ufs_disk_*.mutant.test ufs_disk_*.mutant.out
	rm -f capacity_kernel.o capacity_uarea.o capacity_test
	rm -f diag_stats_kernel.o diag_stats_test diag_stats_*.mutant.c \
	    diag_stats_*.mutant.o diag_stats_*.mutant.test \
	    diag_stats_*.mutant.out
	rm -f capacity_*.mutant.c capacity_*.mutant.o capacity_*.mutant.test
	rm -f buffer_busy_kernel.o buffer_busy_capacity.o buffer_busy_uarea.o \
	    buffer_busy_kernel_diagnostic.o buffer_busy_test \
	    buffer_busy_test_diagnostic
	rm -f buffer_busy_*.mutant.c buffer_busy_*.mutant.o \
	    buffer_busy_*.mutant.test buffer_busy_*.mutant.out
	rm -f machine/*.h ${MACHINE_STAMP}
	@if [ -d machine ]; then rmdir machine; fi
	rm -f ${CONSOLE_C17_MACHINE}/machine/*.h ${CONSOLE_C17_STAMP}
	@if [ -d ${CONSOLE_C17_MACHINE}/machine ]; then \
		rmdir ${CONSOLE_C17_MACHINE}/machine; \
	fi
	@if [ -d ${CONSOLE_C17_MACHINE} ]; then rmdir ${CONSOLE_C17_MACHINE}; fi

.PHONY: all check check-ilp32 check-shutdown check-shutdown-mutants \
	check-rmap-ring-mutants check-swap-ring-io check-sysctl-proc-mutants \
	check-shutdown-order check-capacity-mutants check-credential-sanitizer \
	check-buffer-busy-mutants check-balloc-mutants \
	check-rwuio-mutants check-rwuio-sanitizer \
	check-file-owner-mutants check-file-owner-native-mutants \
	check-file-owner-ubsan-mutant check-file-owner-ubsan-oracle \
	check-file-owner-linker-flags \
	check-file-owner-sanitizer check-file-status-mutants \
	check-fionread-mutants check-fionread-sanitizer \
	check-ptrace-mutants check-ptrace-sanitizer check-ptrace-libc-abi \
	check-futimes-mutants check-openat-ilp32 check-openat-mutants \
	check-unlinkat-beneath-ilp32 check-unlinkat-beneath-mutants \
	check-publishat-beneath-ilp32 check-publishat-beneath-mutants \
	check-linkat-beneath-ilp32 check-linkat-beneath-mutants \
	check-dirremove-ilp32 check-dirremove-mutants \
	check-ufs-namespace-ilp32 check-ufs-namespace-mutants \
	check-ufs-topology-ilp32 check-ufs-topology-mutants \
	check-ufs-disk-ilp32 check-ufs-disk-mutants \
	check-tty-local-mode-mutants check-tty-local-mode-ubsan-oracle \
	check-tty-local-mode-ilp32-mutant \
	check-tty-local-mode-sanitizer check-tty-layout-cross \
	check-console-c17-cross tty-layout-contract-force clean

# Exact production ownership definitions with modeled codec and storage I/O.
FORK_SWAP_FUNCTIONS= fork_swap_functions.c
FORK_SWAP_MUTANTS= quota-off-by-one quota-zombie-effective ignore-reservation-refusal publish-allproc-early \
    advance-cursor-on-failure allocate-again-on-copy \
    child-sidl-during-copy omit-release-wakeup notify-before-release \
    ignore-copy-owner ignore-copy-state ignore-commit-owner \
    ignore-commit-state ignore-cancel-state omit-text-release \
    omit-swapin-ram-wakeup notify-before-swapin-restore \
    child-result-zero parent-result-one fork-child-rval-parent \
    refusal-result-child write-empty-data-segment write-empty-stack-segment \
    accept-unreserved-state sched-drop-sload-restore sched-drop-requeue \
    sched-swapin-after-refusal sched-unreserved-swapout \
    sched-sleep-after-refusal sched-reselect-refused sched-keep-refused-marks \
    early-exchange-count swap-pool-reasons misbin-shortfall-boundary \
    slot-66-without-fork
# The holder scan exists under DIAGNOSTIC alone. Each mutant is named with the
# fork_swap_test.c case whose panic it must change first.
FORK_SWAP_DIAG_MUTANTS= holder-inode-unseen inode_holder_stops_the_kernel \
    holder-buffer-unseen buffer_holder_stops_the_kernel \
    holder-inode-flag-ignored released_inode_lets_its_holder_out \
    holder-buffer-flag-ignored released_buffer_lets_its_holder_out \
    holder-inode-slot-ignored inode_of_another_process_lets_proc_out \
    holder-buffer-slot-ignored buffer_of_another_process_lets_proc_out
# The unaligned fixture drops SwapRAM and SWAP_IMAGE_ALIGN so the three-extent
# malloc3() arms of vm_swap.c execute; its mutants live in those arms.
FORK_SWAP_UNALIGNED_MUTANTS= omit-release-segment-free omit-cancel-segment-free
FORK_SWAP_CFLAGS= ${GATE_CFLAGS} -Wno-int-to-pointer-cast -Wno-pointer-to-int-cast \
    -Wno-deprecated-non-prototype \
    -DSWAPRAM -DSWAPRAM_KB=16 -DSTORAGE_STATS -DUCB_METER
FORK_SWAP_UNALIGNED_CFLAGS= ${FORK_SWAP_CFLAGS:N-DSWAPRAM} \
    -DFORK_SWAP_UNALIGNED -DCOMPACT_SWAPMAP
FORK_SWAP_NOPOOL_CFLAGS= ${FORK_SWAP_CFLAGS:N-DSWAPRAM} -DCOMPACT_SWAPMAP
FORK_SWAP_DEPS= fork_swap_test.c ${FORK_SWAP_FUNCTIONS} hostkern.o \
    hostkern_kern.c hostkern.h ${MACHINE_STAMP} \
    ${TOPSRC}/sys/sys/vmsystm.h ${TOPSRC}/sys/sys/proc.h \
    ${TOPSRC}/sys/arch/rp2040/include/swapram.h \
    ${TOPSRC}/sys/arch/rp2040/rp2040/swapram_pool.c
${FORK_SWAP_FUNCTIONS}: fork_swap_extract.py swap_ioctl_extract.py \
    ${TOPSRC}/sys/kern/kern_fork.c ${TOPSRC}/sys/kern/vm_swap.c \
    ${TOPSRC}/sys/kern/exec_aout.c ${TOPSRC}/sys/kern/init_main.c \
    ${TOPSRC}/sys/kern/vm_sched.c ${TOPSRC}/sys/arch/rp2040/rp2040/swapram.c \
    ${TOPSRC}/sys/kern/kern_exit.c ${TOPSRC}/sys/kern/ufs_inode.c \
    ${TOPSRC}/sys/kern/ufs_bio.c ${TOPSRC}/sys/kern/syscalls.master
	${PYTHON} fork_swap_extract.py --root ${TOPSRC} --output $@

.for shape in compact wide diagnostic full
FORK_SWAP_DEFS_compact= -DCOMPACT_SWAPMAP
FORK_SWAP_DEFS_wide=
FORK_SWAP_DEFS_diagnostic= -DCOMPACT_SWAPMAP -DDIAGNOSTIC
FORK_SWAP_DEFS_full= -DCOMPACT_SWAPMAP -DFORK_SWAP_FULL_MAP
fork_swap_rmap_${shape}.o: ${TOPSRC}/sys/kern/subr_rmap.c ${MACHINE_STAMP}
	${HOST_CC} ${FORK_SWAP_CFLAGS} ${FORK_SWAP_DEFS_${shape}} \
	    -c -o $@ ${TOPSRC}/sys/kern/subr_rmap.c

fork_swap_test_${shape}: ${FORK_SWAP_DEPS} fork_swap_rmap_${shape}.o
	${HOST_CC} ${FORK_SWAP_CFLAGS} ${FORK_SWAP_DEFS_${shape}} -o $@ \
	    fork_swap_test.c ${TOPSRC}/sys/arch/rp2040/rp2040/swapram_pool.c \
	    hostkern_kern.c hostkern.o fork_swap_rmap_${shape}.o
.endfor

.for mutation in ${FORK_SWAP_MUTANTS}
fork_swap_${mutation}.mutant.c: fork_swap_mutate.py ${FORK_SWAP_FUNCTIONS}
	${PYTHON} fork_swap_mutate.py --source ${FORK_SWAP_FUNCTIONS} \
	    --output $@ --mutation ${mutation}

fork_swap_${mutation}.mutant.test: fork_swap_${mutation}.mutant.c \
    ${FORK_SWAP_DEPS} fork_swap_rmap_compact.o
	${HOST_CC} ${FORK_SWAP_CFLAGS} -DCOMPACT_SWAPMAP \
	    -DFORK_SWAP_FUNCTIONS='"fork_swap_${mutation}.mutant.c"' \
	    -o $@ fork_swap_test.c \
	    ${TOPSRC}/sys/arch/rp2040/rp2040/swapram_pool.c \
	    hostkern_kern.c hostkern.o fork_swap_rmap_compact.o
.endfor

.for mutation in ${SWAP_EXCHANGE_MUTANTS}
fork_swap_${mutation}.mutant.c: fork_swap_mutate.py ${FORK_SWAP_FUNCTIONS}
	${PYTHON} fork_swap_mutate.py --source ${FORK_SWAP_FUNCTIONS} \
	    --output $@ --mutation ${mutation}

fork_swap_${mutation}.mutant.test: fork_swap_${mutation}.mutant.c \
    ${FORK_SWAP_DEPS} fork_swap_rmap_compact.o
	${HOST_CC} ${FORK_SWAP_CFLAGS} -DCOMPACT_SWAPMAP \
	    -DFORK_SWAP_FUNCTIONS='"fork_swap_${mutation}.mutant.c"' \
	    -o $@ fork_swap_test.c \
	    ${TOPSRC}/sys/arch/rp2040/rp2040/swapram_pool.c \
	    hostkern_kern.c hostkern.o fork_swap_rmap_compact.o
.endfor

# The same definitions for a kernel whose swap device can leave
# (SDSWAP_ENABLED, swap_lost in sys/systm.h): every scenario above with the
# option compiled in, then the device model failing each transfer of a fork,
# a swap-out and a swap-in, and the retirement rules of swap_lost_sweep().
FORK_SWAP_LOST_MUTANTS= lost-fork-no-unwind lost-fork-keep-files lost-fork-keep-directory lost-fork-keep-text lost-fork-keep-pidhash \
    lost-swapin-loads lost-copy-commits lost-copy-keeps-lock lost-sched-swapin-over-resident lost-sched-no-sweep \
    lost-sched-drop-resident lost-sweep-kills-pool lost-sweep-kills-system lost-reserve-after-loss lost-exchange-on-removable \
    lost-init-retired lost-sleeper-queued lost-children-kept lost-init-unwoken \
    lost-parent-untold lost-status-clean lost-zombie-hashed lost-no-fallback \
    lost-retire-keeps-blocks lost-fallback-ignores-holder lost-timeout-kept \
    lost-keyevs-kept lost-traced-child-kept lost-stopped-child-kept
# The kernels that define SDSWAP_ENABLED are the PicoCalc ones, so the lost
# fixture also compiles the PICOCALC_ENABLED arms (lcdcons_procexit()).
FORK_SWAP_LOST_DEFS= -DCOMPACT_SWAPMAP -DSDSWAP_ENABLED -DPICOCALC_ENABLED
fork_swap_test_lost: ${FORK_SWAP_DEPS} fork_swap_rmap_compact.o
	${HOST_CC} ${FORK_SWAP_CFLAGS} ${FORK_SWAP_LOST_DEFS} \
	    -o $@ fork_swap_test.c \
	    ${TOPSRC}/sys/arch/rp2040/rp2040/swapram_pool.c \
	    hostkern_kern.c hostkern.o fork_swap_rmap_compact.o

.for mutation in ${FORK_SWAP_LOST_MUTANTS}
fork_swap_${mutation}.mutant.c: fork_swap_mutate.py ${FORK_SWAP_FUNCTIONS}
	${PYTHON} fork_swap_mutate.py --source ${FORK_SWAP_FUNCTIONS} \
	    --output $@ --mutation ${mutation}

fork_swap_${mutation}.mutant.test: fork_swap_${mutation}.mutant.c \
    ${FORK_SWAP_DEPS} fork_swap_rmap_compact.o
	${HOST_CC} ${FORK_SWAP_CFLAGS} ${FORK_SWAP_LOST_DEFS} \
	    -DFORK_SWAP_FUNCTIONS='"fork_swap_${mutation}.mutant.c"' \
	    -o $@ fork_swap_test.c \
	    ${TOPSRC}/sys/arch/rp2040/rp2040/swapram_pool.c \
	    hostkern_kern.c hostkern.o fork_swap_rmap_compact.o
.endfor

check-swap-lost: fork_swap_test_lost \
    ${FORK_SWAP_LOST_MUTANTS:@mutation@fork_swap_${mutation}.mutant.test@}
	./fork_swap_test_lost
	@set -eu; for mutation in ${FORK_SWAP_LOST_MUTANTS}; do \
		output=fork_swap_$$mutation.mutant.out; \
		if ./fork_swap_$$mutation.mutant.test >$$output 2>&1; then \
			status=0; else status=$$?; fi; \
		if [ "$$status" -ne 1 ] || ! grep -F "FAIL" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL swap lost $$mutation rejection" >&2; exit 1; \
		fi; \
		echo "PASS swap lost $$mutation rejected: $$(grep -F FAIL $$output | head -1)"; \
	done

fork_swap_nopool.o: ${TOPSRC}/sys/kern/vm_swap.c ${MACHINE_STAMP}
	${HOST_CC} ${FORK_SWAP_NOPOOL_CFLAGS} -c -o $@ \
	    ${TOPSRC}/sys/kern/vm_swap.c

swap_exchange_inplace_vm_swap.o: ${TOPSRC}/sys/kern/vm_swap.c ${MACHINE_STAMP}
	${HOST_CC} ${FORK_SWAP_CFLAGS} -DCOMPACT_SWAPMAP -fno-stack-protector \
	    -c -o $@ ${TOPSRC}/sys/kern/vm_swap.c

SWAP_EXCHANGE_INPLACE_MUTANTS= skip-sector-erase \
	write-u-after-reading-incoming allocate-tail-after-first-write \
	ignore-program-fault copy-buffer-before-program \
	refuse-owned-tail load-data-over-clean-text tail-ignores-ring-end \
	omit-window-gap-clear

.for mutation in ${SWAP_EXCHANGE_INPLACE_MUTANTS}
swap_exchange_inplace_${mutation}.mutant.c: swap_exchange_inplace_mutate.py \
    ${TOPSRC}/sys/kern/vm_swap.c
	${PYTHON} swap_exchange_inplace_mutate.py \
	    --source ${TOPSRC}/sys/kern/vm_swap.c --output $@ \
	    --mutation ${mutation}

swap_exchange_inplace_${mutation}.mutant.o: \
    swap_exchange_inplace_${mutation}.mutant.c ${MACHINE_STAMP}
	${HOST_CC} ${FORK_SWAP_CFLAGS} -DCOMPACT_SWAPMAP -fno-stack-protector \
	    -c -o $@ swap_exchange_inplace_${mutation}.mutant.c

swap_exchange_inplace_${mutation}.mutant.test: \
    swap_exchange_inplace_test.c \
    swap_exchange_inplace_${mutation}.mutant.o fork_swap_rmap_compact.o \
    hostkern.o hostkern_kern.c
	${HOST_CC} ${FORK_SWAP_CFLAGS} -DCOMPACT_SWAPMAP -fno-stack-protector \
	    -no-pie -o $@ swap_exchange_inplace_test.c \
	    swap_exchange_inplace_${mutation}.mutant.o fork_swap_rmap_compact.o \
	    hostkern_kern.c hostkern.o
.endfor

swap_exchange_inplace_test: swap_exchange_inplace_test.c \
    swap_exchange_inplace_vm_swap.o fork_swap_rmap_compact.o hostkern.o \
    hostkern_kern.c
	${HOST_CC} ${FORK_SWAP_CFLAGS} -DCOMPACT_SWAPMAP -fno-stack-protector \
	    -no-pie -o $@ swap_exchange_inplace_test.c \
	    swap_exchange_inplace_vm_swap.o fork_swap_rmap_compact.o \
	    hostkern_kern.c hostkern.o

# The kernel's size_t is 32 bits wide in these objects, and this gate copies
# through the addresses the production exchange computes, so its window must
# sit below 4 GiB. A non-PIE link places it there on ELF hosts. Mach-O
# reserves the low 4 GiB and lacks such a link, so Darwin skips the whole of the
# gate and says so.
.if ${_HOST_OSNAME} == "Darwin"
check-swap-exchange-inplace:
	@echo "SKIP swap exchange in place: the modeled window needs addresses below 4 GiB, which a Darwin host cannot link"
.else
check-swap-exchange-inplace: swap_exchange_inplace_test \
    ${SWAP_EXCHANGE_INPLACE_MUTANTS:@mutation@swap_exchange_inplace_${mutation}.mutant.test@}
	@./swap_exchange_inplace_test
	@set -eu; for mutation in ${SWAP_EXCHANGE_INPLACE_MUTANTS}; do \
		output=swap_exchange_inplace_$$mutation.mutant.out; \
		if ./swap_exchange_inplace_$$mutation.mutant.test \
		    >$$output 2>&1; then status=0; else status=$$?; fi; \
		case $$mutation in \
		skip-sector-erase) expected='swap exchange: media fault' ;; \
		write-u-after-reading-incoming) expected='expected_in_u' ;; \
		allocate-tail-after-first-write) expected='tail_reserved_before_media' ;; \
		ignore-program-fault) expected='run_exchange' ;; \
		copy-buffer-before-program) expected='expected_out_data' ;; \
		refuse-owned-tail) expected='panic_reservation.addr[0] == run' ;; \
		load-data-over-clean-text) expected='expected_in_data' ;; \
		tail-ignores-ring-end) expected='K60' ;; \
		omit-window-gap-clear) expected='zero_bytes' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F "$$expected" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL in-place exchange $$mutation rejection" >&2; \
			exit 1; \
		fi; \
		echo "PASS in-place exchange $$mutation rejected: $$expected"; \
	done
.endif

check-swap-exchange-headroom: fork_swap_test_compact fork_swap_nopool.o
	@./fork_swap_test_compact
	@${PYTHON} swap_exchange_consumer_contract.py --root ${TOPSRC} --self-test

fork_swap_rmap_unaligned.o: ${TOPSRC}/sys/kern/subr_rmap.c ${MACHINE_STAMP}
	${HOST_CC} ${FORK_SWAP_UNALIGNED_CFLAGS} \
	    -c -o $@ ${TOPSRC}/sys/kern/subr_rmap.c

fork_swap_test_unaligned: ${FORK_SWAP_DEPS} fork_swap_rmap_unaligned.o
	${HOST_CC} ${FORK_SWAP_UNALIGNED_CFLAGS} -o $@ \
	    fork_swap_test.c ${TOPSRC}/sys/arch/rp2040/rp2040/swapram_pool.c \
	    hostkern_kern.c hostkern.o fork_swap_rmap_unaligned.o

.for mutation in ${FORK_SWAP_UNALIGNED_MUTANTS}
fork_swap_${mutation}.mutant.c: fork_swap_mutate.py ${FORK_SWAP_FUNCTIONS}
	${PYTHON} fork_swap_mutate.py --source ${FORK_SWAP_FUNCTIONS} \
	    --output $@ --mutation ${mutation}

fork_swap_${mutation}.unaligned.mutant.test: \
    fork_swap_${mutation}.mutant.c ${FORK_SWAP_DEPS} \
    fork_swap_rmap_unaligned.o
	${HOST_CC} ${FORK_SWAP_UNALIGNED_CFLAGS} \
	    -DFORK_SWAP_FUNCTIONS='"fork_swap_${mutation}.mutant.c"' \
	    -o $@ fork_swap_test.c \
	    ${TOPSRC}/sys/arch/rp2040/rp2040/swapram_pool.c \
	    hostkern_kern.c hostkern.o fork_swap_rmap_unaligned.o
.endfor

.for mutation expected in ${FORK_SWAP_DIAG_MUTANTS}
fork_swap_${mutation}.mutant.c: fork_swap_mutate.py ${FORK_SWAP_FUNCTIONS}
	${PYTHON} fork_swap_mutate.py --source ${FORK_SWAP_FUNCTIONS} \
	    --output $@ --mutation ${mutation}

fork_swap_${mutation}.mutant.test: fork_swap_${mutation}.mutant.c \
    ${FORK_SWAP_DEPS} fork_swap_rmap_diagnostic.o
	${HOST_CC} ${FORK_SWAP_CFLAGS} ${FORK_SWAP_DEFS_diagnostic} \
	    -DFORK_SWAP_FUNCTIONS='"fork_swap_${mutation}.mutant.c"' \
	    -o $@ fork_swap_test.c \
	    ${TOPSRC}/sys/arch/rp2040/rp2040/swapram_pool.c \
	    hostkern_kern.c hostkern.o fork_swap_rmap_diagnostic.o
FORK_SWAP_DIAG_TESTS+= fork_swap_${mutation}.mutant.test
FORK_SWAP_DIAG_FIRST+= fork_swap_${mutation}.mutant:${expected}
.endfor

check-fork-swap-refusal: ${FORK_SWAP_DIAG_TESTS} fork_swap_test_compact fork_swap_test_wide \
    fork_swap_test_diagnostic fork_swap_test_full fork_swap_test_unaligned \
    ${FORK_SWAP_MUTANTS:@mutation@fork_swap_${mutation}.mutant.test@} \
    ${FORK_SWAP_UNALIGNED_MUTANTS:@mutation@fork_swap_${mutation}.unaligned.mutant.test@}
	@set -eu; for shape in compact wide diagnostic full unaligned; do \
		echo "run ./fork_swap_test_$$shape"; \
		./fork_swap_test_$$shape; \
	done
	@set -eu; for mutation in ${FORK_SWAP_MUTANTS}; do \
		output=fork_swap_$$mutation.mutant.out; \
		if ./fork_swap_$$mutation.mutant.test >$$output 2>&1; then \
			status=0; else status=$$?; fi; \
		case $$mutation in \
		quota-off-by-one|quota-zombie-effective) expected='u.u_error == EAGAIN' ;; \
		ignore-reservation-refusal) expected='u.u_error == ENOMEM' ;; \
		publish-allproc-early) expected='allproc == &proc[0]' ;; \
		advance-cursor-on-failure) expected='swapnext == cursor' ;; \
		allocate-again-on-copy) expected='copy_consumed_reservation' ;; \
		child-sidl-during-copy) expected='u.u_procp->p_stat == SRUN' ;; \
		omit-release-wakeup) expected='wakeups == 2' ;; \
		notify-before-release) expected='wakeups == 2' ;; \
		ignore-copy-owner|ignore-copy-state) expected='copy_transition_call returned instead of panicking' ;; \
		ignore-commit-owner|ignore-commit-state) expected='commit_transition_call returned instead of panicking' ;; \
		ignore-cancel-state) expected='cancel_transition_call returned instead of panicking' ;; \
		omit-text-release) expected='text_inode.i_count == 1' ;; \
		omit-swapin-ram-wakeup) expected='swapin_woke_swapper' ;; \
		notify-before-swapin-restore) expected='swapin_pool_free_at_wake' ;; \
		child-result-zero) expected='child_result == 1' ;; \
		parent-result-one) expected='parent_result == 0' ;; \
		fork-child-rval-parent) expected='u.u_rval == 0' ;; \
		refusal-result-child) expected='refusal_result == -1' ;; \
		write-empty-data-segment|write-empty-stack-segment) expected='writes == 1 && io_waits == 1' ;; \
		accept-unreserved-state) expected='empty_reservation_call' ;; \
		sched-drop-sload-restore) expected='in_core_keeps_sload' ;; \
		sched-drop-requeue) expected='runnable_requeued' ;; \
		sched-swapin-after-refusal) expected='slept_on_runin' ;; \
		sched-unreserved-swapout) expected='K66' ;; \
		sched-sleep-after-refusal) expected='no_sleep_before_exchange' ;; \
		sched-reselect-refused) expected='reached_next_candidate' ;; \
		sched-keep-refused-marks) expected='refusal_accounted' ;; \
		early-exchange-count) expected='STORAGE_SWAPRAM_EXCHANGE_SWAPOUTS' ;; \
		swap-pool-reasons) expected='storage_counts[reasons[index]] == expected' ;; \
		slot-66-without-fork) expected='child_owns_a_copy' ;; \
		misbin-shortfall-boundary) expected='storage_counts[STORAGE_SWAPRAM_SHORT_1K + index]' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F "$$expected" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL fork swap $$mutation rejection" >&2; exit 1; \
		fi; \
		echo "PASS fork swap $$mutation rejected: $$expected"; \
	done
	@set -eu; for entry in ${FORK_SWAP_DIAG_FIRST}; do \
		name=$${entry%:*}; expected=$${entry##*:}; \
		if ./$$name.test >$$name.out 2>&1; then status=0; \
		else status=$$?; fi; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -E 'FAIL|panick' $$name.out | head -1 | \
		    grep "^  $$expected " >/dev/null; then \
			cat $$name.out >&2; \
			echo "FAIL fork swap $$name first failure is not $$expected" >&2; \
			exit 1; \
		fi; \
		echo "PASS fork swap $$name rejected: $$expected"; \
	done
	@set -eu; for mutation in ${FORK_SWAP_UNALIGNED_MUTANTS}; do \
		output=fork_swap_$$mutation.unaligned.mutant.out; \
		if ./fork_swap_$$mutation.unaligned.mutant.test >$$output 2>&1; then \
			status=0; else status=$$?; fi; \
		case $$mutation in \
		omit-release-segment-free) expected='release_restored' ;; \
		omit-cancel-segment-free) expected='cancel_restored' ;; \
		esac; \
		if [ "$$status" -ne 1 ] || \
		    ! grep -F "$$expected" $$output >/dev/null; then \
			cat $$output >&2; \
			echo "FAIL fork swap unaligned $$mutation rejection" >&2; exit 1; \
		fi; \
		echo "PASS fork swap unaligned $$mutation rejected: $$expected"; \
	done

.PHONY: check-fork-swap-refusal check-swap-lost check-swap-lost-io \
	check-swap-temp-lost \
	check-swap-exchange-headroom \
	check-swap-exchange-inplace \
    check-pipe-rw-mutants check-extract-function
