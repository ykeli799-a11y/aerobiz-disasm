; ===========================================================================
; ROM Data: $0C0000-$0CFFFF
; Chinese font tiles at $0C0000; pointer map begins at $0C8000.
; ===========================================================================
    org     $0C0000
    incbin  "build/zh_font_tiles.bin"
    dcb.b   $0C8000-*, $FF
    incbin  "build/zh_pointer_map_part1.bin"
