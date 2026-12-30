/*
 * Copyright (c) 2026 GizmoBSD
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived from
 *    this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * A directory lister whose sole header is <dirent.h>, so a missing type or
 * declaration stops the translation.  The doubled inclusion checks the guard.
 */
#include <dirent.h>
#include <dirent.h>

/*
 * Lists the directory, rewinds, and lists it again through a saved cookie.
 * Returns the number of entries, or -1 when a pass differs or a call fails.
 */
int
dirent_client_list(const char *path, ino_t *inodes, char *initials, int limit)
{
	DIR *directory;
	struct dirent *entry;
	long start;
	int count = 0;
	int repeated = 0;

	directory = opendir(path);
	if (directory == NULL)
		return -1;
	start = telldir(directory);
	while ((entry = readdir(directory)) != NULL) {
		if (count < limit) {
			inodes[count] = entry->d_ino;
			initials[count] = entry->d_name[0];
		}
		++count;
	}
	rewinddir(directory);
	while (readdir(directory) != NULL)
		++repeated;
	seekdir(directory, start);
	entry = readdir(directory);
	if (repeated != count || (count != 0 && limit != 0 &&
	    (entry == NULL || entry->d_ino != inodes[0])))
		count = -1;
	if (closedir(directory) != 0)
		return -1;
	return count;
}
