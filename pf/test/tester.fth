\ PF unit tests
\
\ Typical test:
\ Test{ S" title" tested-word check }Test
\   tested-word must return a flag
\
\ Example:
\ Test{
\ S" test default BASE is decimal " base @ 10 = check
\ }Test

include lib/colors.fth

variable tests
variable success
variable errors
variable stack-depth

: tests+
  1 tests +! ;

: success+
  1 success +! ;

: errors+
  1 errors +! ;

: .tests
  tests @ . ." tests, " ;

: .success
  success @ green . ." success, " ;

: .errors
  errors @ dup if red then . ." errors" ;

: check ( addr count flag -- )
  tests+
  if success+ drop drop
  else red type ." failed !" reset-colors cr errors+ then ;

: Test{
  0 tests !
  0 success !
  0 errors !
  cr
  depth stack-depth ! ;

: }Test ( -- )
  depth stack-depth @ =
  if   .tests .success .errors
  else red ." Stack error"
  then
  reset-colors
  cr ;

