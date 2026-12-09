; Auto-generated from verified Traditional Chinese ROM disassembly.
; Two map follow-up call sites load pointer-table entry 5 ($0B754C).
; This excerpt records the exact call arguments and does not include ROM bytes.

; First use: $03C6CE
    move.l  ($0B754C).l,-(a7)
    pea     ($FF1804).l
    jsr     ($003FEC).l
    pea     ($0001A0).w
    pea     ($000400).w
    pea     ($FF1804).l
    jsr     ($004668).l

; Second use: $03C97A
    move.l  ($0B754C).l,-(a7)
    pea     ($FF1804).l
    jsr     ($003FEC).l
    pea     ($0001A0).w
    pea     ($000400).w
    pea     ($FF1804).l
    jsr     ($004668).l

; Both upload 0x1A0 tiles to VRAM tile address 0x0400.
; With 32 bytes per Mega Drive 4bpp tile, expected decoded output is 13,312 bytes.
