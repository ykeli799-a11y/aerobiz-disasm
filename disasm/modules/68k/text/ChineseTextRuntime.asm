; ============================================================================
; ChineseTextRuntime -- pointer remapping for the reference 16x16 text engine.
; The complete renderer lives at $0FD000 and reads 16x16 1bpp glyphs from
; $0C2000. The original text pointers are mapped to the relocated text blob.
; Pointer map: $0D0000; translated text: $0E1000.
; ============================================================================

TranslateStringPointer:
    move.l  a1,-(sp)
    cmpa.l  #$0003E1AC,a0
    bcs.s   .pointer_done
    cmpa.l  #$00046400,a0
    bcc.s   .pointer_done
    move.l  a0,d0
    subi.l  #$0003E1AC,d0
    btst    #$0,d0
    bne.s   .pointer_done
    lsr.l   #1,d0
    lsl.l   #2,d0
    movea.l #$000D0000,a1
    adda.l  d0,a1
    move.l  (a1),d0
    beq.s   .pointer_done
    movea.l d0,a0
.pointer_done:
    movea.l (sp)+,a1
    rts

; RenderTextBlock entry wrapper.
; Stack on entry: return address, then the original text pointer argument.
; Resolve the pointer, put it back on the caller's stack, and tail-call the
; reference renderer so its original LINK frame and return path remain intact.
TranslateDirectTextPointer:
    move.l  d0,-(sp)
    move.l  d1,-(sp)
    movea.l $000C(sp),a0
    jsr     TranslateStringPointer
    move.l  a0,$000C(sp)
    move.l  (sp)+,d1
    move.l  (sp)+,d0
    jmp     $000FD000
