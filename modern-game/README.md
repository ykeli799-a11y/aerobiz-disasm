# Modern Game Track

This is the new playable-game track for the Aerobiz-inspired remake.

**Direction:** original-inspired presentation and management flow; independently designed data and gameplay rules.

Start with [DESIGN.md](DESIGN.md). The previous reverse-engineering track remains untouched on the `modern-reimplementation` branch.

## Implemented foundation

The independent C++20 simulation lives in [engine](engine/):

- City and aircraft catalogs are editable CSV files in `engine/data/`.
- Airlines can purchase aircraft and own a fleet.
- Routes validate city pairs, aircraft ownership, range, weekly frequency, ticket price, and duplicate connections.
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

## Visual-first prototype

An interactive landscape web-screen prototype is available in [web-preview](web-preview/). It includes a world map, selectable cities, route drawing/creation, top-bar quarter and cash display, and management tabs. It is a visual interaction prototype; its placeholder quarter settlement is not yet connected to the C++ simulation core.

GitHub Actions publishes this folder to GitHub Pages when it is enabled for the repository. Check the **Publish playable web preview** workflow for the deployment URL and status.
