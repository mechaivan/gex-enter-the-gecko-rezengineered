![Gex: Enter the Gecko — REZengineered](assets/logo02.png)

# Gex: Enter the Gecko — REZengineered

[English](README.md) | [Español](README_ES.md)

**A native PC port rebuilt through reverse engineering and Direct3D 11.**

Our goal is to preserve and modernize the original PC version of *Gex: Enter the Gecko* by first understanding how it works and then building a native implementation that retains its original behavior and personality.

This is neither a remake built on an unrelated engine nor a simple modification of the original executable. We are developing our **own native port**, guided by analysis of the PC release and verifiable technical evidence.

> **Current status:** the native foundation is in place, including audio, a window, the main execution loop, and a Direct3D 11 renderer. The menu scene loads and renders real geometry and textures; the original camera sequence, main menu elements, and the level's 16-panel sky are integrated in DX11; the original chromakey behavior and 7×5 sky topology are modeled and verified. Dynamic menu actors are drawn in DX11 (the tuxedo host `tuxgex2_`, four lamps, two torches, and the UFO `dork____`), with the visual corrections established in S-19. Follow-up research has clarified the original rendering path: S-20 ruled out integrating pcrecomp, S-21 audited the actor material path, and S-22 reconstructed the Q12 per-vertex lighting formula and identified the vertex field as a normal index. S-25 resolved the actor base color (the polygon payload is `0x00BBGGRR`) and S-26 applied the channel-order fix, so the actor groups now show the engine's colors; S-27 audited the host's visual fidelity and S-28 corrected the remaining shirt-tint typo, so the shirt now comes out pink `(198,114,132)` like the original. **S-31 integrated the Q12 per-vertex lighting into the port for the tuxedo host `tuxgex2_` only:** normals come from the 244-entry `0x558800` table (byte `+6` of each vertex), lights and colour matrix are reconstructed from the `.DFX` record, each triangle produces three independent per-vertex colours and `geometry.c` bypasses the old `min(2c,255)` table for the lit host; the rest of the actors and the level stay on the previous path, with 31 test blocks, 219 150 checks and 0 failures. The host is shaded in real DX11 captures, but visual fidelity is not declared accepted yet (the port renders darker than the original; D4–D6 remain open). S-32 is a read-only audit that separates the causes: the port's static pose is the original's frames 410/443 (the original animates per sub-part, and `orig_ref.png` matches frame 1458 of segment 1440–1468), the 3/4 scale is not justified, lighting is constant, and the textured host polygons fail because the port uses the S-28 tint `(198,114,132)` instead of the real base `0x808080` and skips the `min(2c,255)` table that the original applies to textured polygons (flat polygons are already correct). Reconstructions with the real base and table reproduce the original bright shirt `(193,113,140)`; fixes are proposed but not implemented and no visual fidelity is declared accepted until user review. **S-33 implemented those three fixes for the `tuxgex2_` host only:** the 109 textured polygons now use the real `[UV+0xC] = 0x808080` base and keep the `min(2c,255)` table after Q12 lighting, the 506 flat polygons keep raw payload and bypass, and the S-28 tint is retired from the visible path — a real DX11 capture gives bright shirt `(191,113,140)` against `(193,113,140)` in the original; the unjustified 3/4 scale is removed (host box 446–451 px tall, +3/+4 % over ~433 px in the original); and the original per-sub-part animation is replayed from real `MAP7.DFX` data (8 idle clips, 40 parents, real sine table, Q12 maths with floor scaling, schedule for BP 0–3224 plus a documented idle-loop extrapolation from 3225). The full suite passes with 31 blocks, 219 637 checks and 0 failures; real DX11 captures of frames 443, 416, 428, 429, 480, 724, 850, 875, 935, 1030 and 1458 cover all eight idle slots — 443 is pixel-identical to the former static pose, 428 vs 429 changes only the host and flame flipbook, and 1458 reproduces the pose of `orig_ref.png`. Visual fidelity is still not declared accepted until user review: the shirt reads more magenta in shaded areas of frame 1458, and the BP<414 actor gate (S-18) is unchanged. **S-34 is a read-only audit of the geometric integrity and reconstruction of the `tuxgex2_` host model:** the original geometry is intact and matches what the port loads (334 vertices, 615 polygons = 506 flat + 109 textured, 40 sub-parts, 18 UV records, 6 textures, 0 invalid indices; original anomalies preserved); the visual defects of S-32/S-33 are a render issue, not geometry, UV, material or animation: the original emitter `0x425010` culls back faces with `det2d` and paints through a 0xC00-entry depth-bucket table (LIFO, far to near), while the port emits all 615 polygons in model order after the level sort and has no z-buffer. The A–F simulation (D, the original emitter, is clean with pink-mask IoU 0,605 against the real original; A, the port, reproduces the defects with IoU 0,159; culling alone or ascending buckets do not suffice) shows 36.9 % of silhouette pixels with a back-facing winner in A and a 1977-px HOLE region that is 91.5 % pink in the real original against 2.4 % pink / 95.7 % dark in the real port. No code or percentage changes; diagnosis pending user review before authorising any fix, and S-33 visual fidelity is still pending review. **S-35 implements that render fix for the `tuxgex2_` host only:** the host emission now culls back faces with `det2d` (`det < 0` emits, `det >= 0` discards, including degenerate faces) and sorts by depth buckets `(z0+z1+z2)/12 + layer*2` (`flags & 0x200`, `0xC00`-entry table, LIFO within a bucket, far to near), with A–D diagnostic variants via `--actor-host-mode` (default D). No global z-buffer or pipeline change; level, menu, lamps, torches, UFO, geometry, UVs, materials, lighting, scale and animation are untouched. On pose 1458 with the real frozen camera, D emits 315 polygons and discards 300 (290 back + 10 degenerate), buckets 153–207; S-34's 316/299 simulation differed only on polygon 360 (floor vs truncating projection). Real DX11 captures in 10 poses covering all 8 idle clips show D matching the previous default (0 px) and the original's clean chest (HOLE 100 % pink vs 98.2 % in the original, pink-mask IoU 0.699 vs 0.222 for A, 0.407 for B and 0.699 for C); culling alone (B) still leaves a dark hole and ordering alone (C) keeps back faces at the silhouette. The full suite passes with 31 blocks, 231 727 checks and 0 failures; background/framing and shaded-tone residuals remain from S-33, and visual fidelity is still pending user review. **The project is not yet playable:** exact menu framing, full menu interaction, and gameplay systems are still outstanding.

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
