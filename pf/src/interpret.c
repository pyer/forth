/**
 * --  Forth internal interpreter
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <ctype.h>
#include <errno.h>
#include <setjmp.h>

#include "config.h"
#include "const.h"
#include "macro.h"

#include "compiler.h"
#include "exception.h"
#include "interpret.h"
#include "terminal.h"

#if defined PF_WITH_FLOATING
  #include "floating.h"
#endif

/* -------------------------------------------------------------- */

#define PAD    (DP + MIN_HOLD)
#define HLD    hold

/* -------------------------------------------------------------- */
int  debug_word = 0;
char *hold;        /* auxiliary pointer for number output */
/* -------------------------------------------------------------- */
// input buffer
char* source;
int length = 0;
int to_in = 0;
/* -------------------------------------------------------------- */
// parsed word
char* word_ptr;
int word_len = -1;

/* -------------------------------------------------------------- */
void show_word(void)
{
    if (word_ptr && word_len) {
        pf_type (word_ptr, word_len);
        pf_outc(' ');
    }
}

void show_name(p4xt xt)
{
    char *nfa = cfa_to_name(xt);
    if (nfa && (NAMEFLAGS(nfa) & P4xFLAG)) {
        pf_type ((const char *)NAMEPTR(nfa), NAMELEN(nfa));
        pf_space_();
    }
}

void debug_mode(void)
{
    debug_word = 1;
}

/* -------------------------------------------------------------- */
/** SOURCE ( -- c-addr u )
 *  c-addr is the address of, and u is the number of characters in, the input buffer.
 */
FCode (pf_source)
{
    *--SP = (p4cell) source;
    *--SP = (p4cell) length;
}

/* -------------------------------------------------------------- */
/** BASE ( -- a-addr )
 * a-addr is the address of a cell containing the current number-conversion radix {{2...36}}
 */
FCode (pf_base)            
{
    *--SP = (p4cell)&BASE;
}

/* -------------------------------------------------------------- */
/** LATEST ( -- nfa )
 * return the NFA of the latest created word
 */
FCode (pf_latest)            
{
    *--SP = (p4cell) LATEST;
}

/* -------------------------------------------------------------- */
char** name_to_link (const char* p)
{
    return (char **) pf_aligned ((p4cell) (NAMEPTR(p) + NAMELEN(p)) );
}

/** NAME>LFA ( c-addr -- lfa )
 * c-addr is a counted string address of a word name.
 * Return the lfa of this word.
 */
FCode (pf_name_to_lfa)
{
    *SP = (p4cell) name_to_link ((char *) *SP);
}

p4xt name_to_cfa (const char *p)
{
    return LINK_TO_CFA (name_to_link (p));
}

/** NAME>CFA ( c-addr -- cfa )
 * c-addr is a counted string address of a word name.
 * Return the cfa of this word.
 */
FCode (pf_name_to_cfa)
{
    *SP = (p4cell) name_to_cfa ((char *) *SP);
}

char * cfa_to_name (p4xt xt)
{
    /* cfa to lfa */
    char ** cfa;
    p4_Semant *s = (p4_Semant *)xt;
    if (s->magic == P4_SEMANT_MAGIC)
      cfa = name_to_link (s->name);
    else
      cfa = (char**)( xt - 1 );

    /* cfa to lfa
     * scan backward for count byte preceeding name of definition
     * returns pointer to count byte of name field or NULL
     */
    char * p = (char *) cfa;
    unsigned n;

#   define NAME_ALIGN_WIDTH sizeof(p4cell) /* one or two byte */
  /* Skip possible alignment padding: (and ZNAME end-of-string) */
    for (n = 0; *--p == '\0'; n++)
         if (n > NAME_ALIGN_WIDTH)
            return NULL;

  /* Scan for count byte. Note: not reliable even that limits are used. */
    for (n = 0; n < (NAME_SIZE_MAX + NAME_ALIGN_WIDTH); n++, p--)
    {
        /* traditional: search for CHAR of name-area with a hi-bit set
         * and assume that it is the flags/count field for the NAME */
        if ((NAMEFLAGS(p) & P4xFLAG) && ((unsigned)NAMELEN(p) == n))
            return p;
        if (! isprint(*p))
            return NULL;
    }
    return NULL;
}

/* **********************************************************************
 * inner and outer interpreter
 */

/**
 * longjmp following inline
 * - purpose: stop the inner interpreter
 */
FCode (pf_call_stop)
{
    jmp_buf *buf = (jmp_buf *) *IP;
    longjmp (*buf, 1);
}

/**
 * the NEXT call.
 * Run a forth word from within C-code
 * - this is the inner interpreter
 */
void pf_call (p4xt xt)
{
    jmp_buf jump_call;
    p4xt *saved_ip = IP;

    static p4code call_stop = pf_call_stop_;
    p4xt list[3];
    list[0] = xt;
    list[1] = (p4xt) &call_stop;
    list[2] = (p4xt) &jump_call;
    IP = list;

    if (setjmp (jump_call)==0) {
      for (;;) {
        // ip and WP are same: register or not
        if (debug_word)
            show_name(*IP);
        WP = *IP++; (*WP) (); // next
      }
    }
    IP = saved_ip;
}

/* -------------------------------------------------------------- */
/** number to digit ( val -- c )
 * make digit
 */
char pf_number2digit(p4cell n)
{
    if (n < 10)
        return n + '0';
    if (n < 10 + 'Z' - 'A' + 1)
        return n - 10 + 'A';
    else
        return n - (10 + 'Z' - 'A' + 1) + 'a';
}

/** digit to number ( c n* base -- ?ok )
 * Get value of digit c into *n, return flag: valid digit.
 */
int pf_digit2number (char c, p4cell *n, p4cell base)
{
    if (c < '0')
        return P4_FALSE;
    if (c <= '9')
        c -= '0';
    else
    {
        if (c < 'A')
            return P4_FALSE;
        if (c <= 'Z')
            c -= 'A' - ('9' - '0' + 1);
        else
    {
            if (c < 'a')
                return P4_FALSE;
            c -= 'a' - ('9' - '0' + 1);
    }
    }
    if (c >= base)
        return P4_FALSE;
    *n = c;
    return P4_TRUE;
}

/* -------------------------------------------------------------- */
/* search all word lists in the search order for name, return NFA 
 * (we use the id speedup here - the first WLs have each a unique bitmask
 *  in the wl->id. Especially the FORTH wordlist can be present multiple
 *  time - even in being just search via wl->also. With w->id each is just
 *  searched once - atleast for each of the WLs that have gotten an id-bit
 *  which on a 32bit system are 32 WLs - enough for many system setups.
 *  It might be possible to use the old code even here (that walked the
 *  ORDER to see if the next WL is present in an earlier slot) but in a
 *  system with so many vocs it is quite improbable to find duplicates
 *  other than the basic vocs like FORTH in there anyway - so we use this
 *  one that might search a WL twice theoretically. Tell me of occasions
 *  where that is really a problem - in my setups it happens that the ORDER
 *  overflows much before getting duplicates other than the basic wordlists.
 */
char* pf_find (const char *nm, int l)
{
    char upper[256];
    int n;
    char c;
    for ( n = 0; n < l; n++ ) {
        c = nm[n];
        if ( c>='a' && c<='z')
            c -= 32;
        upper[n] = c;
    }
    upper[n] = 0; // zero-terminated string
        /* this thread does contain some upper-case defs 
           AND lower-case input shall match those definitions */
        char *nfa = LATEST;        /* NFA of most recently CREATEd header */
        while (nfa) {
            if (! (NAMEFLAGS(nfa) & P4xSMUDGED) && NAMELEN(nfa) == l) {
                if (!memcmp (nm, NAMEPTR(nfa), l))  break;
                if (!memcmp (upper, NAMEPTR(nfa), l)) break;
            }
            nfa = *name_to_link (nfa);
        }
    return nfa;
}

/** FIND ( name-bstr* -- name-bstr* 0 | name-xt* -1|1 ) [ANS]
 * looks into the current search-order and tries to find
 * the name string as the name of a word. Returns its
 * execution-token or the original-bstring if not found,
 * along with a flag-like value that is zero if nothing
 * could be found. Otherwise it will be 1 (a positive value)
 * if the word had been immediate, -1 otherwise (a negative
 * value).
 */
FCode (pf_find)
{
    char *p = (char *) *SP;

    p = pf_find (p + 1, *p);
    if (p) {
        *SP = (p4cell) name_to_cfa (p);
        *--SP = (NAMEFLAGS(p) & P4xIMMEDIATE) ? 1 : -1;
    } else {
        *--SP = 0;
    }
}

/* -------------------------------------------------------------- */
/** HERE ( -- here* ) [ANS]
 * used with => WORD and many compiling words
 simulate:   : HERE DP @ ;
 */
FCode (pf_here)
{
    *--SP = (p4cell) DP;
}

/** _hold_ ( c -- )
 * insert into pictured numeric output string
 */
void pf_hold (char c)
{
    if (HLD <= DP)
        p4_throw (P4_ON_PICNUM_OVER);
    *--HLD = c;
}

/** HOLD ( char# -- ) [ANS]
 * the old-style forth-formatting system -- this
 * word adds a char to the pictured output string.
 */
FCode (pf_hold)
{
    pf_hold ((char) *SP++);
}

/** PAD ( -- pad* ) [ANS]
 * transient buffer region
 */
FCode (pf_pad)
{
    *--SP = (p4cell) PAD;
}

/* -------------------------------------------------------------- */

/** SIGN ( a# -- ) [ANS]
 * put the sign of the value into the hold-space, this is
 * the forth-style output formatting, see => HOLD
 */
FCode (pf_sign)
{
    if (*SP++ < 0)
        pf_hold ('-');
}

/** <# ( -- ) [ANS]
 * see also => HOLD for old-style forth-formatting words
 * and => PRINTF of the C-style formatting - this word
 * does initialize the pictured numeric output space.
 */
FCode (pf_less_sh)
{
    HLD = PAD;
}

/** # ( n -- n' ) [ANS]
 * see also => HOLD for old-style forth-formatting words
 * and => PRINTF of the C-style formatting - this word
 * divides the argument by => BASE and add it to the
 * picture space - it should be used inside of => <#
 * and => #>
 */
FCode (pf_sh)
{
    p4cell u = *SP;
    p4cell quotient  = u / BASE;
    p4cell remainder = u % BASE;
    *SP = quotient;
    pf_hold (pf_number2digit(remainder));
}

/** #> ( n -- hold-str-ptr hold-str-len ) [ANS]
 * see also => HOLD for old-style forth-formatting words
 * and => PRINTF of the C-style formatting - this word
 * drops the argument and returns the picture space
 * buffer
 */
FCode (pf_sh_greater)
{
    *SP = (p4cell) HLD;
    *--SP = (p4cell) (PAD - HLD);
}

/** #S ( n -- 0 ) [ANS]
 * see also => HOLD for old-style forth-formatting words
 * and => PRINTF of the C-style formatting - this word
 * does repeat the word => # for a number of times, until
 * the argument becomes zero. Hence the result is always
 * null - it should be used inside of => <# and => #>
 */
FCode (pf_sh_s)
{
    do {
        pf_sh_();
    } while (*SP);
}

/* -------------------------------------------------------------- */
void pf_skip_spaces(void)
{
    char *q=source;
    int   n = length;
    int   i = to_in;

    while ( i < n && isascii (q[i]) && isspace (q[i]) )
             i++;
    to_in = i;
}

void pf_parse_word( char delimiter )
{
    char *q=source;
    int   n = length;
    int   i = to_in;

    word_ptr = (char*) q + i;
    word_len = 0;

    /* BL && QUOTED -> before whitespace and after doublequote */
    while ( i < n && q[i]>=' ' && q[i]!=delimiter ) {
        i++;
    }
    word_len = i - to_in;
    /* put the ">IN" pointer just after the delimiter that was found */
    to_in = i+1;
}

// parsed word
char* parsed_word_ptr(void)
{
    return word_ptr;
}

int parsed_word_len(void)
{
    return word_len;
}

/* -------------------------------------------------------------- */
/**
 * tick next word,  and
 * return count byte pointer of name field (to detect immediacy)
 */
char * pf_tick_nfa (void)
{
    register char *p;
    pf_skip_spaces();
    pf_parse_word(' ');
    *DP = 0; /* PARSE-WORD-NOHERE */
    p = pf_find (word_ptr, word_len);
    if (! p)
        p4_throw (P4_ON_UNDEFINED);
    return p;
}

/** "'" ( 'name' -- name-xt* ) [ANS]
 * return the execution token of the following name. This word
 * is _not_ immediate and may not do what you expect in
 * compile-mode. See => ['] and => '> - note that in FIG-forth
 * the word of the same name had returned the PFA (not the CFA)
 * and was immediate/smart, so beware when porting forth-code
 * from FIG-forth to ANSI-forth.
 */
FCode (pf_tick)
{
    *--SP = (p4cell) name_to_cfa (pf_tick_nfa ());
}

/* -------------------------------------------------------------- */
const char * pf_to_number (const char *p, p4cell *n, p4cell *d, p4cell base)
{
    p4cell value = 0;
    int sign = 0;
    if (*p == '-') { p++; n--; sign = 1; }

    for (; *n > 0; p++, --*n) {
        p4cell c;
        if (!pf_digit2number(*p, &c, base))
            break;
        value = value * base + c;
    }
    if ( sign )
       *d = -value;
    else
       *d = value;
    return p;
}

/** >NUMBER ( a str-ptr str-len -- a' str-ptr' str-len) [ANS]
 * try to convert a string into a number, and place
 * that number at a respecting => BASE
 */
FCode (pf_to_number)
{
    SP[1] = (p4cell)
        pf_to_number (
                      (char *) SP[1],
                      (p4cell *) &SP[0],
                      (p4cell *) &SP[2],
                      BASE);
}

/* -------------------------------------------------------------- */
/** CHAR ( 'word' -- char# ) [ANS]
 * return the (ascii-)value of the following word's
 * first character.
 */
FCode (pf_char)
{
    const char *fn = pf_word (' ');
    char len = *fn++;
    if ( len==0 )
        p4_throw (P4_ON_INVALID_NAME);
    *--SP = (p4cell) *fn;
}

/* -------------------------------------------------------------- */
/** COUNT ( string-bstr* -- string-ptr' string-len | some* -- some*' some-len [?] ) [ANS]
 * usually before calling => TYPE
 *
 * (as an unwarranted extension, this word does try to be idempotent).
 */
FCode (pf_count)
{
    /* can not unpack twice - this trick prevents from many common errors */
    if (256 > (p4cell)(SP[0])) goto possibly_idempotent;
    --SP;
    SP[0] = *((*(char **)&(SP[1]))++);
    return;

    /* an idempotent COUNT allows to ease the transition from counted-strings
     * to string-spans:
     c" hello world" count type ( is identical with...)
     s" hello world" count type
     * however: it makes some NULL argument or just illegal argument to be
     * silently accepted that can make debugging programs a pain. Therefore
     * this function has been given some intelligence, with the counter effect
     * of being somewhat undetermined which part gets triggered at runtime.
     */
 possibly_idempotent:
    if (((char**)SP)[1][-1] == (char)(SP[0])) /* idempotent ? */
    { if ((char)(SP[0])) return; } /* only if not null-count ! */
    *--SP = (p4cell)(0); /* makes later functions to copy nothing at all */
}

/* -------------------------------------------------------------- */
/** EXECUTE ( some-xt* -- ??? ) [ANS]
 * run the execution-token on stack - this will usually
 * trap if it was null for some reason
 */
FCode (pf_execute)
{
    pf_call ((p4xt) *SP++);
}

/* -------------------------------------------------------------- */
int pf_find_word(void)
{
    register char *nfa;
    register p4xt xt;

    /* WORD-string is at HERE and at word_ptr / word_len */
    nfa = pf_find (word_ptr, word_len);
    if (! nfa)
        return 0;

    xt = name_to_cfa (nfa);
    if (! STATE || (NAMEFLAGS(nfa) & P4xIMMEDIATE)) {
      pf_call (xt);    /* execute it now */
      pf_Q_stack_();   /* check stack */
    } else {
      FX_XCOMMA (xt);  /* comma token */
    }
    return 1;
}

/* pf_convert_number(void)
 * convert a string to a number using BASE or prefix
 * Prefix are 0x for hexa, 0b for binary, 0o for octal
 *
 */
int pf_convert_number(void)
{
    /* WORD-string is at HERE and at word_ptr / word_len */
    const char *p = word_ptr;
    p4cell      n = word_len;

    p4cell base = 0;
    int sign = 0;
    p4cell value = 0;

    if (*p == '-') {
        p++; n--; sign = 1;
    }

    if( n > 2 && *p == '0' )
    {
        switch(*(p+1))
        {
         case 'x':
         case 'X':
             if (BASE <= 10+'X'-'A') {
                 base = 16; p+=2; n-=2;
             }
             break;
         case 'o':
         case 'O':
             if (BASE <= 10+'O'-'A') {
                 base = 8; p+=2; n-=2;
             }
             break;
         case 'b':
         case 'B':
             if (BASE <= 10+'B'-'A') {
                 base = 2; p+=2; n-=2;
             }
             break;
        }
    }

    if (base == 0)
        base = BASE;

    for (; n > 0; p++, --n)
    {
        p4cell c;
        if (!pf_digit2number(*p, &c, base))
            break;
        value = value * base + c;
    }

    if (n != 0)
        return 0;
    if (sign)
        value = -value;

    if (STATE)
    {
    FX_COMPILE (pf_literal);
        FX_SCOMMA(value);
    }else{
    *--SP = value;
    }
    return 1;
}

/* -------------------------------------------------------------- */
/** "." ( value# -- | value* -- [?] | value -- [??] ) [ANS]
 * print the numerical value to stdout - uses => BASE
 */
FCode (pf_dot)
{
    char sign=' ';
    pf_less_sh_();
    pf_hold (' ');

    if (*SP < 0) {
        sign = '-';
        *SP = -(*SP);
    }

    pf_sh_s_();

    if (sign == '-' )
        pf_hold ('-');

    pf_sh_greater_();
    pf_type_();
}

/** .R ( value# precision# -- | value precision# -- [??] ) [ANS]
 * print with precision - that is to fill
 * a field of the give prec-with with
 * right-aligned number from the converted value
 */
FCode (pf_dot_r)
{
    char sign=' ';
    p4cell w = *SP++;

    pf_less_sh_();

    if (*SP < 0) {
        sign = '-';
        *SP = -(*SP);
    }

    pf_sh_s_();

    if (sign == '-' )
        pf_hold ('-');

    pf_sh_greater_();
    pf_emits (w - *SP, ' ');
    pf_type_();
}

/* -------------------------------------------------------------- */
/** "PARSE,\""  ( "chars<">" -- ) [HIDDEN]
 *  Store a quote-delimited string in data space as a counted
 *  string.
 : ," [CHAR] " PARSE  STRING, ; IMMEDIATE
 *
 * implemented here as
 : PARSE," [CHAR] " PARSE, ; IMMEDIATE
 */
FCode (pf_parse_comma_quote)
{
    pf_parse_word('"');
    const char *s = word_ptr;    
    int len   = word_len; 
    *DP++ = len;                /* store count byte */
    while (--len >= 0)          /* store string */
        *DP++ = *s++;
    pf_align_();
}

/** '((.\"))' ( -- ) [HIDDEN] skipstring
 * compiled by => ." string"
 */
FCode (pf_dot_quote_execution)
{
    register char *p = (char *) IP;
    pf_type ((const char *)p + 1, *p);
    FX_SKIP_STRING;
}

/** '.\"' ( [string<">] -- ) [ANS]
 * print the string to stdout
 */
FCode (pf_dot_quote)
{
    if (STATE) {
        FX_COMPILE (pf_dot_quote);
        pf_parse_comma_quote_();
    } else {
//        pf_skip_spaces();
//        to_in++;    // skip only one space
        pf_parse_word('"');
        pf_type ((const char *)word_ptr, word_len);
    }
}
P4COMPILE (pf_dot_quote, pf_dot_quote_execution, P4_SKIPS_STRING);

/** '((C"))' ( -- string-bstr* ) [HIDDEN]
 * execution compiled by => C" string"
 */
FCode (pf_c_quote_execution)
{
    register char *p = (char *) IP;
    *--SP = (p4cell) p;
    FX_SKIP_STRING;
}

/** 'C"' ( [string<">] -- string-bstr* ) [ANS]
 * in compiling mode place the following string in the current
 * word and return the address of the counted string on execution.
 * (in exec-mode use a => POCKET and leave the bstring-address of it),
 * see => S" string" and the non-portable => " string"
 */
FCode (pf_c_quote)
{
    if (STATE)
    {
        FX_COMPILE (pf_c_quote);
    pf_parse_comma_quote_();
    }else{
        register char *p;
        register p4cell n;
        pf_parse_word('"');
        p = PAD;
    n = word_len;
        *p++ = n;
        memcpy (p, word_ptr, n);
        *--SP = (p4cell)PAD;
    }
}
P4COMPILE (pf_c_quote, pf_c_quote_execution, P4_SKIPS_STRING);

/** '((S"))' ( -- string-ptr string-len ) [HIDDEN]
 * execution compiled by => S"
 */
FCode (pf_s_quote_execution)
{
    register char *p = (char *) IP;
    SP -= 2;
    SP[0] = *p;
    SP[1] = (p4cell) (p + 1);
    FX_SKIP_STRING;
}

/** 'S"' ( [string<">] -- string-ptr string-len) [ANS]
 * if compiling then place the string into the currently
 * compiled word and on execution the string pops up
 * again as a double-cell value yielding the string's address
 * and length. To be most portable this is the word to be
 * best being used. Compare with =>'C"' and non-portable => "
 */
FCode (pf_s_quote)
{
    if (STATE)
    {
        FX_COMPILE (pf_s_quote);
        pf_parse_comma_quote_();
    }else{
        register char *p;
        register p4cell n;
        pf_parse_word('"');
        p = PAD;
    n = word_len;
        *p++ = n;
        memcpy (p, word_ptr, n);
        *--SP = (p4cell)p;
        *--SP = n;
    }
}
P4COMPILE (pf_s_quote, pf_s_quote_execution, P4_SKIPS_STRING);

/* -------------------------------------------------------------- */
/** "\\" ( [comment<eol>] -- ) [ANS]
 * eat everything up to the next end-of-line so that it is
 * getting ignored by the interpreter.
 */
FCode (pf_backslash)
{
        to_in = length;
}

/** "("  ( 'comment<closeparen>' -- ) [ANS]
 * eat everything up to the next closing paren - treat it
 * as a comment.
 */
FCode (pf_paren)
{
        pf_parse_word(')');
}

/** ".(" ( 'comment<closeparen>' -- )
 * Parse and display ccc delimited by )
 * .( is immediate
 */
FCode (pf_dot_paren)
{
        pf_parse_word(')');
        pf_type ((const char *)word_ptr, word_len);
}

/* -------------------------------------------------------------- */
/* >BODY is known to work on both DOES-style and VAR-style words
 * and it will even return the thread-local address of remote-style words
 * (DOES-style words are <BUILDS CREATE and DEFER in ans-forth-mode)
 */
p4cell * cfa_to_body (p4xt xt)
{
    if (! xt) return P4_TO_BODY (xt);

    if (*xt == pf_create_RT_ ||
             *xt == pf_does_RT_ || 
             *xt == pf_defer_RT_) {
        return P4_TO_DOES_BODY(xt); 
    } else { /* it's not particularly right to let primitives return a body... */
             /* but otherwise we would have to if-check all known var-RTs ... */
        return P4_TO_BODY(xt);
    }
}

/** >BODY ( some-xt* -- some-body* ) [ANS]
 * adjust the execution-token (ie. the CFA) to point
 * to the parameter field (ie. the PFA) of a word.
 * this is not a constant operation - most words have their
 * parameters at "1 CELLS +" but CREATE/DOES-words have the
 * parameters at "2 CELLS +" and ROM/USER words go indirect
 * with a rom'ed offset i.e. "CELL + @ UP +"
 */
FCode (pf_to_body)
{
    *SP = (p4cell) cfa_to_body ((p4xt) *SP);
}

/* -------------------------------------------------------------- */
void pf_load_words (const p4Word wl[])
{
  const p4Word *w = wl;
  while ( w ) {
    /* the C-name is really type-byte + count-byte away */
    char type = *w->name;

    word_ptr = ((char*)(w->name+2));
    word_len = -1;

    switch (type) {
    case 'X': // immediate smart-word (semant)
        p4_Semant* semant = (p4_Semant*)(void*)(w->ptr);
        p4_header_in();
        FX_SCOMMA ( semant->comp );
        if (! (semant ->name))
            semant ->name = (char*)( word_ptr-1 ); 
        /* discard const */
        /* BEWARE: the arg' name must come from a wordset entry to
           be both static and have a byte in front that could be 
           a maxlen
        */
        NAMEFLAGS(LATEST) |= P4xIMMEDIATE;
        break;
    case 'r': // creates a word with special runtime
        p4_Runtime* runtime  = ((p4_Runtime *) (w->ptr));
        p4_header_in();
        FX_SCOMMA ( runtime->comp );
        break;
    case 'p': // ordinary primitive
        *--SP = (p4cell)(w->ptr);
        p4_header_in();   /* the p4code directly */
        FX_SCOMMA ( *SP ); 
        ((*(p4cell **)&(SP))++);
        break;
    case 'P': // immediate primitive
        *--SP = (p4cell)(w->ptr);
        p4_header_in();   /* the p4code directly */
        FX_SCOMMA ( *SP ); 
        ((*(p4cell **)&(SP))++);
        NAMEFLAGS(LATEST) |= P4xIMMEDIATE;
        break;
    case 'c': // CONSTANT
        *--SP = (p4cell)(w->ptr);
        pf_constant_();
        break;
    case 'E': // End of words list
        return;
    default:
        pf_outf("\nERROR: unknown typecode for loadlist entry "
              "0x%x -> \"%s\"", 
              type, word_ptr);
    } /*switch*/
    w++;
  } /* while ( w ) */

}

/* -------------------------------------------------------------- */
/**
 * make a new dictionary entry in the word list identified by wid 
 *                   ( TODO: delete the externs in other code portions)
 * This function is really ifdef'd a lot because every implementation
 * needs to be (a) fast because it is used heavily when loading a forth
 * script and (b) robust to bad names like non-ascii characters and (c)
 * each variant has restrictions on header field alignments.
 * 
 */
void name_to_caps(char *dest, const char *src, int len)
{
    int i;
    char c;
    for ( i=0; i<len; i++ ) {
        c = *src++;
        if ( c>='a' && c<='z')
            c -= 32;
        *dest++ = c;
    }
}

char* p4_header_comma (const char *name, int len)
{
    char *last = LATEST;
    /* move exception handling to the end of this word - esp. nametoolong */
    if (len == 0)
        p4_throw (P4_ON_ZERO_NAME);
    
#   define CHAR_SIZE_MAX      ((1 << CHAR_BIT)-1)
    if (len > NAME_SIZE_MAX || len > CHAR_SIZE_MAX)
    {
        pf_outf("\nERROR: name too long '%.*s'", len, name);
        p4_throw (P4_ON_NAME_TOO_LONG);
    }

    if (pf_find(name, len))
        pf_outf ("\n\"%.*s\" is redefined ", len, name);

    /* and now, do the p4_string_comma ... */
# if defined PF_WITH_FFA
    /* for the FFA style we have to insert a flag byte before the 
     * string that might be HERE via a WORD call. However that makes
     * the string to move UP usually - so we have to compute the overall 
     * size of the namefield first and its gaps, then move it */ 
    DP += 2; DP += len; pf_align_(); 
    name_to_caps(DP-len, name, len);
    LATEST = DP-len -1;      /* point to count-byte before the name */
    *LATEST = len;           /* set the count-byte */
    LATEST[-1] = P4xFLAG;    /* set the flag-byte before the count-byte */
# else
    /* traditional way - avoid copying if using WORD. Just look for the
     * only if() in this code which will skip over the memcpy() call if
     * WORD $HEADER, was called. At the same time we do not look for any
     * overlaps - when memcpy runs lower-to-upper address then this is
     * okay with strings shortened at HERE - but there *are* rare cases 
     * that this could fail. That's the responsibility of the user code
     * to avoid this by copying into a scratch pad first. Easy I'd say.
     */
    LATEST = DP++;
    if (name != DP)
       name_to_caps(DP, name, len);
    *LATEST = len;
    *LATEST |= P4xFLAG;
    DP += len;
    pf_align_();
# endif
    FX_PCOMMA (last); /* create the link field... */
    return LATEST;
}

/* -------------------------------------------------------------- */
char* p4_header_in (void)
{
    /* quick path for wordset-loader: */
    if (word_len == -1) {
      word_len = strlen ((char*) word_ptr);
    } else {
      pf_skip_spaces();
      pf_parse_word(' ');
    }
    *DP = 0; /* PARSE-WORD-NOHERE */
    char *h = p4_header_comma (word_ptr, word_len);
    return h;
}

/* -------------------------------------------------------------- */
/** WORD ( delimiter-char# -- here* ) [ANS]
 * read the next => SOURCE section (thereby moving => >IN ) up
 * to the point reaching $delimiter-char - the text is placed
 * at => HERE - where you will find a counted string. You may
 * want to use => PARSE instead.
 */
char* pf_word ( char del )
{
    char *here = (char *)DP;
    char *p;
    int   n;
    pf_skip_spaces();
    pf_parse_word(del);
    p = (char *)word_ptr;
    *here++ = (char)word_len;
    for ( n = word_len; n>0; n-- )
        *here++ = *p++;
    *here = 0; // zero-terminated string
    return (char *)DP;
}

/* same as pf_word but convert the word to capital letters if any
*/
char* cap_word ( char del )
{
    char *here = (char *)DP;
    char *p;
    int   n;
    char  c;
    pf_skip_spaces();
    pf_parse_word(del);
    p = (char *)word_ptr;
    *here++ = (char)word_len;
    for ( n = word_len; n>0; n-- ) {
        c = *p++;
        if ( c>='a' && c<='z')
            c -= 32;
        *here++ = c;
    }
    *here = 0; // zero-terminated string
    return (char *)DP;
}

/* -------------------------------------------------------------- */
char* pf_string ( void )
{
    char *here = (char *)DP;
    char *str = here;
    int   n;
    char *p = (char *)word_ptr;
    *here++ = (char)word_len;
    for ( n = word_len; n>0; n-- )
        *here++ = *p++;
    *here++ = 0; // zero-terminated string
    DP = here;
    return str;
}

/** ( --- addr len )
 */
void pf_convert_string(void)
{
    if (STATE)
    {
        pf_parse_comma_quote_();
        pf_count_();
    }else{
        char *cs = pf_string();
        *--SP = (p4cell)NAMEPTR(cs);
        *--SP = (p4cell)NAMELEN(cs);
    }
}

/* -------------------------------------------------------------- */
#if defined PF_WITH_FLOATING

int pf_convert_float(void)
{
    p4fcell f;
    /* scanned word sits at PFE.word. (not at HERE) */
    if ( BASE != 10 )
        return 0; /* quick path */

    /* WORD-string is at HERE */
    if (! pf_to_float (word_ptr, word_len, &f))
        return 0; /* quick path */
    *--FP = f;
    return 1;
}
#endif

/* -------------------------------------------------------------- */
/**
 * the => INTERPRET as called by the outer interpreter
 */
void pf_interpret(char *buf, int len, int n)
{
    source = buf;
    length = len;
    to_in = 0;
    while( to_in < length ) {
    /* the parsed string is in word_ptr / word_len,
     * and by setting the HERE-string to length null, THROW
     * will not try to report it but instead it prints PFE.word.
     */
        pf_skip_spaces();
        if ( *(source + to_in) == '"' ) {
            to_in++;
            pf_parse_word('"');
            pf_convert_string();
            continue;
        }
        pf_parse_word(' ');
        *DP = 0; /* PARSE-WORD-NOHERE */
        if (word_len>0) {
          if (pf_find_word())
            continue;
          if (pf_convert_number())
            continue;
#if defined PF_WITH_FLOATING
          if (pf_convert_float())
            continue;
#endif
          if (n>0)
            printf( "\nLine %d: %s", n, buf );
          p4_throw (P4_ON_UNDEFINED);
        }
    }
}

/* -------------------------------------------------------------- */
void pf_include(const char *name, int len)
{
    char buffer[256];
    int line=1;
//printf("include %s\n",name);
    FILE *fh = fopen( name, "r" );
    if( fh != NULL ) {
        while( fgets( buffer, 255, fh ) != NULL ) {
             pf_interpret(buffer, strlen(buffer),line++);
        }
        fclose( fh );
    } else {
        printf( "ERROR: file %s not found.\n", name );
    }
}

/** INCLUDE ( "filename" -- ??? ) [FTH]
 * load the specified file, see also => LOAD" filename"
 */
FCode (pf_include)
{
    const char *fn = pf_word (' ');
    char len = *fn++;
    pf_include( fn, len );
}

/** INCLUDED ( name-ptr name-len -- ) [ANS]
 * open the named file and then => INCLUDE-FILE
 * see also the interactive => INCLUDE
 */
FCode (pf_included)
{
    const char *fn = (const char *) SP[1];    /* c-addr, name */
    int  len = SP[0];        /* length of name */
    SP += 2;
    pf_include( fn, len );
}

/* -------------------------------------------------------------- */
/*

<# # #>  #S  >IN  '  (
BASE CONVERT >NUMBER
FIND
HERE  HOLD PAD  SIGN  
. .(
>BODY

not implemented
-TRAILING
DECIMAL HEX
DEFINITIONS  
FORGET  FORTH  
U.
#TIB TIB  WORD 

not here
U.
ABORT QUIT

Forth200x
This standard removes six words that were marked 'obsolescent' in the ANS Forth '94 document. These are:
6.2.0060    #TIB        6.2.1390    EXPECT       6.2.2240    SPAN
6.2.0970    CONVERT     6.2.2040    QUERY        6.2.2290    TIB

Words affected:
#TIB, CONVERT, EXPECT, QUERY, SPAN, TIB, WORD.
Reason:
Obsolescent words have been removed.
Impact:
WORD is no longer required to leave a space at the end of the returned string.
It is recommended that, should the obsolete words be included, they have the behaviour described in
Forth 94. The names should not be reused for other purposes.
Transition/Conversion:
The functions of TIB and #TIB have been superseded by SOURCE.
The function of CONVERT has been superseded by >NUMBER.
The functions of EXPECT and SPAN have been superseded by ACCEPT.
The function of QUERY may be performed with ACCEPT and EVALUATE.
*/

WORDS (interpret) =
{
    P4_FXco ("BASE",         pf_base),
    P4_FXco ("SOURCE",       pf_source),
    P4_FXco ("LATEST",       pf_latest),
    P4_FXco ("SIGN",         pf_sign),
    P4_FXco ("<#",           pf_less_sh),
    P4_FXco ("#",            pf_sh),
    P4_FXco ("#>",           pf_sh_greater),
    P4_FXco ("#S",           pf_sh_s),
    P4_FXco ("'",            pf_tick),
    P4_FXco ("NAME>CFA",     pf_name_to_cfa),
    P4_FXco ("NAME>LFA",     pf_name_to_lfa),
    P4_FXco (">BODY",        pf_to_body),
    P4_FXco (">NUMBER",      pf_to_number),
    P4_FXco ("CHAR",         pf_char),
    P4_FXco ("COUNT",        pf_count),
    P4_FXco ("FIND",         pf_find),
    P4_FXco ("EXECUTE",      pf_execute),
    P4_FXco ("HERE",         pf_here),
    P4_FXco ("HOLD",         pf_hold),
    P4_FXco ("PAD",          pf_pad),

    P4_FXco (".",            pf_dot),
    P4_SXco (".\"",          pf_dot_quote),
    P4_FXco (".R",           pf_dot_r),
    P4_SXco ("C\"",          pf_c_quote),
    P4_SXco ("S\"",          pf_s_quote),
    P4_IXco ("\\",           pf_backslash),
    P4_IXco ("(",            pf_paren),
    P4_IXco (".(",           pf_dot_paren),
    P4_FXco ("INCLUDE",      pf_include),
    P4_FXco ("INCLUDED",     pf_included),
    P4_END
};

