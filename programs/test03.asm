; test03.asm
; Simple loop: sum the numbers 1..5.
; Expected: result = 15.

        ldc 0x1000
        a2sp
        adj -2                  ; locals: 0 = counter, 1 = sum

        ldc 5
        stl 0                   ; counter = 5
        ldc 0
        stl 1                   ; sum = 0

loop:   ldl 0                   ; A = counter
        brz done                ; stop when counter == 0
        ldl 1
        ldl 0
        add                     ; A = sum + counter
        stl 1                   ; sum = sum + counter
        ldl 0
        adc -1                  ; counter - 1
        stl 0                   ; counter--
        br loop

done:   ldl 1
        ldc result
        stnl 0                  ; mem[result] = 15
        halt

result: data 0
