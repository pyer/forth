\ PF unit tests
include test/tester.fth

\ helpers
variable tmp 16 allot

: check_?dup ( -- flag )
  1 ?dup 1 = swap 1 = and
  0 ?dup 0 = and ;

." Testing core words"
Test{

S" test 0          " 0 0= check
S" test 1          " 1 1- 0= check
S" test 2          " 2 1- 1 = check
S" test 3          " 3 1 2 + = check
false tmp !
S" test !          " true tmp ! tmp @ check
S" test *          " 6 7 * 42 = check
S" test +          " 6 7 + 13 = check
6 tmp !
S" test +!         " 7 tmp +! tmp @ 13 = check
S" test -          " 42 dup - 0= check
S" test /          " 42 6 / 7 = check
S" test /MOD       " 44 6 /MOD 7 = swap 2 = and check
S" test 0<         " -1 0<  check
S" test 0=         "  0 0=  check
S" test 0<>        "  1 0<> check
S" test 0>         "  1 0>  check
S" test 1+         "  -1 1+ 0= check
S" test 1-         "   1 1- 0= check
S" test 2+         "  -2 2+ 0= check
S" test 2-         "   2 2- 0= check
S" test 2*         "   21 2* 42 = check
S" test 2/         "   42 2/ 21 = check
S" test <          " -1 0 <  check
S" test =          "  0 0 =  check
S" test <>         "  1 0 <> check
S" test >          "  1 0 >  check
S" test ?DUP       " check_?dup check
false tmp !
S" test @          " true tmp ! tmp @ check
S" test ABS        " -1 abs 1 = check
S" test AND        "  true false and false = check
0 tmp ! 42 tmp C!
S" test C!         " tmp @ 42 = check
S" test C@         " tmp C@ 42 = check

(  CELL+        p4_cell_plus)
(  CELLS        p4_cells)
(  CHAR+        p4_char_plus)
(  CHARS        p4_chars)

S" test DEPTH      " depth tmp ! 0 0 0 depth tmp @ - tmp ! drop drop drop tmp @ 3 = check
S" test DROP       " true false drop check
S" test DUP        " tmp @ dup = check
S" test FILL       " tmp 2 0 fill tmp @ 0= check
S" test INVERT     " -1 invert 0= check
S" test MAX        " 7 6 max 7 = check
S" test MIN        " 7 6 min 6 = check
S" test MOD        " 44 6 MOD 2 = check
S" test NEGATE     " -1 negate 1 = check
S" test NOT        " -1 invert 0= check
S" test OR         " true false or true = check
S" test OVER       " 3 2 1 over 2 = tmp ! drop drop drop tmp @ check
S" test PICK       " 3 2 1 2 pick 3 = tmp ! drop drop drop tmp @ check 
S" test ROLL       " 3 2 1 2 roll 3 = tmp ! drop drop tmp @ check
S" test ROT        " 3 2 1 rot 3 = tmp ! drop drop tmp @ check
S" test SWAP       " 0 1 swap 0= swap drop check
S" test XOR        " 0x55 0xAA xor 0xFF = check
}Test
cr

." Testing core extension words"
Test{

0x1FFFF tmp !
S" test ERASE    " tmp 2 erase tmp @ 0x10000 = check
S" test FALSE    " false 0=  check
S" test TRUE     " true -1 = check
S" test NIP      " true 1 2 nip 2 = and check
S" test TUCK     " 1 0 tuck drop drop 0= check
S" test WITHIN   " 1 2 3 within check

}Test
cr

." Testing interpreter words"
Test{

base @ PAD ! ( PAD is used as a temporary variable )
S" test BASE       " base @ 10 = check
S" test DECIMAL    " base @ PAD ! decimal base @ PAD @ base ! 10 = check
S" test EXECUTE    " ' true execute check
S" test HEX        " base @ PAD ! hex     base @ PAD @ base ! 16 = check

    ( "SOURCE",       pf_source)
    ( "SIGN",         pf_sign)
    ( "<#",           pf_less_sh)
    ( "#",            pf_sh)
    ( "#>",           pf_sh_greater)
    ( "#S",           pf_sh_s)
    ( ">NUMBER",      pf_to_number)
: dummy 42 ;
S" test '          " ' dummy execute 42 = check
S" test LATEST     " ' dummy latest name>cfa = check

create foo
S" test HERE       " ' foo >body here = check
S" test >BODY      " ' foo >body here = check
S" test NAME>CFA   " ' foo latest name>cfa = check
create bar
S" test NAME>LFA   " ' foo latest name>lfa @ name>cfa = check

S" test CHAR       " CHAR B 66 = check
S" test COUNT      " HERE 1 c, 66 c, COUNT 1 = swap C@ 66 = AND check

HERE 4 C, CHAR C C, CHAR H C, CHAR A C, CHAR R C, CONSTANT STRING1
S" test FIND standard word  " STRING1 find -1 = swap ' CHAR = AND check
HERE 1 C, CHAR [ C, CONSTANT STRING2
IMMEDIATE \ Set the last created word STRING2 immediate
S" test FIND immediate word " STRING2 find  1 = swap ' [ = AND check
HERE 3 C, CHAR N C, CHAR O C, CHAR P C, CONSTANT STRING3
S" test FIND undefined word " STRING3 find  0 = swap STRING3 = AND check

}Test
cr

    ( "HOLD",         pf_hold)
    ( "PAD",          pf_pad)

    ( ".",            pf_dot)
    ( ".\"",          pf_dot_quote)
    ( ".R",           pf_dot_r)
    ( "C\"",          pf_c_quote)
    ( "S\"",          pf_s_quote)
    ( "\\",           pf_backslash)
    ( "(",            pf_paren)
    ( ".(",           pf_dot_paren)
    ( "INCLUDE",      pf_include)
    ( "INCLUDED",     pf_included)

." Testing compiler words"
Test{

DECIMAL
: four [ 2 2 + ] literal ;
S" test LITERAL    " four 4 = check
S" test binary     " 0b10000 16 = check
S" test hexa       " 0x10    16 = check
S" test octal      " 0o20    16 = check

: ENDIF POSTPONE THEN ; IMMEDIATE
: test-endif IF 1 ELSE 0 ENDIF ;
S" test POSTPONE 1 " true test-endif check

: state@-now ( -- f ) state @ ; immediate
: state@     ( -- f ) POSTPONE state@-now ;
S" test POSTPONE 2 " state@ state @ = check

: POSTPONE-S" postpone S" ; immediate
: xyz POSTPONE-S" XYZ" ;
S" test POSTPONE 3 " xyz swap drop 3 = check 
\ S" test POSTPONE 4 "  xyz "xyz" compare 0= check 

: POSTPONE-['] POSTPONE ['] ; immediate
: TICK123 123 ;
: PTICK POSTPONE-['] TICK123 ; immediate
S" test POSTPONE [']      " PTICK EXECUTE 123 = check 

: POSTPONE-[CHAR] postpone [char] ; immediate
S" test POSTPONE [char] 1 " POSTPONE-[CHAR] * 42 = check 
S" test POSTPONE [char] 2 " POSTPONE-[CHAR] Hello 72 = check 

( Be sure factorial uses RECURSE )
S" test RECURSE    " 4 factorial 24 = check

}Test

