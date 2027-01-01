# Copyright (c) 1986 Regents of the University of California.
# All rights reserved.  The Berkeley software License Agreement
# specifies the terms and conditions for redistribution.
#
# This makefile is designed to be run as:
#	make
#
# The `make' will compile everything, including a kernel, utilities
# and a root filesystem image.

TOPSRC!=	pwd

include ${TOPSRC}/share/mk/architecture.mk
include ${TOPSRC}/share/mk/source-date.mk

DESTDIR?=	${TOPSRC}/distrib/obj/destdir.${MACHINE}
RELEASEDIR?=	${TOPSRC}/distrib/obj/releasedir.${MACHINE}

# Filesystem and swap sizes, in kbytes. A machine whose disk is smaller
# than an SD card overrides these from distrib/${MACHINE}/Makefile.inc,
# and U_KBYTES=0 omits the /home partition.
FS_KBYTES?=	204800
U_KBYTES?=	204800
SWAP_KBYTES?=	2048
# The machine-independent manifest; a machine with a small disk names a
# shorter one.
MI_MANIFEST?=	distrib/base/mi
# Inodes in the root filesystem; 0 leaves fsutil's one per 16 kbytes.
FS_INODES?=	0
# Machine fragments define image file targets before the root build rules.
# Keep a targetless invocation bound to the complete maintained build.
.MAIN:		all
-include	distrib/${MACHINE}/Makefile.inc

FS_INODES_ARG!=	if [ ${FS_INODES} -gt 0 ] ; then \
			echo "--inodes=${FS_INODES}" ; \
		fi

PARTITIONS!=	if [ ${U_KBYTES} -gt 0 ] ; then \
			echo "fs=${FS_KBYTES}k:swap=${SWAP_KBYTES}k:fs=${U_KBYTES}k" ; \
		elif [ ${SWAP_KBYTES} -gt 0 ] ; then \
			echo "fs=${FS_KBYTES}k:swap=${SWAP_KBYTES}k" ; \
		else \
			echo "fs=${FS_KBYTES}k" ; \
		fi

# SD card filesystem image for ${MACHINE}. A machine whose images depend on a
# board names the board's path from distrib/${MACHINE}/Makefile.inc.
FSIMG?=		${TOPSRC}/distrib/${MACHINE}/sdcard.img

# Set this to the device name for your SD card.  With this
# enabled you can use "make installfs" to copy the sdcard.img
# to the SD card.

#SDCARD          = /dev/sdb

#
# C library options: passed to libc makefile.
# See lib/libc/Makefile for explanation.
#
DEFS		=

TOOLDIR?=	${TOPSRC}/tools
TOOLBINDIR?=	${TOOLDIR}/bin/${MACHINE}
FSUTIL=		${TOOLBINDIR}/fsutil

# The caller selects the interpreter for every verifier and harness. CI and
# documented commands set PYTHON explicitly; sub-makes inherit that identity.
PYTHON?=
.export PYTHON

-include Makefile.user

#
# usr.bin builds before sbin: sbin/textbox's TOOLS loop, like
# sbin/box's and sbin/sysbox's, links each tool's objects out of the
# directory that already built them (see sbin/textbox/Makefile), and
# textbox's tools live under usr.bin.
#
SUBDIR=		share lib bin usr.bin sbin libexec usr.sbin games benchmarks

all:		build

# Optional host research tier; NumPy is not a firmware-build dependency.
.PHONY: check-graph-layout
check-graph-layout: check-python
		PYTHONDONTWRITEBYTECODE=1 ${PYTHON} tools/graph_layout_test.py
		PYTHONDONTWRITEBYTECODE=1 ${PYTHON} tools/graph_layout_trace_test.py
		PYTHONDONTWRITEBYTECODE=1 ${PYTHON} tools/performance_lab_test.py

.PHONY: check-layout-extensions
check-layout-extensions: check-python
		PYTHONDONTWRITEBYTECODE=1 ${PYTHON} tools/layout_solver_extensions_test.py

# The proofs run from tools/proofs, where elan reads lean-toolchain, and lake
# env puts the pinned toolchain's lean on PATH for the checker; a run from the
# repository root would pick the default toolchain instead.
LAKE?=		lake
LEAN?=		lean
.PHONY: check-release-policy check-hybrid-release
check-release-policy: check-python
		cd tools/proofs && ${LAKE} env ${PYTHON} check_policy.py --lean "${LEAN}"

check-hybrid-release: check-python
		cd distrib/rp2040/host && GIZMOBSD_REQUIRE_PQ_TESTS=1 ${PYTHON} -m pytest -q tests/test_release.py

check-python:
		@if [ -z "${PYTHON}" ]; then \
			echo "PYTHON must name the interpreter for this target" >&2; \
			exit 2; \
		fi

# These caller-facing targets retain progress and terminate the complete
# recursive-make process group when either output or total runtime exceeds its
# bound. Internal build targets stay unwrapped so recursive make remains direct.
logged-build: check-python
		${PYTHON} tools/run_logged_gate.py --label rp2040-build-local \
		    --evidence-root .build-logs \
		    --execution-lock .build-logs/rp2040-products.lock \
		    --idle-timeout-seconds 600 --timeout-seconds 3600 \
		    -- ${MAKE} MACHINE=rp2040 build

logged-distribution: check-python
		${PYTHON} tools/run_logged_gate.py --label rp2040-distribution-local \
		    --evidence-root .build-logs \
		    --execution-lock .build-logs/rp2040-products.lock \
		    --idle-timeout-seconds 600 --timeout-seconds 3600 \
		    -- ${MAKE} MACHINE=rp2040 distribution

logged-flash: check-python
		${PYTHON} tools/run_logged_gate.py --label rp2040-flash-local \
		    --evidence-root .build-logs \
		    --execution-lock .build-logs/rp2040-products.lock \
		    --idle-timeout-seconds 600 --timeout-seconds 3600 \
		    -- ${MAKE} MACHINE=rp2040 flash

logged-kernel: check-python
		${PYTHON} tools/run_logged_gate.py --label rp2040-kernel-local \
		    --evidence-root .build-logs \
		    --execution-lock .build-logs/rp2040-products.lock \
		    --idle-timeout-seconds 600 --timeout-seconds 3600 \
		    -- ${MAKE} MACHINE=rp2040 kernel

# The ILP32 execution inventory hosted CI requires. It stands outside
# logged-check, whose total deadline the aggregate already fills.
logged-ilp32: check-python
		${PYTHON} tools/run_logged_gate.py --label rp2040-ilp32-local \
		    --evidence-root .build-logs \
		    --execution-lock .build-logs/rp2040-products.lock \
		    --idle-timeout-seconds 600 --timeout-seconds 3600 \
		    -- ${MAKE} MACHINE=rp2040 check-ilp32-execution

logged-check: check-python
		${PYTHON} tools/run_logged_build_check.py --label rp2040-check-local \
		    --evidence-root .build-logs \
		    --execution-lock .build-logs/rp2040-products.lock \
		    --idle-timeout-seconds 600 --timeout-seconds 5400 \
		    -- ${MAKE} MACHINE=rp2040

.PHONY: logged-build logged-distribution logged-flash logged-kernel \
		logged-ilp32 logged-check

# The SUS discovery tools reject unavailable comparison trees and keep
# source, installed-name, linkage and behavior evidence in separate states.
# Fixtures calibrate declaration-only and implemented API candidates; ledger
# mutations calibrate selected-image and Bourne-shell ownership checks.
check-sus-discovery: check-python
		${PYTHON} docs/research/bsd44-audit/posix_inventory_test.py
		${PYTHON} tools/check_sus_utility_ledger.py --root ${TOPSRC} --self-test

# The source-bound corpus keeps Issue 7 and Issue 8 entity membership separate
# from GizmoBSD applicability and evidence. Its negative controls reject count,
# hash, ordering, mapping and selected-image ownership drift.
check-sus-requirement-corpus: check-python
		${PYTHON} tools/check_sus_requirement_corpus.py --root ${TOPSRC} --self-test

# DPUCP-2024 accounts for every Issue 8 entity without claiming POSIX or UNIX
# conformance. The paired test mutates denominator, state, option, witness and
# claim fields; the verifier then checks the committed 1,518-row ledger.
check-dpucp-profile: check-python
		${PYTHON} tools/check_dpucp_profile_test.py
		${PYTHON} tools/check_dpucp_profile.py --root ${TOPSRC} --self-test \
		    --flashimg "${TOOLBINDIR}/flashimg"

# The retained board record binds the approved UF2 pair, the single flash
# execution, bounded terminal receipt, seven release surfaces and thirteen
# direct observations without promoting any complete POSIX requirement.
check-dpucp-board-acceptance: check-python
		${PYTHON} tools/check_dpucp_board_acceptance_test.py
		${PYTHON} tools/check_dpucp_board_acceptance.py --root ${TOPSRC}

# The donor ledger keeps selected BSD mechanisms advisory until license,
# dependency, C17, ABI and footprint gates agree. Mutation controls reject
# provenance, requirement, dependency, size-evidence and decision drift.
check-dpucp-donor-ledger: check-python
		${PYTHON} tools/measurement_source_identity_test.py
		${PYTHON} tools/check_dpucp_donor_ledger_test.py
		${PYTHON} tools/check_dpucp_donor_ledger.py --root ${TOPSRC}
		${PYTHON} tools/check_archive_donor_frontier_test.py
		${PYTHON} tools/check_archive_donor_frontier.py --root ${TOPSRC}

build:		check-python .WAIT symlinks tools
		$(MAKE) kernel
		$(MAKE) install-world

install-world:
		$(MAKE) -C etc DESTDIR=${DESTDIR} distrib-dirs
		$(MAKE) -C include includes
		for dir in ${SUBDIR} ${LEGACY_SUBDIRS}; do \
			${MAKE} -C $$dir || exit 1; done
		for dir in ${SUBDIR} ${LEGACY_SUBDIRS}; do \
			${MAKE} -C $$dir DESTDIR=${DESTDIR} install || exit 1; done

distribution:	build
		$(MAKE) fs
.if ${MACHINE} == "rp2040"
		${PYTHON} tools/check_rp2040_account_image.py ${FSUTIL} ${FSIMG}
.endif

# check-uf2-validator calibrates the UF2 structure checker on synthetic
# images; check-uf2-images applies it to each kernel and root pair that
# gizmobsd-flash loads, so it follows `kernel` and `flash`. Every board
# kernel in MACHINE_KERNEL_CONFIGS pairs with ${FLASHUF2}: the root occupies
# the same flash region on every board and every kernel boots every profile's
# root, while BOARD (distrib/rp2040/Makefile.inc) picks the profile an unset
# PROFILE builds and the file name: distrib/rp2040/flash.uf2 for PICO,
# flash-${BOARD}.uf2 otherwise.
check-uf2-validator: check-python
		${PYTHON} tools/check_rp2040_uf2.py --self-test

check-uf2-images: check-python
		@set -e; for configuration in ${MACHINE_KERNEL_CONFIGS}; do \
			${PYTHON} tools/check_rp2040_uf2.py \
			    sys/arch/rp2040/compile/$$configuration/unix.uf2 \
			    ${FLASHUF2}; \
		done

check-board-descriptor: check-python
.if ${MACHINE} == "rp2040"
		${MAKE} -C tests/board_descriptor check
.else
		@echo "check-board-descriptor requires MACHINE=rp2040" >&2
		@exit 2
.endif

.PHONY: check-uf2-validator check-uf2-images check-board-descriptor

# The kernel flash image must leave KERNEL_HEADROOM_MARGIN bytes (default in
# tools/check_kernel_headroom.py) free in the FLASH region defined by the
# linker script of each board kernel. The validator calibrates the checker
# on synthetic images; check-kernel-headroom applies it to each built kernel
# and then requires a margin above the region length to fail with exit 1, so
# a checker that accepts every kernel is reported.
check-kernel-headroom-validator: check-python
		${PYTHON} tools/check_kernel_headroom.py --self-test

check-kernel-headroom: check-python
.if ${MACHINE} == "rp2040"
		@set -eu; for configuration in ${MACHINE_KERNEL_CONFIGS}; do \
			dir=sys/arch/rp2040/compile/$$configuration; \
			script=$$(MAKEFLAGS= MFLAGS= ${MAKE} -C "$$dir" -V '$${LDSCRIPT:S/"//g}'); \
			case "$$script" in \
			''|.*|*[!A-Za-z0-9_.-]*) \
				echo "check-kernel-headroom: $$dir has an invalid LDSCRIPT" >&2; \
				exit 2;; \
			esac; \
			${PYTHON} tools/check_kernel_headroom.py \
			    --linker-script "sys/arch/rp2040/conf/$$script" \
			    ${KERNEL_HEADROOM_MARGIN:D--margin ${KERNEL_HEADROOM_MARGIN}} \
			    "$$dir/unix.elf"; \
		done; \
		rc=0; \
		${PYTHON} tools/check_kernel_headroom.py --margin 1000000 \
		    sys/arch/rp2040/compile/PICO/unix.elf >/dev/null 2>&1 || rc=$$?; \
		if [ "$$rc" -ne 1 ]; then \
			echo "check-kernel-headroom: control margin gave exit $$rc, expected 1" >&2; \
			exit 1; \
		fi; \
		echo "PASS kernel-headroom control: a margin above the region length is rejected"
.else
		@echo "check-kernel-headroom requires MACHINE=rp2040" >&2
		@exit 2
.endif

.PHONY: check-kernel-headroom-validator check-kernel-headroom

# The hot path that conf/kern.ldscript lists between __hot_start and __hot_end
# must fit one 8 KB way of the XIP cache, hold every listed symbol the kernel
# links and leave no cache set with two of its lines. check-hot-layout-validator
# calibrates the checker on synthetic images; check-hot-layout applies it to
# each built kernel and then requires a 4,096-byte way to fail the PICO kernel
# with exit 1, so a checker that accepts every kernel is reported.
check-hot-layout-validator: check-python
		${PYTHON} tools/check_hot_layout.py --self-test

check-hot-layout: check-python
.if ${MACHINE} == "rp2040"
		@set -e; elfs=; for configuration in ${MACHINE_KERNEL_CONFIGS}; do \
			elfs="$$elfs sys/arch/rp2040/compile/$$configuration/unix.elf"; \
		done; \
		${PYTHON} tools/check_hot_layout.py $$elfs; \
		rc=0; \
		${PYTHON} tools/check_hot_layout.py --way-bytes 4096 \
		    sys/arch/rp2040/compile/PICO/unix.elf >/dev/null 2>&1 || rc=$$?; \
		if [ "$$rc" -ne 1 ]; then \
			echo "check-hot-layout: control way of 4096 bytes gave exit $$rc, expected 1" >&2; \
			exit 1; \
		fi; \
		echo "PASS hot-layout control: a span longer than a 4096-byte way is rejected"
.else
		@echo "check-hot-layout requires MACHINE=rp2040" >&2
		@exit 2
.endif

.PHONY: check-hot-layout-validator check-hot-layout

# The SD crash-dump writer (sys/arch/rp2040/include/dump.h) is linked into the
# PICOCALC kernels and into no other: tools/check_dump_writer_link.py reads
# each unix.elf's symbol table, and a control with the roles swapped must
# exit 1, so a checker that passes every kernel is reported.
check-dump-writer-link: check-python
.if ${MACHINE} == "rp2040"
		@set -e; c=sys/arch/rp2040/compile; \
		${PYTHON} tools/check_dump_writer_link.py \
		    --with $$c/PICOCALC/unix.elf --with $$c/PICOCALC_LEAN/unix.elf \
		    --with $$c/PICOCALC_LEAN_DIAG/unix.elf \
		    --without $$c/PICO/unix.elf --without $$c/PICO_DIAG/unix.elf \
		    --without $$c/PICO_UART/unix.elf; \
		rc=0; \
		${PYTHON} tools/check_dump_writer_link.py \
		    --with $$c/PICO/unix.elf --without $$c/PICOCALC/unix.elf \
		    >/dev/null 2>&1 || rc=$$?; \
		if [ "$$rc" -ne 1 ]; then \
			echo "check-dump-writer-link: swapped control gave exit $$rc, expected 1" >&2; \
			exit 1; \
		fi; \
		echo "PASS dump-writer-link control: swapped roles are rejected"
.else
		@echo "check-dump-writer-link requires MACHINE=rp2040" >&2
		@exit 2
.endif

.PHONY: check-dump-writer-link

# The buffer cache's memory holds file-system structures that the kernel
# reads with word loads, and a Cortex-M0+ faults on an unaligned one:
# tools/check_kernel_buffer_alignment.py requires bufdata at a multiple of
# eight in every linked kernel. swap_exchange_sector is a byte buffer that
# takes whatever address the link gives it, so requiring four of it must
# exit 1 on the PICO kernel, or a checker that passes every address is
# reported.
check-kernel-buffer-alignment: check-python
.if ${MACHINE} == "rp2040"
		@set -e; elfs=; for configuration in ${MACHINE_KERNEL_CONFIGS}; do \
			elfs="$$elfs sys/arch/rp2040/compile/$$configuration/unix.elf"; \
		done; \
		${PYTHON} tools/check_kernel_buffer_alignment.py --symbol bufdata:8 $$elfs; \
		rc=0; \
		${PYTHON} tools/check_kernel_buffer_alignment.py \
		    --symbol swap_exchange_sector:4 \
		    sys/arch/rp2040/compile/PICO/unix.elf >/dev/null 2>&1 || rc=$$?; \
		if [ "$$rc" -ne 1 ]; then \
			echo "check-kernel-buffer-alignment: control gave exit $$rc, expected 1" >&2; \
			exit 1; \
		fi; \
		echo "PASS buffer-alignment control: an odd byte buffer is rejected"
.else
		@echo "check-kernel-buffer-alignment requires MACHINE=rp2040" >&2
		@exit 2
.endif

.PHONY: check-kernel-buffer-alignment

check-account-image:	check-python .WAIT ${FSIMG}
.if ${MACHINE} == "rp2040"
		${PYTHON} tools/check_rp2040_account_image.py ${FSUTIL} ${FSIMG}
.else
		@echo "check-account-image requires MACHINE=rp2040" >&2
		@exit 2
.endif

tools:
		${MAKE} -C tools MACHINE=${MACHINE} install

kernel:		tools
		${MAKE} -C sys/arch/${MACHINE}/compile all

check-divider:	tools
		@if [ x"${MACHINE}" != x"rp2040" ]; then \
			echo "check-divider requires MACHINE=rp2040" >&2; \
			exit 2; \
		fi
		${MAKE} -C sys/arch/rp2040/compile check-divider

# The host ar and ranlib give equal archive bytes for equal members under
# SOURCE_DATE_EPOCH, across umasks, member dates and builder user ids.
check-archive-identity:	tools
		sh tools/check_archive_identity.sh ${TOOLBINDIR}/ar \
		    ${TOOLBINDIR}/ranlib

check-swapram:	tools
		@if [ x"${MACHINE}" != x"rp2040" ]; then \
			echo "check-swapram requires MACHINE=rp2040" >&2; \
			exit 2; \
		fi
		${MAKE} -C sys/arch/rp2040/compile check-swapram

check-cache-footprint:	tools
		@if [ x"${MACHINE}" != x"rp2040" ]; then \
			echo "check-cache-footprint requires MACHINE=rp2040" >&2; \
			exit 2; \
		fi
		${MAKE} -C sys/arch/rp2040/compile check-cache-footprint

check-exec-spool:	tools
		@if [ x"${MACHINE}" != x"rp2040" ]; then \
			echo "check-exec-spool requires MACHINE=rp2040" >&2; \
			exit 2; \
		fi
		${MAKE} -C sys/arch/rp2040/compile check-exec-spool

check-ufs-prototypes:	tools
		@if [ x"${MACHINE}" != x"rp2040" ]; then \
			echo "check-ufs-prototypes requires MACHINE=rp2040" >&2; \
			exit 2; \
		fi
		${MAKE} -C sys/arch/rp2040/compile check-ufs-prototypes

# The K&R function-interface ledger for sys/kern and sys/sys: kr_scan.py over
# every conditional branch, unioned with the cross compiler's
# -Wold-style-definition and -Wstrict-prototypes diagnostics for PICO and
# PICO_UART. tools/c17/kr_scan_test.py calibrates the scan first.
check-c17-kernel-inventory:	check-python
		@if [ x"${MACHINE}" != x"rp2040" ]; then \
			echo "check-c17-kernel-inventory requires MACHINE=rp2040" >&2; \
			exit 2; \
		fi
		${PYTHON} tools/c17/kr_scan_test.py
		${PYTHON} tools/c17/c17_inventory.py --make "${MAKE}" \
		    --build sys/arch/rp2040/compile/PICO \
		    --build sys/arch/rp2040/compile/PICO_UART \
		    --ledger tools/c17/kernel-ledger.txt sys/kern/*.c sys/sys/*.h

# Every Git-tracked C and header path has exactly one denominator row and one
# deterministic language, ownership, extension and hazard classification.
# Historical and archive exclusions carry exact hashes; unreviewed rows remain
# visible and make --closure fail rather than becoming implicit passes.
# The opt-in capture wrapper exercises actual target compiler, linker,
# archive and object transformations with calibrated rejected controls.
check-c17-tool-capture:	check-python
		${PYTHON} tools/c17/record_tool_test.py
		${PYTHON} tools/c17/shipped_closure_test.py
		${PYTHON} tools/c17/shipped_resources_test.py

check-c17-source-denominator:	check-python
		${PYTHON} tools/c17/source_denominator_test.py
		${PYTHON} tools/c17/source_denominator.py

# The portable mechanism and freestanding kernel use their real production
# commands.  The libc case-folding gate compiles with strict C17 on host and
# Cortex-M0+; kernel builds compile and link every PICO and PICO_UART source
# with the generated GNU17 flags.  Smaller C remains a separate surface.
check-c17-compile-profiles:	check-python .WAIT symlinks
		${MAKE} -C tests/libc_casefold check
		${MAKE} -C tests/libc_casefold check-cross
		${MAKE} kernel

check-passwd-header-contracts: check-python .WAIT symlinks
		@mkdir -p .build-logs
		${PYTHON} tools/c17/passwd_header_contracts.py --root ${TOPSRC:Q} \
		    --host-cc ${HOST_CC:Ucc:Q} \
		    --output ${TOPSRC:Q}/.build-logs/passwd-header-contracts.json

check-network-header-contracts: check-python .WAIT symlinks
		@mkdir -p .build-logs
		${PYTHON} tools/c17/network_header_contracts.py --root ${TOPSRC:Q} \
		    --host-cc ${HOST_CC:Ucc:Q} \
		    --output ${TOPSRC:Q}/.build-logs/network-header-contracts.json

check-public-time-types: check-python .WAIT symlinks
		@mkdir -p .build-logs
		${PYTHON} tools/c17/public_time_types.py --root ${TOPSRC:Q} \
		    --host-cc ${HOST_CC:Ucc:Q} \
		    --output ${TOPSRC:Q}/.build-logs/public-time-types.json

.PHONY: check-public-time-types

check-fd-set-cross: check-python .WAIT symlinks
		@mkdir -p .build-logs
		${PYTHON} tools/c17/fd_set_contracts.py cross --root ${TOPSRC:Q} \
		    --output ${TOPSRC:Q}/.build-logs/fd-set-cross.json

check-fd-set-host: check-python .WAIT symlinks
		@mkdir -p .build-logs
		${PYTHON} tools/c17/fd_set_contracts.py host --root ${TOPSRC:Q} \
		    --output ${TOPSRC:Q}/.build-logs/fd-set-host.json

check-fd-set-qemu: check-python .WAIT symlinks
		@mkdir -p .build-logs
		${PYTHON} tools/c17/fd_set_contracts.py qemu --root ${TOPSRC:Q} \
		    --output ${TOPSRC:Q}/.build-logs/fd-set-qemu.json

.PHONY: check-fd-set-cross check-fd-set-host check-fd-set-qemu

check-public-header-inclusion: check-python .WAIT symlinks
		@mkdir -p .build-logs
		${PYTHON} tools/c17/public_header_inclusion.py --root ${TOPSRC:Q} \
		    --host-cc ${HOST_CC:Ucc:Q} \
		    --output ${TOPSRC:Q}/.build-logs/public-header-inclusion.json

check-record-header-contracts: check-python .WAIT symlinks
		@mkdir -p .build-logs
		${PYTHON} tools/c17/record_header_contracts.py --root ${TOPSRC:Q} \
		    --host-cc ${HOST_CC:Ucc:Q} \
		    --output ${TOPSRC:Q}/.build-logs/record-header-contracts.json

check-character-io-headers: check-python .WAIT symlinks
		@mkdir -p .build-logs
		${PYTHON} tools/c17/character_io_headers.py --root ${TOPSRC:Q} \
		    --host-cc ${HOST_CC:Ucc:Q} \
		    --output ${TOPSRC:Q}/.build-logs/character-io-headers.json

.PHONY: check-character-io-headers

check-string-header-contracts: check-python .WAIT symlinks
		@mkdir -p .build-logs
		${PYTHON} tools/c17/string_header_contracts.py --root ${TOPSRC:Q} \
		    --host-cc ${HOST_CC:Ucc:Q} \
		    --output ${TOPSRC:Q}/.build-logs/string-header-contracts.json

check-c17-smaller-c:	check-python .WAIT symlinks
		${MAKE} -C usr.bin/smlrc test

# The capacity registry binds each smaller-table and USIZE decision to normal,
# exhaustion, deliberate-fault and recovery cases without treating an open
# hardware receipt as a pass.
check-capacity-corpus:	check-python
		${PYTHON} tools/check_capacity_corpus.py --self-test

# The RP2040 user-window bound has one source, USER_DATA_SIZE in machparam.h.
# The production USER_TOP and USER_WINDOW_MAX macros, the RP2040.ld regions,
# the MPU user regions and the host fixtures that model the window must state
# the same bound; twelve mutations calibrate the checker.
check-user-window-contract:	check-python
		${PYTHON} tools/check_user_window_contract.py --self-test

# The copied process-1 image must address its own path and argument vector
# after relocation into the user window with either supported assembler.
check-icode-relocation:	check-python
		${PYTHON} tools/check_icode_relocation.py --gcc ${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-gcc

check-rp2040-load-span: check-python
		${PYTHON} tests/rp2040_load_span/check.py --tool-prefix ${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}

.PHONY: check-rp2040-load-span

check-rp2040-execsw: check-python
		${PYTHON} tests/rp2040_execsw/check.py --kernel sys/arch/rp2040/compile/PICO/unix.elf
.for KERNEL_CONFIGURATION in ${MACHINE_KERNEL_CONFIGS}
		${PYTHON} tools/check_rp2040_execsw.py sys/arch/rp2040/compile/${KERNEL_CONFIGURATION:Q}/unix.elf
.endfor

.PHONY: check-rp2040-execsw

check-rp2040-vectors: check-python
		${PYTHON} tests/rp2040_vectors/check.py --kernel sys/arch/rp2040/compile/PICO/unix.elf
.for KERNEL_CONFIGURATION in ${MACHINE_KERNEL_CONFIGS}
		${PYTHON} tools/check_rp2040_vectors.py sys/arch/rp2040/compile/${KERNEL_CONFIGURATION:Q}/unix.elf
.endfor

.PHONY: check-rp2040-vectors

check-rp2040-syscalls: check-python
		${PYTHON} tests/rp2040_syscalls/check.py --kernel sys/arch/rp2040/compile/PICO/unix.elf \
		    --trace-kernel sys/arch/rp2040/compile/PICO_DIAG/unix.elf
.for KERNEL_CONFIGURATION in ${MACHINE_KERNEL_CONFIGS}
		@set -eu; d=sys/arch/rp2040/compile/${KERNEL_CONFIGURATION:Q}; \
		    param=$$(MAKEFLAGS= MFLAGS= ${MAKE} -C "$$d" -V PARAM \
		        ${.MAKEOVERRIDES:@variable@${variable}=${${variable}:Q}@}); \
		    ${PYTHON} tools/check_rp2040_syscalls.py --master sys/kern/syscalls.master \
		    --param="$$param" "$$d/unix.elf"
.endfor

.PHONY: check-rp2040-syscalls

check-rp2040-devsw: check-python
.for KERNEL_CONFIGURATION in PICO PICOCALC
		${PYTHON} tests/rp2040_devsw/check.py --kernel sys/arch/rp2040/compile/${KERNEL_CONFIGURATION:Q}/unix.elf --object sys/arch/rp2040/compile/${KERNEL_CONFIGURATION:Q}/conf.o
.endfor
.for KERNEL_CONFIGURATION in ${MACHINE_KERNEL_CONFIGS}
		${PYTHON} tools/check_rp2040_devsw.py --object sys/arch/rp2040/compile/${KERNEL_CONFIGURATION:Q}/conf.o sys/arch/rp2040/compile/${KERNEL_CONFIGURATION:Q}/unix.elf
.endfor

.PHONY: check-rp2040-devsw

check-rp2040-fileops: check-python
		${PYTHON} tests/rp2040_fileops/check.py --kernel sys/arch/rp2040/compile/PICO/unix.elf
.for KERNEL_CONFIGURATION in ${MACHINE_KERNEL_CONFIGS}
		${PYTHON} tools/check_rp2040_fileops.py sys/arch/rp2040/compile/${KERNEL_CONFIGURATION:Q}/unix.elf
.endfor

.PHONY: check-rp2040-fileops

check-rp2040-ioconf: check-python
.for KERNEL_CONFIGURATION in PICO PICOCALC
		${PYTHON} tests/rp2040_ioconf/check.py --kernel sys/arch/rp2040/compile/${KERNEL_CONFIGURATION:Q}/unix.elf --object sys/arch/rp2040/compile/${KERNEL_CONFIGURATION:Q}/ioconf.o
.endfor
.for KERNEL_CONFIGURATION in ${MACHINE_KERNEL_CONFIGS}
		${PYTHON} tools/check_rp2040_ioconf.py --object sys/arch/rp2040/compile/${KERNEL_CONFIGURATION:Q}/ioconf.o sys/arch/rp2040/compile/${KERNEL_CONFIGURATION:Q}/unix.elf
.endfor

.PHONY: check-rp2040-ioconf

check-rp2040-tty-roots: check-python
		${PYTHON} tests/rp2040_tty_roots/check.py --build-dir sys/arch/rp2040/compile/PICOCALC
.for KERNEL_CONFIGURATION in ${MACHINE_KERNEL_CONFIGS}
		${PYTHON} tools/check_rp2040_tty_roots.py --build-dir sys/arch/rp2040/compile/${KERNEL_CONFIGURATION:Q}
.endfor

.PHONY: check-rp2040-tty-roots

check-rp2040-callout-roots: check-python
		${PYTHON} tests/rp2040_callout_roots/check.py --build-dir sys/arch/rp2040/compile/PICOCALC
.for KERNEL_CONFIGURATION in ${MACHINE_KERNEL_CONFIGS}
		${PYTHON} tools/check_rp2040_callout_roots.py --build-dir sys/arch/rp2040/compile/${KERNEL_CONFIGURATION:Q}
.endfor

.PHONY: check-rp2040-callout-roots

check-rp2040-nlist: check-python
		${PYTHON} tests/rp2040_nlist/check.py --object sys/arch/rp2040/compile/PICO/sysctl.o --kernel sys/arch/rp2040/compile/PICO/unix.elf
.for KERNEL_CONFIGURATION in ${MACHINE_KERNEL_CONFIGS}
		${PYTHON} tools/check_rp2040_nlist.py --object sys/arch/rp2040/compile/${KERNEL_CONFIGURATION:Q}/sysctl.o sys/arch/rp2040/compile/${KERNEL_CONFIGURATION:Q}/unix.elf
.endfor

.PHONY: check-rp2040-nlist

# The RP2040 compile routes keep the checkout path out of their objects:
# two userland programs and the PICO kernel map it in DWARF without
# changing an instruction, and lib/libc_aout's -B route through the tree's
# Thumb assembler accepts the --debug-prefix-map operand GCC forwards.
check-debug-paths: check-python
		MAKE=${MAKE:Q} ${PYTHON} tools/check_debug_paths.py

.PHONY: check-debug-paths

# Every cross-compiled program and library object a build leaves reaches
# the __NAME64 symbol of each time function sys/sys/_time_t.h binds, never
# the 32-bit entry point libc keeps for its own members and for programs
# Smaller C compiles on the board. The test calibrates the check on a unit
# at the default view, one built with _TIME_BITS=32 and one that declares
# time() by hand; the check then reads the objects of the last build, so it
# runs after build and fails when it finds none.
check-time-binding: check-python
		ARM_GCC=${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-gcc \
		    ARM_NM=${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-nm \
		    ${PYTHON} tools/check_time_binding_test.py
		${PYTHON} tools/check_time_binding.py \
		    --nm ${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-nm

.PHONY: check-time-binding

# check-control-char-contracts deletes and rebuilds four objects of the
# last build in place, check-sh-c17-contracts cleans and rebuilds bin/sh,
# and check-time-binding reads every object of that build through nm, so a
# parallel cross tier runs the reader before either rebuild.
.ORDER: check-time-binding check-control-char-contracts
.ORDER: check-time-binding check-sh-c17-contracts

# check-sh-heap-boundary reads bin/sh/sh.dis, which check-sh-c17-contracts
# removes and rebuilds. The .WAIT between them in CROSS_CONTRACT_GATES does
# not hold once the .ORDER above has deferred the rebuild, so the reader is
# ordered after the rebuild here as well.
.ORDER: check-sh-c17-contracts check-sh-heap-boundary

check-rp2040-target-flags: check-python
		${PYTHON} tests/compiler_matrix/target_flags.py \
		    --gcc ${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-gcc \
		    --readelf ${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-readelf \
		    --clang ${CLANG:Uclang:Q}

.PHONY: check-rp2040-target-flags

check-compiler-object-attribution: check-python
		${PYTHON} tests/compiler_matrix/object_attribution.py \
		    --gcc ${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-gcc \
		    --objdump ${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-objdump

.PHONY: check-compiler-object-attribution

# tools/verify_rp2040_swapram_link.sh judges every linked kernel; its verdicts
# are calibrated here on synthetic nm and objdump listings, two that pass and
# thirteen mutations that each fail with the diagnostic naming its defect.
check-swapram-link-verifier:
		sh tools/verify_rp2040_swapram_link_test.sh

# Literal formats passed to the kernel's printf(), uprintf(), tprintf() and
# log() in the sources of the PICO, PICO_DIAG, PICO_UART, PICOCALC,
# PICOCALC_LEAN and PICOCALC_LEAN_DIAG kernels use only conversions where prf()
# and GCC's format(printf) checking agree; the fixture calibrates the checker.
check-kernel-printf-formats:	check-python
		@if [ x"${MACHINE}" != x"rp2040" ]; then \
			echo "check-kernel-printf-formats requires MACHINE=rp2040" >&2; \
			exit 2; \
		fi
		${PYTHON} tools/c17/kernel_format_check_test.py
		${PYTHON} tools/c17/kernel_format_check.py --make "${MAKE}" \
		    --build sys/arch/rp2040/compile/PICO \
		    --build sys/arch/rp2040/compile/PICO_DIAG \
		    --build sys/arch/rp2040/compile/PICO_UART \
		    --build sys/arch/rp2040/compile/PICOCALC \
		    --build sys/arch/rp2040/compile/PICOCALC_LEAN \
		    --build sys/arch/rp2040/compile/PICOCALC_LEAN_DIAG

check-aout:
		${MAKE} -C tests/aout_header check

.PHONY: check-aout

check-native-linker: check-python
		${MAKE} -C tools/aoututils/ld all
		${PYTHON} tests/native_linker/readers.py
		${PYTHON} tests/native_linker/branches.py
		${PYTHON} tests/native_linker/calibrate.py
		${PYTHON} tests/native_linker/xip_imports_test.py

# The assembler's scratch streams and the linker's output regions: identical
# object and executable bytes against the recorded outputs of the tools that
# kept every segment in temporary files, and strace counts of write, lseek,
# file creation, unlink and ftruncate under ceilings that those tools exceed.
# Linux only; another host prints a SKIP.
check-as-ld-scratch: check-python
		${MAKE} -C tools/aoututils/ar all
		${PYTHON} tests/as_ld_scratch/check.py

# Ten shipped temporary-file users keep data in an exclusive object, a
# private directory, or a protected parent. Sixteen earlier pathname or
# shared-record mechanisms must each fail the source-ownership verifier before
# its production check.
check-tempfile-ownership: check-python
		${PYTHON} tools/check_tempfile_ownership.py --self-test

.PHONY: check-native-linker check-as-ld-scratch check-tempfile-ownership

check-signal-sets: check-python
		${PYTHON} tests/libc_contracts/signal_set_calibrate.py

check-signal-sets-cross: check-python .WAIT symlinks
		HOST_CC=${HOST_CC:Ucc:Q} ${PYTHON} tools/check_signal_sets.py cross

check-signal-sets-qemu: check-python .WAIT symlinks
		${PYTHON} tools/check_signal_sets.py qemu

.PHONY: check-signal-sets check-signal-sets-cross check-signal-sets-qemu

check-native-nm: check-python
		${MAKE} -C tools/aoututils/nm all
		${PYTHON} tools/check_nm_reader.py tools/aoututils/nm/nm
		${PYTHON} tests/nm_reader/calibrate.py

.PHONY: check-native-nm

check-native-nm-qemu: check-python
		${MAKE} -C tests/nm_reader check-qemu

.PHONY: check-native-nm-qemu

# The host filesystem library every root image is built with, exercised
# through the allocation patterns that break one and checked with the
# tree's own consistency checker after each round.
check-fs-stress:
		${MAKE} -C tests/fs_stress check

# sbin/fsck on images whose highest-numbered inode is in use. The inode
# list numbers inodes 1 through imax inclusive, and the gate builds fsck for
# the host against the tree's headers at ILP32, checks images made by the
# fsutil library in preen and repair mode, and requires every mutant
# tests/fsck_inode_range/Makefile registers, each an earlier or faulted form of
# fsck, fsutil, df or mkfs, to fail the scenarios named for it. A host without ILP32 execution
# records a skip receipt; REQUIRE_ILP32=yes and the detached aggregate
# check-ilp32-execution make it a failure.
check-fsck-inode-range:
		${MAKE} -C tests/fsck_inode_range check

# Kernel sources compiled from the tree and linked against a host harness,
# so the gate measures the code the board runs.
check-kernel:
		${MAKE} -C tests/kernel check

check-swap-exchange-headroom:
		${MAKE} -C tests/kernel check-swap-exchange-headroom

check-swap-exchange-inplace:
		${MAKE} -C tests/kernel check-swap-exchange-inplace

# The USB console driver and the tty layer under modeled bus events; see
# sys/arch/rp2040/doc/TESTING.md. check-kernel includes it.
check-usb-console:
		${MAKE} -C tests/kernel check-usb-console

.PHONY: check-swap-exchange-headroom check-swap-exchange-inplace \
	check-usb-console

# Verify callback types and dispatch against the production architecture sources.
check-kernel-abi-contracts: check-python
		${PYTHON} tests/kernel/driver_callback_types.py --compiler ${HOST_CC:Ucc:Q}
		${PYTHON} tests/kernel/driver_dispatch.py --compiler ${HOST_CC:Ucc:Q}
		${PYTHON} tests/kernel/service_dispatch.py
		${PYTHON} tests/kernel/ucall_contract.py
		${PYTHON} tests/kernel/aeabi_memcpy4.py
		${PYTHON} tests/kernel/bcopy_overlap.py

.PHONY: check-kernel-abi-contracts

# The ARM libc wrapper is a cross-target contract. Keep it outside the host
# kernel aggregate so the required ILP32 execution job needs only its declared
# host compiler and runtime, while check-cross retains the exact disassembly.
check-ptrace-libc-abi:
		${MAKE} -C tests/kernel check-ptrace-libc-abi

# One local authority emits the syscall ABI, dispatch metadata, trace names,
# and errno text. The check regenerates into a private temporary directory
# before comparing every shipped output byte for byte.
regen-kernel-metadata:
		${PYTHON} tools/gen_kernel_metadata.py --root ${TOPSRC}

check-kernel-metadata:
		${PYTHON} tools/gen_kernel_metadata.py --root ${TOPSRC} --self-test
		${PYTHON} tools/gen_kernel_metadata.py --root ${TOPSRC} --check
		${PYTHON} tests/kernel_metadata/check.py --root ${TOPSRC}
		${PYTHON} tests/kernel_metadata/dispatch_contracts.py --root ${TOPSRC:Q} \
		    --host-cc ${HOST_CC:Ucc:Q} \
		    --output ${TOPSRC:Q}/.build-logs/syscall-dispatch-contracts.json
		${PYTHON} tests/kernel_metadata/errmsg_contracts.py --root ${TOPSRC:Q} \
		    --host-cc ${HOST_CC:Ucc:Q}

check-root-noatime:
		${PYTHON} tests/root_noatime/check.py --root ${TOPSRC}

check-libc-environment:
		${MAKE} -C tests/libc_environment check

# The libc callers that read a value through sysctl(3) into a fixed buffer.
# sysctl(3) reports the length the value needs rather than the length it
# copied, so the gate holds uname() and gethostname() to bounds taken from
# their own buffers. It compiles the tree's userland headers, whose size_t is
# u_int, so it runs at ILP32 and under the sanitizers beside it.
check-libc-sysctl:
		${MAKE} -C tests/libc_sysctl check

# The termios library members of lib/libc/gen against a model of the sgtty
# ioctls: the header's names and values, the speed accessors and the
# attribute mapping. It compiles the tree's userland headers, so it runs at
# ILP32 like check-libc-sysctl.
check-libc-termios:
		${MAKE} -C tests/libc_termios check

# The kernel half of the termios work: the sys/kern/tty.c code that keeps
# VMIN and VTIME, extracted and compiled against the kernel's own struct tty
# at ILP32.
check-tty-kernel:
		${MAKE} -C tests/tty_kernel check

# sbin/umount's exit status over several operands, and the type list it asks
# once per operand. The gate links the program's own source against a mount
# table it owns, so nothing it decides needs a mounted filesystem. It reaches
# the tree's userland headers for struct statfs, whose size_t is u_int, so it
# runs at ILP32.
check-umount-contracts:
		${MAKE} -C tests/umount_contracts check

# usr.bin/touch against a real filesystem: what it creates, which of the two
# times it moves, and what it exits. The arithmetic behind -t and -d is
# measured separately by check-libc-mktime, against the tree's own mktime.
check-touch-contracts:
		${MAKE} -C tests/touch_contracts check

check-touch-contracts-cross:
		${MAKE} -C tests/touch_contracts check-cross

.PHONY: check-touch-contracts-cross

check-printf-contracts:
		${MAKE} -C tests/printf_contracts check

check-printf-contracts-ilp32:
		${MAKE} -C tests/printf_contracts check-ilp32

check-printf-contracts-cross:
		${MAKE} -C tests/printf_contracts check-cross

check-recovery-utility-contracts: check-python
		${MAKE} -C tests/recovery_utility_contracts check

check-recovery-utility-contracts-cross:
		${MAKE} -C tests/recovery_utility_contracts check-cross

check-timeout-contracts: check-python
		${MAKE} -C tests/timeout_contracts check

check-timeout-contracts-cross:
		${MAKE} -C tests/timeout_contracts check-cross

check-timeout-target-link:
		${MAKE} -C tests/timeout_contracts check-target-link

check-libc-tempfiles:
		${MAKE} -C tests/libc_tempfiles check

check-libc-ctime:
		${MAKE} -C tests/libc_contracts check-ctime

# The zone file reader, which is the one part of libc that decodes bytes a
# caller names through TZ. Every count in the file bounds a walk over a
# fixed-size array, and the gate writes malformed files to prove each bound.
check-libc-zone:
		${MAKE} -C tests/libc_contracts check-zone

# mktime and timegm, the inverse of localtime and gmtime. The gate decides
# them by the round trip rather than by a table, and runs it through a zone
# file it writes, so the offset search is exercised and not only the calendar
# arithmetic.
check-libc-mktime:
		${MAKE} -C tests/libc_contracts check-mktime

# The calendar functions of the 64-bit view of time (ctime.c, mktime.c and
# difftime.c built with _TIME_BITS=64) against fields CPython's datetime
# derives, natively and at ILP32 (tests/time64_calendar/vectors.py).
check-libc-calendar64:
		${MAKE} -C tests/libc_contracts check-calendar64

check-libc-ctime-cross:
		${MAKE} -C tests/libc_contracts check-ctime-cross

check-libc-runtime-limits:
		${MAKE} -C tests/libc_contracts check-runtime-limits

check-libc-runtime-limits-cross:
		${MAKE} -C tests/libc_contracts check-runtime-limits-cross

check-libc-difftime:
		${MAKE} -C tests/libc_contracts check-difftime

check-libc-difftime-cross:
		${MAKE} -C tests/libc_contracts check-difftime-cross

check-libc-sleep:
		${MAKE} -C tests/libc_contracts check-sleep

check-libc-contracts:
		${MAKE} -C tests/libc_contracts check

check-libc-assert: check-python
		HOSTCC=${HOSTCC:U${HOST_CC:Ucc}:Q} ${PYTHON} tests/libc_contracts/assert_check_test.py
		HOSTCC=${HOSTCC:U${HOST_CC:Ucc}:Q} ${PYTHON} tests/libc_contracts/assert_check.py
		HOSTCC=${HOSTCC:U${HOST_CC:Ucc}:Q}' -DDISCOBSD_ASSERT_TEST=1' \
		    ${PYTHON} tests/libc_contracts/assert_check.py

.PHONY: check-libc-assert

# The err family (lib/libc/gen/err.c) against its owning header, with
# calibrating mutants; check-libc-host-contracts runs it through check-host.
check-libc-err: check-python
		${MAKE} -C tests/libc_contracts check-err HOSTCC=${HOSTCC:U${HOST_CC:Ucc}:Q}

.PHONY: check-libc-err

check-libc-host-contracts:
		${MAKE} -C tests/libc_contracts check-host

check-libc-alarm-cross:
		${MAKE} -C tests/libc_contracts check-alarm-contract-cross

check-libc-devname-cross:
		${MAKE} -C tests/libc_contracts check-devname-contract-cross

check-libc-waitpid-cross:
		${MAKE} -C tests/libc_contracts check-waitpid-contract-cross

check-libc-array-memory-line:
		${MAKE} -C tests/libc_contracts check-array-memory-line

.PHONY: check-libc-array-memory-line

check-libc-array-memory-line-cross:
		${MAKE} -C tests/libc_contracts check-array-memory-line-cross

.PHONY: check-libc-array-memory-line-cross

# gets(3) is gone from <stdio.h> and from both libc builds, so a caller fails
# to compile rather than storing an entire line into a fixed buffer. The cross
# form reads the built lib/libc.a for the symbol as well.
check-stdio-bounds-cross:
		${MAKE} -C tests/libc_contracts check-stdio-bounds-cross

.PHONY: check-stdio-bounds-cross

check-libc-aout-contracts:	${BOARDLIBC_WORK}/libc.a
		${MAKE} -C tests/libc_contracts check-aout

check-libc-malloc:
		${MAKE} -C tests/libc_contracts check-malloc

check-libc-bounded-string:
		${MAKE} -C tests/libc_contracts check-bounded-string

.PHONY: check-libc-bounded-string

check-libc-byte-search:
		${MAKE} -C tests/libc_contracts check-byte-search

check-libc-byte-search-instructions:
		${MAKE} -C tests/libc_contracts check-byte-search-instructions

.PHONY: check-libc-byte-search check-libc-byte-search-instructions

check-libc-character-io:
		${MAKE} -C tests/libc_contracts check-character-io

.PHONY: check-libc-character-io

check-libc-absolute-value:
		${MAKE} -C tests/libc_contracts check-absolute-value

.PHONY: check-libc-absolute-value

check-libc-integer-division:
		${MAKE} -C tests/libc_contracts check-integer-division

.PHONY: check-libc-integer-division

check-libc-c17-locale:
		${MAKE} -C tests/libc_contracts check-c17-locale

check-libc-c17-strtof:
		${MAKE} -C tests/libc_contracts check-c17-strtof

check-libc-c17-time:
		${MAKE} -C tests/libc_contracts check-c17-time

check-libc-c17-math:
		${MAKE} -C tests/libc_contracts check-c17-math

check-libc-c17-wide:
		${MAKE} -C tests/libc_contracts check-c17-wide

# Outside every aggregate: NETBSD_SRC names a src-netbsd checkout.
check-libc-c17-netbsd:
		${MAKE} -C tests/libc_contracts check-c17-netbsd \
		    ${NETBSD_SRC:DNETBSD_SRC=${NETBSD_SRC:Q}}

.PHONY: check-libc-c17-netbsd

.PHONY: check-libc-c17-locale check-libc-c17-strtof check-libc-c17-time check-libc-c17-math check-libc-c17-wide

check-libc-qsort-context:
		${MAKE} -C tests/libc_contracts check-qsort-context

check-libc-qsort-context-cross: check-python
		${MAKE} -C tests/libc_contracts check-qsort-context-cross

.PHONY: check-libc-qsort-context check-libc-qsort-context-cross

check-libc-qsort:
		${MAKE} -C tests/libc_contracts check-qsort

check-libc-dbm-open:
		${MAKE} -C tests/libc_contracts check-dbm-open

.PHONY: check-libc-dbm-open

check-libc-random:
		${MAKE} -C tests/libc_contracts check-random

check-libc-random-cross:
		${MAKE} -C tests/libc_contracts check-random-cross

check-libc-strtox:
		${MAKE} -C tests/libc_contracts check-strtox

check-libc-printf:
		${MAKE} -C tests/libc_contracts check-printf

# The formatter with doprnt_float linked: %a and the decimal conversions.
check-libc-printf-float:
		${MAKE} -C tests/libc_contracts check-printf-float

# The %g conversion of the tree formatter against the host C library, with the
# mutants of the float member that each restore one defect.
check-libc-printf-g:
		${MAKE} -C tests/libc_contracts check-printf-g

# HUGE_VAL as an infinity and the overflow returns of the tree libm, ldexp,
# atof and strtod, with the mutants that each restore one defect.
check-libc-huge-val:
		${MAKE} -C tests/libc_contracts check-huge-val

# The formatted input scanner at host width, at ILP32 and under the address
# sanitizer. The sanitizer tier is the one that sees a scratch overrun
# inside the scanner's own frame. check-scanf-llong runs the 64-bit integer
# member against the host C library's conversions, and the scanner without
# that member.
check-libc-scanf:
		${MAKE} -C tests/libc_contracts check-scanf check-scanf-llong

# The r+ read/write mode switch in _filbuf and _flsbuf, over a host file,
# at host width and ILP32.
check-libc-rwmode:
		${MAKE} -C tests/libc_contracts check-rwmode

# The C17 stdio surface outside the read and write path: the mode strings
# fopen accepts and the open(2) flags they produce, fflush over every stream,
# rewind, the position pair and setvbuf. The ILP32 run links the tree's own
# findiop.c, whose FILE layout assertion holds only at four-byte pointers.
# Unbuffered input also checks descriptor-independent storage, allocation
# failure, a shared-byte mutation and the available ILP32 sanitizers.
check-libc-ansi:
		${MAKE} -C tests/libc_contracts check-ansi

check-analysis:
		${MAKE} -C tools/analysis check

check-libc-syslog:
		${MAKE} -C tests/libc_contracts check-syslog

check-libc-vis:
		${MAKE} -C tests/libc_contracts check-vis

check-libc-getgrent:
		${MAKE} -C tests/libc_contracts check-getgrent

check-libc-quick-exit-cross: check-python
		${MAKE} -C tests/libc_contracts check-quick-exit-cross

check-libc-quick-exit:
		${MAKE} -C tests/libc_contracts check-quick-exit

check-libc-exit-lifecycle:
		${MAKE} -C tests/libc_contracts check-exit-lifecycle

check-libc-getgrent-cross:
		${MAKE} -C tests/libc_contracts check-getgrent-cross

.PHONY: check-libc-getgrent-cross

check-sysctl-status: check-python
		${MAKE} -C tests/sysctl_status check

check-libc-output: check-python
		${MAKE} -C tests/libc_output check

check-board-libc-output: check-python ${TOPSRC}/distrib/obj/boardlibc.${MACHINE}/libc.a
		${PYTHON} tests/libc_output/check_board_archive.py ${TOPSRC} ${BOARDLIBC_GCCPREFIX}-gcc

check-libc-output-cross: check-python
		${MAKE} -C tests/libc_output check-cross

check-libc-casefold: check-python
		${MAKE} -C tests/libc_casefold check

check-libc-casefold-cross: check-python
		${MAKE} -C tests/libc_casefold check-cross

check-c17-headers: check-python
		${MAKE} -C tests/c17_headers check-host

check-c17-headers-cross: check-python
		${MAKE} -C tests/c17_headers check-cross

# The tree-libm variant compiles lib/libm against include/, whose
# include/machine link the symlinks target creates.
check-libcalc: check-python .WAIT symlinks
		${MAKE} -C tests/libcalc check

check-libbn: check-python
		${MAKE} -C tests/libbn check

# usr.bin/dc and usr.bin/bc built from the tree sources against lib/libbn and
# run on the host at native width, at -m32 and under the sanitizers, with the
# register-table heap ceilings and the fault-injection check.
check-dcbc: check-python
		${MAKE} -C tests/dcbc check check-peak

# Cortex-M0+ objects of the two libraries, each with its import allow-list
# and a known-bad negative control.
check-libcalc-cross: check-python .WAIT symlinks
		${MAKE} -C tests/libcalc check-cross

check-libbn-cross: check-python .WAIT symlinks
		${MAKE} -C tests/libbn check-cross

check-getwd-lifetime: check-python
		${MAKE} -C tests/dirent_contracts check-getwd-lifetime

check-getwd-lifetime-cross:
		${MAKE} -C tests/dirent_contracts check-getwd-cross

check-dirent-contracts:
		${MAKE} -C tests/dirent_contracts check-stream

check-dirent-contracts-cross:
		${MAKE} -C tests/dirent_contracts check-cross

check-scandir-contracts:
		${MAKE} -C tests/dirent_contracts check-scandir

check-scandir-contracts-cross:
		${MAKE} -C tests/dirent_contracts check-scandir-cross

check-cat-contracts:
		${MAKE} -C tests/cat_contracts check

.PHONY: check-cat-contracts

# getty's tty mode derivation, setflags() in libexec/getty/subr.c, over the
# flag tables it reads, on the host.
check-getty-contracts:
		${MAKE} -C tests/getty_contracts check

.PHONY: check-getty-contracts

# init's refused-fork paths, spawn() through runcom(), single(), dfork() and
# wstart() in sbin/init/init.c, and its -1 restart marker, on the host.
check-init-contracts:
		${MAKE} -C tests/init_contracts check

.PHONY: check-init-contracts

# init's /etc/daemons parser and restart policies, sbin/init/daemons.c, on
# the host.
check-init-daemons:
		${MAKE} -C tests/init_daemons check

.PHONY: check-init-daemons

# The failed-job list of tools/report-nightly-failure.sh against its
# calibration cases: a passing run prints nothing, and a failed, timed-out
# or cancelled job prints with its steps.
check-nightly-report:
		sh tools/report_nightly_failure_test.sh

.PHONY: check-nightly-report

# tools/mutant_pool.py, which the fourfall, puzzlebox and calc mutant runners
# share: list order, serial timing mutants alone, MUTANT_JOBS, and a known-bad
# pool that lets a serial item overlap. The pool's default size and make's -j
# (tools/online-cpus.sh) come from the affinity mask bounded by the cgroup CPU
# quota; tools/available_cpus_test.py holds both counters to fixture
# hierarchies and four mutants.
check-mutant-pool: check-python
		${PYTHON} tools/mutant_pool_test.py
		${PYTHON} tools/available_cpus_test.py

.PHONY: check-mutant-pool

# tools/exact_clifford_t_2q.py: the integer-only two-qubit Clifford+T
# statevector over Z[w]. tools/exact_clifford_t_2q_test.py compares it with a
# float reference, checks the exact norm and the Matsumoto-Amano unitary counts
# for n = 0 to 5, and rejects a state that never reduces its scale, T as S and
# a Hadamard without its scale. The standard library alone runs it.
check-clifford-t: check-python
		${PYTHON} tools/exact_clifford_t_2q_test.py

.PHONY: check-clifford-t

# usr.bin/cliffordt: the C program over the same Z[w] form.
# tests/cliffordt compares a host build with the oracle above, state for
# state, and rejects six mutants of the source at a named check each.
check-cliffordt: check-python
		${MAKE} -C tests/cliffordt check

.PHONY: check-cliffordt

check-cat-contracts-cross:
		${MAKE} -C tests/cat_contracts check-cross

.PHONY: check-cat-contracts-cross

check-colrm-contracts:
		${MAKE} -C tests/colrm_contracts check

check-colrm-contracts-cross:
		${MAKE} -C tests/colrm_contracts check-cross

check-unifdef-contracts:
		${MAKE} -C tests/unifdef_contracts check

check-unifdef-contracts-cross:
		${MAKE} -C tests/unifdef_contracts check-cross

# bin/dd's operand arithmetic, its input position after a failed read, and
# its seek and truncation behavior. The operands wrap where long and off_t
# are four bytes, which is what the RP2040 compiles to, so the gate builds
# the program at ILP32 and answers its open, read and lseek calls itself; a
# host that cannot build 32-bit says so and skips.
check-dd-contracts:
		${MAKE} -C tests/dd_contracts check

# usr.bin/find's locate database builders, bigram and code. Both read one
# pathname per line, and a record holds at most MAXPATH-1 bytes, so the gate
# drives that boundary and decodes the database back through an independent
# reader.
check-find-contracts:
		${MAKE} -C tests/find_contracts check

check-find-contracts-cross:
		${MAKE} -C tests/find_contracts check-cross

# games/backgammon/subs.c reads the terminal's own interrupt and erase
# characters rather than fixed bytes: <sys/ttychars.h> defaults CERASE to
# 0177, so a quit test written as '\177' takes the erase character before
# table.c and save.c can compare it, and an erase-visual test written as
# either '\010' or '\177' alone gets the other display terminal wrong. The
# gate links the shipped subs.c and drives readc() and crterase() over both.
check-backgammon-contracts:
		${MAKE} -C tests/backgammon_contracts check

.PHONY: check-backgammon-contracts

check-backgammon-contracts-cross:
		${MAKE} -C tests/backgammon_contracts check-cross

.PHONY: check-backgammon-contracts-cross

check-rmdir-contracts:
		${MAKE} -C tests/rmdir_contracts check

.PHONY: check-rmdir-contracts

check-rmdir-contracts-cross:
		${MAKE} -C tests/rmdir_contracts check-cross

.PHONY: check-rmdir-contracts-cross

# reboot(8)'s arming rules for the boot ROM loader and boardinfo(1)'s output,
# each with calibration mutants.
check-packed-margin:
		sh tests/packed_margin/check.sh

.PHONY: check-packed-margin

check-reboot-contracts:
		${MAKE} -C tests/reboot_contracts check mutants

.PHONY: check-reboot-contracts

check-tee-contracts:
		${MAKE} -C tests/tee_contracts check

.PHONY: check-tee-contracts

check-tee-contracts-cross:
		${MAKE} -C tests/tee_contracts check-cross

.PHONY: check-tee-contracts-cross

# usr.bin/lex built for the host at the target's table sizes: a grammar that
# needs more than a table holds exits 1 with the table's diagnostic before
# the store, under AddressSanitizer where the host links it.
check-lex-tables:	check-python
		${MAKE} -C tests/lex_tables check

# usr.bin/time linked with sbin/utilbox's dispatcher and a wait3 shim, run
# as "time" and as "utilbox time": the exit status of a normal exit, of a
# signal death (128 plus the signal), of a missing program (127), of a
# program without execute permission (126) and of a failed wait3 (125), and
# the retry of an interrupted wait3. Mutants that drop the retry, restore
# the shifted status or break the 127 or the 126 must fail under gcc and
# clang.
check-time-contracts:
		${MAKE} -C tests/time_contracts check

.PHONY: check-time-contracts

check-time-contracts-cross:
		${MAKE} -C tests/time_contracts check-cross

.PHONY: check-time-contracts-cross

# lib/libtcl's own source under the address and undefined sanitizers, at the
# byte extents and counters it once held in unsigned short: values, results,
# substituted words, expression operands, "end" indexes, regexp backtracking
# and compiled regexp programs, each just past 65535. A mutated copy of the
# library restores each narrow width and must fail its case.
check-libtcl-contracts:
		${MAKE} -C tests/libtcl_contracts check

.PHONY: check-libtcl-contracts

check-du-contracts:
		${MAKE} -C tests/du_contracts check

.PHONY: check-du-contracts

check-du-contracts-cross:
		${MAKE} -C tests/du_contracts check-cross

.PHONY: check-du-contracts-cross

check-resize-contracts:
		${MAKE} -C tests/resize_contracts check

.PHONY: check-resize-contracts

check-resize-contracts-cross:
		${MAKE} -C tests/resize_contracts check-cross

.PHONY: check-resize-contracts-cross

check-libc-string-security:
		${MAKE} -C tests/libc_contracts check-string-security

check-libc-string-security-cross:
		${MAKE} -C tests/libc_contracts check-string-security-cross

check-id-aliases:
		${MAKE} -C tests/id_aliases check

check-pty-runner: check-python
		${PYTHON} tools/ptyrun_test.py

check-tiny-utility-multicall:
		${MAKE} -C tests/tiny_utility_multicall check

check-portable-utilities:
		${MAKE} -C tests/portable_utilities check

check-legacy-pdp11-v7-runner:	check-python .WAIT
		@if [ x"${BUILD_PDP11_V6}" != x"yes" ]; then \
			echo "check-legacy-pdp11-v7-runner requires BUILD_PDP11_V6=yes" >&2; \
			exit 2; \
		fi
		${MAKE} -C legacy/pdp11-v6 BUILD_PDP11_V6=yes MACHINE=rp2040 \
		    PYTHON=${PYTHON} check-v7-runner

check-legacy-pdp11-v7-reference:	check-python .WAIT
		@if [ x"${BUILD_PDP11_V6}" != x"yes" ]; then \
			echo "check-legacy-pdp11-v7-reference requires BUILD_PDP11_V6=yes" >&2; \
			exit 2; \
		fi
		${MAKE} -C legacy/pdp11-v6 BUILD_PDP11_V6=yes \
		    MACHINE=rp2040 PYTHON=${PYTHON} \
		    PDP11_V7_IMAGE=${PDP11_V7_IMAGE} \
		    PDP11_EVIDENCE_DIR=${PDP11_EVIDENCE_DIR} check-v7-reference

legacy-non-arm-verify:
		@if [ x"${BUILD_LEGACY_NON_ARM}" != x"yes" ]; then \
			echo "legacy-non-arm-verify requires BUILD_LEGACY_NON_ARM=yes" >&2; \
			exit 2; \
		fi
		${MAKE} -C legacy/non-arm BUILD_LEGACY_NON_ARM=yes check

legacy-pdp11-v6-build:
		@if [ x"${BUILD_PDP11_V6}" != x"yes" ]; then \
			echo "legacy-pdp11-v6-build requires BUILD_PDP11_V6=yes" >&2; \
			exit 2; \
		fi
		${MAKE} -C legacy/pdp11-v6 BUILD_PDP11_V6=yes \
		    MACHINE=rp2040 all

legacy-pdp11-v6-install:
		@if [ x"${BUILD_PDP11_V6}" != x"yes" ]; then \
			echo "legacy-pdp11-v6-install requires BUILD_PDP11_V6=yes" >&2; \
			exit 2; \
		fi
		${MAKE} -C legacy/pdp11-v6 BUILD_PDP11_V6=yes \
		    MACHINE=rp2040 DESTDIR=${DESTDIR} install

legacy-pdp11-v6-distribution:
		@if [ x"${BUILD_PDP11_V6}" != x"yes" ]; then \
			echo "legacy-pdp11-v6-distribution requires BUILD_PDP11_V6=yes" >&2; \
			exit 2; \
		fi
		${MAKE} MACHINE=rp2040 BUILD_PDP11_V6=yes distribution

check-architecture-isolation:
		sh tools/architecture-isolation/check-architecture-isolation.sh \
		    "${TOPSRC}" "${MAKE}"

check-fgrep-capacity:
		${MAKE} -C usr.bin/fgrep test

# The CRC-32 shared by the packed executable loader and the packer, against
# zlib, with mutants of the table and the shifts that must each be rejected.
check-crc32:	check-python
		${MAKE} -C tests/crc32 check

# The packed a.out container: the loader's stream loop and the packer
# against header and stream corruption, truncation and forged lengths.
check-hsaout: check-python
		sh tools/verify_packed_root_configs.sh
		${MAKE} -C tests/hsaout check
		${PYTHON} tests/hsaout/geometry_test.py --tool ${TOOLBINDIR:Q}/hsaout

# The port's heatshrink decoder against the vendored decoder over every
# a.out in the distribution tree, random data, truncations and corrupted
# streams, then mutants of the decoder and its stream loop that must each
# fail the comparison.
check-hsx-decoder:	check-python
		${MAKE} -C tests/hsaout decoder

check-config-makefile:
		${MAKE} -C tools/config check

# A source export has no repository, so the commit count that names a build
# is 0 there. tools/check_version_outside_git.sh expands VERSION through
# share/mk/sys.mk and runs sys/conf/newvers.sh on a copy of the tested files,
# once where no repository answers and once beneath an unrelated one-commit
# repository, requires a present but uncountable repository to be reported
# and not counted as 0, then requires the same checks to reject the count
# commands in their unguarded form and in a form that searches parent
# directories.
check-version-outside-git:
		sh tools/check_version_outside_git.sh ${TOPSRC:Q} ${MAKE:Q}

.PHONY: check-version-outside-git

# kern.osrev is the packed release number that sys/conf/newvers.sh generates
# from OSR and OSRANK. tools/check_osrev_generator.py runs copies of the script
# on good and malformed version sources, compiles the vers.c of each good one
# and of edited ones with the host compiler, and compares the packed values
# with an independent encoder; --selftest requires seven mutants of the script
# to fail the check each was built to fail.
check-osrev-generator: check-python
		${PYTHON} tools/check_osrev_generator.py --root ${TOPSRC}
		${PYTHON} tools/check_osrev_generator.py --root ${TOPSRC} --selftest

.PHONY: check-osrev-generator

check-agent-instructions: check-python
		${PYTHON} -B tools/agent_instructions_test.py
		${PYTHON} -B tools/check_agent_instructions.py --root ${TOPSRC}

.PHONY: check-agent-instructions

check-run-logging: check-python
		${PYTHON} tools/run_logged_gate_test.py
		${PYTHON} tools/run_logged_build_check_test.py
		${PYTHON} tools/recover_logged_execution_test.py
		${PYTHON} tools/build_observability_test.py
		${PYTHON} tools/storage_counter_driver_test.py

.PHONY: check-run-logging

check-compiler-matrix-harness: check-python
		${PYTHON} tests/compiler_matrix/check.py

.PHONY: check-compiler-matrix-harness

check-callgraph-capture: check-python
		${PYTHON} tests/callgraph/check.py

.PHONY: check-callgraph-capture

check-packed-exec-pair-summary: check-python
		${PYTHON} tests/rp2040/exec_hsaout/paired_summary_test.py

.PHONY: check-packed-exec-pair-summary

check-rp2040-storage-delta: check-python
		${PYTHON} tests/rp2040/storage_delta_test.py

.PHONY: check-rp2040-storage-delta

check-battlestar-generation: check-python
		${PYTHON} tools/check_battlestar_generation.py --root ${TOPSRC}

.PHONY: check-battlestar-generation

# Relink every shipped multicall executable through the shared map seam before
# the finite ledger compares dispatch names, manifest links, libc members and
# packed-root arithmetic. The gate opens the root image directly, so its
# dependency must build the image instead of accepting worktree residue, and
# --root-image hands the checker the selected board's ${FSIMG}: the retained
# receipt keeps the PICO path distrib/rp2040/sdcard.img as its identity. The
# maps remain ignored build evidence. Map timestamps record successful a.out
# conversion, which finishes after the linker writes the map.
# The gate measures every member each box carries against the unfiltered
# manifest, so it unsets the selection's member lists and builds the full
# composition whatever PROFILE, IMAGE_WITH and IMAGE_WITHOUT keep.
check-multicall-composition: check-python .WAIT symlinks .WAIT ${FSIMG}
		@set -eu; \
		unset GAMEBOX_TOOLS PUZZLEBOX_TOOLS; \
		map_root=${TOPSRC}/.build-logs/multicall-link-maps; \
		mkdir -p "$$map_root"; \
		box_directories=$$(${PYTHON} tools/check_multicall_composition.py \
		    --root ${TOPSRC} --list-boxes); \
		for directory in $$box_directories; do \
			program=$$(${MAKE} -C "${TOPSRC}/$$directory" MACHINE=${MACHINE} -V PROG); \
			rm -f "$$map_root/$$program.map"; \
			${MAKE} -C "${TOPSRC}/$$directory" MACHINE=${MACHINE} clean; \
			${MAKE} -C "${TOPSRC}/$$directory" MACHINE=${MACHINE} \
			    LINK_MAP="$$map_root/$$program.map" all; \
			test -s "$$map_root/$$program.map"; \
			touch "$$map_root/$$program.map"; \
		done
		rm -f "${TOPSRC}/.build-logs/multicall-link-maps/sh.map"
		${MAKE} -C ${TOPSRC}/bin/sh MACHINE=${MACHINE} clean
		${MAKE} -C ${TOPSRC}/bin/sh MACHINE=${MACHINE} all \
		    LINK_MAP="${TOPSRC}/.build-logs/multicall-link-maps/sh.map"
		test -s "${TOPSRC}/.build-logs/multicall-link-maps/sh.map"
		touch "${TOPSRC}/.build-logs/multicall-link-maps/sh.map"
		${PYTHON} tools/check_multicall_composition.py --root ${TOPSRC} \
		    --map-root ${TOPSRC}/.build-logs/multicall-link-maps \
		    --root-image ${FSIMG}
		${PYTHON} tools/check_multicall_composition_test.py

.PHONY: check-multicall-composition

check-comment-hygiene: check-python
		${PYTHON} tools/changed_comments_test.py
		${PYTHON} tools/check_changed_comments.py --root ${TOPSRC} --working

check-changed-comments: check-python
		@set -eu; \
		if [ -z "${CHANGED_COMMENT_BASE}" ] || \
		    [ -z "${CHANGED_COMMENT_HEAD}" ]; then \
			echo "check-changed-comments requires CHANGED_COMMENT_BASE and CHANGED_COMMENT_HEAD" >&2; \
			exit 2; \
		fi; \
		${PYTHON} tools/check_changed_comments.py --root ${TOPSRC} \
		    --base ${CHANGED_COMMENT_BASE:Q} \
		    --revision ${CHANGED_COMMENT_HEAD:Q}

.PHONY: check-comment-hygiene check-changed-comments

# Added text: whitespace errors anywhere, and British spellings and new
# "<verb> no|none|nothing" phrases in Markdown prose
# (tools/check_changed_text.py, tools/determiner_negation.py).
# check-text-hygiene calibrates the phrase finder on known-bad and known-good
# prose and the checker on throwaway repositories; check-changed-text
# enforces it on an explicit commit range, the same pair of commits
# check-changed-comments compares.
check-text-hygiene: check-python
		${PYTHON} tools/determiner_negation_test.py
		${PYTHON} tools/changed_text_test.py

check-changed-text: check-python
		@set -eu; \
		if [ -z "${CHANGED_COMMENT_BASE}" ] || \
		    [ -z "${CHANGED_COMMENT_HEAD}" ]; then \
			echo "check-changed-text requires CHANGED_COMMENT_BASE and CHANGED_COMMENT_HEAD" >&2; \
			exit 2; \
		fi; \
		${PYTHON} tools/check_changed_text.py --root ${TOPSRC} \
		    --base ${CHANGED_COMMENT_BASE:Q} \
		    --revision ${CHANGED_COMMENT_HEAD:Q}

.PHONY: check-text-hygiene check-changed-text

# A file whose head names a GizmoBSD copyright line is under the BSD 3-Clause
# words of NOTICE section 1 (tools/check_license_headers.py). The gate compares
# each such head with NOTICE word for word, so a header that stops mid-disclaimer
# fails, and requires every year to lie inside the GizmoBSD range of NOTICE and
# etc/COPYRIGHT. --selftest first rejects a truncated disclaimer, a dropped
# clause, a changed word, a year outside the range, a malformed copyright line,
# and trees with no header or no NOTICE.
check-license-headers: check-python
		${PYTHON} tools/check_license_headers.py --selftest
		${PYTHON} tools/check_license_headers.py --root ${TOPSRC}

# The console palette (lcd_palette in st7365p.c, the web console's xterm.js
# theme and the two lcdgfx test fixtures) must agree entry for entry and meet
# the bounds that the comment above lcd_palette and TESTING.md state, measured
# on the colors the RGB565 panel shows (tools/check_console_palette.py).
# --selftest first requires the exact rules each known-bad table, mutant and
# parser bypass trips.
check-console-palette: check-python
		${PYTHON} tools/check_console_palette.py --selftest
		${PYTHON} tools/check_console_palette.py --root ${TOPSRC}

# The gate's --selftest pins its bounds, ranges, views and checks. The mutants
# target applies each single edit of tools/check_console_palette_mutants.py to a
# copy of the gate and requires --selftest to reject it, so the pinning is a
# result the tree reproduces.
check-console-palette-mutants: check-python
		${PYTHON} tools/check_console_palette_mutants.py

.PHONY: check-license-headers check-console-palette check-console-palette-mutants

# The mutant scripts run a freshly built test through tools/run_bounded.sh,
# which bounds its wall-clock time and the output it keeps. --selftest runs the
# script through a passing command, a failing one, a command that cannot be
# started, a command that leaves a child holding the output, a sleeper, a
# command that ignores the first signal, a loud failure on each stream and an
# endless flood, malformed, oversized and unusable bounds and paths and a failed
# capture, and requires seven mutants of the script (no time bound, no output
# bound, a lost status, a command that did not start taken for its failure, a
# capture failure ignored, a malformed bound accepted, a failing status taken
# for a timeout) to fail the scenario each targets. It prints a SKIP without timeout(1).
check-run-bounded:
		sh tools/run_bounded.sh --selftest

.PHONY: check-run-bounded

# The built Renode models carry the identity of the patch series they were
# built from (tools/renode/models-series.sh): the fetch stamps the build and
# every gate that boots the models compares the stamp. The self-test holds
# the comparison to a fixture series: a build without a stamp, an edited, an
# added and a renamed patch and a moved pin are refused, and a series
# without patches cannot be identified.
check-renode-models-series:
		sh tools/renode/models-series.sh selftest

.PHONY: check-renode-models-series

# The recipes that start Renode without one of the check-*.sh scripts
# compare the stamp themselves.
RENODE_MODELS_CURRENT=	sh tools/renode/models-series.sh check \
		    tools/renode/vendor/Renode_RP2040/emulation/bin/Release/net8.0/Peripherals.dll

# CI installs its packages through tools/ci_apt_install.sh, which bounds each
# network phase of apt-get in wall-clock time and retries it: a mirror that
# trickles bytes never trips apt's idle timeout, and one such download held the
# flash-id job for 16 minutes. --selftest runs the script against a fake
# apt-get through a good run, a run with an archive directory, a stalled
# download, a stalled update, a permanent stall, a download that ignores TERM, an
# install failure and a call with no package, and requires six mutants of the
# script (no bound, no kill after the first signal, no retry, one-call install,
# a swallowed final failure, no archive directory) to fail the scenario each
# targets. It prints a SKIP without timeout(1).
check-ci-apt-install:
		sh tools/ci_apt_install.sh --selftest

.PHONY: check-ci-apt-install

# Production synchronization is independent of the generic-swap line-width test.
check-config-generated-sync: check-python
		HOST_CC=${HOST_CC:Ucc:Q} ${PYTHON} tools/config/generated_sync_test.py
		HOST_CC=${HOST_CC:Ucc:Q} ${PYTHON} tools/config/check_generated_sync.py --root ${TOPSRC} --make ${MAKE}

# One root image serves every RP2040 kernel, so share/mk/sys.mk gives target
# programs only the layout options all of them share.
# tools/check_userland_layout_flags.py reads KERNEL_LAYOUT_CFLAGS as lib/
# expands it, requires each definition in every Config of
# MACHINE_KERNEL_CONFIGS with the same value, and fails when a userland source
# names NMOUNT or SINGLE_UFS_ROOT.
# distrib/rp2040/Makefile.inc and etc/rc.rp2040 restate storage sizes that
# flash.h, psram_xfer.h, fsutil and flashimg define: FS_KBYTES, FLASH_FS_ADDR
# and the size of the PSRAM /tmp. tools/check_storage_geometry.py builds a
# private flashimg from the tested sources and holds each restatement to its
# source; check-picocalc-sd-layout holds the linker scripts to flash.h.
# A check target names no file, so each one is declared .PHONY: otherwise a
# file or directory of the same name in the tree makes bmake skip the gate.
# tools/check_phony_targets.py requires the declaration for every check-*
# target of this Makefile and the makefiles it includes.
check-phony-targets: check-python
		${PYTHON} tools/check_phony_targets.py --self-test
		${PYTHON} tools/check_phony_targets.py

.PHONY: check-phony-targets

check-storage-geometry: check-python
		${PYTHON} tools/check_storage_geometry.py --self-test --cc ${HOST_CC:Ucc:Q}
		${PYTHON} tools/check_storage_geometry.py --cc ${HOST_CC:Ucc:Q}

.PHONY: check-storage-geometry

check-userland-layout-flags: check-python
		${PYTHON} tools/check_userland_layout_flags.py --self-test
		${PYTHON} tools/check_userland_layout_flags.py \
		    --flags "$$(${MAKE} -C lib MACHINE=rp2040 -V KERNEL_LAYOUT_CFLAGS)" \
		    --root ${TOPSRC:Q} --sources ${SUBDIR} \
		    --configs ${MACHINE_KERNEL_CONFIGS:@c@sys/arch/rp2040/compile/${c}/Config@}

.PHONY: check-userland-layout-flags

check-config-include-order: check-python
		HOST_CC=${HOST_CC:Ucc:Q} ${PYTHON} tools/config/check_include_order.py --root ${TOPSRC} --make ${MAKE}

# A kernel Makefile refuses to build from a Config whose cksum differs from
# the CONFIG_CKSUM config wrote (tools/config/check_reconfig_stop.py).
check-config-reconfig-stop: check-python
		${PYTHON} tools/config/check_reconfig_stop.py --root ${TOPSRC} --make ${MAKE}

.PHONY: check-config-generated-sync check-config-include-order check-config-reconfig-stop

# Clean controls must compile; deliberate warnings must fail using the actual
# evaluated commands, including leaves that replace CFLAGS.
check-warning-policy-host:
		${MAKE} -C tests/warning_policy check-host

check-warning-policy-cross:
		${MAKE} -C tests/warning_policy check-cross

check-sh-gnu17: symlinks
		${MAKE} -C bin/sh clean
		${MAKE} -C bin/sh check-gnu17 all

check-sh-c17-contracts: symlinks
		${MAKE} -C bin/sh clean
		${MAKE} -C bin/sh check-strict-c17 check-gnu17 all

.PHONY: check-sh-gnu17 check-sh-c17-contracts

# The inherited sources once passed bare identifiers through macros that
# quoted their parameter names.  Compile the exact consumers so their C17
# assertions bind each terminal action to its intended control byte.
check-control-char-contracts:
		${MAKE} -C tests/control_char_contracts check
		rm -f games/cribbage/io.o usr.bin/tip/cmds.o \
		    usr.bin/tip/cmdtab.o usr.bin/tip/vars.o
		${MAKE} -C games/cribbage io.o
		${MAKE} -C usr.bin/tip cmds.o cmdtab.o vars.o

# A failure injected into each step of lib/Makefile's install and clean
# loops and of the kernel link recipe, with the steps after it asserted
# never to run and the parent make asserted to fail.
check-build-failure:
		${MAKE} -C tests/build_failure check

# The evacuation test compiles the kernel's swapram.c and subr_rmap.c on
# the host; its Makefile is written for GNU make. bmake under -j advertises
# its jobserver to children as "-j N -J fd,fd" in MAKEFLAGS, and GNU make
# rejects -J and prints its usage, so the environment is cleared for the one
# recipe in this tree that runs a foreign make.
check-swapram-evac:
		env -u MAKEFLAGS -u MFLAGS \
		    make -C sys/arch/rp2040/test/swapram evac

.PHONY: check-swapram-evac

check-flash-swap:
		${MAKE} -C tests/rp2040/flash_swap check
		${MAKE} -C sys/arch/rp2040/compile check-flash-swap

.PHONY: check-flash-swap

check-dhara-metadata: check-python
		${MAKE} -C tests/rp2040/dhara_bounds check PYTHON=${PYTHON:Q}

check-dhara-amplification: check-python
		${MAKE} -C tests/rp2040/dhara_amplification check PYTHON=${PYTHON:Q}

check-flash-checkpoint: check-python
		${MAKE} -C tests/rp2040/flash_checkpoint check PYTHON=${PYTHON:Q}

# The processor-reset cells of W03: the checkpoint driver and Dhara over the
# NOR model, cut at every chip command, against the recovered-state table in
# tests/rp2040/flash_reset_cells/cells.tsv.
check-flash-reset-cells: check-python
		${MAKE} -C tests/rp2040/flash_reset_cells check PYTHON=${PYTHON:Q}

# The diagnostic reset at the Nth flash chip command
# (sys/arch/rp2040/dev/flash_reset_hook.h) over a model of the boot ROM's
# erase and program loops; tests/rp2040/flash_reset_hook/check.sh states each
# expectation and its mutants.
check-flash-reset-hook: check-python
		${MAKE} -C tests/rp2040/flash_reset_hook check PYTHON=${PYTHON:Q}

# The swap-sector erase counters of STORAGE_STATS kernels
# (sys/arch/rp2040/dev/flash_wear.h) against an integer model;
# tests/rp2040/flash_wear/check.sh states each expectation and its mutants.
check-flash-wear: check-python
		${MAKE} -C tests/rp2040/flash_wear check PYTHON=${PYTHON:Q}

# The production collector trigger of sys/arch/rp2040/dhara/map.c against an
# adversarial tail-live workload, resets with resume, and a rewrite-cost
# ceiling; tests/rp2040/dhara_trigger/check.sh states each and its mutants.
check-dhara-gc-trigger: check-python
		${MAKE} -C tests/rp2040/dhara_trigger check PYTHON=${PYTHON:Q}

# The shipped SwapRAM pool, swapram.c, flash_swap.c and the swap-map ring
# driven from Python by a swap trace calibrated to the board's admission
# counters; tests/rp2040/swap_tier_model/check.sh states the properties,
# the calibration and its mutants. A host without cffi, hypothesis or
# pytest prints a SKIP.
check-swap-tier-model: check-python
		${MAKE} -C tests/rp2040/swap_tier_model check PYTHON=${PYTHON:Q}

# NetBSD files imported verbatim match tools/netbsd-imports.manifest; the
# selftest first shows verify rejects an altered byte, a missing file, an
# unlisted file and a missing revision.
check-netbsd-imports: check-python
		${PYTHON} tools/netbsd_imports.py selftest
		${PYTHON} tools/netbsd_imports.py verify

.PHONY: check-netbsd-imports

check-storage-recovery: check-python
		${PYTHON} tests/storage_recovery/host_build_test.py
		${PYTHON} tests/storage_recovery/storage_trace_test.py
		${PYTHON} tests/storage_recovery/v7fs_backend_test.py
		${PYTHON} tests/storage_recovery/v7_image_test.py
		${PYTHON} tests/storage_recovery/v7fs_fault_matrix_test.py

.PHONY: check-storage-recovery

STORAGE_PREFIX_PARENT_BLOCKS?=	1 10 138
check-storage-recovery-prefix: check-python
		${PYTHON} tests/storage_recovery/prefix_matrix.py \
		    --parent-blocks ${STORAGE_PREFIX_PARENT_BLOCKS:@block@${block:Q}@}

.PHONY: check-storage-recovery-prefix

check-storage-recovery-models: check-python
		${PYTHON} tests/storage_recovery/transaction_models_test.py
		${PYTHON} tests/storage_recovery/dhara_backend_test.py
		${PYTHON} tests/storage_recovery/compare_policies.py

.PHONY: check-storage-recovery-models

check-v7fs-core: check-python
		${MAKE} -C tests/v7fs_core check PYTHON=${PYTHON:Q}

.PHONY: check-v7fs-core

check-v7-format: check-python
		${MAKE} -C tests/kernel check-v7-format PYTHON=${PYTHON:Q}

.PHONY: check-v7-format

# The time stamps tools/fsutil writes into an image, including a clock past
# January 2038 from FSUTIL_CLOCK, read back with fsutil itself; the gate
# compiles fsutil and four mutants of superblock.c from the tree.
check-fsutil-clock: check-python
		${MAKE} -C tests/fsutil_clock check PYTHON=${PYTHON:Q}

.PHONY: check-fsutil-clock

check-msdosfs-core: check-python
		${MAKE} -C tests/msdosfs_core check PYTHON=${PYTHON:Q}

.PHONY: check-msdosfs-core

# The loader composite (a kernel UF2 followed by the root image, built by
# tools/picocalc/mkloaderuf2.py) and the host-tested locator that finds its
# tail on a FAT32 card, sys/arch/rp2040/dev/fat32tail.c: volumes the msdosfs
# tool writes at three cluster sizes, damaged volumes for each error, and
# mutants of the locator that must fail; tests/fat32tail/check.sh states each.
check-fat32-tail: check-python
		${MAKE} -C tests/fat32tail check PYTHON=${PYTHON:Q}

.PHONY: check-fat32-tail

# check-hsaout and check-fsutil-clock also build tools/hsaout/libhsaout.a, so
# the three never run beside one another. check-fsutil-clock shares the host
# tier and runs first. check-hsaout belongs to the cross tier, which the
# aggregate `check' starts after the host tier's .WAIT; this gate is ordered
# ahead of it, because the opposite order would defer a host gate on a
# cross gate that the .WAIT holds back, and bmake would stop with both
# unbuilt.
.ORDER: check-fat32-tail check-hsaout
.ORDER: check-fsutil-clock check-fat32-tail

# The inter-core rings and SIO FIFO doorbell of corering.c against a model
# of the FIFO registers, under the address, undefined-behavior and thread
# sanitizers, with sixteen mutants that must fail.
check-corering:
		${MAKE} -C tests/corering check

.PHONY: check-corering

# Core 1 as the kernel's observer, sys/arch/rp2040/rp2040/core1.c, in three
# evidence classes. check-core1 runs the two decision functions of core1.h
# on the host with mutants. check-core1-image calibrates
# tools/verify_rp2040_core1_image.py on linked fixtures, holds every built
# kernel's core 1 code to SRAM, requires that at least one kernel carries
# such code, and requires every source line that takes execute-in-place
# down to follow a declared section. check-core1-emulation runs a linked
# kernel's own core 0 and core 1 code on two emulated cores and rebuilds
# the kernel from mutated source to calibrate itself; it needs Unicorn
# under ${PYTHON}, so it stands outside "check" as check-renode does.
check-core1:
		${MAKE} -C tests/core1 check

check-core1-image: check-python
		PYTHON=${PYTHON:Q} GCCPREFIX=${GCCPREFIX:Q} \
		    sh tests/rp2040/core1_image/check.sh
		@set -e; elfs=; for configuration in ${MACHINE_KERNEL_CONFIGS}; do \
			elfs="$$elfs sys/arch/rp2040/compile/$$configuration/unix.elf"; \
		done; \
		${PYTHON} tools/verify_rp2040_core1_image.py $$elfs | tee core1-image.out; \
		if ! grep -q '^PASS core1-image' core1-image.out; then \
			rm -f core1-image.out; \
			echo "check-core1-image: no built kernel carries a core 1 image" >&2; \
			exit 1; \
		fi; \
		rm -f core1-image.out

CORE1_EMULATION_BOARD?=	PICO_UART
check-core1-emulation: check-python
		PYTHON=${PYTHON:Q} MAKE=${MAKE:Q} \
		    sh tests/core1/check-emulation.sh ${CORE1_EMULATION_BOARD}

.PHONY: check-core1 check-core1-image check-core1-emulation

# What core 0 runs while execute-in-place is off stays in SRAM and the boot
# ROM: tools/verify_rp2040_xip_off_image.py on linked fixtures, then on
# every kernel that links the flash routines. The SD and XIP diagnostic
# kernels stand outside MACHINE_KERNEL_CONFIGS, so they are linked first.
check-xip-off-image: check-python .WAIT picocalc-sd-kernel .WAIT \
		picocalc-sd-diag-kernel .WAIT xip-diagnostic-kernel
		PYTHON=${PYTHON:Q} GCCPREFIX=${GCCPREFIX:Q} \
		    sh tests/rp2040/xip_off_image/check.sh
		${PYTHON} tools/verify_rp2040_xip_off_image.py \
		    --pin tests/rp2040/xip_off_image/sites.tsv \
		    ${MACHINE_KERNEL_CONFIGS:@c@sys/arch/rp2040/compile/${c}/unix.elf@} \
		    sys/arch/rp2040/compile/PICOCALC_SD/unix.elf \
		    sys/arch/rp2040/compile/PICOCALC_SD_DIAG/unix.elf \
		    sys/arch/rp2040/compile/PICO_UART_XIP/unix.elf

.PHONY: check-xip-off-image

# The Dhara symbols of every linked kernel agree with its Config's
# FLASH_ROOT_FTL (tools/check_kernel_flash_ftl.py), the SD kernels included.
# The control presents the PICO kernel, which holds the layer, under the
# PICOCALC_SD Config and requires exit 1.
check-kernel-flash-ftl: check-python .WAIT picocalc-sd-kernel .WAIT \
		picocalc-sd-diag-kernel
		${PYTHON} tools/check_kernel_flash_ftl.py --self-test
		${PYTHON} tools/check_kernel_flash_ftl.py --nm ${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-nm \
		    ${MACHINE_KERNEL_CONFIGS:@c@sys/arch/rp2040/compile/${c}/unix.elf@} \
		    sys/arch/rp2040/compile/PICOCALC_SD/unix.elf \
		    sys/arch/rp2040/compile/PICOCALC_SD_DIAG/unix.elf
		@set -eu; rc=0; \
		${PYTHON} tools/check_kernel_flash_ftl.py --nm ${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-nm \
		    --config sys/arch/rp2040/compile/PICOCALC_SD/Config \
		    sys/arch/rp2040/compile/PICO/unix.elf >/dev/null 2>&1 || rc=$$?; \
		if [ "$$rc" -ne 1 ]; then \
			echo "check-kernel-flash-ftl: control gave exit $$rc, expected 1" >&2; \
			exit 1; \
		fi; \
		echo "PASS kernel-flash-ftl control: the layer under an SD Config is rejected"

.PHONY: check-kernel-flash-ftl

# Exercise MPU setup in the linked kernels with an independent register model.
check-mpu-startup: check-python
		${PYTHON} tools/unicorn/check_mpu_startup.py \
		    ${MACHINE_KERNEL_CONFIGS:@cfg@sys/arch/rp2040/compile/${cfg}/unix.elf@}

# Replay the panel register programs in PICOCALC_SD, the kernel that carries
# LCD_PANELTEST, and check console minor routing in PICOCALC, whose console
# lacks LCD_VT's second terminal on minor 2. build links only
# MACHINE_KERNEL_CONFIGS, so picocalc-sd-kernel links the SD ELF first.
check-panel-programs: check-python .WAIT picocalc-sd-kernel
		${PYTHON} tools/unicorn/check_panel_program.py \
		    --console-elf sys/arch/rp2040/compile/PICOCALC/unix.elf \
		    sys/arch/rp2040/compile/PICOCALC_SD/unix.elf

# The PICOCALC_SD kernel's LCD_GFX_EXT panel primitives under Unicorn
# (tools/unicorn/check_panel_gfx_ext.py). build links only
# MACHINE_KERNEL_CONFIGS, so picocalc-sd-kernel links the ELF first.
check-panel-gfx-ext: check-python .WAIT picocalc-sd-kernel
		${PYTHON} tools/unicorn/check_panel_gfx_ext.py \
		    sys/arch/rp2040/compile/PICOCALC_SD/unix.elf

.PHONY: check-mpu-startup check-panel-programs check-panel-gfx-ext

# check-unicorn-kernel calls single functions of a built kernel's unix.elf
# (KERNEL_CONFIGURATION, PICO by default) on an emulated Cortex-M0, compares
# them with Python references under Hypothesis, then requires each property
# to reject mutated copies of its function's machine code
# (tools/unicorn/check_kernel_functions.py). CI installs no Hypothesis, so
# the target stays on demand, outside "check" and every aggregate.
check-unicorn-kernel: check-python
		@# Calibration: a filter naming an unknown property must exit 2
		@# and must not run the remaining ones.
		@set -e; kernel=sys/arch/rp2040/compile/${KERNEL_CONFIGURATION:UPICO:Q}/unix.elf; \
		for only in "--only nosuch" "--only bzero --only nosuch"; do \
			status=0; \
			${PYTHON} tools/unicorn/check_kernel_functions.py \
			    --kernel "$$kernel" --no-mutants $$only \
			    >/dev/null 2>&1 || status=$$?; \
			if [ "$$status" -ne 2 ]; then \
				echo "check_kernel_functions.py exit $$status, expected 2, for $$only" >&2; exit 1; \
			fi; \
		done
		@# Calibration: a property's call sequence, which drives the varied
		@# caller-saved registers, must not depend on the properties run
		@# before it. bcmp after bzero and bcmp alone must print one digest.
		@set -e; kernel=sys/arch/rp2040/compile/${KERNEL_CONFIGURATION:UPICO:Q}/unix.elf; \
		digest() { \
			${PYTHON} tools/unicorn/check_kernel_functions.py \
			    --kernel "$$kernel" --no-mutants "$$@" | \
			    sed -n 's/^PASS unicorn-kernel bcmp: .* trace \([0-9a-f]*\),.*/\1/p'; \
		}; \
		full=$$(digest --only bzero --only bcmp); alone=$$(digest --only bcmp); \
		if [ -z "$$full" ] || [ "$$full" != "$$alone" ]; then \
			echo "bcmp call trace after bzero '$$full', alone '$$alone'" >&2; exit 1; \
		fi
		${PYTHON} tools/unicorn/check_kernel_functions.py \
		    --kernel sys/arch/rp2040/compile/${KERNEL_CONFIGURATION:UPICO:Q}/unix.elf

.PHONY: check-unicorn-kernel

# The swap-codec cycle model of docs/research/picocalc-device-first. Its
# committed run-output.tsv is a fixed oracle for one compiler version: oracle.sh
# compares the synthetic rows and the compiler options with a fresh model run
# and exits 3, reported here as SKIP with its reason, when the compiler differs.
# selftest.sh then calibrates the comparison and the harness on known-bad input
# (a perturbed oracle, aliased output, a missing notice, an incomplete compile
# command, a mismatched binutils prefix, a failed round trip). Both run the
# Unicorn model against the built tree's sh and awk, so the target stands
# outside check-cross.
check-picocalc-cycle-model: check-python
		@rc=0; PYTHON=${PYTHON:Q} sh docs/research/picocalc-device-first/oracle.sh || rc=$$?; \
		if [ $$rc -eq 3 ]; then echo "check-picocalc-cycle-model: oracle comparison skipped"; \
		elif [ $$rc -ne 0 ]; then exit $$rc; fi
		PYTHON=${PYTHON:Q} BMAKE=${MAKE:Q} \
		    sh docs/research/picocalc-device-first/selftest.sh

.PHONY: check-picocalc-cycle-model

# The rump-kernel size measurement behind docs/research/tiny-rump-components.md.
# It needs a NetBSD checkout, which CI lacks, so it stays outside check:
# NETBSD_SRC defaults to BSD_Workspace/netbsd-src beside the primary checkout,
# and MEASURE_OUTDIR, when given, must be absent or empty.
measure-tiny-rump:
		NETBSD_SRC=${NETBSD_SRC:Q} MEASURE_OUTDIR=${MEASURE_OUTDIR:Q} \
		    sh docs/research/tiny-rump-components/measure.sh

check-storage-counters: tools
		sh tools/verify_storage_counters.sh

# The order in which a truncate releases and trims blocks, against the flash
# root's reset semantics; tests/kernel/trim_order_test.c states the claims.
# It reads an image the tree's fsutil makes, so it needs tools. A host without
# ILP32 execution records a skip receipt.
check-trim-order: check-python tools
		${MAKE} -C tests/kernel check-trim-order PYTHON=${PYTHON:Q} \
		    FSUTIL=${TOOLBINDIR:Q}/fsutil

# The three gates build the same hostkern32.o and machine/ headers. The
# host gate runs before check-kernel-ilp32, which an aggregate may hold back
# behind the host tier's .WAIT.
.ORDER: check-kernel check-trim-order check-kernel-ilp32

# The sparse flash image: tools/flashimg leaves free UFS blocks other than
# the free-list chain blocks out of the Dhara map; tests/rp2040/flash_sparse
# reads an fsutil image back through the map and calibrates the comparison
# with two flashimg mutations.
check-flash-sparse: check-python tools
		${MAKE} -C tests/rp2040/flash_sparse check PYTHON=${PYTHON:Q} \
		    FSUTIL=${TOOLBINDIR:Q}/fsutil

check-storage-correctness: check-python
		${PYTHON} tests/kernel/check_correctness.py

check-namei-user-path: check-python
		${PYTHON} tests/rp2040/namei_path/check_origin.py --root ${TOPSRC:Q}
		sh tests/rp2040/namei_path/check.sh

check-rp2040-usercopy-span: check-python
		${PYTHON} tests/libc_contracts/make_query_test.py
		${PYTHON} tests/rp2040/usercopy_span/check.py \
		    --root ${TOPSRC:Q} --host-cc ${HOST_CC:Ucc:Q} \
		    --output ${TOPSRC:Q}/.build-logs/usercopy-span-contracts.json

# The break guard's region 7 encoding (machine/breakguard.h) against an
# independent PMSAv6 match model for every 32-byte break in the user window
# and of the fault-frame overlap test, with seven mutants the model must
# reject.
check-rp2040-break-guard: check-python
		${PYTHON} tests/rp2040/break_guard/check.py \
		    --root ${TOPSRC:Q} --host-cc ${HOST_CC:Ucc:Q} \
		    --output ${TOPSRC:Q}/.build-logs/break-guard-contracts.json

check-usb-reset:
		${MAKE} -C tests/rp2040/usb_reset check

# The PicoCalc console's terminal emulator and key translation against a
# model panel, three calibrating mutants, and the font table's sync with
# its BDF source; tests/picocalc/Makefile states each.
check-picocalc-host:	check-python
		${MAKE} -C tests/picocalc check

# The PicoCalc PSRAM driver against a PIO simulator and a timing model of
# the ESP-PSRAM64H, and calibrating mutants; tests/psram/Makefile
# states each.
check-psram-pio:	check-python
		${MAKE} -C tests/psram check

# The testing kernels' counters, fault records and console message ring
# (sys/kern/subr_diag.c) against a host model, with seven mutants of the
# source; tests/kernel/Makefile states each.
check-diag-stats:	check-python
		${MAKE} -C tests/kernel check-diag-stats check-diag-stats-mutants

# The PicoCalc loader's flash limit: the stamp decode and the flash
# erase/program bound against exhaustive sweeps and a whole-chip NOR model,
# the boot ROM writers' wiring in flash.c, and calibrating mutants;
# tests/loader_stamp/Makefile states each.
check-loader-stamp:
		${MAKE} -C tests/loader_stamp check

# The keyboard controller's bootloader identity reader against a model of
# the STM32 USART bootloader: readable, readout-protected, already-synced,
# silent and garbled parts, the read-only command allow-list, and three
# mutant clients that must miss the flash-size word.
check-picocalc-kbd-bootloader:	check-python
		${PYTHON} tools/picocalc/kbd_bootloader_id_test.py

.PHONY: check-picocalc-kbd-bootloader

check-picocalc-conformance:	check-python
		${PYTHON} tests/picocalc/conformance_test.py

.PHONY: check-picocalc-conformance

check-usb-line-coding:
		${MAKE} -C tests/rp2040/usb_line_coding check

check-usb-cdc-requests:
		${MAKE} -C tests/rp2040/usb_cdc_requests check

check-usb-standard-requests:
		${MAKE} -C tests/rp2040/usb_standard_requests check

check-usb-set-configuration:
		${MAKE} -C tests/rp2040/usb_set_configuration check

check-usb-set-address-interface:
		${MAKE} -C tests/rp2040/usb_set_address_interface check

check-usb-get-descriptor:
		${MAKE} -C tests/rp2040/usb_get_descriptor check

check-flash-device-bounds:
		${MAKE} -C tests/rp2040/flash_device_bounds check

check-adc-conversion:
		${MAKE} -C tests/rp2040/adc_conversion check

check-gpio-requests:
		${MAKE} -C tests/rp2040/gpio_requests check

check-unixbench-run:
		${MAKE} -C tests/unixbench check

check-clock-catchup:
		${MAKE} -C tests/rp2040/clock_catchup check

# tools/elf2aout over the layouts the ARM linker produces. The gate assembles
# and links its own fixtures with the cross toolchain and reads
# lib/elf32-arm.ld, so what it needs is tools, the toolchain and ${PYTHON}
# rather than a built tree; it is a cross contract gate for the isolation the
# other members of that list have, its own temporary directory per run.
check-elf2aout:	tools
		@if [ x"${MACHINE}" != x"rp2040" ]; then \
			echo "check-elf2aout requires MACHINE=rp2040" >&2; \
			exit 2; \
		fi
		${MAKE} -C tests/rp2040/elf2aout_layout check

# Test tiers. Each gate above is its own target; the tiers group them by
# what the host needs, so a machine without the ARM cross toolchain or
# qemu-arm runs the tiers it has and names the rest.
# The cross, qemu, and board-build tiers run after
# "bmake MACHINE=rp2040 build". sys/arch/rp2040/doc/TESTING.md carries
# the matrix, and .github/workflows/firmware.yml runs "check" on Linux.
#
# A tier that compiles names symlinks: share/mk/sys.mk spells the compile
# line -nostdinc -I${TOPSRC}/include, and sys/sys/param.h and
# sys/sys/types.h reach <machine/machparam.h> and <machine/types.h> through
# include/machine. That link is generated rather than tracked, so a fresh
# checkout carries none and "clean" removes it, and .WAIT holds back the
# gates sharing the dependency line until it points at ${MACHINE}. The lint
# and host-package tiers compile no C, and bin/sh/tests/posix-sh.sh builds
# the shell against the host's headers, so those two reach nothing under
# include.
HOST_GATES=	check-architecture-isolation check-kernel-abi-contracts check-packed-exec-pair-summary check-rp2040-storage-delta \
		check-agent-instructions check-uf2-validator check-nightly-report check-mutant-pool \
		check-clifford-t check-cliffordt \
		check-kernel-headroom-validator check-hot-layout-validator \
		check-version-outside-git check-osrev-generator \
		check-run-logging check-compiler-matrix-harness check-callgraph-capture check-battlestar-generation \
		check-sus-discovery check-sus-requirement-corpus check-dpucp-profile \
		check-dpucp-donor-ledger check-dpucp-board-acceptance \
		check-c17-source-denominator \
		check-capacity-corpus check-user-window-contract \
		check-swapram-link-verifier \
		check-comment-hygiene check-text-hygiene check-license-headers check-console-palette check-console-palette-mutants check-ci-apt-install check-run-bounded \
		check-renode-models-series \
		check-warning-policy-host check-build-failure check-analysis \
		check-test-execution check-repository-coverage \
		check-libc-host-contracts check-libc-assert check-c17-headers check-signal-sets check-fd-set-host \
		check-dirent-contracts check-getwd-lifetime check-libc-output check-sysctl-status check-libc-casefold check-scandir-contracts check-getty-contracts check-init-contracts check-init-daemons \
		check-cat-contracts check-colrm-contracts check-unifdef-contracts \
		check-dd-contracts check-find-contracts \
		check-rmdir-contracts check-reboot-contracts check-packed-margin check-tee-contracts check-time-contracts \
		check-libtcl-contracts check-lex-tables \
		check-du-contracts check-resize-contracts \
		check-aout check-native-linker check-as-ld-scratch check-tempfile-ownership check-native-nm check-kernel check-fs-stress check-fsck-inode-range \
		check-kernel-metadata check-root-noatime \
		check-libc-environment check-libc-sysctl check-libc-termios check-tty-kernel \
		check-umount-contracts check-backgammon-contracts \
		check-touch-contracts check-printf-contracts \
		check-recovery-utility-contracts check-timeout-contracts \
		check-libc-tempfiles check-libcalc check-libbn check-dcbc \
		check-id-aliases check-pty-runner check-tiny-utility-multicall \
		check-portable-utilities \
		check-fgrep-capacity check-crc32 check-config-makefile check-swapram-evac \
		check-dhara-metadata check-dhara-amplification check-dhara-gc-trigger \
		check-swap-tier-model \
		check-flash-checkpoint check-flash-reset-cells check-flash-reset-hook check-flash-wear \
		check-netbsd-imports check-v7fs-core check-storage-recovery \
		check-storage-recovery-models check-msdosfs-core check-fat32-tail check-fsutil-clock \
		check-flash-sparse check-trim-order \
		check-corering check-core1 \
		check-namei-user-path check-rp2040-usercopy-span \
		check-rp2040-break-guard \
		check-storage-correctness \
		check-usb-reset check-usb-line-coding check-usb-cdc-requests \
		check-usb-standard-requests \
		check-usb-set-configuration \
		check-usb-set-address-interface check-usb-get-descriptor \
		check-flash-device-bounds check-adc-conversion check-gpio-requests check-unixbench-run check-clock-catchup \
		check-config-generated-sync check-config-include-order \
		check-config-reconfig-stop \
		check-userland-layout-flags check-storage-geometry check-phony-targets \
		check-fs-profiles check-picocalc-host check-matezinho-host check-ulisp-host \
		check-psram-pio check-diag-stats \
		check-loader-stamp check-picocalc-kbd-bootloader check-picocalc-conformance \
		check-signal-traps check-alloc-results check-panic-codes check-signal-trace
HOST_PROGRAM_GATES=	check-stevie-host check-kilo-host \
		check-menu-host check-tail-host check-sort-host check-ls-format check-calendar-rules check-keen-host \
		check-bubble-host check-fifteen-host check-fourfall-host check-coil-host check-ridge-host \
		check-puzzlebox-host check-calc-host check-picofetch-host check-scrshot-host check-lexeme-host \
		check-backlight-host check-fstat-host check-sh-editor \
		check-cp-host check-tar-host check-textbox-host check-cpio-host \
		check-compress-host check-archive-stored-times check-cc-driver \
		check-libwin-host

CROSS_CONTRACT_GATES=	check-signal-sets-cross check-fd-set-cross check-public-time-types check-warning-policy-cross check-debug-paths check-time-binding check-icode-relocation check-rp2040-load-span check-rp2040-target-flags check-compiler-object-attribution check-passwd-header-contracts check-string-header-contracts check-record-header-contracts check-character-io-headers check-public-header-inclusion check-network-header-contracts \
		check-control-char-contracts \
		check-sh-c17-contracts .WAIT check-sh-heap-boundary \
		check-libc-aout-contracts check-libc-quick-exit-cross check-libc-qsort-context-cross \
		check-c17-headers-cross check-libc-pic-replay \
		check-libc-alarm-cross check-libc-devname-cross \
		check-libc-waitpid-cross \
		check-libc-ctime-cross check-libc-getgrent-cross \
		check-touch-contracts-cross \
		check-printf-contracts-cross check-recovery-utility-contracts-cross \
		check-timeout-contracts-cross \
		check-libc-random-cross \
		check-libc-runtime-limits-cross \
		check-libc-difftime-cross \
		check-dirent-contracts-cross check-getwd-lifetime-cross check-libc-output-cross check-board-libc-output check-libc-casefold-cross check-scandir-contracts-cross \
		check-libcalc-cross check-libbn-cross \
		check-cat-contracts-cross check-colrm-contracts-cross \
		check-unifdef-contracts-cross \
		check-find-contracts-cross \
		check-backgammon-contracts-cross \
		check-rmdir-contracts-cross check-tee-contracts-cross \
		check-archive-identity \
		check-time-contracts-cross \
		check-du-contracts-cross check-resize-contracts-cross \
		check-libc-string-security-cross \
		check-stdio-bounds-cross check-elf2aout

check-libc-shared-closure: check-python
		env SHARED_CLOSURE_CC=${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-gcc \
		    SHARED_CLOSURE_AR=${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-ar \
		    ${PYTHON} tools/libc_shared_closure_test.py

.PHONY: check-libc-shared-closure

check-libc-declaration-census: check-python .WAIT symlinks
		env DECLARATION_CENSUS_NM=${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-nm \
		    ${PYTHON} tools/libc_declaration_census_test.py
		${PYTHON} tools/libc_declaration_census.py --root ${TOPSRC:Q} --destdir ${DESTDIR:Q} \
		    --ar ${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-ar

.PHONY: check-libc-declaration-census

check-libc-pic-replay: check-python
		env LIBC_PIC_CC=${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-gcc \
		    LIBC_PIC_AR=${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-ar \
		    LIBC_PIC_READELF=${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-readelf \
		    ${PYTHON} tools/libc_pic_replay_test.py

.PHONY: check-libc-pic-replay

# No object of a shipped program defines a global symbol that lib/libc.a also
# defines, because `ld --just-symbols` against a shared libc image rebinds such
# a symbol to the libc address without a diagnostic. The gate reads the built
# program objects, so it runs before the composition gates clean them.
check-libc-export-namespace:
		sh tools/verify_libc_export_namespace.sh --selftest ${TOPSRC:Q}
		sh tools/verify_libc_export_namespace.sh ${TOPSRC:Q}

# The shared-closure and declaration-census gates hash each lib/*.a before and
# after reading it and fail when it changes. Contract gates such as
# check-libcalc-cross and check-libbn-cross run make in lib/ and can rewrite
# an archive, so these readers run in their own stage after the contract group.
CROSS_ARCHIVE_READERS=	check-libc-shared-closure check-libc-declaration-census

# Composition gates clean and relink shared program directories, so the cross
# graph runs them after the parallel read-only contract group.
CROSS_COMPOSITION_GATES=	check-libc-array-memory-line-cross \
		.WAIT check-timeout-target-link .WAIT \
		check-multicall-composition

# Shell scripts under shellcheck at error severity and Python under ruff.
check-lint:
		sh tools/check-lint.sh

# Host C compiler and ${PYTHON}: the libc, utility and kernel-model gates and
# every maintained program with a host build and a suite. Each program owns a
# target so the jobserver can schedule independent directories.
check-legacy-pdp11-v6:	check-python .WAIT
		@if [ x"${BUILD_PDP11_V6}" != x"yes" ]; then \
			echo "check-legacy-pdp11-v6 requires BUILD_PDP11_V6=yes" >&2; \
			exit 2; \
		fi
		${MAKE} -C legacy/pdp11-v6 BUILD_PDP11_V6=yes \
		    MACHINE=rp2040 PYTHON=${PYTHON} check-v6

check-stevie-host:
		${MAKE} -C usr.bin/stevie test

check-kilo-host:
		${MAKE} -C usr.bin/kilo test

check-menu-host:
		${MAKE} -C usr.bin/menu test

check-tail-host:
		${MAKE} -C usr.bin/tail test

check-sort-host:
		${MAKE} -C usr.bin/sort test

check-ls-format: check-python
		HOST_CC=${HOST_CC:Ucc:Q} ${PYTHON} bin/ls/tests/check_format.py

# February in date and basic, and the year chpass prints, from the production
# functions compiled on the host; --selftest restores each earlier defect.
check-calendar-rules: check-python
		${PYTHON} tests/calendar_rules/check.py --selftest . ${HOST_CC:Ucc:Q}
		${PYTHON} tests/calendar_rules/check.py . ${HOST_CC:Ucc:Q}

.PHONY: check-ls-format check-calendar-rules

check-keen-host:
		${MAKE} -C games/keen test

check-bubble-host:
		${MAKE} -C games/bubble test

check-fifteen-host:
		${MAKE} -C games/fifteen test

check-fourfall-host:
		${MAKE} -C games/fourfall test

check-coil-host:
		${MAKE} -C games/coil test

check-ridge-host: check-python
		${MAKE} -C games/ridge test

check-puzzlebox-host:
		${MAKE} -C games/pzcommon test

check-calc-host: check-python .WAIT symlinks
		${MAKE} -C usr.bin/calc test

# picofetch and picotop over fixture readings: the renderers, their three
# drawing tiers and the glyph shapes, then the mutants. The sysctl collector
# of usr.bin/picofetch/hwinfo_sysctl.c runs on no host.
check-picofetch-host: check-python
		${MAKE} -C usr.bin/picofetch test

# scrshot's pixel conversion and file writers (usr.bin/scrshot/scrfmt.h):
# every format byte for byte against independently built files, then the
# mutants. The panel read of usr.bin/scrshot/scrshot.c runs on no host.
check-scrshot-host: check-python
		${MAKE} -C usr.bin/scrshot test

# backlight(1) over the controller model of usr.bin/backlight/tests/bl_fixture.c:
# argument checks, the kept level it prints and saves, the root-only -s and
# the refusals, then the mutants. The sysctl calls of
# usr.bin/backlight/bl_sysctl.c run on no host.
check-backlight-host: check-python
		${MAKE} -C usr.bin/backlight test

# i86 on the host: the guest program of usr.bin/i86/tests/guest.asm on the
# 8086, 80186 and 80286 with 8, 64 and 640 resident pages, the terminal
# replay, the sampled 8088 vectors, then the mutants. The target a.out
# runs on no host.
check-i86-host: check-python
		${MAKE} -C usr.bin/i86 test

# lexeme on a 53x32 pseudo-terminal: the Word, vi and nano key modes, wrap,
# search and replace, undo, the scrap, the file picker and a document past
# the in-memory add stream, then the mutants (usr.bin/lexeme/tests).
check-lexeme-host: check-python
		${MAKE} -C usr.bin/lexeme test

check-fstat-host: check-python
		${MAKE} -C usr.bin/fstat/tests check

check-sh-editor:
		${MAKE} -C bin/sh/tests test

# bin/sh owns a private allocator and stack arena over sbrk(2). A linked libc
# allocator would establish a second arena over the same break, so the target
# image must use the shell's allocation-free directory reader instead.
check-sh-heap-boundary: check-python
		${PYTHON} bin/sh/tests/target_heap_boundary.py --self-test
		${PYTHON} bin/sh/tests/target_heap_boundary.py bin/sh/sh.dis

# The archive tools read and write file times as the unsigned 32-bit count
# the kernel stores, valid through 4294967295. The gate builds ar, ranlib and
# ld from their target sources for three views of time and needs no built
# tree.
check-archive-stored-times: check-python
		${PYTHON} tools/test_execution.py run archive.stored-times.native -- \
		    sh tests/stored_times/archive_tools.sh

# The board's compile driver, distrib/rp2040/cc, run under the host's sh
# with stub tools and a PATH that holds rm alone: each case's log is the
# complete list of processes the driver started, so a driver that starts
# expr, basename or sed fails. It needs no built tree.
check-cc-driver:
		sh tests/cc_driver/check.sh distrib/rp2040/cc

.PHONY: check-cc-driver

.PHONY: check-cp-host
check-cp-host:
		CC=${HOST_CC:Ucc:Q} sh bin/cp/tests/transfer.sh

check-tar-host:
		sh bin/tar/tests/tartest.sh
		PYTHON=${PYTHON:Q} sh bin/tar/tests/timestamp_identity_test.sh
		${PYTHON} tools/test_execution.py run tar.hardlink-identity.native -- \
		    sh bin/tar/tests/hardlink_identity_test.sh
		${PYTHON} tools/test_execution.py run tar.regular-publication.native -- \
		    sh bin/tar/tests/regular_publication_identity_test.sh
		${PYTHON} tools/test_execution.py run tar.stored-time.native -- \
		    sh bin/tar/tests/stored_time_test.sh

check-textbox-host:
		sh usr.bin/textbox/tests/run.sh

check-cpio-host: check-python
		${PYTHON} tools/test_execution.py run cpio.archive.native -- \
		    sh usr.bin/cpio/tests/cpiotest.sh
		${PYTHON} tools/test_execution.py run cpio.cleanup.native -- \
		    sh usr.bin/cpio/tests/cleanup_identity_test.sh

check-compress-host: check-python
		PYTHON=${PYTHON:Q} sh usr.bin/compress/tests/compresscheck.sh

# Every root filesystem profile composes, and the checker still decides.
# distrib/rp2040/mkmanifest.py resolves each profile in
# distrib/rp2040/profiles against the closure markers in
# distrib/rp2040/mi.rp2040 and rejects a composition whose hard links,
# parent directories or declared closure dependencies do not resolve;
# --selftest feeds it the compositions that must be rejected, so a checker
# that stopped deciding fails here rather than reporting a clean run.
# tools/fsutil/fsutil.c's add_hardlink() only warns on a missing source and
# leaves the exit status at 0, which is the image this gate keeps from
# being written. check-image-selection.sh holds the Make variables
# IMAGE_WITH and IMAGE_WITHOUT to the same standard: it refuses selections
# that must fail, with the reason, and reads back the member lists the
# games Makefiles receive. sys/arch/rp2040/doc/PROFILES.md is the authority.
check-fs-profiles:	check-python .WAIT
		${PYTHON} distrib/rp2040/mkmanifest.py --check-all \
		    ${FS_CLOSURE_ARGS} ${FS_PROFILE_ARGS} ${FS_SELECT_ARGS} \
		    --append=distrib/rp2040/md.rp2040
		${PYTHON} distrib/rp2040/mkmanifest.py --selftest \
		    ${FS_CLOSURE_ARGS} ${FS_PROFILE_ARGS} ${FS_SELECT_ARGS} \
		    --append=distrib/rp2040/md.rp2040
		sh distrib/rp2040/check-image-selection.sh ${MAKE}

# The host tier in two parts, which hosted CI runs as two jobs:
# check-i86-host rebuilds and reruns the emulator once per mutant across every
# processor of its runner, so it takes a runner of its own there.
check-host-shared:	check-python .WAIT symlinks .WAIT \
		${HOST_GATES} ${HOST_PROGRAM_GATES}

check-host:	check-host-shared check-i86-host

# Allocation results in ls, ed and awk: every allocator mention lies in a
# reviewed site that tools/alloc-sites.txt pins with its NULL handling;
# tools/check_alloc_results.py --selftest calibrates the comparison.
ALLOC_RESULT_SOURCES=	bin/ls/ls.c bin/ed/ed.c usr.bin/awk/b.c usr.bin/awk/freeze.c \
		usr.bin/awk/lib.c usr.bin/awk/main.c usr.bin/awk/parse.c \
		usr.bin/awk/proc.c usr.bin/awk/run.c usr.bin/awk/tran.c
check-alloc-results: check-python
		${PYTHON} tools/check_alloc_results.py --selftest
		${PYTHON} tools/check_alloc_results.py ${ALLOC_RESULT_SOURCES}

# Shell scripts that clean a work directory take an EXIT trap and one exiting
# trap per signal: a trap action for HUP, INT or TERM returns to the script,
# so one action bound to EXIT and a signal lets the script run on against the
# removed directory. The scan covers every .sh file git tracks, less the
# exclusions tools/check-signal-traps.sh names with their reasons; its
# --selftest calibrates the scan, the tracked listing and the SIGTERM idiom.
check-signal-traps:
		sh tools/check-signal-traps.sh --selftest
		sh tools/check-signal-traps.sh --tracked ${TOPSRC}

# Kernel panic codes and sys/arch/rp2040/doc/PANICS.md name each other;
# tools/check_panic_codes.py --selftest calibrates the comparison.
check-panic-codes: check-python
		${PYTHON} tools/check_panic_codes.py --selftest
		${PYTHON} tools/check_panic_codes.py ${TOPSRC}

# sendsig() and sigreturn() record each rejection under kern.systrace bit 2;
# tools/check_signal_trace.py calibrates itself on conforming and defective
# text before it reads sys/arch/rp2040/rp2040/sig_machdep.c.
check-signal-trace: check-python
		${PYTHON} tools/check_signal_trace.py

# The kernel formatter and neighboring contracts use target-width integer and
# pointer assumptions. The gate runs them in a 32-bit userspace binary. A host
# that cannot build 32-bit says so and skips.
check-kernel-ilp32:
		${MAKE} -C tests/kernel check-ilp32

check-tty-layout-cross:
		${MAKE} -C tests/kernel check-tty-layout-cross

check-console-c17-cross:
		${MAKE} -C tests/kernel check-console-c17-cross

check-rp2040-shutdown:
		${MAKE} -C tests/kernel check-shutdown

check-rp2040-shutdown-cross:	check-python kernel
		${MAKE} -C tests/kernel check-shutdown-order
		${PYTHON} tools/verify_rp2040_shutdown_order.py --selftest
		@set -e; for configuration in ${MACHINE_KERNEL_CONFIGS}; do \
			tool_prefix=$$(${MAKE} -C sys/arch/rp2040/compile/$$configuration \
			    -v ARM_GCC_PREFIX); \
			${PYTHON} tools/verify_rp2040_shutdown_order.py \
			    --objdump "$${tool_prefix}-objdump" \
			    --machdep-object \
			    sys/arch/rp2040/compile/$$configuration/machdep.o \
			    --helper-object \
			    sys/arch/rp2040/compile/$$configuration/shutdown_sync.o; \
		done

# The designated multilib job requires receipts from every executable variant.
# The Python boundary runs a separate make with a private receipt directory.
check-ilp32-execution: check-python
		${PYTHON} tools/test_execution.py aggregate --make ${MAKE} \
		    ${.MAKEOVERRIDES:@variable@--make-variable ${variable}=${${variable}:Q}@} \
		    ${TEST_EXECUTION_REPORT:D--report ${TEST_EXECUTION_REPORT:Q}}

check-ilp32-execution-recipes: check-python .WAIT symlinks .WAIT \
		check-posix-sh check-kernel .WAIT check-kernel-ilp32 check-libc-sysctl check-libc-termios check-tty-kernel \
		check-dd-contracts check-umount-contracts check-fsck-inode-range check-trim-order \
		check-backgammon-contracts check-libc-host-contracts check-scandir-contracts \
		check-dirent-contracts check-getwd-lifetime check-libc-output check-sysctl-status check-libc-casefold check-textbox-host \
		check-tar-host check-cpio-host check-archive-stored-times \
		check-cc-driver \
		check-libtcl-contracts check-printf-contracts \
		check-printf-contracts-ilp32 check-recovery-utility-contracts \
		check-timeout-contracts check-libcalc check-libbn

check-test-execution: check-python
		${PYTHON} tools/test_execution_test.py

check-repository-coverage: check-python
		${PYTHON} tools/repository_coverage_test.py
		${PYTHON} tools/repository_coverage.py

.PHONY: check-repository-coverage

.PHONY: check-ilp32-execution check-ilp32-execution-recipes check-test-execution \
	check-sh-heap-boundary

# The POSIX conformance run of bin/sh builds the shell as a 32-bit host
# binary (it keeps pointers in int), so it needs a Linux x86-64 host with
# the 32-bit libraries and stands apart from the portable host tier.
# board-break.sh rebuilds it against a model of the RP2040 break.
check-posix-sh:
		${PYTHON} tools/test_execution.py run shell.posix.ilp32 -- \
		    sh bin/sh/tests/posix-sh.sh
		${PYTHON} bin/sh/tests/check_shell_witnesses.py
		${PYTHON} tests/sysctl_status/check_workload.py ${TOPSRC} bin/sh/tests/out/sh
		PYTHON=${PYTHON:Q} ${PYTHON} tools/test_execution.py run shell.board-break.ilp32 -- \
		    sh bin/sh/tests/board-break.sh

# The arm cross toolchain and a built tree: isolated contract directories run
# concurrently. Kernel gates stay ordered because they rebuild and inspect the
# same PICO, PICO_UART, SwapRAM and exec-spool outputs. The assembler runs last
# because its link proof rebuilds the shared a.out libc.
check-cross-contracts:	${CROSS_CONTRACT_GATES}

check-cross-kernel:	xip-diagnostic-kernel .WAIT check-picocalc-sd-layout .WAIT \
		check-c17-tool-capture .WAIT check-divider .WAIT check-swapram .WAIT \
		check-cache-footprint .WAIT check-exec-spool .WAIT \
		check-ufs-prototypes .WAIT check-c17-kernel-inventory .WAIT \
		check-kernel-printf-formats .WAIT check-tty-layout-cross .WAIT \
		check-console-c17-cross .WAIT \
		check-ptrace-libc-abi .WAIT \
		check-hsaout .WAIT check-hsx-decoder .WAIT check-flash-swap .WAIT \
		check-rp2040-shutdown-cross .WAIT check-storage-counters .WAIT check-rp2040-execsw .WAIT \
		check-rp2040-vectors .WAIT check-rp2040-syscalls .WAIT check-rp2040-devsw .WAIT \
		check-rp2040-fileops .WAIT check-rp2040-ioconf .WAIT check-rp2040-tty-roots .WAIT \
		check-rp2040-callout-roots .WAIT check-rp2040-nlist .WAIT \
		check-board-descriptor .WAIT check-core1-image .WAIT \
		check-xip-off-image .WAIT check-kernel-flash-ftl .WAIT \
		check-kernel-headroom .WAIT check-hot-layout

# Divider fixtures calibrate instruction windows and ELF alias extents.
check-cross-assembler:
		${MAKE} -C usr.bin/as/tests test
		${MAKE} -C tests/rp2040/divider_ownership check

check-cross:	check-python .WAIT symlinks .WAIT check-cross-contracts .WAIT \
		${CROSS_ARCHIVE_READERS} .WAIT \
		check-libc-export-namespace .WAIT ${CROSS_COMPOSITION_GATES} .WAIT \
		check-cross-kernel .WAIT \
		check-cross-assembler

# qemu-arm: the u-area exchange loop, the AEABI division helpers over a
# divider model, the Smaller C suite, the libcalc and libbn tests, the calc
# line interface, the dc evaluator, the libc strtol/strtoul, random and
# printf contracts and the tree formatter's float conversions and math
# library returns executed as Thumb-1 programs rather than only linked, and
# a GizmoBSD a.out run through tests/qemu_aout's syscall loader with the
# tree's libc, crt0 and boot ROM float glue.
# tests/qemu_cpu_model first proves that the ARMv6-M CPU model the libc
# contracts run on faults on Thumb-2 and unaligned accesses.
check-aeabi-copy-qemu: check-python
		${PYTHON} tests/kernel/aeabi_copy_qemu.py \
		    --gcc ${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-gcc \
		    --clang ${CLANG:Uclang:Q}

.PHONY: check-aeabi-copy-qemu

check-ucall-qemu: check-python
		${PYTHON} tests/kernel/ucall_qemu.py \
		    --gcc ${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-gcc \
		    --clang ${CLANG:Uclang:Q}

.PHONY: check-ucall-qemu

check-panic-qemu: check-python
		${PYTHON} tests/kernel/panic_qemu.py \
		    --gcc ${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-gcc

.PHONY: check-panic-qemu

check-packed-exec-control-qemu: check-python
		${PYTHON} tests/kernel/packed_exec_control.py \
		    --gcc ${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-gcc \
		    --clang ${CLANG:Uclang:Q}

.PHONY: check-packed-exec-control-qemu

check-exec-dispatch-qemu: check-python
		${PYTHON} tests/kernel/exec_dispatch_qemu.py \
		    --gcc ${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-gcc \
		    --clang ${CLANG:Uclang:Q}

.PHONY: check-exec-dispatch-qemu

check-libc-xip-object-abi: check-python
		${PYTHON} tests/libc_xip_object_abi/run.py \
		    --cc ${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-gcc

.PHONY: check-libc-xip-object-abi

check-libc-xip-rom: check-python
		${PYTHON} tests/libc_xip_rom/run.py

.PHONY: check-libc-xip-rom

check-libc-xip-slots: check-python
		${PYTHON} tests/libc_xip_slots/run.py \
		    --cc ${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-gcc \
		    --objcopy ${ARM_GCC_PREFIX:U${GCCPREFIX:U${BOARDLIBC_GCCPREFIX}}:Q}-objcopy

.PHONY: check-libc-xip-slots

check-native-call-veneer: check-python
		${PYTHON} tests/native_linker/veneers.py

.PHONY: check-native-call-veneer

check-qemu:	check-python .WAIT symlinks
		${MAKE} check-signal-sets-qemu
		${MAKE} check-fd-set-qemu
		${MAKE} check-native-nm-qemu
		REQUIRE_QEMU=1 ${MAKE} -C tests/qemu_cpu_model check
		${MAKE} check-aeabi-copy-qemu
		${MAKE} check-ucall-qemu
		${MAKE} check-panic-qemu
		${MAKE} check-packed-exec-control-qemu
		${MAKE} check-exec-dispatch-qemu
		${MAKE} check-libc-xip-object-abi
		${MAKE} check-libc-xip-rom
		${MAKE} check-libc-xip-slots
		${MAKE} check-native-call-veneer
		${MAKE} check-libc-byte-search-instructions
		${MAKE} -C tests/rp2040/uarea_exchange check
		REQUIRE_QEMU=1 ${MAKE} -C tests/rp2040/divider_helpers check
		REQUIRE_QEMU=1 ${MAKE} -C usr.bin/smlrc test
		REQUIRE_QEMU=1 ${MAKE} -C tests/libcalc check-qemu
		REQUIRE_QEMU=1 ${MAKE} -C usr.bin/calc check-qemu
		REQUIRE_QEMU=1 ${MAKE} -C usr.bin/i86 check-qemu
		REQUIRE_QEMU=1 ${MAKE} -C tests/libbn check-qemu
		REQUIRE_QEMU=1 ${MAKE} -C tests/dcbc check-qemu
		REQUIRE_QEMU=1 ${MAKE} -C tests/libc_contracts check-qemu
		REQUIRE_QEMU=1 ${MAKE} -C tests/time64_wrappers check
		REQUIRE_QEMU=1 ${MAKE} -C tests/time64_calendar check
		REQUIRE_QEMU=1 ${MAKE} -C tests/c17_headers check-qemu
		REQUIRE_QEMU=1 ${MAKE} -C tests/qemu_aout check
		${MAKE} check-matezinho-qemu
		${MAKE} check-ulisp-qemu

xip-diagnostic-kernel: check-python
		${MAKE} -C sys/arch/rp2040/compile/PICO_UART_XIP unix

XIP_MODELS?=	${TOPSRC}/tools/renode/vendor/Renode_RP2040
# xip-gate-inputs builds the three inputs below from the checkout after
# logged-build (tools/xip_gate_inputs.sh); the gate reads the newest set
# unless the caller names other files.
XIP_INPUTS?=	${TOPSRC}/.build-logs/xip-gate-inputs
XIP_SLOT_ELF?=	${XIP_INPUTS}/slot.elf
XIP_PROVIDER?=	${XIP_INPUTS}/provider.bin
XIP_FILESYSTEM?=	${XIP_INPUTS}/root.img
xip-gate-inputs: check-python
		sh tools/xip_gate_inputs.sh ${TOPSRC:Q} ${MAKE:Q}

check-renode-xip-process: xip-diagnostic-kernel
		${PYTHON} tests/native_linker/xip_process.py \
		    --slot-elf ${XIP_SLOT_ELF:U:Q} --provider ${XIP_PROVIDER:U:Q} \
		    --filesystem ${XIP_FILESYSTEM:U:Q} --models ${XIP_MODELS:Q}

.PHONY: xip-diagnostic-kernel xip-gate-inputs check-renode-xip-process

# Renode with the third-party RP2040 models: the kernel boots from the real
# boot ROM and the gate asserts the console lines through the device probe.
# Not in "check": it wants an emulator, a fetched model tree and a built
# image, and tools/renode/check-boot.sh names whichever is missing. It loads
# the selected board's root, ${FLASHBIN}: every kernel boots every root.
check-renode:
		sh tools/renode/check-boot.sh ${FLASHBIN}

# The full PicoCalc kernel (PICOCALC) under the same machine, booted from a
# copy whose board descriptor distrib/rp2040/mkboarduf2.py rewrote to a bare
# Pico with the UART0 console: the console the descriptor names carries the
# boot, the USB attach returns on a machine with no controller model, and no
# PicoCalc device probes. The kernel carries CAPACITY_STATS, so the gate
# asserts its kern.capacity record. Outside "check" for the reason
# check-renode is.
check-renode-union:
		sh tools/renode/check-boot.sh ${FLASHBIN} PICOCALC

# The lean PicoCalc kernel (PICOCALC_LEAN) under the same machine and
# descriptor: it omits CAPACITY_STATS, so the gate asserts that it refuses
# kern.capacity. Outside "check" for the reason check-renode is.
check-renode-union-lean:
		sh tools/renode/check-boot.sh ${FLASHBIN} PICOCALC_LEAN

# PICOCALC_LEAN plus SYSTRACE and CAPACITY_STATS (PICOCALC_LEAN_DIAG) under
# the same machine and descriptor: it serves the kern.capacity record.
# Outside "check" for the reason check-renode is.
check-renode-union-diag:
		sh tools/renode/check-boot.sh ${FLASHBIN} PICOCALC_LEAN_DIAG

# The PICOCALC kernel under Renode with the ST7365P panel and the keyboard
# controller modeled: the boot banner, the panel's registers, a login and a
# command typed through the I2C keyboard, all read back from the decoded
# frame. Outside "check" for the reason check-renode is, and a separate
# evidence class from the board: tools/renode/check-picocalc.sh names what
# is missing. It loads ${FLASHBIN}, the selected board's root, so
# BOARD=PICOCALC pairs the PICOCALC kernel with the PICOCALC profile's root.
check-renode-picocalc:
		sh tools/renode/check-picocalc.sh ${FLASHBIN}

# The PicoCalc tier with Renode's SD card model and the crash-dump stages
# (tools/renode/picocalc_dump.py): reboot -d, savecore and an injected panic,
# each dump validated on the host by tools/check_crash_dump.py. savecore
# ships in the picocalc profile, so the gate boots BOARD=PICOCALC's image.
check-renode-picocalc-dump:
		FSUTIL=${FSUTIL} sh tools/renode/check-picocalc.sh --dump \
		    ${TOPSRC}/distrib/${MACHINE}/flash-PICOCALC.bin

check-renode-picocalc-sd-system: picocalc-sd-system .WAIT picocalc-sd-diag-kernel
		${PYTHON} tests/picocalc/sdroot_staging.py ${TOOLBINDIR}/fsutil
		${RENODE_MODELS_CURRENT}
		@set -e; out=tools/renode/vendor/results; mkdir -p $$out; \
		: > $$out/picocalc-sd-system.log; : > $$out/picocalc-sd-diag-system.log; \
		${PYTHON} -I -u tools/renode/check-picocalc-sdroot.py --configured \
		    "$$(command -v renode)" ${PICOCALC_SD_UF2} \
		    ${TOPSRC}/distrib/rp2040/sdroot-PICOCALC.img \
		    $$out/picocalc-sd-system >> $$out/picocalc-sd-system.log 2>&1 & sd=$$!; \
		${PYTHON} -I -u tools/renode/check-picocalc-sdroot.py --configured-diag \
		    "$$(command -v renode)" ${PICOCALC_SD_DIAG_UF2} \
		    ${TOPSRC}/distrib/${MACHINE}/sdroot-PICOCALC.img \
		    $$out/picocalc-sd-diag-system >> $$out/picocalc-sd-diag-system.log 2>&1 & diag=$$!; \
		tail -f $$out/picocalc-sd-system.log & follow_sd=$$!; \
		tail -f $$out/picocalc-sd-diag-system.log & follow_diag=$$!; \
		status=0; wait $$sd || status=$$?; \
		wait $$diag || { d=$$?; [ $$status -ne 0 ] || status=$$d; }; \
		sleep 2; kill $$follow_sd $$follow_diag 2>/dev/null || true; exit $$status

.PHONY: check-renode-picocalc-sd-system

# The board's kernel UF2, the file the PicoCalc UF2 loader programs, stamped
# (vector entries 4 to 10, foreign bytes over the flash root; the kernel's own
# second stage stays in flash bytes 0-255) with Renode's SD card model
# holding ${SDROOTIMG} in MBR slot 3, type b7: root lines, login and mount on the panel, a login on
# tty0, the flash root untouched, and a panic when the card has no b7 entry
# (tools/renode/check-picocalc-sdroot.py). BOARD is PICOCALC, and
# UNION_KERNEL selects PICOCALC, PICOCALC_LEAN or PICOCALC_LEAN_DIAG.
check-renode-picocalc-sdroot:	sdroot ${BOARD_KERNEL_UF2}
		${RENODE_MODELS_CURRENT}
		${PYTHON} -I -u tools/renode/check-picocalc-sdroot.py \
		    "$$(command -v renode)" ${BOARD_KERNEL_UF2} \
		    ${SDROOTIMG} tools/renode/vendor/results/picocalc-sdroot

# The process, in-core inode and system file tables filled on the emulated
# PICO_DIAG kernel, the lean PICO plus CAPACITY_STATS and SYSTRACE, booted
# from a copy whose board descriptor names the UART0 console:
# tools/renode/check-capacity.sh adds the three programs of
# tests/rp2040/capacity_exhaustion to a copy of ${FSIMG}, boots it and
# requires each refusal on its own counter and a recovery after release.
# The second run boots the lean PICO kernel, which omits CAPACITY_STATS, and
# requires the gate to exit 1 at the missing kern.capacity record, so a gate
# that accepts a kernel without the record turns the target red.
# Outside "check" for the reason check-renode is; the Renode class of the
# exhaustion cases in tests/rp2040/capacity-corpus.json.
check-renode-capacity:
		${MAKE} -C tests/rp2040/capacity_exhaustion MACHINE=${MACHINE}
		sh tools/renode/check-capacity.sh ${FSIMG}
		sh tools/renode/check-capacity.sh ${FSIMG} PICO refuse

.PHONY: check-renode-capacity

# The boot-time image comparison on the emulated PICO_UART kernel:
# tools/renode/check-identity.sh boots the stamped kernel and three altered
# copies on ${FLASHBIN} and requires the image line of each, so the
# "differs" branch of image_identify() runs and the loader's stamp span is
# shown to be skipped. Outside "check" for the reason
# check-renode is.
# The asynchronous system trap on the emulated PICO_UART kernel:
# tools/renode/check-preempt.sh adds tests/rp2040/preempt to a copy of
# ${FSIMG} and boots it once per case; each case runs a loop with no system
# call that only a signal or a switch from the clock tick can end. Outside
# "check" for the reason check-renode is.
check-renode-preempt:
		${MAKE} -C tests/rp2040/preempt MACHINE=${MACHINE}
		sh tools/renode/check-preempt.sh ${FSIMG}

check-renode-identity:
		sh tools/renode/check-identity.sh ${FLASHBIN}

.PHONY: check-renode-identity

# The SRAM-resident board probes, flash-id and flash-semantics, built
# against a Pico SDK that tools/pico-sdk/sdk-path.sh resolves. Outside
# check for the reason check-renode is: it wants cmake and a fetched SDK.
check-flash-id:
		sh tools/pico-sdk/check-flash-id.sh

.PHONY: check-flash-id

# The gizmobsd-host Python package: its own lint and tests.
check-host-package:	check-python .WAIT
		cd distrib/rp2040/host && ruff check . && ${PYTHON} -m pytest -q

# The on-device regression programs under tests/rp2040 build and convert
# to a.out; the board runs them.
check-board-build:	symlinks
		${MAKE} -C tests/rp2040 all

# Cross composition cleans program directories used by host and QEMU tests.
# Tier barriers preserve those executables throughout each suite's lifetime.
check:		check-lint .WAIT check-host .WAIT check-posix-sh .WAIT \
		check-cross .WAIT check-qemu .WAIT check-host-package .WAIT \
		check-board-build

fs:		check-python .WAIT $(FSIMG)

# The image is staged from ${DESTDIR}; etc/passwd, etc/shadow and etc/group
# reach ${DESTDIR}/etc only through etc's own distribution target. Depending on
# it here refreshes them for every image path -- fs, flash, and distribution --
# rather than only the full distribution target, which is why a bare
# "bmake flash" used to reflash a stale account database.
etc-distribution:
		${MAKE} -C etc DESTDIR=${DESTDIR} distribution

# The multicall games link only the members the image selection keeps
# (GAMEBOX_TOOLS and PUZZLEBOX_TOOLS, distrib/rp2040/Makefile.inc), and an
# image path after build names the selection again, so each image relinks
# and restages both boxes: a gamebox staged by an earlier, narrower build
# would otherwise ship without a member whose link the manifest installs.
# The dispatch source is regenerated on every build and the member objects
# stay, so an unchanged selection relinks in place.
multicall-staging:
		for box in games/gamebox games/puzzlebox; do \
			${MAKE} -C ${TOPSRC}/$$box MACHINE=${MACHINE} \
			    DESTDIR=${DESTDIR} install || exit 1; \
		done

# /etc/release names the build the root came from: the commit (with
# -dirty when the tree had changes), the date, and the builder's host OS,
# so a board answers "which firmware is this?" with "cat /etc/release".
# The date is SOURCE_DATE_EPOCH (share/mk/source-date.mk), read by GNU
# date as -d @seconds and by BSD date as -r seconds, and the build time
# where the variable is unset.
# A tree without git history says so rather than failing.
root-release:	etc-distribution
		commit=`git -C ${TOPSRC} describe --always --dirty --tags 2>/dev/null || echo unknown`; \
		stamp=`date -u -d "@$${SOURCE_DATE_EPOCH-}" +%Y-%m-%dT%H:%M:%SZ 2>/dev/null || \
		    date -u -r "$${SOURCE_DATE_EPOCH-}" +%Y-%m-%dT%H:%M:%SZ 2>/dev/null || \
		    date -u +%Y-%m-%dT%H:%M:%SZ`; \
		printf 'GizmoBSD/${MACHINE} root built %s from %s on %s\n' \
		    "$$stamp" "$$commit" "`uname -s`" \
		    > ${DESTDIR}/etc/release

${FSIMG}:	distrib/${MACHINE}/md.${MACHINE} ${MI_MANIFEST} distrib/base/mi.home \
		root-release multicall-staging
		rm -f $@ distrib/$(MACHINE)/_manifest
		cat ${MI_MANIFEST} distrib/$(MACHINE)/md.$(MACHINE) > distrib/$(MACHINE)/_manifest
		$(FSUTIL) --repartition=${PARTITIONS} $@
		${FSUTIL} --new --partition=1 ${FS_INODES_ARG} --manifest=distrib/${MACHINE}/_manifest $@ ${DESTDIR}
		[ ${U_KBYTES} -eq 0 ] || \
		$(FSUTIL) --new --partition=3 --manifest=distrib/base/mi.home $@ distrib/home

release:
		${MAKE} -C etc MACHINE=${MACHINE} RELEASEDIR=${RELEASEDIR} \
		    FSIMG=${FSIMG} release

clean:
		status=0; rm -f *~ include/machine || status=1; \
		for dir in ${SUBDIR} ${LEGACY_SUBDIRS}; do \
			${MAKE} -C $$dir clean || status=1; \
		done; exit $$status

cleantools:
		status=0; for machine in ${SUPPORTED_MACHINES}; do \
			${MAKE} -C tools MACHINE=$$machine clean || status=1; \
		done; exit $$status

cleankernel:
		status=0; for machine in ${SUPPORTED_MACHINES}; do \
			${MAKE} -C sys/arch/$$machine/compile \
			    MACHINE=$$machine clean || status=1; \
		done; exit $$status

cleantests:
		status=0; for mf in tests/*/Makefile tests/rp2040/*/Makefile \
		    sys/arch/rp2040/test/swapram/Makefile; do \
			[ -f "$$mf" ] || continue; \
			grep -q '^clean:' "$$mf" || continue; \
			${MAKE} -C "$${mf%/Makefile}" clean || status=1; \
		done; exit $$status

# Every board's root image, flash image, descriptor-stamped kernel and SD
# root, which distrib/rp2040/Makefile.inc names sdcard${BOARD_OUT_SUFFIX}.img,
# flash${BOARD_OUT_SUFFIX}.{bin,uf2}, unix${BOARD_OUT_SUFFIX}.uf2 and
# sdroot${BOARD_OUT_SUFFIX}${IMAGE_OUT_SUFFIX}.img, so a clean after one
# board's build also removes another's.
cleanfs:
		rm -f distrib/$(MACHINE)/_manifest distrib/$(MACHINE)/_manifest.*
		rm -f $(FSIMG) distrib/$(MACHINE)/sdcard.img \
		    distrib/$(MACHINE)/sdcard-*.img distrib/$(MACHINE)/flash.bin \
		    distrib/$(MACHINE)/flash.uf2 distrib/$(MACHINE)/flash-*.bin \
		    distrib/$(MACHINE)/flash-*.uf2 distrib/$(MACHINE)/unix.uf2 \
		    distrib/$(MACHINE)/unix-*.uf2 distrib/$(MACHINE)/sdroot.img \
		    distrib/$(MACHINE)/sdroot-*.img

# A tuple switch is safe only after every source-directory artifact class has
# cleaned successfully. The serialized recipe avoids overlapping cleanup of
# shared directories under -j and leaves the stamp in place on any failure.
cleanall:
		sh tools/clean-build-machines.sh "${TOPSRC}" \
		    "${MAKE}" ${SUPPORTED_MACHINES}

# cleanall, then every untracked file left, ignored files included, against
# tools/clean-residue-allow.txt.  It destroys the build products, so it runs
# last and outside the logged-check aggregate.
check-clean-residue:
		sh tools/check-clean-residue.sh --selftest
		${MAKE} cleanall
		sh tools/check-clean-residue.sh "${TOPSRC}" \
		    "${TOPSRC}/tools/clean-residue-allow.txt"

symlinks:
		rm -f include/machine
		ln -s $(MACHINE) include/machine

installfs:
		@[ -n "${SDCARD}" ] || (echo "SDCARD not defined." && exit 1)
		@[ -f $(FSIMG) ] || $(MAKE) $(FSIMG)
		sudo dd bs=1M if=${FSIMG} of=${SDCARD}

.PHONY:		check-clean-residue check-storage-counters check-flash-sparse check-trim-order check-storage-correctness check-python check-icode-relocation check-sus-discovery check-sus-requirement-corpus check-dpucp-profile check-dpucp-donor-ledger check-dpucp-board-acceptance check-warning-policy-host check-warning-policy-cross check-sh-gnu17 check-sh-c17-contracts \
		check-control-char-contracts check-build-failure check-analysis all \
		build distribution release tools kernel check-divider check-swapram \
		check-archive-identity \
		check-cache-footprint check-exec-spool check-ufs-prototypes \
		check-tty-layout-cross check-console-c17-cross \
		check-c17-tool-capture check-c17-kernel-inventory check-c17-source-denominator check-c17-compile-profiles check-c17-smaller-c check-capacity-corpus check-user-window-contract check-swapram-link-verifier check-kernel-printf-formats check-elf2aout check-dhara-metadata check-dhara-amplification check-dhara-gc-trigger check-swap-tier-model check-flash-checkpoint check-flash-reset-cells check-flash-reset-hook check-flash-wear check-namei-user-path check-rp2040-usercopy-span check-rp2040-break-guard check-usb-reset check-picocalc-host check-psram-pio check-diag-stats check-loader-stamp check-usb-line-coding check-usb-cdc-requests check-usb-standard-requests check-usb-set-configuration check-usb-set-address-interface check-usb-get-descriptor check-flash-device-bounds check-adc-conversion check-gpio-requests check-unixbench-run check-clock-catchup check-kernel check-kernel-ilp32 check-ptrace-libc-abi \
		check-rp2040-shutdown check-rp2040-shutdown-cross check-libc-export-namespace \
		check-kernel-metadata check-root-noatime \
		check-account-image regen-kernel-metadata check-fs-stress \
		check-fsck-inode-range \
		check-libc-environment check-libc-sysctl check-libc-termios check-tty-kernel check-umount-contracts \
		check-touch-contracts check-lex-tables check-printf-contracts \
		check-printf-contracts-ilp32 check-printf-contracts-cross \
		check-recovery-utility-contracts \
		check-recovery-utility-contracts-cross check-timeout-contracts \
		check-timeout-contracts-cross check-timeout-target-link \
		check-libc-tempfiles check-libc-ctime \
		check-libc-ctime-cross check-libc-zone check-libc-mktime \
		check-libc-calendar64 \
		check-libc-runtime-limits check-libc-runtime-limits-cross \
		check-libc-difftime check-libc-difftime-cross check-libc-sleep \
		check-libc-contracts \
		check-libc-host-contracts check-libc-alarm-cross check-libc-devname-cross \
		check-libc-waitpid-cross \
		check-libc-aout-contracts check-libc-quick-exit-cross check-libc-malloc \
		check-libc-qsort check-libc-strtox check-libc-printf \
		check-libc-random check-libc-random-cross check-libc-scanf \
		check-libc-rwmode check-libc-ansi check-libc-syslog check-libc-vis \
		check-libc-getgrent check-libc-exit-lifecycle check-libc-quick-exit \
		check-libc-printf-float check-libc-printf-g check-libc-huge-val check-dirent-contracts \
		check-dirent-contracts-cross check-scandir-contracts \
		check-scandir-contracts-cross check-colrm-contracts \
		check-colrm-contracts-cross check-unifdef-contracts \
		check-unifdef-contracts-cross check-libc-string-security \
		check-libc-string-security-cross check-id-aliases \
		check-find-contracts check-find-contracts-cross \
		check-pty-runner check-tiny-utility-multicall check-fgrep-capacity check-crc32 check-hsaout check-hsx-decoder \
		check-config-makefile check-portable-utilities \
		check-architecture-isolation legacy-non-arm-verify \
		legacy-pdp11-v6-build legacy-pdp11-v6-install \
		legacy-pdp11-v6-distribution check-legacy-pdp11-v7-runner \
		check-legacy-pdp11-v7-reference check-legacy-pdp11-v6 \
		check-stevie-host check-kilo-host \
		check-menu-host check-tail-host check-sort-host check-keen-host \
		check-bubble-host check-fifteen-host check-fourfall-host check-coil-host check-ridge-host \
		check-puzzlebox-host check-calc-host check-picofetch-host check-scrshot-host check-lexeme-host \
		check-backlight-host check-i86-host check-fstat-host check-sh-editor check-tar-host \
		check-libwin-host \
		check-archive-stored-times \
		check-textbox-host check-cpio-host check-compress-host \
		check-lint check-host check-host-shared \
		check-signal-traps check-alloc-results check-panic-codes check-signal-trace \
		check-posix-sh check-cross-contracts check-cross-kernel \
		check-cross-assembler check-cross check-qemu check-renode \
		check-renode-picocalc check-renode-picocalc-dump \
		check-renode-picocalc-sdroot check-renode-union \
		check-renode-preempt \
		check-renode-union-lean check-renode-union-diag \
		check-host-package check-board-build check symlinks etc-distribution \
		multicall-staging \
		${FSIMG} fs installfs clean cleantools cleankernel cleantests cleanfs cleanall \
		check-fs-profiles check-dd-contracts \

# Architecture-specific debugging and loading.
-include sys/arch/${MACHINE}/conf/Makefile.inc

.PHONY: check-getwd-lifetime check-getwd-lifetime-cross

.PHONY: check-c17-headers check-c17-headers-cross
.PHONY: check-libc-casefold check-libc-casefold-cross check-libcalc check-libbn check-dcbc \
	check-libcalc-cross check-libbn-cross

.PHONY: check-libc-output check-libc-output-cross

.PHONY: check-board-libc-output

.PHONY: check-sysctl-status

.PHONY: check-passwd-header-contracts check-string-header-contracts check-record-header-contracts check-public-header-inclusion check-network-header-contracts

# Original desktop rendering, retained views and external artwork validation.
check-matezinho-host: check-python
	${MAKE} -C tests/matezinho check

check-matezinho-qemu: check-python
	${MAKE} -C tests/matezinho check-qemu

# Optional .NET protocol seam: actual sdspi.c against the file-backed card.
check-matezinho-sd: check-python
	${MAKE} -C tests/matezinho check-sd

.PHONY: check-matezinho-host check-matezinho-qemu check-matezinho-sd

# The uLisp interpreter's transcripts: the host build with its mutants, and
# the linked a.out under qemu-arm through tests/qemu_aout's loader.
check-ulisp-host: check-python
	${MAKE} -C tests/ulisp check

check-ulisp-qemu: check-python
	REQUIRE_QEMU=1 ${MAKE} -C tests/ulisp check-qemu

# The interpreter on the kernel itself: a PICO_UART boot under Renode, driven
# over UART0 (tools/renode/check-ulisp.py). Outside "check" for the reason
# check-renode is, and it needs a flash image built with IMAGE_WITH=ulisp.
check-renode-ulisp: check-python
	${RENODE_MODELS_CURRENT}
	${PYTHON} -I -u tools/renode/check-ulisp.py renode \
	    ${.CURDIR}/sys/arch/rp2040/compile/PICO_UART/unix.bin \
	    ${FLASHBIN} ${.CURDIR}/tools/renode/vendor/results/ulisp

.PHONY: check-ulisp-host check-ulisp-qemu check-renode-ulisp

# lib/libwin's strip compositor against a model of the /dev/lcdgfx panel and
# an independent per-pixel reference painter, natively and under the
# sanitizers, then the mutants of win.c.
check-libwin-host: check-python
	${MAKE} -C tests/libwin check

.PHONY: check-libwin-host

.PHONY: install-world root-release
