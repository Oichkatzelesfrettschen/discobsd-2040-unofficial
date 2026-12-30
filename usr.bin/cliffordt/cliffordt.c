/*
 * Copyright (c) 2026 GizmoBSD
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 * 3. Neither the name of the copyright holder nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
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
 * cliffordt: the exact state vector of two qubits under Clifford+T gates
 * (cliffordt.1).  tools/exact_clifford_t_2q.py defines the gate set, the
 * qubit order (qubit j is bit j of the amplitude index) and the normal
 * form this program matches state for state.
 *
 * An amplitude is (a + b*w + c*w^2 + d*w^3) / sqrt(2)^k with w =
 * exp(i*pi/4), and the four amplitudes share the smallest k that keeps
 * every a..d an integer.
 *
 * Bound: the probabilities of a state sum to 1, under both signs of
 * sqrt(2), so the squares of all coefficients sum to 2^k and every
 * coefficient has magnitude at most 2^(k/2).  With k at most EXPONENT_MAX
 * a coefficient fits int32_t (magnitude at most 2^30) and the two integers
 * of a probability fit int64_t (at most 2^60).  A gate that leaves k above
 * the bound is refused.
 */
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define AMPLITUDES	4
#define COEFFICIENTS	4
#define EXPONENT_MAX	60
#define WORD_SIZE	8

struct state {
	int32_t v[AMPLITUDES][COEFFICIENTS];
	int k;
};

enum kind { HADAMARD, FLIP, FLIP_Y, PHASE, CNOT, CZ };

struct gate {
	const char *name;
	enum kind kind;
	int power;	/* PHASE: the diagonal entry of |1> is w^power */
	int qubits;
};

static const struct gate gates[] = {
	{ "h", HADAMARD, 0, 1 },
	{ "x", FLIP, 0, 1 },
	{ "y", FLIP_Y, 0, 1 },
	{ "z", PHASE, 4, 1 },
	{ "s", PHASE, 2, 1 },
	{ "t", PHASE, 1, 1 },
	{ "tdg", PHASE, 7, 1 },
	{ "cnot", CNOT, 0, 2 },
	{ "cx", CNOT, 0, 2 },
	{ "cz", CZ, 0, 2 },
};

/* Multiply an amplitude by w^power; w^4 = -1. */
static void
rotate(int32_t x[COEFFICIENTS], int power)
{
	while (power-- > 0) {
		int32_t d = x[3];

		x[3] = x[2];
		x[2] = x[1];
		x[1] = x[0];
		x[0] = -d;
	}
}

static void
swap(int32_t x[COEFFICIENTS], int32_t y[COEFFICIENTS])
{
	for (int n = 0; n < COEFFICIENTS; n++) {
		int32_t t = x[n];

		x[n] = y[n];
		y[n] = t;
	}
}

/*
 * The butterfly on qubit j, then the division of the shared scale by
 * sqrt(2) while every amplitude stays in Z[w].  x * sqrt(2) is
 * (b - d, a + c, b + d, c - a), so x / sqrt(2) is that product halved and
 * is legal when a, c and b, d agree in parity.  The work runs in int64_t
 * and the state changes only when the result is within the bound.
 */
static int
hadamard(struct state *s, int j)
{
	int64_t w[AMPLITUDES][COEFFICIENTS];
	int k = s->k + 1;

	for (int i = 0; i < AMPLITUDES; i++) {
		if (i & (1 << j))
			continue;
		for (int n = 0; n < COEFFICIENTS; n++) {
			int64_t x = s->v[i][n];
			int64_t y = s->v[i | (1 << j)][n];

			w[i][n] = x + y;
			w[i | (1 << j)][n] = x - y;
		}
	}
	while (k > 0) {
		int odd = 0;

		for (int i = 0; i < AMPLITUDES; i++)
			odd |= (int)((w[i][0] ^ w[i][2]) & 1) |
			    (int)((w[i][1] ^ w[i][3]) & 1);
		if (odd)
			break;
		for (int i = 0; i < AMPLITUDES; i++) {
			int64_t a = w[i][0], b = w[i][1];
			int64_t c = w[i][2], d = w[i][3];

			w[i][0] = (b - d) / 2;
			w[i][1] = (a + c) / 2;
			w[i][2] = (b + d) / 2;
			w[i][3] = (c - a) / 2;
		}
		k--;
	}
	if (k > EXPONENT_MAX)
		return -1;
	for (int i = 0; i < AMPLITUDES; i++)
		for (int n = 0; n < COEFFICIENTS; n++)
			s->v[i][n] = (int32_t)w[i][n];
	s->k = k;
	return 0;
}

/* Apply one gate; -1 leaves the state as it was. */
static int
apply(struct state *s, const struct gate *g, int q0, int q1)
{
	int bit = 1 << q0;

	switch (g->kind) {
	case HADAMARD:
		return hadamard(s, q0);
	case FLIP:
	case FLIP_Y:
		for (int i = 0; i < AMPLITUDES; i++) {
			if (i & bit)
				continue;
			swap(s->v[i], s->v[i | bit]);
			if (g->kind == FLIP_Y) {
				/* Y = ((0, -i), (i, 0)) */
				rotate(s->v[i], 6);
				rotate(s->v[i | bit], 2);
			}
		}
		break;
	case PHASE:
		for (int i = 0; i < AMPLITUDES; i++)
			if (i & bit)
				rotate(s->v[i], g->power);
		break;
	case CNOT:
		/* q0 is the control and q1 the target. */
		for (int i = 0; i < AMPLITUDES; i++)
			if ((i & bit) && !(i & (1 << q1)))
				swap(s->v[i], s->v[i | (1 << q1)]);
		break;
	case CZ:
		rotate(s->v[3], 4);
		break;
	}
	return 0;
}

/*
 * The next word of the circuit: an argument, or, without arguments, a
 * blank-separated word of standard input.  A word that does not fit the
 * buffer becomes "?", which is not a gate or a qubit.
 */
static int
next_word(char ***argp, char word[WORD_SIZE])
{
	size_t n = 0;
	int c;

	if (*argp != NULL) {
		const char *a = **argp;

		if (a == NULL)
			return 0;
		(*argp)++;
		snprintf(word, WORD_SIZE, "%s", strlen(a) < WORD_SIZE ? a : "?");
		return 1;
	}
	while ((c = getchar()) != EOF && isspace(c))
		;
	if (c == EOF)
		return 0;
	do {
		/* A NUL byte would end the word early for strcmp(). */
		if (c == '\0')
			n = WORD_SIZE;
		if (n < WORD_SIZE)
			word[n++] = (char)c;
	} while ((c = getchar()) != EOF && !isspace(c));
	if (n == WORD_SIZE)
		snprintf(word, WORD_SIZE, "?");
	else
		word[n] = '\0';
	return 1;
}

static int
qubit(char ***argp)
{
	char word[WORD_SIZE];

	if (!next_word(argp, word))
		return -1;
	if (strcmp(word, "0") == 0)
		return 0;
	if (strcmp(word, "1") == 0)
		return 1;
	return -1;
}

static void
fail(unsigned long number, const char *what)
{
	fflush(stdout);
	fprintf(stderr, "cliffordt: gate %lu: %s\n", number, what);
	exit(EXIT_FAILURE);
}

/* p_i = (u + v*sqrt(2)) / 2^k, printed as "prob k u0 v0 ... u3 v3". */
static void
probabilities(const struct state *s)
{
	printf("prob %d", s->k);
	for (int i = 0; i < AMPLITUDES; i++) {
		int64_t a = s->v[i][0], b = s->v[i][1];
		int64_t c = s->v[i][2], d = s->v[i][3];

		printf(" %lld %lld", (long long)(a * a + b * b + c * c + d * d),
		    (long long)(a * b + b * c + c * d - d * a));
	}
	putchar('\n');
}

int
main(int argc, char **argv)
{
	struct state s = { .v = { { 1 } }, .k = 0 };
	char **arg = argc > 1 ? argv + 1 : NULL;
	char word[WORD_SIZE];
	unsigned long number = 0;

	while (next_word(&arg, word)) {
		const struct gate *g = NULL;
		int q0, q1 = -1;

		number++;
		for (size_t i = 0; i < sizeof(gates) / sizeof(gates[0]); i++)
			if (strcmp(word, gates[i].name) == 0)
				g = &gates[i];
		if (g == NULL)
			fail(number, "unknown gate");
		q0 = qubit(&arg);
		if (g->qubits == 2)
			q1 = qubit(&arg);
		if (q0 < 0 || (g->qubits == 2 && (q1 < 0 || q1 == q0)))
			fail(number, "bad qubit index");
		if (apply(&s, g, q0, q1) != 0)
			fail(number, "denominator exponent exceeds the bound of 60");
		printf("state %lu %d", number, s.k);
		for (int i = 0; i < AMPLITUDES; i++)
			for (int n = 0; n < COEFFICIENTS; n++)
				printf(" %ld", (long)s.v[i][n]);
		putchar('\n');
	}
	if (ferror(stdin)) {
		fprintf(stderr, "cliffordt: read error\n");
		return EXIT_FAILURE;
	}
	probabilities(&s);
	if (fflush(stdout) != 0 || ferror(stdout)) {
		fprintf(stderr, "cliffordt: write error\n");
		return EXIT_FAILURE;
	}
	return EXIT_SUCCESS;
}
