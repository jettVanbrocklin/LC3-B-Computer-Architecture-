.ORIG x3000


    LEA R0, PTR
    LDW R0, R0, #0
    ADD R0, R0, #1
    STW R1, R0, #0 ; prot exception
    TRAP x25

PTR .FILL 0x2000

.END