! integer division for gcc's code, which gives 0 for a divisor of 0, as
! shc's runtime does.
!
! gcc divides a 32-bit integer by a call of libgcc's __sdivsi3_i4i or
! __udivsi3_i4i, which take the dividend in r4 and the divisor in r5 and
! return the quotient in r0. it takes a remainder from that quotient, as
! x - x / y * y. make dc's link passes ld --wrap for both names, as
! tools/gcclink.py's WRAPPED gives them, so each of gcc's calls reaches a
! wrapper here, and the wrapper's __real_ name reaches libgcc's routine.
!
! for a divisor of 0, libgcc's routines load a word of their table from
! an address off 4, which is an address error, and shc's runtime gives 0.
! each wrapper gives 0 for a divisor of 0, and otherwise jumps to
! libgcc's routine, which returns to gcc's caller. so x / 0 gives 0, and
! x % 0 gives x. gcc's call is no normal call: gcc takes it to change r0,
! r1, t, pr, mach and macl alone, and keeps r2 to r7, fpul and the fpu's
! registers live across it. each wrapper changes r0, r1 and t alone.

    .section .text.__wrap___sdivsi3_i4i, "ax", %progbits
    .globl ___wrap___sdivsi3_i4i
    .align 2
___wrap___sdivsi3_i4i:
    tst       r5, r5
    bt        1f
    mov.l     2f, r1
    jmp       @r1
    nop
1:  rts
    mov       #0, r0
    .align 2
2:  .long     ___real___sdivsi3_i4i

    .section .text.__wrap___udivsi3_i4i, "ax", %progbits
    .globl ___wrap___udivsi3_i4i
    .align 2
___wrap___udivsi3_i4i:
    tst       r5, r5
    bt        1f
    mov.l     2f, r1
    jmp       @r1
    nop
1:  rts
    mov       #0, r0
    .align 2
2:  .long     ___real___udivsi3_i4i
