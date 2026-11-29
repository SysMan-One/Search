#define	__MODULE__	"SRCHNUM"
#define	__IDENT__	"X.01-33ECO04"
#define	__REV__		"1.33.4"

/*
**++
**
**  FACILITY:	SEARCH - OpenVMS-style record search utility for Linux
**
**  MODULE:	srchnum.c
**
**  ABSTRACT:	The number of a qualifier value: /THREADS=n, /CONTINUE=n,
**		/WINDOW=(n,m).
**
**  DESCRIPTION: The value is scanned by $SCAN_FAO of StarLet 1.9.1, so what
**		is a number is stated by a control string and not by what
**		strtoul() lets through.  The language of strtoul(, , 0) is kept:
**		decimal, octal with a leading 0 ("010" is 8), hexadecimal with
**		0x or 0X ("0x10" is 16); but strictly: no sign, no blank, nothing
**		behind the last digit, no "0x" without a digit, no 8 or 9 in an
**		octal number, the range of the qualifier checked on the 64-bit
**		value (a number of 2**32 + 1 is out of range, not 1).
**
**  AUTHOR:	StarLet Squad and Ruslan R. Laishev (AKA: BadAss SysMan)
**
**  CREATION DATE:  29-NOV-2026
**
**  MODIFICATION HISTORY:
**
**	X.01-33ECO04	29-NOV-2026	RRL
**		Initial version: the numbers of /THREADS, /CONTINUE and /WINDOW
**		were taken by strtoul(, , 0), which took "3x", "+3" or " 3" for 3, an
**		empty value or a word for 0, and cast a number of 2**32 + 1 to 1.
**		The base-0 language (decimal, octal, 0x hexadecimal) is kept.
**--
*/

#include	<stdint.h>
#include	<stddef.h>

#include	"srchdef.h"

/*
**++
**  FUNCTIONAL DESCRIPTION:
**
**	Scan the value of a qualifier as a C number of base 0: decimal, octal (a leading 0 and octal digits) or
**	hexadecimal (0x or 0X and at least one digit), of a_lo to a_hi.  A lone "0" is zero.
**
**  FORMAL PARAMETERS:
**
**	a_len		length of the value, bytes
**	a_str		the value; no NUL is needed
**	a_lo		the smallest number allowed
**	a_hi		the largest number allowed
**	a_val		receives the number; written only on success
**	a_pos		receives the offset where the scan stopped (the column
**			of the fault less one); may be NULL
**
**  RETURN VALUE:
**	A condition value of $SCAN_FAO: low bit set - success, otherwise
**	FAO$K_BADFLD (no digit), FAO$K_RANGE (out of a_lo..a_hi or of 64 bits),
**	FAO$K_TRAIL (junk behind the number), FAO$K_EOS (empty).
**--
*/
int	srch$cvtnum	(
		size_t		a_len,
		const char	*a_str,
		uint32_t	a_lo,
		uint32_t	a_hi,
		uint32_t	*a_val,
		size_t		*a_pos
			)
{
uint64_t	l_val;
size_t		l_pos;
int		l_sts;

	if ( (a_len > 1) && (a_str [0] == '0') && ((a_str [1] == 'x') || (a_str [1] == 'X')) )
		l_sts = $SCAN_FAO("0x!XQ{#,#}", a_str, a_len, &l_pos, (uint64_t) a_lo, (uint64_t) a_hi, $U64(&l_val));
	else if ( (a_len > 1) && (a_str [0] == '0') )
		l_sts = $SCAN_FAO("0!OQ{#,#}", a_str, a_len, &l_pos, (uint64_t) a_lo, (uint64_t) a_hi, $U64(&l_val));
	else	l_sts = $SCAN_FAO("!UQ{#,#}", a_str, a_len, &l_pos, (uint64_t) a_lo, (uint64_t) a_hi, $U64(&l_val));

	if ( a_pos )
		*a_pos	= l_pos;

	if ( 1 & l_sts )
		*a_val	= (uint32_t) l_val;

	return	l_sts;
}
