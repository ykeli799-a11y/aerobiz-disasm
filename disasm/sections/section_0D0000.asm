; ===========================================================================
; ROM Data: $0D0000-$0DFFFF
; First 64 KiB of the old-string pointer map.
; ===========================================================================
    org     $0D0000
    incbin  "build/zh_pointer_map_part1.bin"
    dcb.b   $0E0000-*, $FF
