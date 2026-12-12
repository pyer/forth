\ colors lib
\ 2026 - Pierre BAZONNARD

\ Set Attribute Mode	<ESC> [{attr1};...;{attrn}m
\ 0	Reset all attributes
\ 1	Bright
\ 2	Dim
\ 4	Underscore	
\ 5	Blink
\ 7	Reverse
\ 8	Hidden
\ 
\ 	Foreground Colours
\ 30	Black
\ 31	Red
\ 32	Green
\ 33	Yellow
\ 34	Blue
\ 35	Magenta
\ 36	Cyan
\ 37	White
\ 
\ 	Background Colours
\ 40	Black
\ 41	Red
\ 42	Green
\ 43	Yellow
\ 44	Blue
\ 45	Magenta
\ 46	Cyan
\ 47	White 
\ 
 
: ESC 27 emit ;
: RESET-COLORS ( -- ) ESC ." [0m" ;

\ Regular foreground colors
: BLACK   ( -- )    ESC ." [30m" ;
: RED     ( -- )    ESC ." [31m" ;
: GREEN   ( -- )    ESC ." [32m" ;
: YELLOW  ( -- )    ESC ." [33m" ;
: BLUE    ( -- )    ESC ." [34m" ;
: MAGENTA ( -- )    ESC ." [35m" ;
: CYAN    ( -- )    ESC ." [36m" ;
: WHITE   ( -- )    ESC ." [37m" ;

\ Bold foreground colors
: BOLD-BLACK   ( -- )    ESC ." [1;30m" ;
: BOLD-RED     ( -- )    ESC ." [1;31m" ;
: BOLD-GREEN   ( -- )    ESC ." [1;32m" ;
: BOLD-YELLOW  ( -- )    ESC ." [1;33m" ;
: BOLD-BLUE    ( -- )    ESC ." [1;34m" ;
: BOLD-MAGENTA ( -- )    ESC ." [1;35m" ;
: BOLD-CYAN    ( -- )    ESC ." [1;36m" ;
: BOLD-WHITE   ( -- )    ESC ." [1;37m" ;

