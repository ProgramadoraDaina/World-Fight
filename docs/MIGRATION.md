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
| 4 | **Combat** | **In progress** (slices 1-3 committed; slice 4 HUD + pause implemented, pending user check) | `Combate.*`, `jugador.cpp`, `Jugador.h`, `MaquinaDeEstados.*`, `BarraDeVida.*`, `Reloj.*`, `fondo_combate.*`, `box.*`, `RutasSprites.*`, `ParametroSprites.*`, `Objeto.*` |
| 5 | Leaderboard + win streaks | **Implemented, not committed** (pending user check) | `Archivo.*`, `JugadorData.h`, `leaderboard.dat`, `rachas.dat` |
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

Slice 5 (Selector -> Combat -> Leaderboard) is implemented, not yet committed: see "Slice 5" below. Combat slices 1-4 were play-tested by the user (2026-12-20).

**Decided (2026-12-21):** win streaks are per slot (P1/P2), session only (in memory), `rachas.dat` is dropped, HUD/leaderboard shows "Racha actual: P1 N / P2 M". (Legacy `rachas.dat` was an append-only log never read back.)

Leaderboard defaults (approved by the user 2026-12-21): points accumulate per name (legacy); `name;points;wins` format validated (skip bad lines, reject `;`, sort on load); names max 8 printable chars; save file in `saves/` next to the exe, outside `assets/` (the build copy would overwrite it), importing the current `leaderboard.dat` once; BothLose saves nothing, Enter goes to the menu and both streaks break; one scene with save/view modes; top 10 rows.

**Next:** the user plays slice 5 in the real game (win a match, type a name with the keyboard, check the table, the streak line, BothLose and the menu entry), then fresh-context review and commit. After that: slice 6 (delete legacy code, SFML folder and DLLs; keep `assets/data/legacy_leaderboard.dat`, it is the import seed).

### Slice 5: leaderboard and win streaks (implemented, not committed)

Code: `core/Leaderboard` (entries, parse/serialize, accumulate, sort), `core/NameEditor` (name input filter), `core/WinStreaks` (per-slot session streaks), all SDL-free and tested in `tests/core/LeaderboardTests.cpp` (+18 tests, core suite is 127). `infra/LeaderboardStore` (file IO), `ui/LeaderboardScene` (save and view modes). `SceneContext` gained `leaderboards` and `streaks` (owned by `app::Game`). Dev flag `--start-scene leaderboard` (view mode) and `leaderboard-save` (save mode with a fake P1 winner, 4200 points).

Flow: `CombatScene` match-over Enter / START / save button -> `LeaderboardScene` in save mode with the winner's points (`MatchResult::winnerScore`); `BothLose` -> menu, nothing saved. The main menu entry opens the same scene in view mode (the `PlaceholderScene` is no longer used by anything; the file is kept for now). Streaks are recorded once, when the match result is known (not when the name is saved, as in the legacy, so abandoning the name screen does not change them). Leaving a match through the pause menu does not touch the streaks (user decision 2026-12-21: abandoning is not a loss). Name entry is keyboard-only, as in the legacy; no on-screen letter picker for gamepads (user decision 2026-12-21: the game targets PC).

Data:

- File `saves/leaderboard.dat` next to the exe (`WF_SAVE_ROOT` overrides the directory for development, like `WF_ASSET_ROOT`), lines `name;points;wins`, LF on write, LF or CRLF on read (the legacy file is CRLF and has the same line format). Written to a temp file and renamed over the target. Read once when the scene opens, written only when a score is saved.
- First run (no save file): imports `assets/data/legacy_leaderboard.dat` (a byte copy of the root `leaderboard.dat`, which stays untouched until slice 6) and writes it to `saves/`, so the import happens once. The legacy read the file from the working directory, which the new exe cannot rely on, hence the seed inside assets.
- Load validation: lines with a missing field, non-numeric or negative numbers, an empty / blank / over-8-char name, non-printable characters or extra `;` are skipped; duplicate names are merged (points and wins summed); sorted by points, then wins, then file order (legacy bubble sort only used points).
- Names: 1-8 printable ASCII chars, no `;` (non-ASCII bytes are dropped, as the legacy accepted only codes < 128); at least one non-space. Text comes from `SDL_EVENT_TEXT_INPUT` (`SDL_StartTextInput` while editing), BACKSPACE erases, Enter saves, ESC / button / gamepad B leave without saving. After saving, the name is locked, the hint turns into "Puntaje guardado" and Enter returns to the menu.
- Points and wins: points accumulate per name, each save adds one win (legacy). Totals saturate at INT_MAX.

Review fixes (2026-12-21): `LeaderboardStore::load()` imports the seed only when the save file does not exist; if it exists but cannot be read it returns an empty board and `save()` refuses to write (`readFailed()`), so the real file is never overwritten. `LeaderboardScene::trySave()` records into a copy, so a failed save keeps editing ("No se pudo guardar. Enter para reintentar") and a retry does not add the points twice. Text input is ignored until no key is held (a key held from combat and its auto-repeat no longer leak into the name). Names are trimmed in core (`trimName`, used by `record`, `parse` and `NameEditor::trimmed()`), so "Bob " and "Bob" are the same player. `startTextInput()` logs failures with `SDL_Log`. New `tests/infra/LeaderboardStoreTests.cpp` (ctest `infra`, 7 tests, temp directory; `forGame` moved to `LeaderboardStoreLocation.cpp` so the store has no SDL dependency); core suite is now 130.

Legacy screen (`Archivo.cpp`) converted to 1280x720 (positions are fractions of the screen or multiples of `uiScale = W / background width`, same as the menu): logo like the menu; red button "Volver al menu" 230x30 x uiScale at (30, H - 80 x uiScale), white 14 pt; titles "Tabla de" (x 0.55 W, y 20) and "Clasificacion" (x 0.48 W, y 55) at 18; column headers NOMBRES / PUNTOS / VICTORIAS at x 0.45 / 0.61 / 0.75 W, y 80, size 10, with one row per player below (line step = header line height, top 10); save mode: prompt "Escribe el nombre del ganador" (8 at (30, 170)), typed name (22 at (40, 192)), hint "Presiona ENTER para guardar" (8, alpha 100, at (30, 220), only when something is typed). The streak line "Racha actual: P1 N / P2 M" replaces the legacy `rachas.dat` log at the same spot (x 0.45 W, y 0.55 H, size 8), pushed below the table if 10 rows reach it. Screenshot-checked with both dev scenes.

Deviations / legacy bugs NOT ported:

- "N puntos" was drawn at y = 485 x uiScale, off-screen at any resolution (legacy bug): shown under the hint (y 245).
- Legacy headers read NOMBRE / PUNTOS / VICTORIAS when the table was empty and NOMBRES... otherwise (it rewrote them in a loop): always NOMBRES.
- `stoi` crash on bad lines, `;` in names, `rachas.dat` re-read every frame per row, `ganadorID` uninitialized, an unlimited table, saving on scene destruction (also on ESC): all replaced as described above. The legacy also reset nothing on BothLose (no such outcome existed).
- Not verified by hand: typing with a real keyboard (text input events cannot be injected from the screenshot flow); logic is covered by the `NameEditor` tests.

### Slice 4: HUD and pause (implemented, not committed)

Code: `ui/CombatHudLogic` (SDL-free layout and message logic, tested in `tests/ui/CombatHudLogicTests.cpp`), `ui/CombatHud` (SDL drawing with `TextureCache`, `FontCache` and cached `TextLabel`s), pause and messages wired in `CombatScene`; `ui/FighterAnimations` gained `knockoutDuration` / `knockoutFinished`. Dev flag `--stage dojo|bamboo` (next to `--start-scene`) forces the stage. No change in `core`.

Legacy HUD (`BarraDeVida.cpp`, `Reloj.cpp`, `Combate.cpp:429-445,453-566`), converted to 1280x720 (W = 1280, legacy px x 2/3; the legacy view was as big as the desktop and every HUD element hangs from the camera centre, so on screen they are fixed):

- Life bars: `no_health.png` (empty), `Barra de Vida Vacia.png` (frame), `Linea de Vida.png` (fill), all 128x16 drawn at scale 4.25 x 2.25 (362.7 x 24 px), in that order. Centred at W/2 -+ 0.275 W (P1 left, P2 right), top at 30 px (20). The fill shrinks by scaling the WHOLE texture horizontally (it is squeezed, not cropped), P1 anchored on its left edge and P2 on its right edge. P2 is not a mirrored image, only anchored on the other side.
- Clock: `Kanit.ttf` 56 px, red (204,0,0), centred, top at y = 50 (33). Port shows `ceil(remaining)` as `mm:ss` (180 -> `03:00`; the legacy started at `02:59`), COMBAT_RULES #15.
- Scores: `arcade.ttf` 40 px, gray (120,120,120), y = 70 (47); P1 right-aligned to W/2 - 0.1 W, P2 left-aligned from W/2 + 0.1 W. Cumulative points (hits + time bonus, `Match::score`). No round-win markers, no names, no portraits and no round counter in the legacy HUD (the round number only appears in the round banner), so none were added.
- "Fight!": `arcade.ttf` 20 px, red, centred, y = 40 (27). The legacy drew it ALWAYS (no intro/countdown), right after the back layers and BEFORE the fighters. Decision: kept as is (permanent label, same draw order); it is partly covered by the clock, as in the legacy. Addition not in the legacy: in the tie-break round the label reads "Ronda de desempate!" so the player knows that round is decisive (one constant, `kHudTieBreakText`).
- Round banner (`Combate.cpp:287-343`): when the round ends (KO: after the loser's fall/death animation finishes; time-out/draw: at once) a black 50 % veil covers the screen and a red `arcade.ttf` 47 px text is centred on the screen: `Jugador N Gano la ronda #R!` (note "Gano", capital G, no accent) or `Es un empate!` for a drawn round. Port: same strings and timing; the banner leaves by itself after 6 s or on Enter/START (core, COMBAT_RULES #2/#3) instead of the legacy "only Enter".
- Match end (`Combate.cpp:483-555`): same veil, white `arcade.ttf` 47 px text centred: `Jugador N gano la batalla!` (lowercase "gano") or `Es un empate!`; above it a red (212,43,43) button (text width + 40 px by 80 px, centre at (H/2)/1.2 = y 300) with white 21 px `Presiona ENTER para guardar puntos`. Decision: for `MatchOutcome::BothLose` the text is `Es un empate!` and the save button is NOT shown (nothing to save, no leaderboard entry). Enter / START / click on the button still leave the scene (provisional: back to the menu until slice 5).
- Pause (`Combate.cpp:172-186,204-217`): ESC toggles `menu_pausa` (it does NOT leave the combat). While paused: same 50 % veil and a centred red button 330x80 (220 x 53) with white 18 px `Regresar al Menu`; Enter or a click on the button returns to the menu. Nothing else (no title, no other options). Port: ESC / gamepad BACK toggle the pause, Enter / START (or a click on the button) return to the menu while paused. The match and the sprites do not tick while paused (nothing uses wall clock) and on resume the input trackers are re-primed so held keys do not leak into the first tick. ESC also works on the match-over screen, as in the legacy.
- Draw order: back layers, "Fight!", P1, P2, indicators, front layers, clock, scores, bars, veil, banner / match text, pause button. F1 debug boxes are still last.

Legacy bugs NOT ported (slice 4):

- Round banner never expires (`m_clock.restart()` every frame, `Combate.cpp:223`): core auto-advances after 6 s.
- Winner decided inside `Combate::Draw`, `PuntosDelGanador` uninitialized on a draw: core's `MatchResult`.
- `leaderboardRect` is created 430x80 at world (0,0) with a transparent fill and a click on that area opens the leaderboard at any time (`Combate.cpp:63,155`, invisible hidden button in the top-left corner). Not ported: the save button only exists on the match-over screen.
- Round clock restarted every frame / real-time pause (round time elapsed during pause): the pause stops the tick.
- Life bar was only refreshed inside the "not paused and time left" block; the port reads the fighters' life every frame.
- Text positioned by glyph bounds (`getLocalBounds`) in SFML; SDL_ttf labels are centred by their line box, so vertical centring of the banner can differ by a pixel or two.

Not replicable / judgement calls: points shown include the core time bonus (10 pts/s, user decision) instead of the legacy 100 pts/s; the round number in the banner repeats on a replayed (drawn) round, because core keeps the number.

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

Slice 4 notes: confirm (Enter/START/click) only counts while a message is visible, as in the legacy, so it cannot skip the loser's fall/death animation. On a double KO the round message waits for BOTH fighters to finish falling (the legacy waited for the first one). `--stage` only applies to `--start-scene combat`; the normal selector flow always picks at random.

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
4. **Done (pending user check)** `ui/`: HUD (life bars, clock, round results), pause.
5. **Done (pending user check)** Wire Selector → Combat → Leaderboard (see "Slice 5").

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
