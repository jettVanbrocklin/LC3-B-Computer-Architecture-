; vector_table.asm
        .ORIG   x0200

; vector 0 (unused)
        .FILL   x0000

; vector 1 -> timer interrupt handler (x1200)
        .FILL   x1200

; vector 2 -> protection exception handler (x1600)
        .FILL   x1600

; vector 3 -> unaligned access exception handler (x1A00)
        .FILL   x1A00

; vector 4 -> unknown opcode exception handler (x1C00)
        .FILL   x1C00

        ; (other vector entries could follow)
        .END
