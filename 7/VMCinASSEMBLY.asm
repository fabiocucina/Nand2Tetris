//hack assembly code for Push, Pop, and the arithmetic.

//PUSH STATIC x
    @Filename.x
    D=M
    @SP
    A=M
    M=D
    @SP
    M=M+1
//PUSH CONSTAMT x
    @x
    D=A
    @SP
    A=M
    M=D
    @SP
    M=M+1
//PUSH LOCAL x
    @LCL
    D=M
    @x
    A=A+D
    D=M
    @SP
    A=M
    M=D
    @SP
    M=M+1


//POP STATIC x
    @SP
    M=M-1
    A=M
    D=M
    @Filename.x
    M=D
//POP LOCAL x
    @LCL
    D=M
    @x
    D=D+A
    @R13
    M=D
    @SP
    M=M-1
    A=M
    D=M
    @R13
    A=M
    M=D

//ADD
    @SP
    M=M-1
    A=M
    D=M
    A=A-1
    M=D+M

//SUB
    @SP
    M=M-1
    A=M
    D=M
    A=A-1
    M=M-D

//AND
    @SP
    M=M-1
    A=M
    D=M
    A=A-1
    M=M&D

//OR
    @SP
    M=M-1
    A=M
    D=M
    A=A-1
    M=M|D

//NEG
    @SP
    A=M-1
    M=-M

//NOT
    @SP
    A=M-1
    M=!M

//EQ x coresponds to the time that specific instructions has been called.
    @SP
    M=M-1
    A=M
    D=M
    A=A-1
    D=M-D
    M=-1
    @$eq.end.x$
    D;JEQ
    @SP
    A=M-1
    M=0
    ($eq.end.x$)

//GT x coresponds to the time that specific instructions has been called.
    @SP
    M=M-1
    A=M
    D=M
    A=A-1
    D=M-D
    M=-1
    @$gt.end.x$
    D;JGT
    @SP
    A=M-1
    M=0
    ($gt.end.x$)

//LT x coresponds to the time that specific instructions has been called.
    @SP
    M=M-1
    A=M
    D=M
    A=A-1
    D=M-D
    M=-1
    @$lt.end.x$
    D;JLT
    @SP
    A=M-1
    M=0
    ($lt.end.x$)