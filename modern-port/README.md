# Aerobiz Supersonic — Modern Reimplementation

This directory is a separate modern-language port track. It does not modify the original 68000 assembly/ROM localization build.

## Current scope

- C++20 platform-independent game-state model.
- Four player slots, city and aircraft catalogs, 40 route slots per player.
- Route creation, suspension/resumption and removal.
- Aircraft purchase with cash validation.
- Quarterly financial accumulator snapshots.
- Calendar month/quarter advancement.
- Automated unit tests and a CI build.

## Build and test

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/aerobiz_modern
```

## Fidelity policy

The original project analysis is the specification source. Rules that are not yet verified against the user's Traditional Chinese ROM are deliberately not invented. In particular, route revenue, operating costs, demand, AI strategy and scenario initialization remain unimplemented. This is an engineering foundation, not yet a playable recreation. SDL2 presentation and Android packaging are later milestones.
