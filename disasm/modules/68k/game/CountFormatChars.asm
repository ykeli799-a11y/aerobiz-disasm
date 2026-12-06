; ============================================================================
; CountFormatChars -- Counts printable (non-escape-sequence) characters in a formatted string, skipping ESC control sequences; returns character count in D0
; 86 bytes | $03AB50-$03ABA5
; ============================================================================
CountFormatChars:
    move.l  d2, -(a7)
    movea.l $8(a7),a1
    movea.l (a1),a0
    jsr     TranslateStringPointer
    move.l  a0,(a1)
    clr.w   d2
    bra.b   l_3ab9c
l_3ab5a:
    cmpi.b  #$1b, (a0)
    bne.b   l_3ab98
    addq.l  #$1, a0
    move.b  (a0), d0
    moveq   #$3D,d1
    cmp.b   d1, d0
    beq.b   l_3ab92
    moveq   #$52,d1
    cmp.b   d1, d0
    beq.b   l_3ab94
    moveq   #$45,d1
    cmp.b   d1, d0
    beq.b   l_3ab94
    moveq   #$50,d1
    cmp.b   d1, d0
    beq.b   l_3ab94
    ; Other escape types have no parameter bytes.
    bra.b   l_3ab9a
l_3ab92:
    addq.l  #$1, a0
l_3ab94:
    addq.l  #$1, a0
    bra.b   l_3ab9a
l_3ab98:
    addq.w  #$1, d2
    cmpi.b  #$80,(a0)
    bcs.b   l_3ab9a
    addq.l  #$1,a0
l_3ab9a:
    addq.l  #$1, a0
l_3ab9c:
    tst.b   (a0)
    bne.b   l_3ab5a
    move.w  d2, d0
    nop
    move.l  (a7)+, d2
    rts
