/** 
 * -- Process command line, get memory and start up.
 * 
 *  Copyright (C) Tektronix, Inc. 1999 - 2001.
 *  Copyright (C) 2005 - 2008 Guido U. Draheim <guidod@gmx.de>
 *
 *  @see     GNU LGPL
 *  @author  Guido U. Draheim            (modified by $Author: guidod $)
 *  @version $Revision: 1.3 $
 *     (modified $Date: 2008-04-20 04:46:30 $)
 *
 *  @description
 *  Process command line, get memory and start up the interpret loop of PFE
 */
#include "config.h"

#include <ctype.h>
#include <errno.h>
#include <locale.h>
#include <setjmp.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "const.h"
#include "macro.h"

#include "compiler.h"
#include "exception.h"
#include "interpret.h"
#include "terminal.h"

#if defined PF_WITH_FLOATING
  #include "floating.h"
#endif

/************************************************************************/
const char* pf_version_string(void);
void pf_init_signals (void);

/************************************************************************/

static char memory[TOTAL_SIZE]; /* BSS */

jmp_buf jump_loop;    /* BYE and ABORT do a THROW which longjmp() */
                      /* here thus C-stack gets cleaned up too */

/************************************************************************/
/* dictionary */
char* dict;
char* dictlimit;
char* DP;           /* actual top of the dictionary */

p4cell* stack;      /*  data stack */
p4cell* S0;
p4cell* SP;         /* the stack pointer */

p4xt**  rstack;     /*  return stack */
p4xt**  R0;
p4xt**  RP;         /* the return stack pointer */

char *LATEST;     /* NFA of most recently CREATEd header */

p4cell STATE;       /* interpreting (0) or compiling (-1) */
p4cell BASE;        /* of number i/o conversion */

/************************************************************************/
/**
 * helper routine to allocate a portion of the dictionary
 * especially for some stack-areas of the forth system
 * ... just decreases dictlimit, returns 0 if impossible.
 */
void* p4_dict_allocate (int items, int size, int align, void** lower, void** upper)
{
    register char* memtop = dictlimit;
    if (! align) align = sizeof(p4cell);
    memtop =(char*)( ((p4cell)memtop) &~ ((p4cell)(align) -1) );
    if (upper) *upper = memtop;
    memtop -= items * size;
    if (lower) *lower = memtop;
    if (upper) dictlimit = memtop; /* always save if upper-ref given */
    if (memtop < DP + 256) return 0; /* error condition */
    return (dictlimit = memtop);
}
/************************************************************************/

extern WORDS(compiler);
extern WORDS(core);
extern WORDS(exception);
extern WORDS(facility);
extern WORDS(file);
#if defined PF_WITH_FLOATING
extern WORDS(floating);
#endif
extern WORDS(interpret);
extern WORDS(shell);
extern WORDS(signals);
extern WORDS(string);
extern WORDS(terminal);
extern WORDS(tools);

/************************************************************************/
/**
 */
void pf_init_system() /* main_init */
{
    long int total_size = TOTAL_SIZE;
    long int stack_size = (TOTAL_SIZE / 32 + 256)  / sizeof(p4cell); 
    long int ret_stack_size = (TOTAL_SIZE / 64 + 256) / sizeof(p4cell);
#if defined PF_WITH_FLOATING
    long int float_stack_size = (TOTAL_SIZE / 32) / sizeof(p4fcell);
#endif

    /* _______________ dictionary block __________________ */

    dict = calloc (1, (size_t) total_size);
    if (dict == NULL) {
        printf("[%p] FAILED to alloc any base memory (len %lu): %s\n",
              memory, total_size, strerror(errno));
        puts ("ERROR: out of memory");
        exit(6);
    }

    /* ________________ initialize dictionary _____________ */

    dictlimit = dict + total_size;

    p4_dict_allocate (ret_stack_size, sizeof(p4xt*),
                      sizeof(p4cell),
                      (void**) & rstack, (void**) &R0);
    p4_dict_allocate (stack_size, sizeof(p4cell),
                      sizeof(p4cell),
                      (void**) & stack,  (void**) &S0);
#if defined PF_WITH_FLOATING
    p4_dict_allocate (float_stack_size, sizeof(p4fcell),
                      sizeof(p4fcell),
                      (void**) &fstack,  (void**) &F0);
#endif

    if (dictlimit < dict + MIN_PAD + MIN_HOLD + 0x4000) {
        puts ("ERROR: impossible memory map");
        free(dict);
        exit(3);
    }

    /* -------- cold boot stage ------- */
    BASE = 10;
    /* Wipe the dictionary */
    memset (dict, 0, (dictlimit - dict));
    DP = dict;
    /* Init stack */
    SP = S0;
    /* Load primitive words */
    pf_load_words (core_WORDS);
    pf_load_words(compiler_WORDS);
    pf_load_words(interpret_WORDS);
    pf_load_words(file_WORDS);
    pf_load_words(terminal_WORDS);
    pf_load_words(shell_WORDS);
    pf_load_words(exception_WORDS);
#if defined PF_WITH_FLOATING
    FP = F0;
    precision = 6;
    pf_load_words(floating_WORDS);
#endif
    pf_load_words(signals_WORDS);
    pf_load_words(string_WORDS);
    pf_load_words(tools_WORDS);
    pf_load_words(facility_WORDS);

    /* -------- warm boot stage ------- */
    CSP = (p4cell*) RP;        /* come_back marker */
    RP = R0;                   /* return stack to its bottom */
    STATE = P4_FALSE;          /* interpreting now */
}

void help_opt(char *progname)
{
    printf("Usage: %s [OPTION] [script file]\n", progname);
    puts("   -d       : debug, trace words");
    puts("   -e word  : execute word");
    puts("   -i file  : include file");
    printf("   -s       : skip boot file '%s'\n", PF_BOOT_FILE);
    puts("   -v       : print version");
    puts("   -h       : print this help");
}
 
/************************************************************************/
/* Here's main()                                                        */
/************************************************************************/
int main (int argc, char** argv)
{
    char buffer[256];
    char *option = NULL;
    char *exec_word = NULL;
    char *include = NULL;
    char *load = NULL;
    bool boot_file = true;
    bool debug = false;

    int index = 1;
  
    while (index<argc) {
      option = argv[index];
      if (option[0] == '-') {
        switch (option[1]) {
        case '-':
            break;
        case 'd':
            debug = true;
            break;
        case 'e':
            index++;
            exec_word = argv[index];
            break;
        case 'i':
            index++;
            include = argv[index];
            break;
        case 's':
            boot_file = false;
            break;
        case 'v':
            puts(pf_version_string());
            return 0;
        case 'h':
            help_opt(argv[0]);
            return 0;
        default: /* '?' */
            help_opt(argv[0]);
            return 1;
        }
      } else {
        // file name to load
        load = option;
      }
      index++;
    }

    /* boot stages */
    setlocale (LC_ALL, "C");
    pf_init_terminal();
    pf_init_signals();
    pf_init_system();

    switch (setjmp (jump_loop)) {
    /* classify unhandled throw codes */
    case 'A': /* do abort */
        SP = S0;             /* stacks */
#if defined PF_WITH_FLOATING
        FP = F0;
        precision = 6;
#endif
        STATE = P4_FALSE;    /* force return to interpreter */
        break;
    case 'X': /* do quit */
        pf_cr_();
        pf_cleanup_terminal();
        free(dict);
        return 0;
    case 0: /* manage options */
        if ( boot_file )
          pf_include((const char *)PF_BOOT_FILE, strlen(PF_BOOT_FILE) );
        if ( include )
          pf_include(include, strlen(include));
        if ( debug )
          debug_mode();
        if ( load )
          pf_include(load, strlen(load));
        if ( exec_word )
          pf_interpret(exec_word, strlen(exec_word), 0);

        if ( load || exec_word ) {
            pf_longjmp_exit ();
        }
        break;
    default: /* same as quit */
        pf_cr_();
        pf_cleanup_terminal();
        free(dict);
        return 0;
    }

    for (;;) {
            if (isatty (STDIN_FILENO))
                pf_outs (" ok\n");
            int len = pf_accept (buffer, 255);
            pf_interpret(buffer, len, 0);
            pf_Q_stack_();
    }
}
