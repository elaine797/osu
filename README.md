# Osu!-Style Rhythm Game (Raylib C Project)

A browser-playable rhythm game written in C with [Raylib](https://www.raylib.com/) and compiled to WebAssembly.

## Gameplay

- Circles appear on screen with an approaching outline
- Hover the mouse over a circle and press **Z** at the right timing to hit it
- Hit circles in the order they spawn
- Scoring is timing-based: **300 / 200 / 100 / 50**, plus miss detection
- If you miss more than half the circles, you fail

## Features

- **Beatmap parser** — reads `.osu` files, extracting hit objects, CircleSize, ApproachRate and audio filename
- **Timing and accuracy engine** — shrinks the approach circle over time and scores based on how close the outline is to the hit circle
- **Song and difficulty selection** — three songs (Facade, Harumachi Clover, Rockefeller Street) with Normal / Hard / Insane difficulties
- **Multi-screen state machine** — menu → song select → difficulty select → gameplay → results
- **Audio** — background music streamed with Raylib, synced to beatmap timing

## Tech

- **Language:** C
- **Library:** Raylib
- **Target:** WebAssembly (Emscripten, built via the POP toolchain)
- **Environment:** CSCT Cloud (Linux)

## Controls

| Input | Action |
|---|---|
| Mouse hover | Aim at a circle |
| `Z` | Hit the circle under the cursor |
| Mouse click | Select menu buttons |

## Credits

Beatmaps are from the official osu! beatmap listings: https://osu.ppy.sh/beatmapsets

- **Facade** — mapped by miraie & blackwinterwells
- **Rockefeller Street** — mapped by Getter Jaani
- **Harumachi Clover** — mapped by Will Stetson

## Building

```bash
/opt/pop/bin/build-wasm.sh src/main.c
