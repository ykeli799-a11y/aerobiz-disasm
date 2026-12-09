# ROM Reference Provenance

This project has two distinct ROM references. They must never be conflated.

| Role | User Library file | SHA-256 |
|---|---|---|
| Original/base ROM | `aerobiz(1)_3.bin` | `144e743cb18319c9f4594ddb5ce41c7f45dccf9b128c1b214e8fe1feccee4964` |
| Verified playable Traditional Chinese reference | `AEROBIZ_SUPERSONIC_繁體中文_已驗證參考ROM_3.md` (the bytes are a 1 MiB Mega Drive ROM despite the `.md` suffix) | `93d5cd2cc68bb9030470977eb6540aa84b1d948a7a66453e66b0cae14f20a819` |

## Important capture correction

The 2026-12-09 Actions run `48193531393` checked out branch
`traditional-chinese-localization` at commit
`8bcc8f6b86a1eaa4a05aa25fa718756f8902cf06`, ran `make all`, and produced
SHA-256 `144e743cb18319c9f4594ddb5ce41c7f45dccf9b128c1b214e8fe1feccee4964`.
That output matches the base ROM, **not** the user's verified Traditional Chinese
reference ROM.

Therefore, screenshots from run `48193531393` are useful only as provisional
layout/control-flow observations. They are not approved Chinese-text references
and must not be used to validate Traditional Chinese glyphs, wording, or text
placement. The user-verified ROM with SHA-256
`93d5cd2cc68bb9030470977eb6540aa84b1d948a7a66453e66b0cae14f20a819` is the
sole authority for Chinese text and Chinese-screen captures.

Do not replace this reference with a locally rebuilt ROM unless its complete
SHA-256 has been compared with the verified reference and the user has confirmed
that the resulting ROM is the same normal, playable Chinese version.
