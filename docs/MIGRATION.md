# SFML → SDL3 Migration Status

Living checklist for the migration of World Fight from the legacy SFML 2 code (repo root) to the layered SDL3 code (`src/`). Update it at the end of every step.

## Strategy

- **Strangler pattern**: the legacy game stays intact and playable from Code::Blocks (`World Fight.cbp`) until the new game reaches feature parity. Only then is the legacy code deleted, in a single commit.
- **Faithful port**: every legacy feature is preserved. Legacy bugs are NOT ported; each one is verified against the code and documented in the commit.
- Branch: `refactor/sdl3-migration`. Architecture and layer rules: [ARCHITECTURE.md](ARCHITECTURE.md).

## Workflow per screen

1. Port the screen from the legacy code, reusing existing `src/` patterns.
2. Verify visually with `--start-scene <name> --screenshot <file.bmp> --smoke-frames N`.
3. The user plays it in the real game (keyboard, mouse, gamepad).
4. Fresh-context code review.
5. Commit (conventional commits, one per screen).

## Progress

| # | Screen | Status | Legacy source |
|---|--------|--------|---------------|
| 0 | CMake + SDL3 skeleton, layers, scene manager | Done | `Juego.*`, `main.cpp` |
| 1 | Main menu | Done | `menu.*` |
| 2 | Instructions | Done | `Instrucciones.*` |
| 3 | Character selector + `core/` roster + first tests | Done | `seleccion.*` |
| 4 | **Combat** | **In progress** (slices 1-2 committed; slice 3 stage + camera implemented, pending user check) | `Combate.*`, `jugador.cpp`, `Jugador.h`, `MaquinaDeEstados.*`, `BarraDeVida.*`, `Reloj.*`, `fondo_combate.*`, `box.*`, `RutasSprites.*`, `ParametroSprites.*`, `Objeto.*` |
| 5 | Leaderboard + win streaks | Pending | `Archivo.*`, `JugadorData.h`, `leaderboard.dat`, `rachas.dat` |
| 6 | Delete legacy code, SFML folder and DLLs | Pending (after parity) | — |

## Resume here (2026-12-20)

Combat slice 1 (`src/core/combat/` + 109 tests) is committed. Winning the tie-break round wins the match (user decision); Moon's punch fixed to 8 frames as in the legacy. Code comments are in Spanish (project convention); identifiers stay in English.

Slice 2 (sprite animation and drawing, `src/ui/FighterAnimations|FighterSprite|CombatScene|SpriteSheetScene`) is implemented, not yet committed. Selector -> `CombatScene` is wired. Try it with `--start-scene combat` and check the active frames with `--start-scene sprites` (left/right changes character); then resolve the `TODO(visual-check)` in `CharacterCombatData.cpp`.

Slice 2 decisions (faithful to the legacy):

1. Hit pose: a random frame of the GOLPEADO list, picked when a hit lands and held for the whole stun (`jugador.cpp:626-658`). The randomness lives in the UI and is injectable.
2. Shock loops the SHOKEADO list with no extra effect (Joseph's is a single frame).
3. Knockout: MUERTE if the KO decides the match (`Match::result()->decidedByKnockOut`), otherwise CAYENDO (the legacy checked "winner already has 2 rounds", which does not exist for the new tie-break round: a tie-break KO shows MUERTE and the celebration). Both play once at 1/3 s per frame (what the legacy really showed) and hold the last frame.
4. Victory: the winner stays in its Idle loop until the loser's MUERTE has fully played, then loops CELEBRANDO (`Combate.cpp:241-244`); core still sets Victory immediately.
5. Camila's `Muerte/SpriteCMuerte2.png` is 831 px wide: every frame is drawn with a source rect of the character's base frame size, as SFML did without `resetRect`.

Also: sprites face left in the art and are mirrored when facing right; vertical placement snaps the hurtbox base to `Fighter::y()` (a test checks sprite and `hurtbox()` line up); P1 is drawn before P2; no tint effects. (The provisional camera of slice 2 was replaced in slice 3.)

Next: slice 4 (HUD: life bars, clock, scores, round text, the legacy red "Fight!" label, pause).

### Slice 3: stage, parallax and camera (implemented, not committed)

Code: `ui/StageLayout` (SDL-free geometry + camera, tested in `tests/ui/StageLayoutTests.cpp`), `ui/CombatStage` (SDL drawing, P1/P2 indicators), wired in `CombatScene::render`. Textures copied to `assets/Stage/{Dojo,Bamboo}` (legacy `sprites/dojo/`); indicators reuse `assets/Fondo/P1.png|P2.png`.

Legacy stage (`fondo_combate.cpp`, `Combate.cpp:396-445`), converted to 1280x720 (W = 1280, legacy px x 2/3):

- Two stages, picked 50/50 per combat (`rand() % 100 < 50` -> dojo). The legacy never calls `srand`, and the first `rand()` of the process is 41 (checked with MSYS2; the old MSVCRT uses the same generator), so the legacy always showed the dojo. The port really picks at random (seeded) per `CombatScene`.
- Layers (back): 0 sky/bamboo far (1.25 W x H, parallax factor 1.2), 1 cherry trees (0.8 W wide, y = 0.4 H) or bamboo mid (1.25 W x H), factor 0.7; 2 the dojo wall (1.35 W x 2 W/1024 scale) or bamboo near (1.25 W x H), factor 0; 3 floor tiles (`piso.png` x1.3 / `4.png` x1.7 vertical, one tile per 0.9 of its width, from x = -100 px); then black bands (`margenes_negros`, 1.5 stage width x H/4) above and below layer 2. In 720p only the bamboo bottom band shows (8.4 px at the bottom edge).
- Layer x on stage = base + factor * camera centre; on screen it moves (factor - 1) * camera. Nothing animates by itself (no drifting clouds).
- Front layers (drawn after the fighters and indicators, before the HUD): `luz.png` (dojo) or `5.png` twice (bamboo, at `width - w` and `width / 1.7 - w`), 0.6 W x 0.74 W / tex scale, fixed to the stage (factor 0), top at the layer 2 top.
- Camera: no zoom, no vertical follow (centre y = H/2). Centre x = midpoint of the fighters, clamped so the view never leaves layer 2 (dojo: stage x in [-0.05 W, 1.30 W]; bamboo: [0, 1.25 W]). Fighters move in [0, 1.25 W]. The port uses `Fighter::x()` (the legacy used the centre of the current sprite bounds, which varies per animation frame).
- Draw order: clear black, back layers, floor, black bands, ("Fight!" text), P1, P2, P1 indicator, P2 indicator, front layers, HUD. The port skips "Fight!" (HUD, slice 4). F1 debug boxes are drawn last.
- Indicators: `P1.png`/`P2.png` at scale 0.3 and a 4 px margin, both x 2/3, centred on the hurtbox above its top edge.

Decisions:

1. `kGroundY` 640 -> **678**. Bamboo floor: 720 - 74 x 1.7 x 0.5 x 2/3 = 678.07 (exact). Dojo floor would be 732.5 (layer bottom 786.25 - 53.7), BELOW the 720 px screen (the legacy layer is taller than the screen and the floor math depends on W and the fixed tile px, so on 1080p the floor was off-screen too and fighters' feet were cut). One value for both stages; the dojo fighters stand on the brown floor band of the picture instead. Core tests did not hard-code 640 (they use `kGroundY`).
2. Parallax factor 1.2 of layer 0 is ported as is: since the factor is > 1 the sky drifts on screen in the same direction as the camera (+0.2x) while the other layers move the opposite way. It looks like a tuning artefact but it is subtle and not a crash or visual error, so it was kept (one constant in `StageLayout.cpp`; change it to taste).
3. Textures use linear filtering (like the fighters).

Legacy bugs NOT ported (confirmed in `fondo_combate.cpp`):

- Textures 2-4 and the front layer are loaded twice (`loadFromFile` called, then again inside the `if`); lines 119/120, 133/134, 150/151, 160/161, 183/184, 197/198. The port loads each once through `TextureCache`.
- Bamboo layer 2 is positioned with `capasAtras[0].setPosition(...)` (line 143), so it stayed at (0, 0). The port centres it on the stage like the dojo layer, which is also (0, 0).
- `setFondoCombate` never sets the position of the dojo layer 2 for bamboo and `Fondo_combate` has empty stub methods (`setCapa0..3`, `setSuelo`, declared `getCamara`/`margen_left/right` never defined or sized): not ported.

## Step 4: Combat (the big one)

Split it into several commits; do not port it in one go.

Features to preserve:

- 4 characters (Ryu, Joseph, Camila, Moon) with their animations from `RutasSprites.cpp` and per-character box/scale tuning from `ParametroSprites.cpp`.
- Movement, jump, crouch, punch, kick; hurtbox/hitbox collision.
- Damage, knockback, hit stun, shock state at low life (random chance), death and victory animations.
- Best of 3 rounds (first to 2 wins), round timer, respawn per round, winner flow.
- Life bars, clock, camera following the fighters, parallax stage backgrounds.
- Pause and return to menu.
- Score per winner (feeds the leaderboard).

Suggested slicing:

1. **Done** `core/combat/`: fighter state machine, physics with `dt`, hitboxes, damage rules, round/match rules, all with tests. No SDL. Rules and numbers: [COMBAT_RULES.md](COMBAT_RULES.md) ("Decisions for the port").
2. **Done (pending user check)** `ui/`: sprite animation and drawing per character.
3. **Done (pending user check)** `ui/`: stage with parallax and camera.
4. `ui/`: HUD (life bars, clock, round results), pause.
5. Wire Selector → Combat → Leaderboard placeholder.

Legacy bugs to NOT port (found in the initial analysis):

- Physics and animation step per frame instead of per `dt`; `rand()` never seeded.
- Keyboard polled inside `Jugador::Update`; move input to an input layer mapped to actions.
- Winner decided inside `Combate::Draw`; logic must live in `core/`.
- `Combate.cpp:222` restarts the round clock every frame, so the 6 s auto-advance never fires.
- `PuntosDelGanador` (`Combate.h:71`) is never initialized.
- `Jugador::Update` restarts the punch cooldown every frame (`jugador.cpp:292`).
- Sprites loaded twice (`Combate.h:58-59` + constructor) and `fondo_combate.cpp` loads several textures twice; `capasAtras[0]` positioned where `[2]` was meant (`fondo_combate.cpp:142`).
- `MaquinaDeEstados` has duplicated fields and declared-but-undefined methods.

## Step 5: Leaderboard

- Keep the text format readable; validate on load (legacy `stoi` crashes on bad lines, `;` in names corrupts the file).
- Do not re-read files every frame (legacy `Archivo::Update` re-reads `rachas.dat` per frame per row).
- Initialize the winner id and points (legacy `Archivo::ganadorID` is uninitialized).
- Win streaks: legacy keeps them only in memory and appends an ever-growing log; decide on a proper persisted format.

## Known issues in the new code

- `CharacterSelection` grid code for a partial last row is untested (roster is 2x2 today).
- `tests/core/TestHarness.h:4` mentions a `CHECK_EQ` macro that does not exist.

## Ideas for after the migration

- **Haduken** special move: planned by the user but never implemented (the legacy instructions screen advertised it on the punch keys).
- Translate the "Go back to menu" button (kept in English to match legacy).

## Build and run

```powershell
cmake --preset debug          # once
cmake --build --preset debug  # after every change
.\build\debug\world_fight.exe
ctest --preset debug          # core and ui-logic tests
```

Requires MSYS2 UCRT64 with `cmake`, `ninja`, `sdl3`, `sdl3-image`, `sdl3-ttf` (see ARCHITECTURE.md).
