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
    ; Render mixed ASCII/CJK strings in separate runs. ASCII retains the
    ; original 8-pixel advance; each two-byte CJK glyph uses 16-pixel advance.
    ; The renderer preserves A2-A5 and advances the shared text cursor, so
    ; consecutive runs remain on the same line and retain newline handling.
    move.l  d0,-(sp)
    move.l  d1,-(sp)
    move.w  ($FF1800).l,-(sp)
    move.w  ($FFA77A).l,-(sp)
    move.w  ($FF99DE).l,-(sp)
    move.l  a1,-(sp)
    move.l  a2,-(sp)
    lea     -152(sp),sp
    movea.l $000000B2(sp),a0
    jsr     TranslateStringPointer
    movea.l a0,a2

    ; Preserve the caller's original width for blocks that contain no CJK.
    movea.l a2,a3
.scan_for_cjk:
    moveq   #0,d0
    move.b  (a3)+,d0
    beq.s   .ascii_only
    cmpi.b  #$81,d0
    bcc.s   .next_run

.scan_for_ascii:
    bra.s   .scan_for_cjk

.ascii_only:
    move.l  a2,-(sp)
    jsr     $000FD000
    addq.l  #4,sp
    bra.s   .all_runs_done

.next_run:
    moveq   #0,d0
    move.b  (a2),d0
    beq.s   .all_runs_done
    lea     0(sp),a3

    cmpi.b  #$81,d0
    bcc.s   .copy_cjk_run

    ; Narrow ASCII/control run.
    clr.w   ($FF1800).l
    move.w  #1,($FFA77A).l
    move.w  #1,($FF99DE).l
.copy_ascii:
    move.b  (a2)+,(a3)+
    moveq   #0,d0
    move.b  (a2),d0
    beq.s   .render_run
    cmpi.b  #$81,d0
    bcs.s   .copy_ascii
    bra.s   .render_run

.copy_cjk_run:
    ; Wide run: each CJK glyph is a two-byte code.
    move.w  #1,($FF1800).l
    move.w  #2,($FFA77A).l
    move.w  #2,($FF99DE).l
.copy_cjk:
    move.b  (a2)+,(a3)+
    move.b  (a2)+,(a3)+
    moveq   #0,d0
    move.b  (a2),d0
    beq.s   .render_run
    cmpi.b  #$81,d0
    bcc.s   .copy_cjk

.render_run:
    clr.b   (a3)
    movea.l sp,a0
    move.l  a0,-(sp)
    jsr     $000FD000
    addq.l  #4,sp
    bra.s   .next_run

.all_runs_done:
    lea     152(sp),sp
    movea.l (sp)+,a2
    movea.l (sp)+,a1
    move.w  (sp)+,($FF99DE).l
    move.w  (sp)+,($FFA77A).l
    move.w  (sp)+,($FF1800).l
    move.l  (sp)+,d1
    move.l  (sp)+,d0
    rts


; ============================================================================
; Chinese route-panel display helpers (16x16 wide-text runtime).
; ============================================================================
    org     $0B8000
    dc.w    $4EF9,$000B,$801E,$4EF9,$000B,$8048,$4EF9,$000B
    dc.w    $8072,$4EF9,$000B,$8098,$4EF9,$000B,$80AC,$48E7
    dc.w    $FFFC,$4879,$000B,$8044,$4EB9,$0003,$B270,$4FEF
    dc.w    $0004,$4CDF,$3FFF,$47EB,$00A4,$5242,$4243,$4EF9
    dc.w    $0000,$F186,$1B43,$0100,$48E7,$FFFC,$4879,$000B
    dc.w    $806E,$4EB9,$0003,$B270,$4FEF,$0004,$4CDF,$3FFF
    dc.w    $47EB,$00A4,$5242,$4243,$4EF9,$0000,$F37E,$1B43
    dc.w    $2800,$48E7,$FFFC,$4879,$000B,$8094,$4EB9,$0003
    dc.w    $B270,$4FEF,$0004,$4CDF,$3FFF,$4EB8,$0D64,$4EF9
    dc.w    $0001,$1058,$1B43,$4000,$0C40,$0001,$6600,$0008
    dc.w    $4EF9,$0000,$E9BE,$4EF9,$0000,$EA7A,$287C,$0040
    dc.w    $0006,$4878,$0010,$4878,$0002,$4EB9,$0003,$AB2C
    dc.w    $4FEF,$0008,$4280,$1014,$2F00,$220C,$C2BC,$000F
    dc.w    $FFFF,$E689,$2F01,$4879,$000B,$8116,$4EB9,$0003
    dc.w    $B270,$4FEF,$000C,$D9FC,$0000,$0008,$4878,$0020
    dc.w    $4878,$0040,$4EB9,$0001,$E290,$4FEF,$0008,$C07C
    dc.w    $0020,$67E8,$4878,$0020,$4878,$000E,$4EB8,$0D64
    dc.w    $4FEF,$0008,$609C,$2539,$6420,$2025,$3964,$0000
