# Aerobiz-style Modern Game — Design Direction

## Decision

This branch starts the playable modern remake as a **new game implementation**.

- Recreate the original game's overall presentation, screen organization, information density, menu flow, and airline-management feel.
- Define all gameplay data, formulas, balancing, and computer-player behavior independently.
- Do not spend implementation time reverse-engineering 68000 routines unless a specific finding is useful as optional reference.
- Keep the original reverse-engineering work on `modern-reimplementation`; do not overwrite it.

## Product goals

1. A complete airline-management game loop: start a company, choose cities, buy aircraft, open routes, set service, earn revenue, pay costs, compete, and finish a campaign.
2. A world map with city markers and route lines as the main navigation surface.
3. Original-inspired menus and compact management panels rather than a generic modern dashboard.
4. Readable UI on desktop and Android landscape screens.
5. Data-driven game rules so aircraft, cities, route demand, prices, events, and AI difficulty can be changed without rewriting the engine.

## New game rules (initial design, all values provisional)

### World and cities
Each city has:
- stable ID and display name
- map position
- population and economic strength
- passenger-demand index
- airport capacity and airport level
- regional tags

City demand is generated from population, economic strength, regional attraction, season, and events. Values are authored in data files and can be tuned.

### Aircraft
Each aircraft model has:
- purchase price
- seat capacity
- range
- cruise-speed rating
- fuel-efficiency rating
- maintenance cost
- operating-cost coefficient
- introduction and retirement years (optional)

Aircraft performance and costs are new balance values, not claimed to match the original ROM.

### Routes
A route connects two cities and stores:
- assigned aircraft/frequency
- ticket price
- service level
- route status

Demand is estimated from both cities' demand, distance suitability, ticket price, service, and competition. Revenue is passengers carried multiplied by ticket price. Costs include fuel, maintenance allocation, airport fees, and staffing. The engine must expose each factor separately for easy balancing.

### Competition and AI
Each AI airline has cash, fleet, route network, and a strategy profile. AI turns use the same public rules as the player, with difficulty changing decision quality and starting resources rather than secretly changing arithmetic.

### Time and finance
The game advances in clear turns (initial target: one quarter per turn). Every settlement produces an inspectable income/expense breakdown. No hidden magic multipliers.

## Presentation direction

- Rebuild the original-style information hierarchy: world map, airline status, city/route details, aircraft purchase, finance, and event/quarter summary screens.
- Use newly authored UI assets and typography. Do not assume ROM graphics can be reused.
- Prioritize faithful layout and interaction patterns over pixel-perfect copying at the first milestone.
- All important panels must fit a phone in landscape; support scrolling or tabs where necessary.

## Technical direction

- C++20 simulation/core library.
- SDL2 presentation and input layer.
- Data files (JSON or a similarly simple text format) for city, aircraft, airline, event, and balance definitions.
- Deterministic simulation tests with fixed seeds.
- CMake + GitHub Actions for build and tests.
- Android packaging is a later milestone after the desktop game loop is stable.

## Milestones

1. **Foundation:** define data schemas, game state, turn progression, and deterministic tests.
2. **First playable loop:** map, city selection, aircraft purchase, route creation, quarterly settlement.
3. **Competition:** AI airlines, route competition, events, campaign progression.
4. **Original-inspired UI pass:** menus, panels, typography, map presentation, and summary screens.
5. **Android:** landscape touch controls, performance pass, and APK packaging.

## Explicit non-goals

- No more exhaustive 68000 reverse engineering as a prerequisite.
- No claim that the new formulas are the original game's formulas.
- No placeholder-only demo presented as a finished remake.
- No Android/APK completion claim until an actual build is produced and tested.
