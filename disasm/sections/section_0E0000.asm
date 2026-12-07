; ===========================================================================
; ROM Data: $0E0000-$0EFFFF
; Pointer-map tail at $0E0000; translated strings at $0E1000.
; ===========================================================================
    org     $0E0000
    incbin  "build/zh_pointer_map_part2.bin"
    dcb.b   $0E1000-*, $FF
    org     $0E1000
    incbin  "build/zh_text_blob.bin"
    dcb.b   $0F0000-*, $FF
