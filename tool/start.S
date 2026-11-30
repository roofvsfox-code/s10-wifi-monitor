.global _start
_start:
    mov x0, #1
    adr x1, msg
    mov x2, #3
    mov x8, #64
    svc #0
    mov x0, sp
    b start_c
msg: .ascii "HI\n"
