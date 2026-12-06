include test/tester.fth

\ helpers
variable tmp 16 allot
: expected tmp count ;

." Testing string words"
\ BLANK
Test{
tmp 8 erase
tmp 5 blank 4 tmp C!
S" test BLANK    " "    "  expected COMPARE  0= check
S" not blank     " "     " expected COMPARE 1 = check

\ CMOVE
tmp 8 erase
C" xyz" tmp 0 CMOVE
S" test CMOVE 0 char " tmp @ 0= check
C" abcdefg" tmp 8 CMOVE
S" test CMOVE        " "abcdefg" expected COMPARE 0= check

\ CMOVE>
tmp 8 erase
C" xyz" tmp 0 CMOVE>
S" test CMOVE> 0 char" tmp @ 0= check
C" abcdefg" tmp 8 CMOVE>
S" test CMOVE>       " "abcdefg" expected COMPARE 0= check

\ MOVE
tmp 8 erase
C" xyz" tmp 0 MOVE
S" test MOVE 0 char  " tmp @ 0= check
C" abcdefg" tmp 8 MOVE
S" test MOVE         " "abcdefg" expected COMPARE 0= check

\ COMPARE
tmp 8 erase
tmp 5 blank 4 tmp C!
C" abcdefg" tmp 8 cmove
S" same              " "abcdefg"     expected COMPARE   0= check
S" shorter           " "abcd"        expected COMPARE -1 = check
S" longer            " "abcdefghijk" expected COMPARE  1 = check
S" below             " "12345678"    expected COMPARE -1 = check
S" below and short   " "123456"      expected COMPARE -1 = check
S" below and long    " "0123456789"  expected COMPARE -1 = check
S" above             " "hijklmno"    expected COMPARE  1 = check
S" above and short   " "hijkl"       expected COMPARE  1 = check
S" above and long    " "hijklmnopqr" expected COMPARE  1 = check

C" xyz" tmp 4 CMOVE
S" test -TRAILING without space " tmp count -TRAILING swap drop 3 = check
C" xyz   " tmp 7 CMOVE
S" test -TRAILING with spaces   " tmp count -TRAILING swap drop 3 = check
tmp 8 erase
S" test -TRAILING on null string" tmp count -TRAILING swap drop  0= check

}Test

