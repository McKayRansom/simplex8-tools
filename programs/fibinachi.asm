_start:
    UI 0
    LI 5 ; JMP ADDRESS
    MOVE $15
    LI 1
    MOVE $2

run:
    ACC $2 ; 2 -> new number
    ADD $3 ; 3 -> Older number
    MOVE $3 ; overrite older number 
    ACC $2  ; swap 2/3
    MOVE $4
    ACC $3
    MOVE $2
    ACC $4
    MOVE $3
    ACC $15
    JMP 0
