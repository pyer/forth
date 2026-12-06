include test/tester.fth

\ helpers
fvariable tmp

." Testing floating point words"
Test{
S" test PRECISON   " precision @ 6 = check \ default precision
\ S" test FALIGN",     p4_d_f_align)
\ S" test FALIGNED",   p4_d_f_aligned)
S" test >FLOAT     " S" 1.234 " >float 1.234 F= and check ( the float string must be ended with a space )
S" test S>F        " 1 S>F 1.0 F= check
S" test F>S        " 1.234 F>S 1 = check
S" test F!         " 1.234 tmp F! tmp F@ 1.234 F= check
S" test F*         " 1.2 3.4 F* 4.08 F= check
S" test F+         " 1.2 3.4 F+ 4.6  F= check
S" test F-         " 6.99 6.99 F- 0.0 F= check
S" test F/         " 4.8 4.0 F/ 1.2  F= check
S" test F0<        " -1.234 F0< check
S" test F0=        " 0.0 F0= check
S" test F<         " -1.2 3.4 F< check
S" test F=         " 1.2 1.2 F= check
1.2 tmp F!
S" test F@         " tmp F@ 1.2 F= check
( FCONSTANT )
S" test FDEPTH     " fdepth 0= check
S" test FDROP      " 1.2 3.4 FDROP 1.2 F= check
S" test FDUP       " 1.2 FDUP F= check
\ ("FLITERAL",   p4_f_literal)
\ S" test FLOAT+",     p4_float_plus)
\ S" test FLOATS",     p4_floats)
S" test FLOOR      " 1.9 floor 1.0 F= -3.2 floor -4.0 F= and check
S" test FMAX       " 1.2 -2.0 FMAX  1.2 F= check
S" test FMIN       " 1.2 -2.0 FMIN -2.0 F= check
S" test FNEGATE 1  " 1.234 FNEGATE -1.234 F= check
S" test FNEGATE 2  " -1.234 FNEGATE 1.234 F= check
S" test FOVER      " 1.2 3.4 FOVER 1.2 F= FDROP FDROP check
S" test FROT       " 1.2 3.4 5.6 FROT 1.2 F= FDROP FDROP check
S" test FROUND 1.0 " 1.0 FROUND 1.0 F= check
S" test FROUND 1.4 " 1.4 FROUND 1.0 F= check
S" test FROUND 1.5 " 2.0 FROUND 2.0 F= check
S" test FROUND 1.9 " 1.9 FROUND 2.0 F= check
S" test FSWAP      " 1.2 3.4 FSWAP 1.2 F= FDROP check
( FVARIABLE )
\ S" test REPRESENT",   p4_represent)
\ S" test F.",     pf_f_dot)
\ S" test FE.",     pf_f_e_dot)
\ S" test F**",     p4_f_star_star)
S" test FABS 1     "  1.234 FABS 1.234 F= check
S" test FABS 2     " -1.234 FABS 1.234 F= check
}Test

