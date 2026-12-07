\ PF unit tests
include test/tester.fth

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

