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
| 4 | **Combat** | **In progress** (slice 1 `core/combat` committed; slice 2 sprites implemented, pending user check) | `Combate.*`, `jugador.cpp`, `Jugador.h`, `MaquinaDeEstados.*`, `BarraDeVida.*`, `Reloj.*`, `fondo_combate.*`, `box.*`, `RutasSprites.*`, `ParametroSprites.*`, `Objeto.*` |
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

Also: sprites face left in the art and are mirrored when facing right; vertical placement snaps the hurtbox base to `Fighter::y()` (a test checks sprite and `hurtbox()` line up); P1 is drawn before P2; no tint effects. The camera in `CombatScene` is provisional (fixed at the midpoint between fighters) until slice 3.

Next: slice 3 (stage with parallax and camera).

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
3. `ui/`: stage with parallax and camera.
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
