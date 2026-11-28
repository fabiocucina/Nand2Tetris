// This file is part of www.nand2tetris.org
// and the book "The Elements of Computing Systems"
// by Nisan and Schocken, MIT Press.
// File name: projects/4/Fill.asm

// Runs an infinite loop that listens to the keyboard input. 
// When a key is pressed (any key), the program blackens the screen,
// i.e. writes "black" in every pixel. When no key is pressed, 
// the screen should be cleared.

//// Replace this comment with your code.
@SCREEN
D = A
@i
M = D
@KBD
D = A
@max
M = D - 1
(WHILE)
    @KBD
    D = M
    @IF
    D;JNE
    @ELSE
    0;JMP
(IF)
    @i
    D = M
    A = M
    M = 0
    M = !M
    @max
    D = D - M
    @NOTMAX
    D;JNE
    @WHILE
    0;JMP
(ELSE)
    @i
    D = M
    A = M
    M = 0
    @SCREEN
    D = D - A
    @NOTMIN
    D;JNE
    @WHILE
    0;JMP
(NOTMAX)
    @i
    M = M + 1
    @WHILE
    0;JMP
(NOTMIN)
    @i
    M = M - 1
    @WHILE
    0;JMP