/*
 * Copyright (c) 1986 Regents of the University of California.
 * All rights reserved.  The Berkeley software License Agreement
 * specifies the terms and conditions for redistribution.
 */

#ifndef _SYS_EXEC_H_
#define _SYS_EXEC_H_
#ifdef KERNEL

#define SHSIZE      64
#define SHPATHLEN   64
#define STRLEN      32
#include "exec_aout.h"
#include "exec_elf.h"

#define NO_ADDR     ((caddr_t)(~0U)) /* Indicates addr. not yet filled in */
#define EXEC_INTERPRETED        0x01
#define EXEC_COMMITTED_FAILURE  0x02
#define EXEC_CLOSE_PENDING      0x04    /* close-on-exec files still open */
#define EXEC_SCRIPT_UNLOCKED    0x08    /* the script's inode lock is released */

struct memsect {
    caddr_t vaddr;
    unsigned len;
};

struct exec_params {
    char *userfname;            /* The arguments to the exec() call */
    char **userargp;
    char **userenvp;
    union {
        char sh[SHSIZE];
        struct exec aout;
        struct elf_ehdr elf;
    } hdr;                      /* head of file to exec */
    int hdr_len;                /* number of bytes valid in image_header */
    u_short argc, envc;         /* count of argument and environment strings */
    u_short argbc, envbc;       /* total number of chars in argc and envc string pool */
    u_char flags;               /* recursive and post-commit execution state */
    union {
        struct {
            char interpname[20];        /* real name of the script interpreter */
            char interparg[SHPATHLEN];  /* interpreter arg */
        } sh;
        struct {
            struct buf *stbp;   /* String table buffer pointer */
            int stbpos;         /* String table pos in buffer */
            int stsize;         /* String table size */
            int stoffset;       /* String table file pos */
            char str[STRLEN];
        } elf;
        /* An a.out image keeps no per-format state in this union. */
    };

    gid_t gid;
    uid_t uid;
#define MAXALLOCBUF 1
    struct {
        struct buf *bp;         /* Memory allocator buffer */
        u_short fill;           /* Memory allocator "free" pointer */
    } alloc[MAXALLOCBUF];
    struct {
#define EXEC_SPOOL_NONE     0
#define EXEC_SPOOL_SWAPRAM  1
#define EXEC_SPOOL_FLASH    2
        u_char backing;
        u_int size;
        u_int pos;
        u_int ramoff;
        size_t blkno;
        size_t span;
        struct buf *bp;
        u_short fill;
        u_short readblock;
    } spool;
    u_long ep_taddr, ep_tsize, ep_daddr, ep_dsize;
    struct inode *ip;           /* executable file ip */
    struct memsect text, data, bss, heap, stack;
};

struct execsw {
    int (*es_check)(struct exec_params *epp);
    const char* es_name;
};
extern const struct execsw execsw[];
extern int nexecs, exec_maxhdrsz;


struct buf *exec_copy_args(char **argp, struct exec_params *epp, int isargv, int *argc, int *argbc);
int exec_check(struct exec_params *epp);
int exec_image_access(struct exec_params *epp, struct inode *ip);
void exec_setupstack(unsigned entryaddr, struct exec_params *epp);
void exec_alloc_freeall(struct exec_params *epp);
void *exec_alloc(int size, int ru, struct exec_params *epp);
int exec_estab(struct exec_params *epp);
int exec_save_args(struct exec_params *epp);
void exec_clear(struct exec_params *epp);

struct inode;
struct proc;
int exec_text_hold(struct inode *ip);
void exec_text_unhold(struct inode *ip);
void exec_text_release(struct proc *p, struct inode *next);
int exec_text_restore(struct proc *p, caddr_t dst, size_t len);

#else /* KERNEL */
#include <sys/exec_aout.h>
#endif
#endif
