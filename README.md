# Cheesy Does It

**Cheesy Does It** is an independent game project developed by `yoyemanct`.

> **Development status:** this repository contains an evolving Unreal Engine project and integration work. Some subsystems have been tested outside Unreal, but the project has not yet been fully compiled, packaged, or validated in the Unreal Editor. See the component-level `LEEME.md` files before attempting an integration.

## What is in this repository

The source tree includes C++ gameplay and simulation code, Unreal integration patches and assets, tools and tests, interface resources, level content, audio, and multilingual UI material.

The project currently includes work on:
- Gameplay, physics, movement and race systems.
- Menus, interface, save/replay flows and medals.
- Multiple environments and level concepts.
- 3D models, textures, illustrations, music and sound effects.
- Spanish and English UI, with additional language work in progress.

This is a work in progress, not a claim of a finished or release-ready game.

## Getting started

There is not yet a single verified, end-to-end build procedure for the complete repository. Start by reading:
1. [ORDEN.md](ORDEN.md) for the intended integration order.
2. The relevant `LEEME.md` inside each component folder.
3. The Unreal-specific instructions before applying patches or importing assets.

The notes identify which tests were run outside Unreal and which steps still require compilation or validation in the actual engine. Do not assume that a passing standalone test means the Unreal project has been built successfully.

## Tests and validation

Test results are documented in the relevant component notes. Many tests exercise standalone C++ simulations, UI harnesses, scripts, or browser-rendered previews. These are useful development checks but are not substitutes for:
- Building the complete project with the intended Unreal Engine version.
- Importing all assets in the editor.
- Testing packaged Development and Shipping builds.
- Testing supported controllers, resolutions, performance and save/replay behavior on target hardware.

## Languages

Spanish and English are documented in the UI notes. Portuguese, Japanese and Simplified Chinese work is also present, but the notes state that some translations have not yet been reviewed by native speakers and have not been validated in Unreal. Please treat those languages as work in progress.

## Licensing

- Original source code is offered under the [MIT License](LICENSE).
- Original art and audiovisual assets are offered under [CC BY 4.0](ASSETS-LICENSE.md), subject to the exclusions and provenance conditions stated there.
- Third-party materials retain their own licenses and notices. Do not assume that this repository-wide licensing overrides an individual font, library, engine, plugin, or other third-party license.

If you redistribute or adapt any material, check the applicable license for that specific file and preserve required notices and attribution.

## Contributions

Bug reports, reproducible test cases, documentation improvements and carefully scoped pull requests are welcome. Please explain the exact engine version, build configuration, steps to reproduce, and whether the result was verified inside Unreal.

## Disclaimer

This project is provided as-is. It is an independent development project and is not affiliated with, endorsed by, or sponsored by Epic Games or Unreal Engine.
