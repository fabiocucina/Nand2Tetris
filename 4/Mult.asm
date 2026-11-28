@i
M = 0
@sum
M = 0
@R0
D = M
@STOP
D;JEQ
@R1
D = M
@STOP
D;JEQ
@R0
D = M
@R1
D = D - M
@IFTRUE
D;JGT
@IFFALSE
0;JMP
(IFTRUE)
    @R0
    D = M
    @a
    M = D
    @R1
    D = M
    @b
    M = D
    @LOOP
    0;JMP
(IFFALSE)
    @R1
    D = M
    @a
    M = D
    @R0
    D = M
    @b
    M = D
    @LOOP
    0;JMP
(LOOP)
    @a
    D = M
    @i
    D = D - M
    @STOP
    D;JEQ
    @sum
    D = M
    @b
    D = D + M
    @sum
    M = D
    @i
    M = M + 1
    @LOOP
    0;JMP
(STOP)
    @sum
    D = M
    @R2
    M = D
    @END
    0;JMP
(END)
    @END
    0;JMP