; bubble.asm
; Bubble sort of an array of n numbers, in place.
; Sorted result is left in memory at label arr.

        ldc 0x1000
        a2sp                    ; point SP at a high, unused stack area
        adj -7                  ; allocate 7 locals below SP

        ldc arr
        stl 0                   ; local 0 = base address of arr
        ldc n
        ldnl 0
        stl 1                   ; local 1 = n
        ldc 0
        stl 2                   ; local 2 = i (outer index)

outer:  ldl 2                   ; A = i
        ldl 1                   ; B = i, A = n
        adc -1                  ; A = n - 1
        sub                     ; A = i - (n - 1)
        brlz innerstart         ; if i < n-1, run inner loop
        br done                 ; else finished

innerstart:
        ldc 0
        stl 3                   ; local 3 = j (inner index)

inner:  ldl 3                   ; j
        ldl 1
        adc -1
        sub                     ; j - (n - 1)
        brlz body               ; if j < n-1, compare arr[j], arr[j+1]
        br nexti

body:
        ldl 0                   ; base
        ldl 3                   ; B = base, A = j
        add                     ; A = base + j
        stl 6                   ; local 6 = address of arr[j]  (A := B after this)
        ldl 6                   ; A = address of arr[j]
        ldnl 0                  ; A = arr[j]
        stl 4                   ; local 4 = a = arr[j]

        ldl 6
        adc 1                   ; address of arr[j+1]
        ldnl 0                  ; A = arr[j+1]
        stl 5                   ; local 5 = b = arr[j+1]

        ldl 4
        ldl 5
        sub                     ; A = a - b
        brlz nextj             ; a < b  -> already ordered
        brz nextj              ; a == b -> already ordered

        ldl 5                   ; A = b
        ldl 6                   ; B = b, A = address of arr[j]
        stnl 0                  ; arr[j] = b
        ldl 4                   ; A = a
        ldl 6                   ; B = a, A = address of arr[j]
        adc 1                   ; address of arr[j+1]
        stnl 0                  ; arr[j+1] = a

nextj:
        ldl 3
        adc 1
        stl 3                   ; j++
        br inner

nexti:
        ldl 2
        adc 1
        stl 2                   ; i++
        br outer

done:   halt

arr:    data 5
        data 3
        data 8
        data 1
        data 4
n:      data 5
