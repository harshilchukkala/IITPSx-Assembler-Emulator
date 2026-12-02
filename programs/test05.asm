; test05.asm
; Sum an array of three numbers.
; Expected: result = 60  (10 + 20 + 30).

        ldc arr
        ldnl 0                  ; A = arr[0] = 10
        ldc arr
        ldnl 1                  ; B = 10, A = arr[1] = 20
        add                     ; A = 30
        ldc arr
        ldnl 2                  ; B = 30, A = arr[2] = 30
        add                     ; A = 60

        ldc result
        stnl 0                  ; mem[result] = 60
        halt

arr:    data 10
        data 20
        data 30
result: data 0
