CR ." Testing SEE ..."
CR

CREATE new-word
CR ." You must see:"
CR ." CREATE NEW-WORD"
CR ." SEE returns : "
see NEW-WORD
CR

<BUILDS new-builds
CR ." You must see:"
CR ." <BUILDS NEW-BUILDS"
CR ." SEE returns : "
see NEW-BUILDS
CR

: def1 create  42 , does> @ . ;
def1 word1
CR ." You must see:"
CR ." <BUILDS WORD1 DOES> ??? DOES> 0x7f8dd7cf8488 ;"
CR ." SEE returns : "
see WORD1
CR

: def2 <builds 42 , does> @ . ;
def2 word2
CR ." You must see:"
CR ." <BUILDS WORD2 DOES> ??? DOES> 0x7f8dd7cf8508 ;"
CR ." SEE returns : "
see WORD2
CR

42 constant LEVEL
CR ." You must see:"
CR ." 42 CONSTANT LEVEL"
CR ." SEE returns : "
see LEVEL
CR

variable VAR
CR ." You must see:"
CR ." VARIABLE VAR"
CR ." SEE returns : "
see VAR
CR

3.14 fconstant PI
CR ." You must see:"
CR ." 3.140000 FCONSTANT PI"
CR ." SEE returns : "
see PI
CR

fvariable FVAR
CR ." You must see:"
CR ." FVARIABLE FVAR"
CR ." SEE returns : "
see FVAR
CR

: HELLO ." Hello world !" cr ;
CR ." You must see:"
CR ." : HELLO ." quote space ." Hello world !" quote space ." CR ;"
CR ." SEE returns : "
see HELLO
CR

: answer [ 42 ] literal . ;
CR ." You must see:"
CR ." : ANSWER 42 . ;"
CR ." SEE returns : "
see answer
CR

: pi? [ 3.14 ] fliteral f. ;
CR ." You must see:"
CR ." : PI? 3.140000 F. ;"
CR ." SEE returns : "
see pi?
CR

