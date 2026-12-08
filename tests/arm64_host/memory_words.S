// Original AArch64 memory experiments, ELF/AAPCS64.
// Copy 16 bytes inside one caller-provided buffer; optionally require alignment.
.text
.p2align 2
.global ee_copy_quad
.type ee_copy_quad, %function
ee_copy_quad:
    cmp x1, #16
    b.lo .Lcopy_bad
    sub x1, x1, #16
    cmp x2, x1
    b.hi .Lcopy_bad
    cmp x3, x1
    b.hi .Lcopy_bad
    cbz w4, .Lcopy_access
    orr x5, x2, x3
    tst x5, #15
    b.ne .Lcopy_bad
.Lcopy_access:
    ldr q0, [x0, x2]
    str q0, [x0, x3]
    mov w0, #1
    ret
.Lcopy_bad:
    mov w0, #0
    ret
.size ee_copy_quad, .-ee_copy_quad

// Width is 1, 2 or 4 bytes; signed flag selects sign extension.
// Return {valid, value} in X0 and X1. Guard before access.
.p2align 2
.global ee_load_scalar
.type ee_load_scalar, %function
ee_load_scalar:
    cmp x3, #1
    b.eq .Lwidth_ok
    cmp x3, #2
    b.eq .Lwidth_ok
    cmp x3, #4
    b.ne .Lload_bad
.Lwidth_ok:
    cmp x1, x3
    b.lo .Lload_bad
    sub x1, x1, x3
    cmp x2, x1
    b.hi .Lload_bad
    cmp x3, #1
    b.eq .Lbyte
    cmp x3, #2
    b.eq .Lhalf
    cbz w4, .Lword_unsigned
    ldrsw x1, [x0, x2]
    b .Lload_ok
.Lword_unsigned:
    ldr w1, [x0, x2]
    b .Lload_ok
.Lhalf:
    cbz w4, .Lhalf_unsigned
    ldrsh x1, [x0, x2]
    b .Lload_ok
.Lhalf_unsigned:
    ldrh w1, [x0, x2]
    b .Lload_ok
.Lbyte:
    cbz w4, .Lbyte_unsigned
    ldrsb x1, [x0, x2]
    b .Lload_ok
.Lbyte_unsigned:
    ldrb w1, [x0, x2]
.Lload_ok:
    mov x0, #1
    ret
.Lload_bad:
    mov x0, #0
    mov x1, #0
    ret
.size ee_load_scalar, .-ee_load_scalar
.section .note.GNU-stack,"",%progbits
