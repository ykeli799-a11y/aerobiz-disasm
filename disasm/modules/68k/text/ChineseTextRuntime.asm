; ============================================================================
; ChineseTextRuntime -- Big5 string redirection and 8x8 glyph cache
; Loaded at ROM $0B7550. Data tables:
;   $0B8000 Big5 code -> glyph ID (16-bit)
;   $0C0000 glyph tiles (32 bytes each)
;   $0C8000 old string pointer -> relocated text pointer (32-bit)
; VRAM glyph cache: tiles $0300-$033F at VRAM $6000-$67FF
; RAM cache: $FFB000-$FFB07F, next slot $FFB080, init marker $FFB082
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
    movea.l #$000C8000,a1
    adda.l  d0,a1
    move.l  (a1),d0
    beq.s   .pointer_done
    movea.l d0,a0
.pointer_done:
    movea.l (sp)+,a1
    rts

; Entry from RenderTextBlock for each non-control text byte.
; a2 points at the current source byte; d2 contains the current tile attributes.
RenderChineseGlyph:
    ; D3 is live in RenderTextBlock and is also used as DMA scratch here.
    ; Preserve D3, D4 (pending-line-flush flag), and the D0/D1 decode scratch.
    move.l  d3,-(sp)
    move.l  d4,-(sp)
    move.l  d0,-(sp)
    move.l  d1,-(sp)
    moveq   #$0,d0
    move.b  (a2),d0
    cmpi.b  #$A1,d0
    bcs.w   .ascii_fallback
    cmpi.b  #$F9,d0
    bhi.w   .ascii_fallback
    moveq   #$0,d1
    move.b  $0001(a2),d1
    cmpi.b  #$40,d1
    bcs.w   .ascii_fallback
    cmpi.b  #$7E,d1
    bls.s   .trail_low
    cmpi.b  #$A1,d1
    bcs.w   .ascii_fallback
    cmpi.b  #$FE,d1
    bhi.w   .ascii_fallback
    subi.w  #$0062,d1
    bra.s   .trail_ready
.trail_low:
    subi.w  #$0040,d1
.trail_ready:
    addq.l  #$8,sp
    subi.w  #$00A1,d0
    mulu.w  #$009D,d0
    add.w   d1,d0
    lsl.l   #1,d0
    movea.l #$000B8000,a0
    adda.l  d0,a0
    move.w  (a0),d4
    cmpi.w  #$FFFF,d4
    beq.w   .glyph_fallback

    ; PreGameInit clears work RAM, so initialize the cache once per game.
    cmpi.l  #$43484E53,($00FFB082).l
    beq.s   .cache_ready
    movea.l #$00FFB000,a0
    moveq   #$3F,d1
.cache_init_loop:
    move.w  #$FFFF,(a0)+
    dbra    d1,.cache_init_loop
    clr.w   ($00FFB080).l
    move.l  #$43484E53,($00FFB082).l
.cache_ready:
    ; Search the 64-slot Big5 glyph cache.
    movea.l #$00FFB000,a0
    moveq   #$0,d1
.cache_loop:
    cmp.w   (a0)+,d0
    beq.s   .cache_found
    addq.w  #$1,d1
    cmpi.w  #$40,d1
    bne.s   .cache_loop

    ; Cache miss: allocate the next round-robin slot and upload one tile.
    move.w  ($00FFB080).l,d1
    addq.w  #$1,($00FFB080).l
    andi.w  #$003F,($00FFB080).l
    movea.l #$00FFB000,a0
    move.w  d1,d3
    add.w   d3,d3
    adda.w  d3,a0
    move.w  d0,(a0)

    bra.w   .upload_glyph

.cache_found:
    ; Re-upload cache hits as well: game screen transitions can overwrite
    ; the reserved VRAM tile area while the RAM cache IDs remain valid.
.upload_glyph:
    ; a0 = ROM glyph tile address ($0C0000 + glyph_id * 32).
    move.w  d4,d3
    ext.l   d3
    lsl.l   #5,d3
    movea.l #$000C0000,a0
    adda.l  d3,a0

    ; d3 = VRAM destination ($6000 + cache_slot * 32).
    move.w  d1,d3
    ext.l   d3
    lsl.l   #5,d3
    addi.l  #$00006000,d3

    ; Preserve tile attributes and cache slot across GameCommand.
    move.w  d2,-(sp)
    move.w  d1,-(sp)
    clr.l   -(sp)
    move.l  d3,-(sp)
    move.l  a0,-(sp)
    pea     ($0010).w
    pea     ($0002).w
    pea     ($0005).w
    jsr     ($00000D64).l
    lea     $0018(sp),sp
    move.w  (sp)+,d1
    move.w  (sp)+,d2
.emit_glyph:
    ; The glyph ID is no longer needed; restore RenderTextBlock's D4 flag.
    move.l  (sp)+,d4
    move.l  (sp)+,d3
    andi.w  #$F800,d2
    addi.w  #$0300,d1
    add.w   d1,d2
    addq.l  #$1,a2
    jmp     $00003AEB0

.glyph_fallback:
    ; Use the original question-mark glyph if a valid Big5 pair is unmapped.
    move.l  (sp)+,d4
    move.l  (sp)+,d3
    moveq   #$1F,d1
    add.w   d1,d2
    addq.l  #$1,a2
    jmp     $00003AEB0

.ascii_fallback:
    ; Restore the caller's registers and continue the original
    ; single-byte/control-character renderer at the instruction after the hook.
    move.l  (sp)+,d1
    move.l  (sp)+,d0
    move.l  (sp)+,d4
    move.l  (sp)+,d3
    jmp     $00003AFC4


; Translate direct RenderTextBlock callers (for example the 20 scenario intro pages).
; Keep the original function frame/register save layout, then resume at its body.
TranslateDirectTextPointer:
    link    a6,#-$94
    movem.l d2-d7/a2-a5,-(sp)
    movea.l $0008(a6),a2
    movea.l a2,a0
    jsr     TranslateStringPointer
    movea.l a0,a2
    movea.l #$00FF128A,a3
    jmp     $0003ACEE
