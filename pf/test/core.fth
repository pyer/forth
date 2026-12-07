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

