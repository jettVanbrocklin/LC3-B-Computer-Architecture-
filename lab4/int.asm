        .ORIG   x1200

        ;PUSH R;
        ADD R6, R6, #-2
        STW R1, R6, #0
        ADD R6, R6, #-2
        STW R2, R6, #0

        LEA R1, PTR    ; R1 <= &x4000
        LDW R1, R1, #0 ; R1 <= x4000
        LDW R2, R1, #0 ; R2 <= m[x4000]
        ADD R2, R2, #1 ; R2 + 1
        STW R2, R1, #0 ; MEM[R1] <- R2

        ;POP R;
        LDW R2, R6, #0
        ADD R6, R6, #2
        LDW R1, R6, #0
        ADD R6, R6, #2

        RTI

PTR      .FILL   x4000

        .END
