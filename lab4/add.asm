; add.asm  (user program)  -- loaded at x3000
        .ORIG   x3000

        ;initiallize x4000 to 1
        LEA R0, INIT    ;R0 <= &x4000
        LDW R0, R0, #0  ;R0 <= x4000
        AND R1, R1, #0  ;R1 <= 0
        ADD R1, R1, #1  ;R1 <= 1
        STW R1, R0, #0  ;M[R0] <= 1

        ;prepare for LOOP
        LEA R0, PTR
        LDW R0, R0, #0
        LEA R1, SUM
        LDW R1, R1, #0 ;xC014
        LEA R2, COUNT ;x13 = 19
        LDW R2, R2, #0
        LDB R3, R0, #0

LOOP    ADD R0, R0, #1 ;move to next location
        LDB R4, R0, #0 ;load value into R4
        ADD R3, R3, R4 ;add Current sum to new value
        ADD R2, R2, #-1;subtract from counter
        BRP LOOP

        STW R3, R1, #0 ;store sum into xC014

        AND R0, R0, #0 ;For exception
        STW R3, R0, #0

        ;LEA R0, SUM
        ;LDW R0, R0, #0
        ;ADD R0, R0, #3
        ;STW R3, R0, #0 ;unaligned

        TRAP x25

PTR     .FILL xC000
SUM     .FILL xC014
INIT    .FILL x4000
COUNT   .FILL x0013

        .END
