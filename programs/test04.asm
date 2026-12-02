; test04.asm
; Factorial 4! with a loop, using mul.
; Expected: result = 24.

        ldc 0x1000
        a2sp
        adj -2                  ; locals: 0 = counter, 1 = factorial

        ldc 4
        stl 0                   ; counter = 4
        ldc 1
        stl 1                   ; factorial = 1

loop:   ldl 0                   ; A = counter
        brz done                ; stop when counter == 0
        ldl 1
        ldl 0
        mul                     ; A = factorial * counter
        stl 1                   ; factorial = factorial * counter
        ldl 0
        adc -1
        stl 0                   ; counter--
        br loop

done:   ldl 1
        ldc result
        stnl 0                  ; mem[result] = 24
        halt

result: data 0
