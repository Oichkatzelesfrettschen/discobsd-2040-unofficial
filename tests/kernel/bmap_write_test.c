/* Production bmap: publish only initialized allocations, even on async roots. */
#include "hostkern.h"
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/user.h>
#include <sys/inode.h>
#include <sys/fs.h>
#include <sys/buf.h>
#include <sys/mount.h>

struct user u;
daddr_t rablock;
static struct inode node;
static struct fs fs;
static struct buf buffers[5];
static daddr_t contents[5][NINDIR];
/* An i-list block, below fs_isize, that a corrupt pointer names. */
#define ILIST_BLOCK 2
static struct buf ilist_buffer;
static daddr_t ilist[NINDIR], ilist_saved[NINDIR];
static unsigned allocated, writes, delayed, released, freed, fail_write;
static daddr_t reclaimed;

struct buf *balloc(struct inode *ip, int flags)
{
    struct buf *bp;
    (void)ip;
    HK_CHECK(allocated < 4);
    bp = &buffers[++allocated];
    bp->b_blkno = 100 + allocated;
    bp->b_flags = B_BUSY;
    bp->b_addr = (char *)contents[allocated];
    if (flags & B_CLRBUF)
        bzero(bp->b_addr, DEV_BSIZE);
    return bp;
}

struct buf *bread(dev_t dev, daddr_t block)
{
    unsigned i;
    (void)dev;
    if (block == ILIST_BLOCK) {
        ilist_buffer.b_flags |= B_BUSY;
        return &ilist_buffer;
    }
    for (i = 0; i <= allocated; i++) {
        if (buffers[i].b_blkno == block) {
            buffers[i].b_flags |= B_BUSY;
            return &buffers[i];
        }
    }
    HK_CHECK(0);
    return &buffers[0];
}

void brelse(struct buf *bp)
{
    released++;
    bp->b_flags &= ~B_BUSY;
}

int bwrite(struct buf *bp)
{
    writes++;
    brelse(bp);
    /* Return-only failure: bmap must propagate the error itself. */
    return writes == fail_write ? EIO : 0;
}

void bdwrite(struct buf *bp)
{
    delayed++;
    bp->b_flags |= B_DELWRI;
    brelse(bp);
}

void free(struct inode *ip, daddr_t block)
{
    unsigned i, j;
    HK_CHECK(ip == &node);
    for (i = 0; i < NADDR; i++)
        HK_CHECK(ip->i_addr[i] != block);
    for (i = 0; i <= allocated; i++)
        for (j = 0; j < NINDIR; j++)
            HK_CHECK(contents[i][j] != block);
    freed++;
    reclaimed = block;
    /* Cleanup may fail too; retain the original initialization error. */
    u.u_error = ENOSPC;
}

static void reset(int mount_flags, unsigned failure)
{
    unsigned i;

    u = (struct user){0}; node = (struct inode){0}; fs = (struct fs){0};
    bzero(buffers, sizeof(buffers)); bzero(contents, sizeof(contents));
    allocated = writes = delayed = released = freed = 0;
    reclaimed = 0; fail_write = failure;
    node.i_fs = &fs; node.i_dev = 1; fs.fs_flags = mount_flags;
    buffers[0].b_blkno = 50; buffers[0].b_addr = (char *)contents[0];
    fs.fs_isize = 10; fs.fs_fsize = 200;
    ilist_buffer = (struct buf){0};
    ilist_buffer.b_blkno = ILIST_BLOCK;
    ilist_buffer.b_addr = (char *)ilist;
    /* Entry 0 reads as a hole when the block is taken for an indirect one. */
    for (i = 1; i < NINDIR; i++)
        ilist[i] = 0x5a5a;
    ilist[0] = 0;
    bcopy(ilist, ilist_saved, sizeof(ilist));
}

/* bmap() returns EIO and leaves the allocator and the i-list block as found. */
static void refused(daddr_t lbn)
{
    int result = bmap(&node, lbn, B_WRITE, B_SYNC);

    HK_CHECK(result == -1 && u.u_error == EIO);
    HK_CHECK(allocated == 0 && writes == 0 && delayed == 0);
    HK_CHECK(bcmp(ilist, ilist_saved, sizeof(ilist)) == 0);
    HK_CHECK(!(ilist_buffer.b_flags & B_BUSY));
}

static void ranges(void)
{
    daddr_t bad[] = {1, ILIST_BLOCK, 9, 200, -1};
    unsigned i;

    /* The i-list block as a single indirect block. */
    reset(0, 0);
    node.i_addr[NADDR-3] = ILIST_BLOCK;
    refused(NADDR-3);

    /* The same block one level down, under a valid double indirect root. */
    reset(0, 0);
    node.i_addr[NADDR-2] = 50;
    contents[0][0] = ILIST_BLOCK;
    refused(NADDR-3 + (1L << NSHIFT));
    HK_CHECK(!(buffers[0].b_flags & B_BUSY));

    for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        reset(0, 0);
        node.i_addr[0] = bad[i];
        refused(0);
    }

    /* Both ends of the data area are valid. */
    reset(0, 0);
    node.i_addr[0] = 10;
    node.i_addr[1] = 199;
    HK_CHECK(bmap(&node, 0, B_READ, 0) == 10);
    HK_CHECK(bmap(&node, 1, B_READ, 0) == 199);
    HK_CHECK(u.u_error == 0);

    /* A hole, direct or under an indirect block, stays a hole. */
    reset(0, 0);
    HK_CHECK(bmap(&node, 0, B_READ, 0) == -1);
    node.i_addr[NADDR-3] = 50;
    HK_CHECK(bmap(&node, NADDR-3, B_READ, 0) == -1);
    HK_CHECK(u.u_error == 0 && allocated == 0);
}

static void failures(void)
{
    int modes[] = {0, MNT_ASYNC};
    unsigned m;
    for (m = 0; m < sizeof(modes) / sizeof(modes[0]); m++) {
        reset(modes[m], 1);
        HK_CHECK(bmap(&node, 0, B_WRITE, B_SYNC | B_CLRBUF) == -1);
        HK_CHECK(u.u_error == EIO && node.i_addr[0] == 0);
        HK_CHECK(freed == 1 && reclaimed == 101 && writes == 1 && delayed == 0);
        HK_CHECK(node.i_flag == 0 && !(buffers[1].b_flags & B_BUSY));

        reset(modes[m], 1);
        HK_CHECK(bmap(&node, NADDR-3, B_WRITE, B_SYNC) == -1);
        HK_CHECK(u.u_error == EIO && node.i_addr[NADDR-3] == 0);
        HK_CHECK(freed == 1 && reclaimed == 101 && writes == 1 && delayed == 0);
        HK_CHECK(node.i_flag == 0);

        /* An existing double-indirect root must not publish a failed child. */
        reset(modes[m], 1);
        node.i_addr[NADDR-2] = 50;
        HK_CHECK(bmap(&node, NADDR-3 + (1L << NSHIFT), B_WRITE, B_SYNC) == -1);
        HK_CHECK(u.u_error == EIO && node.i_addr[NADDR-2] == 50);
        HK_CHECK(contents[0][0] == 0 && freed == 1 && reclaimed == 101);
        HK_CHECK(writes == 1 && delayed == 0 && released == 2);
        HK_CHECK(!(buffers[0].b_flags & B_BUSY));

        /* Keep earlier initialized ancestors, but reclaim the unpublished child. */
        reset(modes[m], 2);
        HK_CHECK(bmap(&node, NADDR-3 + (1L << NSHIFT), B_WRITE, B_SYNC) == -1);
        HK_CHECK(u.u_error == EIO && node.i_addr[NADDR-2] == 101);
        HK_CHECK(contents[1][0] == 0 && freed == 1 && reclaimed == 102);
        HK_CHECK(writes == 2 && delayed == 0);
        HK_CHECK(!(buffers[1].b_flags & B_BUSY));

        /* Triple-indirect failure preserves both initialized ancestors. */
        reset(modes[m], 3);
        HK_CHECK(bmap(&node, NADDR-3 + (1L << NSHIFT) + (1L << (2 * NSHIFT)),
            B_WRITE, B_SYNC) == -1);
        HK_CHECK(u.u_error == EIO && node.i_addr[NADDR-1] == 101);
        HK_CHECK(contents[1][0] == 102 && contents[2][0] == 0);
        HK_CHECK(freed == 1 && reclaimed == 103 && writes == 3 && delayed == 1);
        HK_CHECK(!(buffers[2].b_flags & B_BUSY));

        /* The final data-block initialization is subject to the same rule. */
        reset(modes[m], 1);
        node.i_addr[NADDR-3] = 50;
        HK_CHECK(bmap(&node, NADDR-3, B_WRITE, B_SYNC) == -1);
        HK_CHECK(u.u_error == EIO && contents[0][0] == 0 && freed == 1);
        HK_CHECK(writes == 1 && delayed == 0 && !(buffers[0].b_flags & B_BUSY));
    }
}

static void successes(void)
{
    reset(MNT_ASYNC, 0);
    HK_CHECK(bmap(&node, NADDR-3 + (1L << NSHIFT), B_WRITE, B_SYNC) == 103);
    HK_CHECK(node.i_addr[NADDR-2] == 101 && contents[1][0] == 102);
    HK_CHECK(contents[2][0] == 103 && writes == 3 && freed == 0);
    HK_CHECK(delayed == 2 && u.u_error == 0);

    reset(MNT_ASYNC, 0);
    HK_CHECK(bmap(&node, NADDR-3, B_WRITE, 0) == 102);
    HK_CHECK(node.i_addr[NADDR-3] == 101 && contents[1][0] == 102);
    HK_CHECK(writes == 0 && delayed == 3 && freed == 0 && u.u_error == 0);
}

int main(void)
{
    failures(); successes(); ranges();
    return hk_verdict("bmap publication and reclamation");
}
