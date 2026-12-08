include test/tester.fth
include lib/signals.fth

variable flag
: sighup-handler ( -- ) 1 flag ! ;

." Testing signals"
Test{
\ Reset flag
0 flag !
\ Install handler
' sighup-handler SIGHUP SIGNAL
S" Test before SIGHUP " flag @  0= check
\ Raise signal
SIGHUP RAISE
S" Test after  SIGHUP " flag @ 1 = check

}Test

