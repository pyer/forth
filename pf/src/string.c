/**
 *  STRING -- The optional string wordset
 *
 */

#include <string.h>

#include "config.h"
#include "macro.h"
#include "compiler.h"

/** BLANK ( str-ptr str-len -- )
 * => FILL a given buffer with => BL blanks
 */
FCode (p4_blank)
{
    memset ((char *)SP[1], ' ', SP[0]);
    SP+=2;
}

/** CMOVE ( from-ptr to-ptr len# -- )
 *  memcpy an area from->to for len bytes, starting at
 *  the lower addresses, see => CMOVE>
 */
FCode (p4_cmove)
{
    char *p = (char *)SP[2];
    char *q = (char *)SP[1];
    p4cell n = SP[0];
    SP+=3;
    while (n--)
        *q++ = *p++;
}

/** CMOVE> ( from-ptr to-ptr len# -- )
 *  memcpy an area from->to for len bytes, starting 
 *  with the higher addresses, see => CMOVE
 */
FCode (p4_cmove_up)
{
    char *p = (char *)SP[2];
    char *q = (char *)SP[1];
    p4cell n = SP[0];
    SP+=3;
    p += n;
    q += n;
    while (n--)
        *--q = *--p;
}

/** MOVE ( from-ptr to-ptr len# -- ) [ANS]
 *  memcpy an area from->to for len bytes, dealing with overlapping regions
 */
FCode (p4_move)
{
    unsigned char *p = (unsigned char *)SP[2];
    unsigned char *q = (unsigned char *)SP[1];
    p4cell n = SP[0];
    SP+=3;
    /* check overlap */
    if ( p < q ) {
        for (q += n, p += n; n--;)
            *--q = *--p;
    } else {
        while (n--)
            *q++ = *p++;
    }
}

/** COMPARE ( str1-ptr str1-len str2-ptr str2-len -- diff# )
 * compare both str-buffers, return 0 if they are equal,
 * -1 if lower or shorter, and 1 if greater or longer
 */
FCode (p4_compare)
{
    char *p1 = (char *)SP[3];
    p4cell u1 = SP[2];
    char *p2 = (char *)SP[1];
    p4cell u2 = SP[0];
    int d;
    SP+=3;

    if (u1 < u2)
        *SP = (d = memcmp (p1, p2, u1)) == 0
            ? -1
            : d < 0 ? -1 : 1;
    else
        *SP = (d = memcmp (p1, p2, u2)) == 0
            ? u1 == u2 ? 0 : 1
            : d < 0 ? -1 : 1;
}


WORDS (string) =
{
    P4_FXco ("BLANK",        p4_blank),
    P4_FXco ("CMOVE",        p4_cmove),
    P4_FXco ("CMOVE>",       p4_cmove_up),
    P4_FXco ("MOVE",         p4_move),
    P4_FXco ("COMPARE",		   p4_compare),
    P4_END
};

