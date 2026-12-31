/*
 * Copyright (c) 2026 GizmoBSD
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * * Redistributions of source code must retain the above copyright notice, this
 *   list of conditions and the following disclaimer.
 * * Redistributions in binary form must reproduce the above copyright notice,
 *   this list of conditions and the following disclaimer in the documentation
 *   and/or other materials provided with the distribution.
 * * Neither the name of the copyright holder nor the names of its
 *   contributors may be used to endorse or promote products derived from
 *   this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */


/*
 * ILP32 host gate for the inode locks of a script exec. execve() arrives in
 * exec_script_check() (sys/kern/exec_script.c) with the script's inode
 * locked. The interpreter lookup runs with that lock released, since iget()
 * sleeps without a signal catch on a locked inode and a script may name
 * itself. exec_finish() (sys/kern/kern_exec.c) then drops execve()'s
 * reference without unlocking, because another process may hold the lock by
 * that time. Both functions are extracted from the production sources. The
 * fixture's namei() models igrab() and iget(): a lookup that reaches an
 * inode whose ILOCKED flag is set records the sleep and fails the lookup.
 *
 * exec_image_access() (sys/kern/kern_exec.c), also extracted, chooses the
 * image's credentials. execve() calls it for the named file and
 * exec_script_check() for the interpreter, so the set-ID bits of a script
 * grant nothing and those of its interpreter apply.
 */

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#ifndef EXEC_SCRIPT_LOCK_FUNCTIONS
#define EXEC_SCRIPT_LOCK_FUNCTIONS "exec_script_lock_functions.c"
#endif

typedef char *caddr_t;
typedef unsigned int u_int;

#define DEBUG(...) ((void)0)
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define bzero(pointer, length) ((void)memset((pointer), 0, (length)))
#define SIGKILL 9
#define ENOENT 2
#define ENOEXEC 8
#define EACCES 13
#define EIO 5
#define EDEADLK 11
#define ENAMETOOLONG 63
#define SHSIZE 64
#define SHPATHLEN 64
#define ILOCKED 0x1
#define ISUID 04000
#define ISGID 02000
#define MNT_NOEXEC 0x0004
#define MNT_NOSUID 0x0008
#define INODE_FILESYSTEM(inode) ((inode)->i_fs)
#define EXEC_INTERPRETED 0x01
#define EXEC_COMMITTED_FAILURE 0x02
#define EXEC_CLOSE_PENDING 0x04
#ifndef EXEC_SCRIPT_UNLOCKED
#define EXEC_SCRIPT_UNLOCKED 0x08
#endif
#define LOOKUP 0
#define FOLLOW 0x40
#define NI_USERPATH 0x80
#define NAMEI_INIT_USER(lookup, operation, flags, name) do { \
	(lookup)->ni_nameiop = (operation) | (flags) | NI_USERPATH; \
	(lookup)->ni_path = (name); \
} while (0)
#define NAMEI_INIT_KERNEL(lookup, operation, flags, name) \
	((lookup)->ni_path = (name))

_Static_assert(sizeof(void *) == 4, "exec fixture requires ILP32 pointers");

struct fs {
	int fs_flags;
};

struct inode {
	int i_flag;
	int i_count;
	int i_mode;
	int i_uid;
	int i_gid;
	struct fs *i_fs;
};

struct nameidata {
	int ni_nameiop;
	const char *ni_path;
	struct {
		char d_name[32];
	} ni_dent;
};

/* execve()'s arguments, as sys/kern/kern_exec.c lays them out. */
struct execa {
	char *fname;
	char **argp;
	char **envp;
};

struct exec_params {
	union {
		char sh[SHSIZE];
	} hdr;
	int hdr_len;
	unsigned char flags;
	struct {
		char interpname[20];
		char interparg[SHPATHLEN];
	} sh;
	struct inode *ip;
	int gid;
	int uid;
};

struct user {
	int u_error;
	int u_uid;
	int u_groups[1];
};

/* The caller of every exec in the fixture: an unprivileged user. */
#define CALLER_UID 100
#define CALLER_GID 20

static struct user u;
static struct inode script, interpreter;
static struct fs script_fs, interpreter_fs;
static int nested_uid;
static int lookup_nameiop;
static int nested_gid;
static int failures;
static int checks;
static int sequence;
static int exit_order;
static int exit_status;
static int release_order;
static int release_fails;
static int nested_commits_and_fails;
static int lookups;
static int lookup_slept_on_held_lock;
static int foreign_lock_during_lookup;
static int nested_calls;
static int nested_result;
static struct inode *nested_inode;
static int nested_inode_locked;
static int script_locked_at_nested;

static void
exec_alloc_freeall(struct exec_params *parameters)
{
	(void)parameters;
}

static void
fdcloseexec(void)
{
}

/* exec_finish() ends the process only after a committed failure. */
static void
kernel_exit(int status)
{
	exit_status = status;
	exit_order = ++sequence;
	if (!nested_commits_and_fails) {
		fprintf(stderr, "FAIL exec_finish exits only after a committed failure\n");
		failures++;
	}
}

static void
iunlock(struct inode *inode)
{
	inode->i_flag &= ~ILOCKED;
}

/*
 * The last reference of an inode is dropped under the inode's own lock, which
 * irele() takes and releases; a reference that is not the last leaves the
 * lock flag to its holder. Truncating an unlinked file can fail.
 */
static void
irele(struct inode *inode)
{
	if (inode == &script)
		release_order = ++sequence;
	if (inode->i_count == 1) {
		inode->i_flag &= ~ILOCKED;
		if (release_fails)
			u.u_error = EIO;
	}
	inode->i_count--;
}

static void
iput(struct inode *inode)
{
	inode->i_flag &= ~ILOCKED;
	irele(inode);
}

static int
copystr(const char *source, char *destination, u_int length, u_int *copied)
{
	(void)copied;
	if (strlen(source) >= length)
		return ENAMETOOLONG;
	strcpy(destination, source);
	return 0;
}

/*
 * The lookup of the kernel, reduced to its lock: the found inode is returned
 * locked with one more reference, and a locked inode is slept on. That sleep
 * never ends when the caller holds the lock, so the model records it and
 * fails the lookup.
 */
static struct inode *
namei(struct nameidata *lookup)
{
	struct inode *found;
	const char *name;

	lookups++;
	lookup_nameiop = lookup->ni_nameiop;
	if (strcmp(lookup->ni_path, "/bin/self") == 0)
		found = &script;
	else if (strcmp(lookup->ni_path, "/bin/sh") == 0 ||
	    strcmp(lookup->ni_path, "/bin/interpreter-of-many-letters") == 0)
		found = &interpreter;
	else {
		u.u_error = ENOENT;
		return NULL;
	}
	if (found->i_flag & ILOCKED) {
		lookup_slept_on_held_lock = 1;
		u.u_error = EDEADLK;
		return NULL;
	}
	found->i_flag |= ILOCKED;
	found->i_count++;
	name = strrchr(lookup->ni_path, '/') + 1;
	strcpy(lookup->ni_dent.d_name, name);
	/*
	 * Another process takes the script's lock, with its own reference,
	 * while this one looks up.
	 */
	if (foreign_lock_during_lookup && found != &script) {
		script.i_flag |= ILOCKED;
		script.i_count++;
	}
	return found;
}

/* The recursive exec: a nested script is refused, any other image accepted. */
static int
exec_check(struct exec_params *parameters)
{
	nested_calls++;
	nested_uid = parameters->uid;
	nested_gid = parameters->gid;
	nested_inode = parameters->ip;
	nested_inode_locked = (parameters->ip->i_flag & ILOCKED) != 0;
	script_locked_at_nested = (script.i_flag & ILOCKED) != 0;
	if (parameters->ip == &script)
		return ENOEXEC;
	if (nested_commits_and_fails) {
		parameters->flags |= EXEC_COMMITTED_FAILURE;
		return EIO;
	}
	return nested_result;
}

#define exit kernel_exit
#include EXEC_SCRIPT_LOCK_FUNCTIONS
#undef exit

#define CHECK(label, expression) do { \
	checks++; \
	if (!(expression)) { \
		fprintf(stderr, "FAIL %s\n", label); \
		failures++; \
	} \
} while (0)

static void
reset_fixture(struct exec_params *parameters, const char *first_line)
{
	size_t length;

	memset(parameters, 0, sizeof(*parameters));
	memset(&u, 0, sizeof(u));
	memset(&interpreter, 0, sizeof(interpreter));
	memset(&script, 0, sizeof(script));
	memset(&script_fs, 0, sizeof(script_fs));
	memset(&interpreter_fs, 0, sizeof(interpreter_fs));
	script.i_fs = &script_fs;
	interpreter.i_fs = &interpreter_fs;
	u.u_uid = CALLER_UID;
	u.u_groups[0] = CALLER_GID;
	nested_uid = -1;
	nested_gid = -1;
	/* execve() holds the script locked, with its one reference. */
	script.i_flag = ILOCKED;
	script.i_count = 1;
	parameters->ip = &script;
	/* exec_check() reads at most the header's size from the file. */
	length = strlen(first_line);
	if (length > sizeof(parameters->hdr.sh))
		length = sizeof(parameters->hdr.sh);
	parameters->hdr_len = (int)length;
	memcpy(parameters->hdr.sh, first_line, length);
	sequence = 0;
	exit_order = 0;
	exit_status = 0;
	release_order = 0;
	release_fails = 0;
	nested_commits_and_fails = 0;
	lookups = 0;
	lookup_slept_on_held_lock = 0;
	foreign_lock_during_lookup = 0;
	nested_calls = 0;
	nested_result = 0;
	nested_inode = NULL;
	nested_inode_locked = 0;
	script_locked_at_nested = 0;
}

static void
check_script_names_itself(void)
{
	struct exec_params parameters;
	int error;

	reset_fixture(&parameters, "#!/bin/self\n");
	error = exec_script_check(&parameters);
	CHECK("the interpreter lookup runs with the script unlocked",
	    lookups == 1 && !lookup_slept_on_held_lock);
	CHECK("a script that names itself is refused as a nested script",
	    error == ENOEXEC && nested_calls == 1 && nested_inode == &script);
	CHECK("the lookup's lock and reference on the script are released",
	    script.i_count == 1 && (script.i_flag & ILOCKED) == 0);
	exec_finish(&parameters, &script);
	CHECK("exec_finish drops the last reference of a script that names itself",
	    script.i_count == 0 && (script.i_flag & ILOCKED) == 0);
}

static void
check_ordinary_script(void)
{
	struct exec_params parameters;
	int error;

	reset_fixture(&parameters, "#! /bin/sh\t-e\n");
	error = exec_script_check(&parameters);
	CHECK("an ordinary script execs its interpreter",
	    error == 0 && lookups == 1 && nested_calls == 1 &&
	    nested_inode == &interpreter && nested_inode_locked);
	CHECK("the interpreter runs its exec with the script unlocked",
	    !script_locked_at_nested);
	CHECK("the interpreter's name and argument are recorded",
	    strcmp(parameters.sh.interpname, "sh") == 0 &&
	    strcmp(parameters.sh.interparg, "-e") == 0);
	CHECK("exec_script_check releases the interpreter",
	    interpreter.i_count == 0 && (interpreter.i_flag & ILOCKED) == 0);
	CHECK("exec_script_check records the released script lock",
	    (parameters.flags & EXEC_SCRIPT_UNLOCKED) != 0);
	CHECK("execve's reference to the script outlives exec_script_check",
	    script.i_count == 1 && (script.i_flag & ILOCKED) == 0);
	exec_finish(&parameters, &script);
	CHECK("exec_finish drops the reference of an ordinary script",
	    script.i_count == 0);
}

static void
check_foreign_lock_survives(void)
{
	struct exec_params parameters;

	reset_fixture(&parameters, "#!/bin/sh\n");
	foreign_lock_during_lookup = 1;
	(void)exec_script_check(&parameters);
	exec_finish(&parameters, &script);
	CHECK("exec_finish leaves a lock another process took on the script",
	    (script.i_flag & ILOCKED) != 0 && script.i_count == 1);
}

static void
check_exit_before_lookup(const char *first_line, int is_script,
    int line_ended, const char *label)
{
	struct exec_params parameters;
	int error;

	reset_fixture(&parameters, first_line);
	error = exec_script_check(&parameters);
	CHECK(label, error == ENOEXEC && lookups == 0 &&
	    (script.i_flag & ILOCKED) != 0 && script.i_count == 1 &&
	    (parameters.flags & EXEC_SCRIPT_UNLOCKED) == 0);
	/*
	 * A script sets EXEC_INTERPRETED, and exec_script_check() ends a first
	 * line it found whole with a NUL.
	 */
	CHECK("the exit ahead of the lookup is the one the first line selects",
	    ((parameters.flags & EXEC_INTERPRETED) != 0) == is_script &&
	    (memchr(parameters.hdr.sh, '\0', (size_t)parameters.hdr_len) !=
	    NULL) == line_ended);
	exec_finish(&parameters, &script);
	CHECK("exec_finish unlocks a script it still holds locked",
	    script.i_count == 0 && (script.i_flag & ILOCKED) == 0);
}

static void
check_lookup_failure(void)
{
	struct exec_params parameters;
	int error;

	reset_fixture(&parameters, "#!/missing\n");
	error = exec_script_check(&parameters);
	CHECK("a missing interpreter returns the lookup's error",
	    error == ENOENT && lookups == 1 && nested_calls == 0);
	CHECK("a failed lookup leaves the script unlocked and recorded",
	    (script.i_flag & ILOCKED) == 0 && script.i_count == 1 &&
	    (parameters.flags & EXEC_SCRIPT_UNLOCKED) != 0);
	exec_finish(&parameters, &script);
	CHECK("exec_finish drops the reference after a failed lookup",
	    script.i_count == 0);
}

/* The interpreter's name outgrows its field after the lookup found it. */
static void
check_interpreter_name_too_long(void)
{
	struct exec_params parameters;
	int error;

	reset_fixture(&parameters, "#!/bin/interpreter-of-many-letters\n");
	error = exec_script_check(&parameters);
	CHECK("an interpreter name longer than its field fails the exec",
	    error == ENAMETOOLONG && lookups == 1 && nested_calls == 0);
	CHECK("the failed exec releases the interpreter and leaves the script unlocked",
	    interpreter.i_count == 0 && (interpreter.i_flag & ILOCKED) == 0 &&
	    (script.i_flag & ILOCKED) == 0 && script.i_count == 1 &&
	    (parameters.flags & EXEC_SCRIPT_UNLOCKED) != 0);
	exec_finish(&parameters, &script);
	CHECK("exec_finish drops the reference after the name failure",
	    script.i_count == 0);
}

/* The interpreter's image fails after it replaced the old one. */
static void
check_committed_failure(void)
{
	struct exec_params parameters;
	int error;

	reset_fixture(&parameters, "#!/bin/sh\n");
	nested_commits_and_fails = 1;
	error = exec_script_check(&parameters);
	CHECK("a committed failure of the interpreter returns through the script",
	    error == EIO && interpreter.i_count == 0 &&
	    (interpreter.i_flag & ILOCKED) == 0);
	exec_finish(&parameters, &script);
	CHECK("exec_finish releases the script before the process exits",
	    script.i_count == 0 && release_order != 0 &&
	    exit_order > release_order && exit_status == SIGKILL);
}

/* The script was unlinked during the lookup and its truncation fails. */
static void
check_release_error_stays_out(void)
{
	struct exec_params parameters;

	reset_fixture(&parameters, "#!/bin/sh\n");
	(void)exec_script_check(&parameters);
	release_fails = 1;
	u.u_error = 0;
	exec_finish(&parameters, &script);
	CHECK("exec_finish keeps an error of the release out of the exec's result",
	    u.u_error == 0 && script.i_count == 0);
}

/* execve()'s call for the named file. */
static void
check_named_file_credentials(void)
{
	struct exec_params parameters;
	int error;

	reset_fixture(&parameters, "\177ELF\n");
	parameters.uid = 7;
	parameters.gid = 8;
	error = exec_image_access(&parameters, &script);
	CHECK("a plain file runs as the caller",
	    error == 0 && parameters.uid == CALLER_UID &&
	    parameters.gid == CALLER_GID);

	reset_fixture(&parameters, "\177ELF\n");
	script.i_mode = ISUID;
	script.i_uid = 7;
	script.i_gid = 8;
	error = exec_image_access(&parameters, &script);
	CHECK("a set-user-ID file runs as its owner in the caller's group",
	    error == 0 && parameters.uid == 7 && parameters.gid == CALLER_GID);

	reset_fixture(&parameters, "\177ELF\n");
	script.i_mode = ISGID;
	script.i_uid = 7;
	script.i_gid = 8;
	error = exec_image_access(&parameters, &script);
	CHECK("a set-group-ID file runs as the caller in its group",
	    error == 0 && parameters.uid == CALLER_UID && parameters.gid == 8);

	reset_fixture(&parameters, "\177ELF\n");
	script.i_mode = ISUID | ISGID;
	script.i_uid = 7;
	script.i_gid = 8;
	script_fs.fs_flags = MNT_NOSUID;
	error = exec_image_access(&parameters, &script);
	CHECK("a nosuid mount grants no set-ID credentials",
	    error == 0 && parameters.uid == CALLER_UID &&
	    parameters.gid == CALLER_GID);

	reset_fixture(&parameters, "\177ELF\n");
	script_fs.fs_flags = MNT_NOEXEC;
	error = exec_image_access(&parameters, &script);
	CHECK("a file on a noexec mount is refused", error == EACCES);
}

/* A set-ID script, entered as execve() enters it: its bits already chosen. */
static void
check_script_credentials(void)
{
	struct exec_params parameters;
	int error;

	reset_fixture(&parameters, "#!/bin/sh\n");
	script.i_mode = ISUID | ISGID;
	script.i_uid = 0;
	script.i_gid = 0;
	error = exec_image_access(&parameters, &script);
	CHECK("a set-ID script's bits are chosen before the handlers run",
	    error == 0 && parameters.uid == 0 && parameters.gid == 0);
	error = exec_script_check(&parameters);
	CHECK("a set-ID script runs with the caller's credentials",
	    error == 0 && nested_calls == 1 && nested_uid == CALLER_UID &&
	    nested_gid == CALLER_GID && parameters.uid == CALLER_UID &&
	    parameters.gid == CALLER_GID);
	exec_finish(&parameters, &script);

	reset_fixture(&parameters, "#!/bin/sh\n");
	(void)exec_image_access(&parameters, &script);
	interpreter.i_mode = ISUID | ISGID;
	interpreter.i_uid = 7;
	interpreter.i_gid = 8;
	error = exec_script_check(&parameters);
	CHECK("a set-ID interpreter's credentials apply through a script",
	    error == 0 && nested_uid == 7 && nested_gid == 8);
	exec_finish(&parameters, &script);

	reset_fixture(&parameters, "#!/bin/sh\n");
	(void)exec_image_access(&parameters, &script);
	interpreter.i_mode = ISUID | ISGID;
	interpreter.i_uid = 7;
	interpreter.i_gid = 8;
	interpreter_fs.fs_flags = MNT_NOSUID;
	error = exec_script_check(&parameters);
	CHECK("an interpreter on a nosuid mount runs as the caller",
	    error == 0 && nested_uid == CALLER_UID && nested_gid == CALLER_GID);
	exec_finish(&parameters, &script);

	reset_fixture(&parameters, "#!/bin/sh\n");
	(void)exec_image_access(&parameters, &script);
	interpreter_fs.fs_flags = MNT_NOEXEC;
	error = exec_script_check(&parameters);
	CHECK("an interpreter on a noexec mount is refused before its exec",
	    error == EACCES && lookups == 1 && nested_calls == 0);
	CHECK("the refused interpreter is released and the script stays unlocked",
	    interpreter.i_count == 0 && (interpreter.i_flag & ILOCKED) == 0 &&
	    (script.i_flag & ILOCKED) == 0 && script.i_count == 1 &&
	    (parameters.flags & EXEC_SCRIPT_UNLOCKED) != 0);
	exec_finish(&parameters, &script);
	CHECK("exec_finish drops the reference after the refusal",
	    script.i_count == 0);

	/*
	 * A set-ID script whose interpreter carries one bit: the other
	 * credential is the caller's, never the script's.
	 */
	reset_fixture(&parameters, "#!/bin/sh\n");
	script.i_mode = ISUID | ISGID;
	(void)exec_image_access(&parameters, &script);
	interpreter.i_mode = ISGID;
	interpreter.i_uid = 7;
	interpreter.i_gid = 8;
	error = exec_script_check(&parameters);
	CHECK("a set-group-ID interpreter leaves the user the caller's",
	    error == 0 && nested_uid == CALLER_UID && nested_gid == 8);
	exec_finish(&parameters, &script);

	reset_fixture(&parameters, "#!/bin/sh\n");
	script.i_mode = ISUID | ISGID;
	(void)exec_image_access(&parameters, &script);
	interpreter.i_mode = ISUID;
	interpreter.i_uid = 7;
	interpreter.i_gid = 8;
	error = exec_script_check(&parameters);
	CHECK("a set-user-ID interpreter leaves the group the caller's",
	    error == 0 && nested_uid == 7 && nested_gid == CALLER_GID);
	exec_finish(&parameters, &script);

	reset_fixture(&parameters, "#!/bin/sh\n");
	script.i_mode = ISUID | ISGID;
	script_fs.fs_flags = MNT_NOSUID;
	(void)exec_image_access(&parameters, &script);
	interpreter.i_mode = ISUID | ISGID;
	interpreter.i_uid = 7;
	interpreter.i_gid = 8;
	error = exec_script_check(&parameters);
	CHECK("the script's nosuid mount does not bind its interpreter",
	    error == 0 && nested_uid == 7 && nested_gid == 8);
	exec_finish(&parameters, &script);
}

/* execve()'s own lookup: it follows links and reads a user path. */
static void
check_execve_lookup(void)
{
	struct exec_params parameters;
	static char path[] = "/bin/sh";
	struct execa arguments = { .fname = path };
	struct inode *found;

	reset_fixture(&parameters, "\177ELF\n");
	found = exec_lookup(&arguments);
	CHECK("execve looks up a user path and follows its links",
	    found == &interpreter && lookups == 1 &&
	    lookup_nameiop == (LOOKUP | FOLLOW | NI_USERPATH));
}

int
main(void)
{
	check_execve_lookup();
	check_script_names_itself();
	check_ordinary_script();
	check_foreign_lock_survives();
	check_exit_before_lookup("\177ELF\n", 0, 0,
	    "a file that is not a script keeps its lock");
	check_exit_before_lookup("#!/bin/sh", 1, 0,
	    "an unterminated first line keeps the script locked");
	check_exit_before_lookup("#! \n", 1, 1,
	    "a first line without an interpreter keeps the script locked");
	check_exit_before_lookup("#!/bin/sh -aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
	    "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\n",
	    1, 0, "a first line longer than the header keeps the script locked");
	check_lookup_failure();
	check_interpreter_name_too_long();
	check_committed_failure();
	check_release_error_stays_out();
	check_named_file_credentials();
	check_script_credentials();
	if (failures != 0) {
		fprintf(stderr, "exec script locks: %d failure(s)\n", failures);
		return 1;
	}
	printf("PASS exec script locks: %d checks\n", checks);
	return 0;
}
