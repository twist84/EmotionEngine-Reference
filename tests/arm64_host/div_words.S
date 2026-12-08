// Original host arithmetic experiments, AArch64 ELF/AAPCS64.
// Inputs are low 32-bit words; return two sign-extended words in X0/X1.
.text
.p2align 2
.global ee_div_words
.type ee_div_words, %function
ee_div_words:
    cbz w1, .Lzero
    cbz w2, .Lunsigned
    sdiv w3, w0, w1
    b .Lremainder
.Lunsigned:
    udiv w3, w0, w1
.Lremainder:
    msub w4, w3, w1, w0
    b .Lpack
.Lzero:
    mov w3, #-1
    mov w4, w0
    cbz w2, .Lpack
    cmp w0, #0
    cneg w3, w3, lt
.Lpack:
    sxtw x0, w3
    sxtw x1, w4
    ret
.size ee_div_words, .-ee_div_words

// Arguments: raw dividend, exponent 0..31, negative divisor, signed mode.
// Magnitude division avoids signed-overflow UB and uses modular word ops.
// Caller restricts exponent/sign combination to representable divisors.
.p2align 2
.global ee_div_pow2
.type ee_div_pow2, %function
ee_div_pow2:
    mov w4, w0
    cbz w3, .Lmag
    cmp w0, #0
    cneg w4, w0, lt
.Lmag:
    lsrv w5, w4, w1
    lslv w6, w5, w1
    sub w6, w4, w6
    cbz w3, .Lpow_pack
    cmp w0, #0
    cneg w6, w6, lt
    cneg w5, w5, lt
    cmp w2, #0
    cneg w5, w5, ne
.Lpow_pack:
    sxtw x0, w5
    sxtw x1, w6
    ret
.size ee_div_pow2, .-ee_div_pow2
.section .note.GNU-stack,"",%progbits
