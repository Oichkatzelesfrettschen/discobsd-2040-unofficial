HOSTCC?= cc
CFLAGS= -std=gnu17 -Wall -Wextra -Werror
PROGRAMS= getopt_host yes_host strings_host users_host mkdir_host yes_error_test \
	chown_host rm_host mv_host fixture_writer strings_stream_test strings_output_error_test

check: ${PROGRAMS}
	sh ./check.sh
	./yes_error_test
	./strings_stream_test
	./strings_output_error_test

getopt_host: ../../usr.bin/getopt/getopt.c
	${HOSTCC} ${CFLAGS} -o $@ ../../usr.bin/getopt/getopt.c

yes_host: ../../usr.bin/yes/yes.c
	${HOSTCC} ${CFLAGS} -o $@ ../../usr.bin/yes/yes.c

strings_host: ../../usr.bin/strings/strings.c
	${HOSTCC} ${CFLAGS} -idirafter ../../sys -o $@ ../../usr.bin/strings/strings.c

strings_stream.o: ../../usr.bin/strings/strings.c
	${HOSTCC} ${CFLAGS} -idirafter ../../sys \
		-Dmain=discobsd_strings_main -Dread=test_read -Dwrite=test_write \
		-c -o $@ ../../usr.bin/strings/strings.c

strings_stream_test: strings_stream_test.c strings_stream.o
	${HOSTCC} ${CFLAGS} -o $@ strings_stream_test.c strings_stream.o

strings_output_error_test: strings_output_error_test.c strings_stream.o
	${HOSTCC} ${CFLAGS} -idirafter ../../sys -o $@ \
		strings_output_error_test.c strings_stream.o

# macOS marks struct utmp deprecated in <utmp.h>; users.c reads the
# board's utmp records, which is the point of the program, and
# fixture_writer.c writes the records the test feeds it.
UTMP_CFLAGS= -Wno-deprecated-declarations

users_host: ../../usr.bin/users/users.c
	${HOSTCC} ${CFLAGS} ${UTMP_CFLAGS} -o $@ ../../usr.bin/users/users.c

# chown, rm and mv keep K&R definitions, so their host builds stop short of
# -Werror. chown.c defines its own isnumber(), a name a host <ctype.h> can
# also declare, so its build asks for the POSIX feature level and spells
# index() as strchr().
LEGACY_CFLAGS= -std=gnu17 -w
CHOWN_CFLAGS= ${LEGACY_CFLAGS} -D_DEFAULT_SOURCE -D_POSIX_C_SOURCE=200809L

chown_host: ../../sbin/chown/chown.c
	${HOSTCC} ${CHOWN_CFLAGS} -include string.h -Dindex=strchr \
	    -o $@ ../../sbin/chown/chown.c

rm_host: ../../bin/rm/rm.c
	${HOSTCC} ${LEGACY_CFLAGS} -o $@ ../../bin/rm/rm.c

mv_host: ../../bin/mv/mv.c
	${HOSTCC} ${LEGACY_CFLAGS} -DMAXBSIZE=1024 -o $@ ../../bin/mv/mv.c

mkdir_host: ../../bin/mkdir/mkdir.c
	${HOSTCC} ${CFLAGS} -o $@ ../../bin/mkdir/mkdir.c

yes_error.o: ../../usr.bin/yes/yes.c
	${HOSTCC} ${CFLAGS} -Dmain=discobsd_yes_main -Dwrite=test_write \
		-c -o $@ ../../usr.bin/yes/yes.c

yes_error_test: yes_error_test.c yes_error.o
	${HOSTCC} ${CFLAGS} -o $@ yes_error_test.c yes_error.o

fixture_writer: fixture_writer.c
	${HOSTCC} ${CFLAGS} ${UTMP_CFLAGS} -idirafter ../../sys -o $@ \
	    fixture_writer.c

clean:
	rm -f ${PROGRAMS} strings_stream.o yes_error.o regular.bin raw.aout raw-truncated.aout \
		packed.aout users.utmp users-overflow.utmp

all: check

.PHONY: all check clean
