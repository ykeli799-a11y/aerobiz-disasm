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
    ; Preserve the caller's width mode while rendering this translated block
    ; with the two-tile (16-pixel) character advance required by CJK glyphs.
    move.l  d0,-(sp)
    move.l  d1,-(sp)
    move.w  ($FF1800).l,-(sp)
    move.w  ($FFA77A).l,-(sp)
    move.w  ($FF99DE).l,-(sp)
    movea.l $0012(sp),a0
    ; Enable stable glyph reuse only for the long manufacturer notice.
    ; Other game screens keep the original renderer/cache behavior.
    cmpa.l  #$00045034,a0
    bcs.s   .glyph_cache_disabled
    cmpa.l  #$000454F4,a0
    bhi.s   .glyph_cache_disabled
    move.w  #1,($00FF17FE).l
    bra.s   .glyph_cache_mode_ready
.glyph_cache_disabled:
    clr.w   ($00FF17FE).l
.glyph_cache_mode_ready:
    jsr     TranslateStringPointer
    ; Start a fresh cache once at the first notice paragraph, then retain
    ; glyph-to-tile mappings across the remaining paragraphs on this page.
    cmpa.l  #$000E5B32,a0
    bne.s   .skip_glyph_reset
    clr.w   ($00FFFFFA).l
    jsr     $000B8200
.skip_glyph_reset:
    ; Scan the complete translated string. Mixed labels can begin with
    ; ASCII digits or punctuation before their first CJK character.
    ; ASCII-only labels retain the caller's original width mode.
    move.l  a1,-(sp)
    movea.l a0,a1
.scan_text:
    moveq   #0,d1
    move.b  (a1)+,d1
    beq.s   .restore_scan
    cmpi.b  #$81,d1
    bcc.s   .cjk_wide
    bra.s   .scan_text
.restore_scan:
    movea.l (sp)+,a1
    bra.s   .render_translated
.cjk_wide:
    movea.l (sp)+,a1
    move.w  #1,($FF1800).l
    move.w  #2,($FFA77A).l
    move.w  #$0208,($FF99DE).l
.render_translated:
    move.l  a0,-(sp)
    jsr     $000FD000
    addq.l  #4,sp
    clr.w   ($00FF17FE).l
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


; ---------------------------------------------------------------------------
; Stable glyph cache helpers, placed in the unused $0B8200 ROM gap.
; RAM table $FF1584-$FF1743: 112 entries of {renderer code, tile index}.
; ---------------------------------------------------------------------------
    org     $0B8200
GlyphCacheClear:
    movea.l #$00FF1584,a0
    moveq   #111,d0
.glyph_cache_clear_loop:
    clr.l   (a0)+
    dbra    d0,.glyph_cache_clear_loop
    rts

    org     $0B8220
GlyphCacheRender:
    link    a6,#$0000
    movem.l d1-d3/a0-a1,-(sp)
    tst.w   ($00FF17FE).l
    beq.s   .glyph_cache_passthrough

    move.l  $0008(a6),d1
    andi.l  #$0000FFFF,d1
    move.w  ($00FFFFFA).l,d2
    lsr.w   #$1,d2
    beq.s   .glyph_cache_miss
    movea.l #$00FF1584,a0
.glyph_cache_search:
    cmp.w   (a0),d1
    beq.s   .glyph_cache_hit
    adda.w  #$0004,a0
    subq.w  #$1,d2
    bne.s   .glyph_cache_search

.glyph_cache_miss:
    ; Clear stale lookup entries whenever the original tile allocator wraps.
    cmpi.w  #$00E0,($00FFFFFA).l
    bcs.s   .glyph_cache_load
    clr.w   ($00FFFFFA).l
    jsr     GlyphCacheClear
.glyph_cache_load:
    move.l  $0008(a6),-(sp)
    jsr     $000FD490
    addq.l  #$4,sp
    move.w  ($00FFFFFA).l,d2
    subq.w  #$2,d2
    lsl.w   #$1,d2
    movea.l #$00FF1584,a0
    adda.w  d2,a0
    move.l  $0008(a6),d1
    move.w  d1,(a0)
    move.w  d0,$0002(a0)
    bra.s   .glyph_cache_done

.glyph_cache_hit:
    moveq   #$0,d0
    move.w  $0002(a0),d0
    bra.s   .glyph_cache_done

.glyph_cache_passthrough:
    move.l  $0008(a6),-(sp)
    jsr     $000FD490
    addq.l  #$4,sp

.glyph_cache_done:
    movem.l (sp)+,d1-d3/a0-a1
    unlk    a6
    rts
