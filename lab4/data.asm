; data.asm
; Data for xC000..xC013 and placeholder at xC014
        .ORIG   xC000
; first 20 bytes
        .FILL   x1112
        .FILL   x2339
        .FILL   xF602
        .FILL   x2312
        .FILL   x8956
        .FILL   xEFBC
        .FILL   x0100
        .FILL   x0302
        .FILL   x0504
        .FILL   x0706
        
; location to store the computed sum (word) at xC014
        .FILL   x0000  ; xC014: placeholder for sum

        .END
