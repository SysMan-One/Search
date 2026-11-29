/*
**  cvtnum.c - differential test of SRCH$CVTNUM ($SCAN_FAO, X.01-33ECO04) against the code it replaced:
**
**	(unsigned) strtoul(str, NULL, 0), then the range test of the qualifier (THREADS 1..64, CONTINUE 1..3600, WINDOW 0..4096).
**
**  (a) every legitimate value of base 0 (decimal, octal "010", hexadecimal "0x10", "0X1F"; in range) must give the same number;
**  (b) every hostile value that the old code took must be refused by the new one (counted and listed);
**  (c) every value the old code refused must be refused by the new one.
**  The test is free to use printf: tests are exempt from the logging rule.
*/
#include	<stdio.h>
#include	<stdlib.h>
#include	<ctype.h>
#include	<string.h>
#include	<stdint.h>
#include	<errno.h>

#include	"srchdef.h"

static	int	s_fail, s_same, s_intended, s_refused, s_total;

/* The old code, verbatim: strtoul(l_str, NULL, 0) cast to unsigned, then the qualifier's range test */
static int s_old (const char *a_str, unsigned a_lo, unsigned a_hi, unsigned *a_val)
{
unsigned	l_val = (unsigned) strtoul(a_str, NULL, 0);

	*a_val = l_val;
	return	!((l_val < a_lo) || (l_val > a_hi));
}

/* A legitimate value: C base 0 syntax and nothing else, and a value that fits 32 bits (a wider one wrapped in the old code) */
static int s_legit (const char *a_s)
{
const char	*p = a_s;

	if ( !*p )
		return	0;
	if ( (p[0] == '0') && ((p[1] == 'x') || (p[1] == 'X')) )
		{
		p += 2;
		if ( !*p )	return 0;
		for ( ; *p; p++ )
			if ( !isxdigit((unsigned char) *p) )	return 0;
		}
	else if ( (p[0] == '0') && p[1] )
		{
		for ( p++; *p; p++ )
			if ( (*p < '0') || (*p > '7') )		return 0;
		}
	else	for ( ; *p; p++ )
			if ( (*p < '0') || (*p > '9') )		return 0;
	if ( strlen(a_s) > 40 )
		return	0;
	errno = 0;
	return	(strtoull(a_s, NULL, 0) <= UINT32_MAX) && !errno;
}

static void s_one (const char *a_s, size_t a_len, unsigned a_lo, unsigned a_hi, const char *a_why)
{
char		l_buf[600];
unsigned	l_ov;
uint32_t	l_nv32 = 0xdeadbeef;
size_t		l_pos = 99999;
int		l_ook, l_nok;

	memcpy(l_buf, a_s, a_len);
	l_buf[a_len] = 0;
	s_total++;
	l_ook = s_old(l_buf, a_lo, a_hi, &l_ov);
	l_nok = 1 & srch$cvtnum(a_len, a_s, a_lo, a_hi, &l_nv32, &l_pos);

	if ( !l_nok && l_nv32 != 0xdeadbeef )
		{ printf("FAIL: %s: refused \"%s\" but wrote the value\n", a_why, l_buf); s_fail++; }
	if ( l_nok && (l_nv32 < a_lo || l_nv32 > a_hi) )
		{ printf("FAIL: %s: \"%s\" taken outside %u..%u\n", a_why, l_buf, a_lo, a_hi); s_fail++; }
	if ( !l_nok && l_pos > a_len )
		{ printf("FAIL: %s: \"%s\" position %zu beyond the input\n", a_why, l_buf, l_pos); s_fail++; }

	if ( l_ook && l_nok && l_ov == l_nv32 )
		{ s_same++; return; }
	if ( !l_ook && !l_nok )
		{ s_refused++; return; }
	if ( l_ook && !l_nok )
		{
		if ( s_legit(l_buf) && (strlen(l_buf) == a_len) )
			{ printf("FAIL: %s: legitimate \"%s\" refused\n", a_why, l_buf); s_fail++; }
		else	{ s_intended++; printf("intended: %s: old took \"%.40s\" as %u, new refuses it\n", a_why, l_buf, l_ov); }
		return;
		}
	if ( !l_ook && l_nok )
		{ printf("FAIL: %s: \"%s\" refused by the old code, taken by the new one\n", a_why, l_buf); s_fail++; return; }
	printf("FAIL: %s: \"%s\" old %u new %u\n", a_why, l_buf, l_ov, l_nv32);
	s_fail++;
}

static const struct { const char *name; unsigned lo, hi; } s_q [] = { {"THREADS", 1, 64}, {"CONTINUE", 1, 3600}, {"WINDOW", 0, 4096} };

static const char *s_hostile [] = {
	"", " ", "+3", "-1", "-0", " 3", "3 ", "3x", "x3", "abc", "3.5", "1e3", "08", "09", "0778", "3\t", "0x", "0X", "0x ", "0xg", "0x-1", "0x+1", "0b1", "--1", "1,2", "(1)", "1;2",
	"4294967296", "4294967297", "18446744073709551615", "18446744073709551616", "99999999999999999999999999", "0x100000000", "0x100000001", "0xffffffffffffffff",
	"0x10000000000000000", "040000000001", "\xc2\xb2", "\xd9\xa3", "\xff", NULL
};
static const char *s_legitl [] = { "0", "00", "000", "1", "7", "8", "9", "010", "011", "0100", "0x10", "0X10", "0x1f", "0X1F", "0x0", "0x00", "0xA", "0xa", "64", "0x40", "0x41", "3600",
	"07020", "0x0e10", "0x1000", "010000", "010001", "4096", "4097", "0x7fffffff", "0xffffffff", "037777777777", "4294967295", "2147483647", "0777", NULL };

int main (void)
{
char	l_buf[600];

	for ( int l_q = 0; l_q < 3; l_q++ )
		{
		unsigned lo = s_q[l_q].lo, hi = s_q[l_q].hi;
		const char *w = s_q[l_q].name;

		/* (a) legitimate: every number around and inside the range in decimal, octal, hex (both cases of the prefix and the digits) */
		for ( unsigned n = 0; n <= hi + 50; n++ )
			{
			static const char *l_fmt[] = { "%u", "0%o", "0x%x", "0X%X", "0x%08x", "00%o", NULL };
			for ( int f = 0; l_fmt[f]; f++ )
				{ int l = snprintf(l_buf, sizeof(l_buf), l_fmt[f], n); s_one(l_buf, (size_t) l, lo, hi, w); }
			}
		for ( int i = 0; s_legitl[i]; i++ )
			s_one(s_legitl[i], strlen(s_legitl[i]), lo, hi, w);
		{
		unsigned bnd[] = {65535, 65536, 999999, 2147483647u, 2147483648u, 4294967295u};
		static const char *l_fmt[] = { "%u", "0%o", "0x%x", NULL };

		for ( int i = 0; i < 6; i++ )
			for ( int f = 0; l_fmt[f]; f++ )
				{ int l = snprintf(l_buf, sizeof(l_buf), l_fmt[f], bnd[i]); s_one(l_buf, (size_t) l, lo, hi, w); }
		}

		/* (b) hostile */
		for ( int i = 0; s_hostile[i]; i++ )
			s_one(s_hostile[i], strlen(s_hostile[i]), lo, hi, w);

		/* CR/LF/NUL after a number, a string cut by its length, overlong strings */
		s_one("5\n", 2, lo, hi, w);
		s_one("5\r", 2, lo, hi, w);
		s_one("5\0" "7", 3, lo, hi, w);
		s_one("57", 1, lo, hi, w);
		s_one("0x1f", 3, lo, hi, w);
		memset(l_buf, '1', 500);
		s_one(l_buf, 500, lo, hi, w);
		memset(l_buf, '0', 500);
		s_one(l_buf, 500, lo, hi, w);			/* 500 zeros: octal, zero */
		l_buf[499] = '7';
		s_one(l_buf, 500, lo, hi, w);
		l_buf[0] = '0'; l_buf[1] = 'x'; l_buf[2] = '1';
		s_one(l_buf, 500, lo, hi, w);
		}

	{ uint32_t v = 7; if ( 1 & srch$cvtnum(2, "ab", 0, 9, &v, NULL) || v != 7 ) { printf("FAIL: NULL pos\n"); s_fail++; } }

	printf("cvtnum: %d cases, %d identical, %d refused by both, %d intended differences, %d FAILURES\n", s_total, s_same, s_refused, s_intended, s_fail);
	return	s_fail ? 1 : 0;
}
