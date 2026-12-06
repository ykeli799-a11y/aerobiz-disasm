; ===========================================================================
; ROM Data: $0D0000-$0DFFFF
; Remainder of old-string pointer map.
; ===========================================================================
    org     $0D0000
    incbin  "build/zh_pointer_map_part2.bin"
    dcb.b   $0E0000-*, $FF
