![Gex: Enter the Gecko — REZengineered](assets/logo02.png)

# Gex: Enter the Gecko — REZengineered

[English](README.md) | [Español](README_ES.md)

**A native PC port rebuilt through reverse engineering and Direct3D 11.**

Our goal is to preserve and modernize the original PC version of *Gex: Enter the Gecko* by first understanding how it works and then building a native implementation that retains its original behavior and personality.

This is neither a remake built on an unrelated engine nor a simple modification of the original executable. We are developing our **own native port**, guided by analysis of the PC release and verifiable technical evidence.

> **Current status:** the native foundation (window, frame loop, audio path and Direct3D 11 renderer) is implemented. MAP7 and the main-menu scene are being integrated; the dynamic menu actors are rendered in DX11. For the tuxedo host, S-31 reconstructed the original Q12 per-vertex lighting, S-33 restored the textured materials, scale and sub-part idle animation, S-34 proved that the original 334-vertex/615-polygon model matches the port, and S-35 reproduced the original host render path with back-face culling and far-to-near depth buckets. S-35 was validated with real DX11 captures across 10 poses and 31 test blocks (231,727 checks, 0 failures). **The user has approved the visual progress shown in the reviewed captures:** the host now looks very close to the original. This approval is limited to the reviewed results; exhaustive frame-by-frame validation and residual facial differences are still open. S-36 completed that facial audit of the mouth and snout without changing code: `orig_ref.png` is pixel-identical to real frame n=307, which matches traced pose **1456**, not 1458 (≈+3 game frames per captured frame; 1456 is best at `acc 0.882`, MAE 5.9, orange IoU 0.663, while 1458 drops to `acc 0.766`, MAE 10.7, IoU 0.594). The mouth is 37 flat polygons with no texture or UV (20 red, 9 darkred, 8 pink); the thin dark line is the overlay of shaded darkred/pink polygons on the reds, the jaw is a rigid group (sub-parts 14–19), and none of the host's 6 textures is used on mouth or muzzle. Real DX11 captures of mode D: 1456 gives `acc 0.884` (`R=8 r=19 d=107 o=305 other=521` against the original's `R=5 r=6 d=118 o=322 other=509`), 1458 gives `acc 0.791` (`R=23 r=35`); D/C/FIFO tie and A/B/ascending are worse. The residual (~3 bright-red pixels plus ~12 transition pixels at the edge of polygon 575) is attributed to the original's bilinear ×2 upscale/16-bit dithering, exact gesture phase and rasterisation, with no demonstrated code defect. The minimal proposed correction (not implemented; awaiting user review and approval) is to use pose 1456 (1454–1456) as the facial reference and compare at 512×384 or with the same degradation; no code, percentage or SVG changes. The project is not yet playable: exact menu framing, full menu interaction, and gameplay systems remain outstanding.

[![ByteMatch progress](https://bytematch.dev/mechaivan/gex-enter-the-gecko-rezengineered.svg?label=Code&measure=matched_code_percent)](https://bytematch.dev/mechaivan/gex-enter-the-gecko-rezengineered)

## Project progress

<img src="docs/PROJECT_STATUS.svg" alt="Gex REZengineered project progress" width="100%" />

The main progress bar tracks the path to the first playable DX11 build: **10 milestones defined, 1 completed (10%)**. Independent subsystem percentages are shown below it. Partial milestones do not count until they have been verified. See the [progress criteria and breakdown](docs/PROJECT_STATUS.md).

## What are we aiming to achieve?

### 1. Recover the original game

- Understand the PC executable, its formats, subsystems, and behavior.
- Reconstruct level loading, geometry, cameras, materials, audio, and game logic.
- Cross-check findings against the original PC executable and historical PC ports when they provide useful evidence.
- Document discoveries, decisions, limitations, and tests.

### 2. Build a native port

- Replace the legacy graphics path with a modern Direct3D 11 renderer.
- Recreate the original environments, models, textures, effects, and presentation.
- Integrate audio, input, controls, cameras, and gameplay systems.
- Maintain a reusable architecture across different levels.

### 3. Modernize the experience

Once the original game foundation has been recovered, we plan to offer optional improvements without losing the original experience:

| Area | Planned improvements |
|---|---|
| Display | Modern resolutions, 16:9, ultrawide, and camera settings |
| Controls | Modern controllers, button remapping, dead zones, and vibration |
| Options | Accessible configuration and Original / Modern modes |
| Experience | Alt-tab, multi-monitor, DPI, and presentation settings |
| Content | Localization, optional voice support, and skippable intro |
| Graphics | Optional HD resources and configurable visual enhancements |

These are future goals, not features we claim to have implemented. The full catalogue is available in [MODERNIZATION_GOALS.md](MODERNIZATION_GOALS.md).

## Feature status

| Subsystem | Current status |
|---|---|
| Native port foundation | ✓ Implemented and tested |
| Direct3D 11 renderer | ✓ Core renderer and pipeline running on real GPU hardware |
| Menu scene | ◐ Scene, camera, geometry, textures, and the original 16-panel sky integrated; visual polish remains |
| Main menu | ◐ Scene, buttons, and the real sky visible; exact framing, navigation, and interaction still need implementation |
| Audio | ◐ Base audio path implemented; game content and logic integration remain |
| Input | ◐ Window and keyboard input captured; complete character controls remain |
| Gameplay | ○ Integration pending |
| Modernization | ○ Planned |

**Legend:** ✓ implemented and verified · ◐ partial / in progress · ○ planned or pending · Ⅱ deferred.

## Roadmap

1. **Native foundations** — process, audio, input, execution loop, and renderer.
2. **First scene and menu** — geometry, textures, camera, sky, 2D composition, and menu presentation.
3. **Game integration** — functional menu, character, controls, animations, physics, collisions, objects, and logic.
4. **Content and levels** — reuse common systems and validate each level's specific requirements.
5. **First playable version** — deliver and test a complete playable experience from beginning to end.
6. **Modernization and polish** — options, controllers, resolutions, visual enhancements, and compatibility.

The order may change as reverse engineering reveals new dependencies. We do not announce delivery dates until milestones can be verified.

See the [detailed roadmap](ROADMAP.md) and the [current technical state](PROJECT_STATE.md).

## How we work

- **Evidence first, implementation second.** Hypotheses are clearly identified.
- **Faithful to the original PC release.** Other versions are secondary references, not substitutes for the PC behavior.
- **Test before completion.** Changes are validated with tests and, where appropriate, real execution and GPU output.
- **Continuous documentation.** Technical findings are preserved so the work remains reproducible.
- **Respect for original content.** We do not distribute executables, assets, or other proprietary game files.

## Documentation

| Document | Purpose |
|---|---|
| [PROJECT_STATE.md](PROJECT_STATE.md) | Detailed technical record and current state |
| [Technical documentation index](docs/TECHNICAL_DOCUMENTATION_INDEX.md) | Research reports, phase results, and audits organized by topic |
| [ROADMAP.md](ROADMAP.md) | Project stages and upcoming milestones |
| [PROJECT_STATUS.svg](docs/PROJECT_STATUS.svg) | Visual progress dashboard |
| [PROJECT_STATUS.md](docs/PROJECT_STATUS.md) | Progress criteria, inventories, and percentage calculations |
| [MODERNIZATION_GOALS.md](MODERNIZATION_GOALS.md) | Full catalogue of future improvements |
| [CHANGELOG.md](CHANGELOG.md) | Change history |
| [D3D11_FIRST_SCENE_PLAN.md](docs/D3D11_FIRST_SCENE_PLAN.md) | First-scene research and implementation |
| [port/README.md](port/README.md) | Native port architecture and components |
| [BUILD.md](BUILD.md) · [TESTING.md](TESTING.md) | Build and testing instructions |
| [LICENSE.md](LICENSE.md) | License and distribution limitations |

## Repository and project content

Research reports and phase results are organized under `docs/reports/`, while audits are kept under `docs/audits/`. See the [technical documentation index](docs/TECHNICAL_DOCUMENTATION_INDEX.md).

The repository contains original code, custom tools, and documentation. Original game files and other proprietary materials are not published here. See [LICENSE.md](LICENSE.md).

---

*Independent preservation and development project. Not affiliated with Crystal Dynamics, Eidos, Square Enix, Midway, Ubisoft, or Limited Run Games. Gex is a trademark of its respective owners.*
