# Architecture

World Fight is being migrated from SFML 2 (legacy, repo root) to SDL3 (new code, `src/`).

## Layers

```
src/
  core/    pure game rules, NO SDL includes (static lib `world_fight_core`; unit-tested)
  app/     game loop, scene management (orchestration)
  infra/   SDL adapters: window/renderer, textures, (later) audio, input, fonts
  ui/      scenes and presentation
  main.cpp composition root
```

Dependency rule (arrow = "may include"):

- `core` includes nothing from the other layers (no SDL, windows or files).
- `ui` may include `core` and `infra`; it never includes `app`. Scenes talk to the game loop
  only through the `ui::SceneControl` interface (`src/ui/SceneControl.h`).
- `infra` may include `core`; it never includes `app` or `ui`.
- `app` may include everything: it implements the `ui` interfaces (`SceneManager` implements
  `SceneControl`) and wires `ui` and `infra` together. `main.cpp` is the composition root.

This keeps the rules testable headless and makes the rendering backend replaceable.

Key decisions:
- Fixed timestep (60 Hz) with an accumulator and a clamped frame time.
- `SceneManager` only stores a *pending* scene; the swap happens at the end of the frame
  (`applyPendingChange`). This fixes the legacy use-after-free where a scene deleted itself
  from inside its own event handler.
- Scenes receive a `ui::SceneContext` (references to `TextureCache`, `FontCache` and `SceneControl`) in their constructor, so they can load resources and create the next scene without including `app`. Current scenes: `MenuScene` (initial; keyboard, mouse and gamepad), `InstructionsScene` (how to play; ESC, the back button or gamepad B return to the menu), `SelectorScene` (character selection: P1 = WASD / left click / gamepad 1, P2 = arrows / right click / gamepad 2; Enter, Space or the Jugar button starts the fight once both picked), `CombatScene` (runs a `core::Match` for the chosen matchup and draws a random one of the two legacy stages (parallax, camera that follows the fighters, P1/P2 indicators) with both fighters and the HUD; P1 WASD/F/Space, P2 arrows/K/I, gamepads via `GamepadManager::heldActions`; ESC / gamepad BACK toggle the pause, where Enter / START or the button return to the menu), `SpriteSheetScene` (dev only, see below) and `LeaderboardScene` (top-10 table; after a match the winner types a name and Enter saves it to `saves/leaderboard.dat`; from the menu it only shows the table; ESC returns to the menu) and `PlaceholderScene` (generic stand-in, currently unused). `SceneContext` also carries the `LeaderboardStore` (file IO) and the session `core::WinStreaks`, both owned by `app::Game`.
- Sprites: `ui/FighterAnimations` is SDL-free (per-character state -> PNG lists copied from the legacy `RutasSprites.cpp`, frame selection, per-fighter presentation state such as the held hit pose and the victory delay) and is unit-tested in `tests/ui`. `ui/FighterSprite` preloads the textures and draws; `FighterAnimations` also aligns the sprite with `core::Fighter::hurtbox()`.
- Stage: `ui/StageLayout` is SDL-free (layer geometry, parallax factors, floor tiles, camera clamp, indicator placement; all numbers from `fondo_combate.cpp`) and unit-tested; `ui/CombatStage` loads the textures (`assets/Stage/`) and draws back layers, indicators and front layers. The camera is presentation, so it lives in `ui`; `core` only owns the physics ground line `kGroundY`.
- `core` content so far: `Roster` (character ids, display names, grid columns) and `CharacterSelection` (the two players' picks; both may pick the same fighter, as in the legacy game). Asset paths and portrait crops are presentation data and live in `ui/CharacterArt`, never in `core`. The scene only turns input into calls on the model and draws it. `core/combat/` holds the fight rules: `Fighter` (state machine and physics, `update(dt, input)`), `CharacterCombatData` (boxes and attack timelines per character), `CombatResolution` (hit detection and pushbox separation), `Round` (clock, simultaneous hit resolution, KO/time-out result), `Match` (best of 3, round-over phase, score) and `FighterInput` (actions, no devices). Randomness is injected as `RandomSource`.
- HUD: `ui/CombatHudLogic` is SDL-free (life bar rects and fill, clock text `mm:ss`, text sizes/positions from the legacy, which message each `MatchPhase` / outcome shows) and unit-tested; `ui/CombatHud` draws it with cached `TextLabel`s. Pause lives in `CombatScene`: while paused nothing ticks and the input trackers are re-primed on resume.
- Text: `infra::FontCache` caches `TTF_Font` by (path, size); `infra::TextLabel` caches its rendered texture and only re-renders when text or color changes. `infra::GamepadManager` opens gamepads on hot-plug.
- Dev options: `--screenshot <file.bmp> --smoke-frames N` saves the last rendered frame before exiting; `--stage <dojo|bamboo>` forces the combat stage (default: random); `--start-scene <menu|instructions|selector|combat|sprites|leaderboard|leaderboard-save>` starts directly in that scene (`combat` = Ryu vs Moon; `sprites` = dev sprite sheet with the punch/kick frames of one character, core active frames outlined and the boxes drawn; `--dev-page N` picks the character, or use left/right in the scene).
- Logical presentation 1280x720 with letterbox: scenes use logical coordinates and scale to any window size.
- Assets live in `assets/`; the build copies them next to the exe, and the game resolves them at runtime as `<exe dir>/assets` (`infra::resolveAssetRoot`). Set the env var `WF_ASSET_ROOT` to override the location during development.

## Tests

`core` is covered by `world_fight_core_tests` (tiny assert-based harness in `tests/core/TestHarness.h`, no external framework), registered with CTest:

```
cmake --build --preset debug
ctest --preset debug          # or: ctest --test-dir build/debug --output-on-failure
```

The SDL-free part of `ui` (`FighterAnimations`, `StageLayout`, `CombatHudLogic`) has its own executable, `world_fight_ui_tests` (`tests/ui`, same harness), also registered with CTest.

## Strangler plan

The legacy SFML game (root `*.cpp`/`*.h`, `World Fight.cbp`, bundled `SFML/`) stays intact and
playable from Code::Blocks. Its asset paths now point to `assets/`. New features are ported
into `src/` slice by slice (menu, selection, combat, ...) until feature parity, then the legacy
sources are removed.

## Build (MSYS2 UCRT64)

Requirements in `C:\msys64\ucrt64`: g++, cmake, ninja, SDL3, SDL3_image, SDL3_ttf.

```
export PATH=/c/msys64/ucrt64/bin:$PATH
cmake --preset debug          # or: release
cmake --build --preset debug
build/debug/world_fight.exe   # add --smoke-frames 120 to exit after 120 frames
```

A post-build step copies the SDL DLLs and their transitive dependencies next to the exe, and
libgcc/libstdc++ are linked statically, so the exe runs without MSYS2 on `PATH`.
