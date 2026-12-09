# Map bit-mask table at `$004684C`

Extracted locally from the user's verified Traditional Chinese reference ROM with the repository's `sega2asm` v1.0.0 toolchain. The ROM and compressed asset bytes are not included.

The helper indexes this word table at `2 * bit_count`; 17 entries cover counts 0 through 16.

| Bit count | ROM address | Word |
|---:|---:|---:|
| 0 | `$04684C` | `$0000` |
| 1 | `$04684E` | `$0001` |
| 2 | `$046850` | `$0003` |
| 3 | `$046852` | `$0007` |
| 4 | `$046854` | `$000F` |
| 5 | `$046856` | `$001F` |
| 6 | `$046858` | `$003F` |
| 7 | `$04685A` | `$007F` |
| 8 | `$04685C` | `$00FF` |
| 9 | `$04685E` | `$01FF` |
| 10 | `$046860` | `$03FF` |
| 11 | `$046862` | `$07FF` |
| 12 | `$046864` | `$0FFF` |
| 13 | `$046866` | `$1FFF` |
| 14 | `$046868` | `$3FFF` |
| 15 | `$04686A` | `$7FFF` |
| 16 | `$04686C` | `$FFFF` |

