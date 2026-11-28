// This file is part of www.nand2tetris.org
// and the book "The Elements of Computing Systems"
// by Nisan and Schocken, MIT Press.
// File name: projects/4/Mult.asm

// Multiplies R0 and R1 and stores the result in R2.
// (R0, R1, R2 refer to RAM[0], RAM[1], and RAM[2], respectively.)
// The algorithm is based on repetitive addition.

@sum
M = 0
@i
M = 0
@R2
M = 0
@R0
D = M
@END
D;JEQ
@R1
D = M
@END
D;JEQ
@R0
D = D - M
@LOOP2
D;JLT
@LOOP1
0;JMP
(LOOP1)
    @R0
    D = M
    @i
    D = D - M
    @STOP
    D;JEQ
    @sum
    D = M
    @R1
    D = D + M
    @sum
    M = D
    @i
    M = M + 1
    @LOOP1
    0;JMP
(LOOP2)
    @R1
    D = M
    @i
    D = D - M
    @STOP
    D;JEQ
    @sum
    D = M
    @R0
    D = D + M
    @sum
    M = D
    @i
    M = M + 1
    @LOOP2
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