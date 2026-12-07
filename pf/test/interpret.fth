\ PF unit tests
include test/tester.fth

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

