# Cheesy Does It

A little mouse balances on a rolling wheel of cheese and travels the world: Paris rooftops, a hillside harbor, a Japanese garden, a sea of clouds, grandma's kitchen. Hold to charge your jump, keep your balance, and race up to three friends on the same screen.

Made with Unreal Engine 5.9 and C++. In development, planned for Steam.

![Menu](https://raw.githubusercontent.com/yoyemanct/cheesy-does-it/entregas/capturas/idioma_en_menu.jpg)

| Japan | Sky Waltz |
|---|---|
| ![Japan](https://raw.githubusercontent.com/yoyemanct/cheesy-does-it/entregas/capturas/14_japon_a.jpg) | ![Sky Waltz](https://raw.githubusercontent.com/yoyemanct/cheesy-does-it/entregas/capturas/vals_cielo3_12s.jpg) |
| **Harbor** | **Four-player race** |
| ![Harbor](https://raw.githubusercontent.com/yoyemanct/cheesy-does-it/entregas/capturas/12_puerto_a.jpg) | ![Race](https://raw.githubusercontent.com/yoyemanct/cheesy-does-it/entregas/capturas/17_carrera_japon.jpg) |

Screenshots are from the game running in Unreal Engine.

## What works today

This branch, `main`, is the version compiled and packaged for Windows on December 23, 2026. Since then, two test courses and three test wheels were removed from it, and it has not been compiled again. It includes:

- Ten courses, from a gentle tutorial to an expert course in the sky.
- Same-screen play for 2 to 4: races on every course, plus an arena game.
- Menus, settings and results in Spanish and English.
- Music and sounds for each place.

Written and tested outside the engine, but not yet compiled in Unreal: medals, replays, ghosts, a daily challenge, rematches, and Portuguese, Japanese and Chinese text.

So far the game has been tested with simulated players. Testing with people comes next.

## How it is built

- **Physics** (`Source/CheesyDoesIt/RCCore`): plain C++ with no engine code, at a fixed 120 steps per second. It runs and is tested without opening Unreal.
- **Game** (`RCGame`): connects the physics to Unreal, along with levels, cameras, light and sound.
- **Interface** (`RCUI`): Slate, written in C++.
- **Levels** (`Content/Data`): JSON files with each place's course and decoration.
- **Tests** (`Tests`): simulated players that finish every course, random-input runs that look for physics faults, and frame-rate measurements.

## Build it

You need Windows, Unreal Engine 5.9 and Visual Studio.

1. Clone the `main` branch: `git clone -b main https://github.com/yoyemanct/cheesy-does-it`
2. Open `CheesyDoesIt.uproject` and accept when Unreal offers to compile.
3. Press **Play**.

The full guide is in [docs/compilar.md](docs/compilar.md), in Spanish. Code comments and notes are also in Spanish.

## Branches

- `main`: the game.
- `entrada`: finished parts waiting to be added to the game. See [ORDEN.md](https://github.com/yoyemanct/cheesy-does-it/blob/entrada/ORDEN.md).
- `entregas`: screenshots and progress notes.

## How AI is used

The code, 3D models, music arrangements and tests were made with Claude, by Anthropic, under the author's direction.

## Credits and license

- Code: [MIT](https://github.com/yoyemanct/cheesy-does-it/blob/entrada/LICENSE). Original art and audio: [CC BY 4.0](https://github.com/yoyemanct/cheesy-does-it/blob/entrada/ASSETS-LICENSE.md).
- Fonts, under the SIL Open Font License: Chango and Rubik here; Dela Gothic One, M PLUS Rounded 1c and Noto Sans SC in `entrada`.
- Public domain (CC0) recordings: VCSL, VSCO 2 CE, FreePats, sfzinstruments, Kenney.
- Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal Engine is not included here and has its own license.
