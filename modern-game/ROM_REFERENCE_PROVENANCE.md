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

## Direct capture from the user's verified ROM (2026-12-09)

The verified library ROM was run directly (not rebuilt) in PlumSG v1.2.0.
Its SHA-256 was checked before capture and equals the reference hash above.
The ROM identifies itself as `AEROBIZ SUPERSONIC`; its title screen visibly says
`航空產業II 中文版`.

Observed boot/menu sequence from the verified ROM:
- Frame 12600: Traditional Chinese title screen, including `航空產業II 中文版`.
- Frame 13800: world-map main menu, `新遊戲 / 繼續`.
- Frame 14400: scenario selection; entries show 1955–1975, 1970–1990,
  1985–2005, and 2000–2020. The first entry is selected.
- Frame 15000: scenario confirmation with Chinese scenario description and
  aircraft list (B707, DC8, B727, B737, DC9, Caravelle).
- Frame 15600: difficulty selection, with 入門 / 容易 / 一般 / 较難 / 超難
  and 水準 1–5.

Input sequence used after the observed title: press Start to reach the new-game
menu, then press C to advance through scenario confirmation and difficulty.
These are direct screenshots from the verified user ROM; they supersede all
earlier screenshots from the mismatched rebuilt ROM for Chinese text/layout
validation. The first playable world-map screen after difficulty/player setup
still needs to be captured from this verified ROM.

The emulator binary was built on Ubuntu 24.04 to remain runnable in the
current Debian 13 container (glibc 2.41); the earlier Ubuntu-latest binary
required glibc 2.43 and could not run here.

## Continued direct capture from the verified ROM — player and region setup

The verified ROM was materialized again from the user's Library on 2026-12-09.
Its SHA-256 was rechecked and remains exactly
`93d5cd2cc68bb9030470977eb6540aa84b1d948a7a66453e66b0cae14f20a819`.
The same PlumSG v1.2.0 headless binary was downloaded from successful Actions
run `48196763966` and used locally; the ROM itself was not uploaded to GitHub.

Additional screens captured directly from that verified ROM:

- Player-count selection: the difficulty menu advances after holding Down
  long enough to register the selection, then confirming with C.
- Region selection: confirming the default one-player selection with C opens
  the world overview and region label (Europe is the current default).
- Europe city-selection map: confirming the region with C zooms into the
  European city map with the original city markers and the localized dialogue
  panel.

The confirmed transition sequence, expressed as actions from each saved menu
state, is:
1. Difficulty menu: Down (held; short 4-frame taps were not sufficient in the
   earlier tests), then C.
2. Player-count menu: C (default one-player selection).
3. Region menu: C (default Europe selection).
4. Europe city-selection map appears.

The native 256x224 captures are preserved locally as
`down60-c.png`, `after-player-count.png`, and
`after-region-confirm.png`; a three-screen contact sheet was generated for
review. This is **not yet** the first stable gameplay HUD/map screen. The next
unresolved step is selecting/confirming a home-base city and capturing the
actual in-game map with the player information panel.

Do not infer that an unchanged city map means a city was selected. The city
cursor/selection input and transition into the first gameplay screen remain
unverified.

## Workflow provenance warning

The GitHub Actions workflow `.github/workflows/rom-screen-reference.yml`
still checks out `traditional-chinese-localization` and runs `make all`.
That build is not the user's verified ROM (as proven by the hash mismatch
above). Its screenshots must remain labelled provisional and must not be
described as direct captures of the verified Chinese ROM. The verified ROM is
kept in the user's private Library and is only used for local reference capture;
it must not be committed or uploaded as a public workflow artifact.

## First playable gameplay screen reached (2026-12-09)

The verified-ROM capture has now progressed beyond player/region setup. Paris was
selected as the home base, the airline setup defaults were confirmed, and the
opening advisor/route prompt was dismissed. The first stable gameplay HUD is
captured directly from the same verified ROM:

- Screenshot: `verified-main-gameplay.png`, native 256x224.
- VDP dump: `verified-main-gameplay.vdp`, 65,776 bytes.
- RAM dump: `verified-main-gameplay.ram`, 65,536 bytes.
- Screenshot SHA-256:
  `a7fd05e6c2afe01b2d4f6d69e796defa776236cda6b98b4a65aa5661e32b99de`.
- VDP dump SHA-256:
  `27e57d3e5b74c6686723e30fbf8b4f40a3023aa2908b157ae8ba06ab510625d1`.

The screen visibly contains the original world map, Paris home-base marker,
localized date, command icon strip, and company/capital display. The prompt
`從巴黎開闢新航線，請選到達城市` is a setup/tutorial overlay; pressing B
dismisses it and reveals the actual gameplay HUD.

See
[`main-game-menu.md`](ROM_SCREEN_RECONSTRUCTION/main-game-menu.md)
for the verified saved-state input path and implementation implications.
