

.ORIG x3000

LEA R7, MASK ; load address of overflow mask
LDW R7, R7, #0 ; load overflow mask into R7
LEA R0, PTR ; load address of PTR into R0
LDW R0, R0, #0 ; load PTR into R0
LDB R4, R0, #0 ; load num1 into R4
LDB R5, R0, #1 ; load num2 into R5
AND R1, R1, #0 ;product = 0
STB R1, R0, #3 ;sets overflow to 0 in case there is no overflow.

LOOP ADD R1, R1, R5 ; add num2 into product
ADD R4, R4, #-1 ; count 1 off num1
BRz CHOF
BR LOOP
    

CHOF AND R6, R1, R7 ; mask R1 off for the second byte
BRz DONE ;if no overflow, go to done
BR OVERFLOW

OVERFLOW AND R7, R7, #0 
ADD R7, R7, #1
STB R7, R0, #3 ;store 1 in x3100 + 3 = x3103
BR DONE

DONE STB R1, R0, #2 ; store product in x3100 + 2 = x3102

PTR .FILL x3100 ; NUM1: x3100, NUM2: x3101, Product: x3102, OVERFLOW: x3103
MASK .FILL xFF00 ; overflow mask
HALT
.END

