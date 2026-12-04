    .text
    .globl __mulsi3
__mulsi3:
    /* Low word of a product. RD32I has shifts and no multiply instruction. */
    li    r5, 0
.Lbit:
    beq   r4, r0, .Ldone
    andi  r6, r4, 1
    beq   r6, r0, .Lshift
    add   r5, r5, r3
.Lshift:
    slli  r3, r3, 1
    srli  r4, r4, 1
    jal   r0, .Lbit
.Ldone:
    addi  r3, r5, 0
    ret
