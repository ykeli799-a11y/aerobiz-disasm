; Full instruction listing extracted from the verified Traditional Chinese ROM.
; Generated with sega2asm v1.0.0. ROM and compressed streams are not included.
; Function-entry MOVEM opcodes manually decoded from bytes 48E7 303C and 48E7 3838.

        org     $003F72
MapBitstreamReadHelper:
        movem.l d2-d5/a4-a5,-(a7)       ; $003F72
        move.l  $1C(a7),d2              ; $003F76
        movea.l #$00FF1802,a3           ; $003F7A
        movea.l #$00FFBD56,a4           ; $003F80
        movea.l #$00FFBD54,a5           ; $003F86
        move.w  (a4),d0                 ; $003F8C
        roxl.w  d2,d0                   ; $003F8E
        move.w  d0,(a4)                 ; $003F90
        cmp.w   (a3),d2                 ; $003F92
        bls.s   .bits_buffered          ; $003F94
        sub.w   (a3),d2                 ; $003F96
        move.w  (a3),d0                 ; $003F98
        add.w   d0,d0                   ; $003F9A
        movea.l #$0004684C,a2           ; $003F9C
        move.w  ($0,a2,d0.w),d3         ; $003FA2
        and.w   (a5),d3                 ; $003FA6
        andi.l  #$0000FFFF,d3           ; $003FA8
        move.w  d3,d0                   ; $003FAE
        roxl.w  d2,d0                   ; $003FB0
        or.w    d0,(a4)                 ; $003FB2
        move.b  $1(a1),d0               ; $003FB4
        asl.w   #8,d0                   ; $003FB8
        move.b  (a1),d0                 ; $003FBA
        move.w  d0,(a5)                 ; $003FBC
        addq.l  #2,a1                  ; $003FBE
        moveq   #16,d0                  ; $003FC0
        sub.w   d2,d0                   ; $003FC2
        move.w  d0,(a3)                 ; $003FC4
        bra.s   .extract_bits           ; $003FC6
.bits_buffered:
        sub.w   d2,(a3)                 ; $003FC8
.extract_bits:
        moveq   #0,d0                   ; $003FCA
        move.w  (a3),d0                 ; $003FCC
        moveq   #0,d1                   ; $003FCE
        move.w  (a5),d1                 ; $003FD0
        asr.l   d0,d1                   ; $003FD2
        move.l  d1,d0                   ; $003FD4
        move.w  d2,d1                   ; $003FD6
        add.w   d1,d1                   ; $003FD8
        movea.l #$0004684C,a2           ; $003FDA
        and.w   ($0,a2,d1.w),d0         ; $003FE0
        or.w    d0,(a4)                 ; $003FE4
        movem.l (a7)+,d2-d5/a4-a5       ; $003FE6
        rts                             ; $003FEA

MapGraphicsDecompressor:
        movem.l d3-d5/a3-a5,-(a7)       ; $003FEC
        movea.l $1C(a7),a0              ; $003FF0
        movea.l $20(a7),a1              ; $003FF4
        movea.l #$00FFBD56,a3           ; $003FF8
        movea.l #$00003F72,a4           ; $003FFE
        clr.w   ($FF1802).l             ; $004004
        pea     ($0010).w               ; $00400A
        jsr     (a4)                    ; $00400E
        addq.l  #4,a7                   ; $004010
.control_byte:
        move.b  (a1)+,($FFA78C).l       ; $004012
        clr.w   d4                      ; $004018
.token:
        move.b  ($FFA78C).l,d0          ; $00401A
        btst    #7,d0                   ; $004020
        beq.s   .match                  ; $004024
        move.b  (a1)+,(a0)+             ; $004026
        bra.w   .next_token             ; $004028
.match:
        move.w  (a3),d0                 ; $00402C
        andi.w  #$8000,d0               ; $00402E
        beq.s   .length_2               ; $004032
        moveq   #1,d3                   ; $004034
        bra.w   .decode_offset          ; $004036
.length_2:
        move.w  (a3),d0                 ; $00403A
        andi.w  #$4000,d0               ; $00403C
        beq.s   .length_3               ; $004040
        move.w  (a3),d3                 ; $004042
        andi.l  #$00006000,d3           ; $004044
        moveq   #13,d0                  ; $00404A
        asr.l   d0,d3                   ; $00404C
        pea     ($0002).w               ; $00404E
        bra.w   .advance_length         ; $004052
.length_3:
        move.w  (a3),d0                 ; $004056
        andi.w  #$2000,d0               ; $004058
        beq.s   .length_4               ; $00405C
        move.w  (a3),d3                 ; $00405E
        andi.l  #$00003800,d3           ; $004060
        moveq   #11,d0                  ; $004066
        asr.l   d0,d3                   ; $004068
        pea     ($0004).w               ; $00406A
        bra.s   .advance_length         ; $00406E
.length_4:
        move.w  (a3),d0                 ; $004070
        andi.w  #$1000,d0               ; $004072
        beq.s   .length_5               ; $004076
        move.w  (a3),d3                 ; $004078
        andi.l  #$00001E00,d3           ; $00407A
        moveq   #9,d0                   ; $004080
        asr.l   d0,d3                   ; $004082
        pea     ($0006).w               ; $004084
        bra.s   .advance_length         ; $004088
.length_5:
        move.w  (a3),d0                 ; $00408A
        andi.w  #$0800,d0               ; $00408C
        beq.s   .length_6               ; $004090
        move.w  (a3),d3                 ; $004092
        andi.l  #$00000F80,d3           ; $004094
        ror.l   #7,d3                   ; $00409A
        pea     ($0008).w               ; $00409C
        bra.s   .advance_length         ; $0040A0
.length_6:
        move.w  (a3),d0                 ; $0040A2
        andi.w  #$0400,d0               ; $0040A4
        beq.s   .length_7               ; $0040A8
        move.w  (a3),d3                 ; $0040AA
        andi.l  #$000007E0,d3           ; $0040AC
        lsr.l   #5,d3                   ; $0040B2
        pea     ($000A).w               ; $0040B4
        bra.s   .advance_length         ; $0040B8
.length_7:
        move.w  (a3),d0                 ; $0040BA
        andi.w  #$0200,d0               ; $0040BC
        beq.s   .length_8               ; $0040C0
        move.w  (a3),d3                 ; $0040C2
        andi.l  #$000003F8,d3           ; $0040C4
        ror.l   #3,d3                   ; $0040CA
        pea     ($000C).w               ; $0040CC
        bra.s   .advance_length         ; $0040D0
.length_8:
        move.w  (a3),d3                 ; $0040D2
        andi.l  #$000001FC,d3           ; $0040D4
        roxr.l  #2,d3                   ; $0040DA
        addi.w  #$0080,d3               ; $0040DC
        cmpi.w  #$00FF,d3               ; $0040E0
        beq.w   .finish                 ; $0040E4
        pea     ($000D).w               ; $0040E8
.advance_length:
        jsr     (a4)                    ; $0040EC
        addq.l  #4,a7                   ; $0040EE
.decode_offset:
        andi.w  #$7FFF,(a3)             ; $0040F0
        cmpi.w  #$0800,(a3)             ; $0040F4
        bcc.s   .offset_2               ; $0040F8
        move.w  (a3),d2                 ; $0040FA
        andi.l  #$00000600,d2           ; $0040FC
        moveq   #9,d0                   ; $004102
        asr.l   d0,d2                   ; $004104
        pea     ($0007).w               ; $004106
        bra.w   .advance_offset         ; $00410A
.offset_2:
        cmpi.w  #$0C00,(a3)             ; $00410E
        bcc.s   .offset_3               ; $004112
        move.w  (a3),d2                 ; $004114
        andi.l  #$00000300,d2           ; $004116
        asr.l   #8,d2                   ; $00411C
        addq.w  #4,d2                   ; $00411E
        pea     ($0008).w               ; $004120
        bra.w   .advance_offset         ; $004124
.offset_3:
        cmpi.w  #$1800,(a3)             ; $004128
        bcc.s   .offset_4               ; $00412C
        moveq   #0,d2                   ; $00412E
        move.w  (a3),d2                 ; $004130
        subi.l  #$00000C00,d2           ; $004132
        andi.l  #$00000F80,d2           ; $004138
        ror.l   #7,d2                   ; $00413E
        addq.w  #8,d2                   ; $004140
        pea     ($0009).w               ; $004142
        bra.w   .advance_offset         ; $004146
.offset_4:
        cmpi.w  #$3000,(a3)             ; $00414A
        bcc.s   .offset_5               ; $00414E
        moveq   #0,d2                   ; $004150
        move.w  (a3),d2                 ; $004152
        subi.l  #$00001800,d2           ; $004154
        andi.l  #$00001FC0,d2           ; $00415A
        roxr.l  #6,d2                   ; $004160
        addi.w  #$0020,d2               ; $004162
        pea     ($000A).w               ; $004166
        bra.s   .advance_offset         ; $00416A
.offset_5:
        cmpi.w  #$4000,(a3)             ; $00416E
        bcc.s   .offset_6               ; $004172
        move.w  (a3),d2                 ; $004174
        andi.l  #$00001FFF,d2           ; $004176
        ori.l   #$00001000,d2           ; $00417C
        lsr.l   #5,d2                   ; $004182
        pea     ($000B).w               ; $004184
        bra.s   .advance_offset         ; $004188
.offset_6:
        cmpi.w  #$5000,(a3)             ; $00418A
        bcc.s   .offset_7               ; $00418E
        move.w  (a3),d2                 ; $004190
        andi.l  #$00001FFF,d2           ; $004192
        ori.l   #$00001000,d2           ; $004198
        asr.l   #4,d2                   ; $00419E
        pea     ($000C).w               ; $0041A0
        bra.s   .advance_offset         ; $0041A4
.offset_7:
        cmpi.w  #$6000,(a3)             ; $0041A6
        bcc.s   .offset_8               ; $0041AA
        move.w  (a3),d2                 ; $0041AC
        andi.l  #$00001FFF,d2           ; $0041AE
        ori.l   #$00001000,d2           ; $0041B4
        ror.l   #3,d2                   ; $0041BA
        pea     ($000D).w               ; $0041BC
        bra.s   .advance_offset         ; $0041C0
.offset_8:
        cmpi.w  #$7000,(a3)             ; $0041C2
        bcc.s   .offset_9               ; $0041C6
        move.w  (a3),d2                 ; $0041C8
        andi.l  #$00001FFF,d2           ; $0041CA
        ori.l   #$00001000,d2           ; $0041D0
        roxr.l  #2,d2                   ; $0041D6
        pea     ($000E).w               ; $0041D8
        bra.s   .advance_offset         ; $0041DC
.offset_9:
        move.w  (a3),d2                 ; $0041DE
        andi.l  #$00001FFF,d2           ; $0041E0
        ori.l   #$00001000,d2           ; $0041E6
        lsr.l   #1,d2                   ; $0041EC
        pea     ($000F).w               ; $0041EE
.advance_offset:
        jsr     (a4)                    ; $0041F2
        addq.l  #4,a7                   ; $0041F4
        moveq   #0,d0                   ; $0041F6
        move.w  d2,d0                   ; $0041F8
        move.l  a0,d1                   ; $0041FA
        sub.l   d0,d1                   ; $0041FC
        subq.l  #1,d1                   ; $0041FE
        movea.l d1,a2                   ; $004200
        clr.w   d2                      ; $004202
        bra.s   .copy_check             ; $004204
.copy_byte:
        move.b  (a2)+,(a0)+             ; $004206
        addq.w  #1,d2                   ; $004208
.copy_check:
        moveq   #0,d0                   ; $00420A
        move.w  d2,d0                   ; $00420C
        moveq   #0,d1                   ; $00420E
        move.w  d3,d1                   ; $004210
        addq.l  #1,d1                   ; $004212
        cmp.l   d1,d0                   ; $004214
        blt.s   .copy_byte              ; $004216
.next_token:
        move.b  ($FFA78C).l,d0          ; $004218
        add.b   d0,($FFA78C).l          ; $00421E
        addq.w  #1,d4                   ; $004224
        cmpi.w  #$0008,d4               ; $004226
        bcs.w   .token                  ; $00422A
        bra.w   .control_byte           ; $00422E
.finish:
        move.l  $1C(a7),d1              ; $004232
        move.l  a0,d0                   ; $004236
        sub.l   d1,d0                   ; $004238
        movem.l (a7)+,d3-d5/a3-a5       ; $00423A
        rts                             ; $00423E
