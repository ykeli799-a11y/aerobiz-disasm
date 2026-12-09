# Modern Game Track

This is the new playable-game track for the Aerobiz-inspired remake.

**Direction:** original-inspired presentation and management flow; independently designed data and gameplay rules.

Start with [DESIGN.md](DESIGN.md). The previous reverse-engineering track remains untouched on the `modern-reimplementation` branch.

## Implemented foundation

The independent C++20 simulation lives in [engine](engine/):

- City and aircraft catalogs are editable CSV files in `engine/data/`.
- Airlines can purchase aircraft and own a fleet.
- Routes validate city pairs, aircraft ownership and per-aircraft assignment capacity, range, weekly frequency, ticket price, duplicate route IDs, and duplicate connections.
- Quarterly settlement estimates demand, applies seat capacity, calculates ticket revenue, flight operating cost, aircraft maintenance, and updates airline cash.
- Rival airlines on the same city pair reduce estimated demand.
- The game advances through quarters and years.
- CMake/CTest tests cover purchases, route validation, quarterly settlement, competition-ready route state, and route closure.
- GitHub Actions builds, tests, and runs a data-loading smoke test on changes to this engine.

## Build and run

From `modern-game/engine`:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/aerobiz_game
```

## Current state

- [x] Independent game branch and design direction.
- [x] Editable starter city and aircraft data.
- [x] New airline, aircraft purchase, and route-management model.
- [x] Independent passenger-demand and quarterly finance calculations.
- [x] Automated tests and dedicated GitHub Actions workflow.
- [ ] SDL2 world-map and original-inspired management screens.
- [ ] Interactive player turns and route/aircraft management UI.
- [ ] AI airline turn logic and campaign progression.
- [ ] Android landscape controls and APK packaging.

This is a simulation-core milestone, not yet a playable graphical game. The current economic formulas are intentionally new and tunable; they are not claimed to reproduce the original ROM.

## Visual reconstruction status

The old [web-preview](web-preview/) airline dashboard is a disposable prototype and is **not** the accepted game UI. Do not extend its tabs, layout, or invented map presentation.

The current visual work is driven by the original ROM and the verified Traditional Chinese ROM. The pre-game `NEW GAME / CONTINUE` menu has been captured at native 256×224 and matched pixel-for-pixel against the saved original reference. The next target is the actual NEW GAME confirmation/setup flow, followed by the in-game map/player panel and the separate management command menu. See [ROM_REFERENCE_BASELINE.md](ROM_REFERENCE_BASELINE.md) for verified addresses, capture results, and input tracing.
