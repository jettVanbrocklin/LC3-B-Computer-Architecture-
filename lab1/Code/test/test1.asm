        .ORIG x3000

        LEA R0, PTR
        LDW R0, R0, #0
        LDW R1, R0, #0
        LDB R2, R0, #2
        LDW R3, R0, #2
        NOT R4, R3
        ADD R4, R4, #1
        ADD R5, R4, R3
        XOR R5, R5, #1
        STB R5, R0, #0
        XOR R5, R5, R2
        STB R5, R0, #1
        STW R5, R0, #1
        HALT

PTR     .FILL x1000
        .FILL x00FF
        .FILL x000A
        .END