# Emulator Reference Capture Log

## Confirmed capture

- Source: GitHub Actions run `48126812336` on branch `traditional-chinese-localization`, commit `8bcc8f6b86a1eaa4a05aa25fa718756f8902cf06`.
- Emulator: PlumSG headless, tag `v1.2.0`.
- Input ROM: CI-built localized ROM artifact `aerobiz-supersonic-build`.
- Captured frame: `frame_004200.png`.
- Resolution: 256 × 224 pixels (native Mega Drive H32 frame).
- Observed state: Aerobiz Supersonic title screen with `PUSH START` prompt.
- Artifact: `aerobiz-emulator-test`, artifact ID `16196129224` (expires 2027-01-07).

## Test correction

The previous CI script pressed Start at frame 3600, while the observed frame 3600 was still the cloud/intro transition. The screenshot at frame 4200 still showed the title screen. This did not verify entry into the game.

A follow-up capture workflow was added to the default branch and triggered for `modern-game`. It waits until frame 4800 before pressing Start, captures later states, and then presses Start again to test the next transition. Do not interpret the first title-screen screenshot as a gameplay screenshot.

## What this proves — and what it does not

- Proven: the CI-built localized ROM boots in PlumSG and reaches the original title screen at native resolution.
- Not yet proven: scenario selection, main gameplay map, management menu, or 90% visual parity in the new renderer.
- The screenshots are reference material only; the new remake renderer has not yet been compared against them.

Run links:

- Original boot test: https://github.com/ykeli799-a11y/aerobiz-disasm/actions/runs/48126812336
- Follow-up timed capture: https://github.com/ykeli799-a11y/aerobiz-disasm/actions/runs/48184093190

## Extended navigation capture

The next capture run extends to frame 18,000. It confirms the title/menu sequence, then sends A at frame 9,600 to select the highlighted `NEW GAME` option and captures the following state. A later Start press is included as a probe for the scenario/gameplay transition. This is a diagnostic input sequence, not yet a verified scenario-selection walkthrough.

## First post-title menu recovered

From the same emulator artifact, `frame_007800.png` is the first confirmed post-title menu state. It shows the original world map as the background and a framed two-row menu with `NEW GAME` and `CONTINUE` near the bottom. The frame is 256 × 224 pixels. This is a genuine ROM-rendered reference image and the first usable menu-screen comparison target; it is not the main in-turn management menu yet.

The follow-up capture run `48184584067` extends the input sequence by pressing A on the highlighted `NEW GAME` entry and capturing the subsequent state. Its result is pending at the time of this note.
