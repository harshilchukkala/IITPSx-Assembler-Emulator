; test01.asm
; Polynomial 2x^2 + 3x + 4 at x = 5, evaluated with Horner's method.
; Expected: result = 69.

        ldc 0x1000
        a2sp
        adj -1                  ; local 0 = x

        ldc x
        ldnl 0
        stl 0                   ; local 0 = 5

        ldc 2
        ldl 0
        mul                     ; A = 2 * x
        adc 3                   ; A = 2x + 3
        ldl 0
        mul                     ; A = (2x + 3) * x
        adc 4                   ; A = 2x^2 + 3x + 4

        ldc result
        stnl 0                  ; mem[result] = 69
        halt

x:      data 5
result: data 0
