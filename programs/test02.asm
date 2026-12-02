; test02.asm
; Runtime error case: divide by zero.
; Expected: emulator reports "divide by zero" and exits with status 1.

        ldc 10
        ldc 0
        div
        halt
