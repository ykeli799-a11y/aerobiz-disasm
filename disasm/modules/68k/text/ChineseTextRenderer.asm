; ============================================================================
; ChineseTextRenderer -- 16x16 1bpp CJK renderer from the supplied working ROM.
; Entry $0FD000; font base $0C2000; 32 bytes per glyph.
; Original 68000 machine-code body, preserved byte-for-byte for compatibility.
; ============================================================================
    org     $0FD000
    dc.w    $4E56,$FF6C,$48E7,$3F3C,$246E,$0008,$267C,$00FF ; $0FD000
    dc.w    $128A,$33FC,$0000,$00FF,$FFFC,$49EE,$FF7C,$4BEE ; $0FD010
    dc.w    $FF74,$2D4C,$FF78,$200C,$7242,$D081,$2A80,$7000 ; $0FD020
    dc.w    $3013,$7220,$4EB9,$0003,$E146,$3680,$7000,$3039 ; $0FD030
    dc.w    $00FF,$BDA6,$7220,$4EB9,$0003,$E146,$33C0,$00FF ; $0FD040
    dc.w    $BDA6,$426E,$FF70,$3D53,$FF72,$4245,$4244,$4247 ; $0FD050
    dc.w    $4246,$6000,$0386,$1D6A,$0001,$FF6F,$3013,$B079 ; $0FD060
    dc.w    $00FF,$1000,$6500,$000A,$0C03,$001B,$6600,$0028 ; $0FD070
    dc.w    $2F0A,$4EB9,$000F,$D56A,$588F,$0280,$0000,$FFFF ; $0FD080
    dc.w    $7200,$3213,$D081,$5380,$7200,$3239,$00FF,$1000 ; $0FD090
    dc.w    $B081,$6D00,$0030,$4878,$0001,$3005,$2F00,$486E ; $0FD0A0
    dc.w    $FF70,$486E,$FF72,$486E,$FF74,$486E,$FF78,$2F0C ; $0FD0B0
    dc.w    $4EB9,$0003,$ABA6,$4FEF,$001C,$7801,$0C03,$0020 ; $0FD0C0
    dc.w    $6700,$0316,$0C03,$000A,$6600,$0032,$4A44,$6600 ; $0FD0D0
    dc.w    $0026,$4878,$0001,$3005,$2F00,$486E,$FF70,$486E ; $0FD0E0
    dc.w    $FF72,$486E,$FF74,$486E,$FF78,$2F0C,$4EB9,$0003 ; $0FD0F0
    dc.w    $ABA6,$4FEF,$001C,$4244,$6000,$02DE,$4A47,$6700 ; $0FD100
    dc.w    $0050,$42A7,$3005,$2F00,$486E,$FF70,$486E,$FF72 ; $0FD110
    dc.w    $486E,$FF74,$486E,$FF78,$2F0C,$4EB9,$0003,$ABA6 ; $0FD120
    dc.w    $4878,$0001,$4EB9,$0001,$E2F4,$4FEF,$0020,$3400 ; $0FD130
    dc.w    $4A42,$6700,$000A,$BC42,$6700,$0004,$4247,$4A42 ; $0FD140
    dc.w    $6700,$000A,$7000,$3006,$6000,$0004,$7000,$3C00 ; $0FD150
    dc.w    $4A79,$00FF,$128C,$6700,$000A,$343C,$8404,$6000 ; $0FD160
    dc.w    $0006,$343C,$0404,$0C03,$0020,$6600,$003E,$4A79 ; $0FD170
    dc.w    $00FF,$128C,$6700,$001A,$206E,$FF78,$54AE,$FF78 ; $0FD180
    dc.w    $30BC,$8000,$2055,$5495,$30BC,$8000,$6000,$0012 ; $0FD190
    dc.w    $206E,$FF78,$54AE,$FF78,$4250,$2055,$5495,$4250 ; $0FD1A0
    dc.w    $5253,$526E,$FF70,$6000,$FF4E,$0C03,$0021,$6500 ; $0FD1B0
    dc.w    $00BE,$0C03,$007E,$6200,$0056,$4A79,$00FF,$1800 ; $0FD1C0
    dc.w    $6700,$0006,$6000,$001A,$7800,$1803,$0644,$FFE0 ; $0FD1D0
    dc.w    $D444,$6000,$0082,$4A79,$00FF,$1800,$6700,$0078 ; $0FD1E0
    dc.w    $2F03,$4EB9,$000F,$D418,$588F,$2400,$5242,$4A79 ; $0FD1F0
    dc.w    $00FF,$FFFC,$6700,$0006,$6000,$000C,$206E,$FF78 ; $0FD200
    dc.w    $54AE,$FF78,$4250,$2055,$5495,$3080,$6092,$0C03 ; $0FD210
    dc.w    $0080,$6D00,$005A,$0C03,$0090,$6C00,$0052,$528A ; $0FD220
    dc.w    $1012,$E18B,$1600,$2F03,$4EB9,$000F,$D640,$588F ; $0FD230
    dc.w    $2400,$5442,$206E,$FF78,$58AE,$FF78,$30C0,$5240 ; $0FD240
    dc.w    $3080,$2055,$5895,$30C2,$5242,$3082,$5253,$526E ; $0FD250
    dc.w    $FF70,$6000,$FF4C,$206E,$FF78,$54AE,$FF78,$3082 ; $0FD260
    dc.w    $4A79,$00FF,$128C,$6700,$FF32,$6000,$FF18,$0C03 ; $0FD270
    dc.w    $001B,$6600,$0164,$4A6E,$FF70,$6700,$0038,$102E ; $0FD280
    dc.w    $FF6F,$2F00,$4EB9,$0003,$ACB2,$588F,$4A40,$6700 ; $0FD290
    dc.w    $0024,$42A7,$3005,$2F00,$486E,$FF70,$486E,$FF72 ; $0FD2A0
    dc.w    $486E,$FF74,$486E,$FF78,$2F0C,$4EB9,$0003,$ABA6 ; $0FD2B0
    dc.w    $4FEF,$001C,$528A,$7000,$102E,$FF6F,$723D,$B001 ; $0FD2C0
    dc.w    $6700,$004E,$7252,$B001,$6700,$006A,$7245,$B001 ; $0FD2D0
    dc.w    $6700,$0076,$7247,$B001,$6700,$0082,$7257,$B001 ; $0FD2E0
    dc.w    $6700,$008C,$724D,$B001,$6700,$0096,$7250,$B001 ; $0FD2F0
    dc.w    $6700,$00CE,$7243,$B001,$6700,$009A,$7244,$B001 ; $0FD300
    dc.w    $6700,$00A8,$7246,$B001,$6700,$00AA,$6000,$00CA ; $0FD310
    dc.w    $7000,$528A,$1012,$0640,$FFE0,$33C0,$00FF,$BDA6 ; $0FD320
    dc.w    $7000,$528A,$1012,$0640,$FFE0,$3680,$3D40,$FF72 ; $0FD330
    dc.w    $6000,$00A6,$7000,$528A,$1012,$0640,$FFE0,$33C0 ; $0FD340
    dc.w    $00FF,$1290,$6000,$0092,$7000,$528A,$1012,$0640 ; $0FD350
    dc.w    $FFE0,$33C0,$00FF,$1000,$6000,$007E,$7E01,$42A7 ; $0FD360
    dc.w    $4EB9,$0001,$E1EC,$588F,$3C00,$6000,$006C,$4878 ; $0FD370
    dc.w    $0001,$4878,$000E,$4EB8,$0D64,$508F,$6000,$005A ; $0FD380
    dc.w    $4A45,$6600,$0008,$7001,$6000,$0004,$7000,$3A00 ; $0FD390
    dc.w    $6000,$0046,$4280,$528A,$1012,$0640,$FFFF,$207C ; $0FD3A0
    dc.w    $00FF,$FFFA,$3080,$6000,$0030,$5379,$00FF,$BDA6 ; $0FD3B0
    dc.w    $6000,$0026,$33FC,$0001,$00FF,$FFFC,$6000,$001A ; $0FD3C0
    dc.w    $528A,$0C12,$0031,$6600,$0008,$7001,$6000,$0004 ; $0FD3D0
    dc.w    $7000,$33C0,$00FF,$128C,$528A,$1612,$6600,$FC78 ; $0FD3E0
    dc.w    $42A7,$3005,$2F00,$486E,$FF70,$486E,$FF72,$486E ; $0FD3F0
    dc.w    $FF74,$486E,$FF78,$2F0C,$4EB9,$0003,$ABA6,$4CEE ; $0FD400
    dc.w    $3CFC,$FF44,$4E5E,$4E75,$4E56,$FF7C,$48E7,$7FFC ; $0FD410
    dc.w    $262E,$0008,$C6BC,$0000,$00FF,$0483,$0000,$0021 ; $0FD420
    dc.w    $0683,$0000,$8405,$2003,$4CDF,$3FFE,$4E5E,$4E75 ; $0FD430
    dc.w    $207C,$00FF,$FFFA,$0250,$0FFF,$0C50,$00E0,$6F00 ; $0FD440
    dc.w    $0006,$30BC,$0000,$4280,$3010,$4E75,$207C,$00FF ; $0FD450
    dc.w    $FFFA,$0250,$0FFF,$5250,$0C50,$00E0,$6F00,$0006 ; $0FD460
    dc.w    $30BC,$0000,$4E75,$207C,$00FF,$FFFA,$0250,$0FFF ; $0FD470
    dc.w    $5450,$0C50,$00E0,$6F00,$0006,$30BC,$0000,$4E75 ; $0FD480
    dc.w    $4E56,$FF7C,$48E7,$7FFC,$262E,$0008,$C6BC,$0000 ; $0FD490
    dc.w    $FFFF,$0483,$0000,$8140,$EB8B,$C6BC,$000F,$FFFF ; $0FD4A0
    dc.w    $207C,$000C,$2000,$D1C3,$2648,$42AE,$FFFC,$302E ; $0FD4B0
    dc.w    $FFFE,$EB48,$41EE,$FF7C,$43F0,$0000,$2449,$7A00 ; $0FD4C0
    dc.w    $181B,$143C,$0080,$7600,$1E04,$CE02,$6700,$0008 ; $0FD4D0
    dc.w    $7E70,$6000,$0004,$7E00,$1002,$E208,$1400,$1C04 ; $0FD4E0
    dc.w    $CC02,$6700,$0008,$7C07,$6000,$0004,$7C00,$1002 ; $0FD4F0
    dc.w    $E208,$1400,$1007,$D006,$14C0,$5283,$7004,$B083 ; $0FD500
    dc.w    $6EC6,$5285,$7008,$B085,$6EB6,$52AE,$FFFC,$7004 ; $0FD510
    dc.w    $B0AE,$FFFC,$6E98,$42A7,$4EB9,$000F,$D440,$2400 ; $0FD520
    dc.w    $E38A,$0682,$0000,$045F,$2602,$EB4A,$7000,$3002 ; $0FD530
    dc.w    $2F00,$486E,$FF7C,$4878,$0040,$4878,$0002,$4878 ; $0FD540
    dc.w    $0005,$4EB8,$0D64,$4FEF,$0018,$4EB9,$000F,$D476 ; $0FD550
    dc.w    $2003,$4CDF,$3FFE,$4E5E,$4E75,$2F02,$206F,$0008 ; $0FD560
    dc.w    $4242,$0C10,$0020,$6700,$0088,$0C10,$000A,$6700 ; $0FD570
    dc.w    $0080,$0C10,$0080,$6C00,$0078,$4A10,$6700,$0072 ; $0FD580
    dc.w    $0C10,$001B,$6600,$0062,$5288,$7000,$1010,$723D ; $0FD590
    dc.w    $B001,$6700,$005C,$7257,$B001,$6700,$0054,$724D ; $0FD5A0
    dc.w    $B001,$6700,$004C,$7252,$B001,$6700,$0036,$7245 ; $0FD5B0
    dc.w    $B001,$6700,$002E,$7250,$B001,$6700,$0026,$7247 ; $0FD5C0
    dc.w    $B001,$6700,$0026,$7243,$B001,$6700,$001E,$7244 ; $0FD5D0
    dc.w    $B001,$6700,$0016,$7246,$B001,$6700,$000E,$6000 ; $0FD5E0
    dc.w    $000A,$5288,$6000,$0004,$5242,$5288,$6000,$FF74 ; $0FD5F0
    dc.w    $3002,$241F,$4E75 ; $0FD600


; ---------------------------------------------------------------------------
; Stable glyph cache for the long manufacturer notice.
; 112 entries: [16-bit renderer code, 16-bit returned tile index].
; Cache table RAM: $FF1584-$FF1743 (448 bytes).
; ---------------------------------------------------------------------------
    org     $0FD620
GlyphCacheClear:
    movea.l #$00FF1584,a0
    moveq   #111,d0
.glyph_cache_clear_loop:
    clr.l   (a0)+
    dbra    d0,.glyph_cache_clear_loop
    rts

; Entry ABI matches the original $0FD490 glyph loader.
; When cache mode is off, delegate unchanged to the original loader.
; When on, reuse the tile index for any glyph already loaded on this page.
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
    ; The original allocator wraps at $00E0. Clear our lookup table at
    ; the same boundary so no entry can point at a tile that was recycled.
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
