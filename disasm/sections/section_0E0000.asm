; ===========================================================================
; ROM Data: $0E0000-$0EFFFF
; Relocated Traditional Chinese text strings.
; ===========================================================================
    org     $0E0000
    incbin  "build/zh_text_blob.bin"
    dcb.b   $0F0000-*, $FF
