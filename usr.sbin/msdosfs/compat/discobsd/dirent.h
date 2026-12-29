/*
 * The <dirent.h> msdosfs_conv.c and msdosfs.c include outside the kernel.
 * GizmoBSD's <dirent.h> gives struct direct's 63-byte names, so the Makefile
 * force-includes this header for the GizmoBSD build only, and the _DIRENT_H_
 * definition below makes a later #include <dirent.h> empty. Host builds use
 * the host's header. The only
 * reader is msdosfs_win2unixfn, which assembles a long name into d_name
 * and clamps it to sizeof(d_name) - 1: 255 bytes, the longest FAT name in
 * the single-byte encoding the tool mounts with.
 */
#ifndef MSDOSFS_DISCOBSD_DIRENT_H
#define MSDOSFS_DISCOBSD_DIRENT_H
#define _DIRENT_H_		/* the guard of include/dirent.h */

struct dirent {
	unsigned short d_namlen;
	char d_name[256];
};

#endif /* !MSDOSFS_DISCOBSD_DIRENT_H */
