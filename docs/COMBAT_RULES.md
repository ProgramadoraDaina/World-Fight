# Legacy Combat Rules (extracted for the `src/core` port)

Source of truth: the legacy SFML 2 files in the repo root. All references are `file:line` against the current tree.
Identifiers are the legacy Spanish ones. "Tick" means one call of `Jugador::Update` (one rendered frame).
Values marked **(UNKNOWN)** cannot be determined from code alone (they depend on texture sizes or the desktop resolution).

## Decisions for the port (2026-12-19)

Decided by the user; implemented in `src/core/combat/` (slice 1). Sections below describe the LEGACY behavior; this section wins wherever they differ.

1. **Resolution 1280x720** (`infra/SdlContext.h`). One factor converts every legacy pixel length: `k = 720 / 1080 = 2/3` (legacy jump/gravity/box pixels assume a 1920x1080 reference). Horizontal values that scaled with the desktop width use `W = 1280` directly, which is the same factor: walk `0.252 * 1280 = 322.56 px/s` (= 483.84 * 2/3). Jump 1200 px/s -> **800 px/s**, gravity 2520 -> **1680 px/s^2**, same integration order as the legacy (move, then accelerate), so peak = 295.8 * 2/3 = **197 px** (27% of 720) and air time stays 59 ticks = **0.98 s**. Stage width `1.25 * 1280 = 1600`, spawns `0.38 W = 486.4` and `0.85 W = 1088`, max distance `0.97 W = 1241.6`. Box sizes, knockback (22/32 px -> 14.7/21.3) and the knockout push (431.7 -> 287.8) use the same `2/3`.
2. **Round over**: advances automatically after **6 s** or earlier on a confirm action (edge-triggered).
3. **Punch cooldown implemented**: 3.0 s from punch start. Kick has none.
4. **Hit stun** 1.0 s, cancelled at once when any action input is held (intentional design, not a bug; a cancel also stops the knockback). Being hit cancels an attack in progress (no freeze/resume).
5. **Double KO on the same tick = draw**, nobody scores a round win, the round is replayed (same round number). Equal-life time-out is also a draw and is replayed. Replays are capped (user decision): after **3 consecutive drawn rounds** the next round is a **4th tie-break round**; if that one is drawn too, the match ends as `MatchOver` with outcome `BothLose` (no winner, no leaderboard entry; `MatchResult::outcome` lets the future streaks feature break BOTH players' streaks). **Winning the tie-break round wins the match outright** (user decision 2026-12-20), whatever the round count (a 1-0 tie-break win, or a 1-1 where the trailing player won it, both end the match). Any other decisive round resets the consecutive-draw counter and the match continues. No P1 advantage: both fighters read the same pre-tick positions, both hits are decided from the same pre-damage state and then applied together.
6. **Pushbox**: fighters cannot pass through each other (centered box, hurtbox width, separated by half the penetration each; against a wall the other one gives way). Since the jump peak (197 px) is lower than the body (233 px), nobody can jump over the other. **No auto-facing**: facing changes only on a direction input (legacy rule).
7. **Attack phases**: startup / active / recovery. The hitbox exists only in the active frames and connects at most once per attack. Animation frame = 0.1 s. Active frames were measured from the PNGs: how far the opaque silhouette of each attack frame extends past the idle silhouette on the facing side (sprites face left); the frames at >= ~70-80% of the maximum extension, contiguous around the peak. Result (0-based frame index, frames total): Ryu punch 2-3 of 5, kick 3-4 of 5; Joseph punch 5-6 of 11, kick 2 of 5; Camila punch 2 of 7, kick 3 of 6; Moon punch 2-3 of 8 (ping-pong of 5 PNGs: 1,2,3,4,5,4,3,1; active on the forward pass only), kick 3 of 6. TODO(visual-check): confirm by eye when the sprite slice renders them (Moon's kick is a lifted flip-kick, so the metric is the least reliable there).
8. **Crouch = immune to both attacks** (legacy). A crouching fighter cannot start an attack (crouch is a real state; PROPOSAL 11).
9. **Section 11 PROPOSALs applied**: #1 fixed-step `dt` physics and injected/seedable RNG (`RandomSource`, consumed only when life <= 40 after damage and the fighter survives); #2 logical 1280x720 stage; #3 round-over countdown; #5 no uninitialized score (winner and `winnerScore` live in `MatchResult`; a drawn match cannot exist because draws are replayed); #6 gravity keeps applying when hit or shocked in mid-air; #8 fixed ground line, feet at `kGroundY`, independent of the frame; #9 state derived each tick (airborne = Jump, also after an air attack ends); #10 one attack at a time, see below; #11 crouch is a state; #12 two-phase tick, symmetric; #13 winner/draw decided in `core`; #14 pause stops the tick (nothing uses wall clock); #15 clock is 180 s with whole-second display = ceil(remaining), time-out at 0; #18 knockout push direction = away from the attacker; #19/#20 full fighter reset on respawn; #22 per-character boxes fixed relative to the feet and facing; #24 edge-triggered confirm. #4 and #25 are the user decisions above.
10. **Attack lock (user rule)**: an attack locks out every other attack input until its animation fully ends (startup + active + recovery). The first attack pressed is the one that plays. Any punch or kick pressed during that animation is IGNORED: not buffered, not queued, it does not fire afterwards; the player must press again once the animation is over. The only same-tick conflict is both buttons pressed on the same tick: punch has priority (if the punch is on cooldown, the kick plays). The punch cooldown applies as before.

Other port choices (not in the list above, flag if wrong):
- Facing is locked while an attack plays (user decision; legacy let a direction key flip it mid-swing, which would let the hitbox be steered during the active window).
- Stage clamp keeps the pushbox inside `[0, 1600]` (legacy clamped the sprite center).
- Shock: no knockback; a hit while shocked still deals damage, a successful roll restarts the 2 s timer, a failed roll leaves the shock running. Shock and hit stun never rolled on KO.
- Victory pose only for a KO that decides the match (legacy, #17). Rounds start with both fighters standing on the floor (the legacy spawn drop from y=300 is presentation).
- Scoring: +300 punch / +100 kick on connected hits, plus a **time bonus (user decision)**: both fighters earn **10 points per elapsed round second** (legacy: 100/s of wall-clock; max 1800 per 180 s round). It is counted from simulated round time (`dt`), accrues only while the round is being fought (not during round-over) and also goes to the loser.
- Knockback during an air hit and the knockout push are linear-decay pushes whose integral is exactly the legacy distance, independent of `dt`.

## 0. Time base

| Item | Value | Ref |
|---|---|---|
| Frame limit | `setFramerateLimit(60)`, no `setVerticalSyncEnabled` call anywhere | `Juego.cpp:11` |
| Window | Fullscreen at desktop resolution `W x H` | `Juego.cpp:7` |
| Simulation step | None. Physics, movement and animation advance **per tick**, not per `dt` | `jugador.cpp:173-174,235,256,326` |
| Wall-clock timers (real time, `sf::Clock`) | hit stun 1.0 s, shock 2.0 s, score +100/s, round clock, 6 s banner | see sections 4, 5, 7 |

Per-second conversions below assume exactly 60 ticks/s. Anything driven by `sf::Clock` is real time and is NOT frozen by pause (section 10).

Animation clock: `actualizarAnimacion(0.02f)` is called once per tick (`jugador.cpp:326`) with a frame threshold of `tiempoPorFrame = 0.1f` (`Jugador.h:64`). The accumulator is a `float` summed from `0.02f`, and after 5 additions it is `0.09999999 < 0.1`, so it needs **6 ticks per animation frame = 0.100 s at 60 fps** (verified numerically in float32). For MUERTE and CAYENDO the multiplier is 4 (`jugador.cpp:850-853`), threshold `0.4f`, reached after **20 ticks per frame = 0.333 s** (not 0.4 s).
The accumulator is reset to 0 (not decremented) on each frame advance (`jugador.cpp:863`).

## 1. Fighter states and transitions

Enum `Estado` (`MaquinaDeEstados.h:7-19`): QUIETO (idle), CORRIENDO (walk), SALTO (jump), AGACHADO (crouch), ATACAR_PATADA (kick), ATACAR_PUNIO (punch), GOLPEADO (hit), SHOKEADO (shock), MUERTE (death), CAYENDO (fall/KO), CELEBRANDO (victory).

State is split across two things that can disagree: the FSM `estado_` (what animation plays) and boolean flags in `MaquinaDeEstados` (`saltando`, `agachado`, `isDePie`, `golpeado`, `shokeado`, `estaAtacando`, `caidoMuerto`, attack lock). Gameplay rules mostly read the **flags**, not `estado_`.

| State | Entered by | Blocked when | Ends |
|---|---|---|---|
| Spawn fall | `restart()`/ctor: sprite at y=300, `saltando=true`, speed 0 (`jugador.cpp:63-66,609-623`) | n/a | `caerSuelo` clears `saltando` when hurtbox overlaps floor (`jugador.cpp:795-827`) |
| QUIETO | `Depie()` when no direction, not jumping, no attack key held (`jugador.cpp:260-275,669-677`); also attack end (`jugador.cpp:889`), shock end (`jugador.cpp:283-289`) | `Depie()` only acts if `isDePie` is false | replaced by any other state |
| CORRIENDO | left/right held, not jumping, not attacking (`jugador.cpp:217-222,239-244,457-465`) | jumping, attacking, shocked | direction released -> `Depie()` |
| SALTO | `up` pressed and `!saltando` (`jugador.cpp:160-168`) | already jumping, shocked | `saltando` cleared by floor contact; **state is not changed on landing** (stays SALTO until another state replaces it; see 11.9) |
| AGACHADO | `down` held, no left/right, `!saltando` (`jugador.cpp:260-268,660-668`) | jumping, shocked, left/right held (walk wins) | `down` released and no attack key held -> `Depie()` |
| ATACAR_PATADA / ATACAR_PUNIO | attack key rising edge, `!estaAtacando`, (`isDePie` or `saltando` or state==CORRIENDO), state != same attack (`jugador.cpp:184-209`) | crouching (isDePie false), shocked, already attacking | animation wraps -> QUIETO, lock released (`jugador.cpp:886-892`) |
| GOLPEADO (flag only) | `Golpeado()`: sets `golpeado=true` and a random hit-frame texture; **FSM state is NOT changed** (`jugador.cpp:644-658`) | 30% shock roll when life <= 40 | any key pressed, or 1.0 s real time (section 4) |
| SHOKEADO | `Golpeado()` roll (section 5) | n/a | 2.0 s real time (`jugador.cpp:279-290`) |
| CAYENDO | Combate when loser life <= 0 and the winner has < 2 round wins (`Combate.cpp:229-234,247-252`, `jugador.cpp:703-726`) | already CAYENDO | animation freezes on last frame, sets `caidoMuerto=true` (`jugador.cpp:866-880`); cleared only by `restart()` |
| MUERTE | Combate when loser life <= 0 and winner already has 2 round wins (`Combate.cpp:239,255`, `jugador.cpp:678-701`) | already MUERTE | same as CAYENDO |
| CELEBRANDO | Combate, winner side, only in the MUERTE branch and only after loser `caidoMuerto` (`Combate.cpp:241-244,256-259`, `jugador.cpp:727-739`) | already CELEBRANDO | loops forever (not in the frozen list) |

Attack lock: `activarLockAtaquePara` (`MaquinaDeEstados.cpp:241-246`). While `m_lockAtaque` and `estado_` is the locked attack, `cambiar()` rejects every state except the same one (`MaquinaDeEstados.cpp:228-239`). Released only when the attack animation wraps (`jugador.cpp:888`).

Death-state ordering quirk (confirmed from code order): in `Combate::Update` the Caer/Morir decision (`Combate.cpp:226-262`) runs **before** `WonARound()` (`:265-285`). On the first frame of a KO the winner's win count has not been incremented yet. Net effect: Caer is called on frame 1 of the KO; if that KO is the winner's 2nd round, frame 2 calls `Morir()` which replaces it (state != MUERTE, so it re-enters and resets knockback). Result: **MUERTE (and later celebration) happens only when the KO decides the match; every earlier KO plays CAYENDO.** Round decided by time-out never triggers death or celebration.

Frame counts per state (from `RutasSprites.cpp`; used for durations):

| State | Ryu | Joseph | Camila | Moon |
|---|---|---|---|---|
| QUIETO | 7 | 7 | 7 | 1 |
| SALTO | 1 | 1 | 1 | 1 |
| ATACAR_PATADA | 5 | 5 | 6 | 6 |
| ATACAR_PUNIO | 5 | 11 | 7 | 8 |
| CAYENDO | 4 | 2 | 7 | 8 |
| AGACHADO | 1 | 1 | 1 | 1 |
| CORRIENDO | 8 | 12 | 12 | 6 |
| GOLPEADO | 4 | 3 | 2 | 3 |
| CELEBRANDO | 7 | 10 | 17 | 8 |
| MUERTE | 9 | 6 | 9 | 4 |
| SHOKEADO | 6 | 1 | 4 | 2 |

(`RutasSprites.cpp` lines: Ryu 19-107, Joseph 113-201, Moon 209-285, Camila 294-393.)

## 2. Movement and physics

All lengths are pixels of the desktop-resolution window (`W`, `H`). Values that scale with `W` are marked; jump values do NOT scale.

| Rule | Value | Per second (60 tps) | Ref |
|---|---|---|---|
| Walk speed | `W * 0.0042` px/tick | `W * 0.252` px/s (1920 wide: 8.064 px/tick = 483.8 px/s) | `jugador.cpp:212` |
| Jump initial vertical speed | -20 px/tick (up) | -1200 px/s | `jugador.cpp:166` |
| Gravity | +0.7 px/tick per tick | 2520 px/s^2 | `jugador.cpp:174` |
| Jump integration order | `move(0, speed)` then `speed += 0.7` (position first) | | `jugador.cpp:173-174` |
| Peak height | about 295.8 px (sum of first 29 moves) | | computed |
| Air time | 59 ticks = 0.98 s (back at start height, ends at the tick the hurtbox overlaps the floor) | | computed |
| Spawn | x = `(1.25*W/5) * 1.52` (P1, = 0.38 W) and `(1.25*W/5) * 3.4` (P2, = 0.85 W); y = 300; vertical speed starts at 0 for the first round | | `jugador.cpp:27,38,623` |
| Facing at spawn | P1 faces right (`scale.x < 0`), P2 faces left (`scale.x > 0`) | | `jugador.cpp:57,60` |
| Horizontal clamp | sprite x in `[0, 1.25*W]` | | `jugador.cpp:570-577` |
| Max distance between fighters | `0.97 * W` | | `jugador.cpp:149-155` |
| Floor | see below | | `fondo_combate.cpp:170-179` |

Horizontal input rules (`jugador.cpp:217-259`):
- Left has priority over right (`else if`).
- Moving left is applied if `distance < 0.97 W` OR the fighter is already to the right of the opponent (moving toward). Mirror for right. So the distance limit only stops fighters walking *away* from each other.
- Movement is blocked while attacking on the ground; allowed while attacking in the air (`!estaAtacando || saltando`).
- Air control: full horizontal control in the air at walking speed.
- Both keys release -> crouch/stand rules in section 1.
- A fighter in `golpeado` or `shokeado` cannot move or apply gravity (see 11.6).

Facing: only changes on a left/right key (`aplicarDireccion`, `jugador.cpp:224,246`) and when hit (defender is turned toward the attacker, `jugador.cpp:487-489,527-530`). There is **no automatic facing toward the opponent**. A fighter can stand with its back to the opponent and its hitbox ends up on the far side (see 3).

Fighter-vs-fighter pushing: **none**. There is no body/pushbox collision; fighters can overlap and cross each other. `CheckCollision` on `Objeto` exists but is never used for gameplay.

Floor (`fondo_combate.cpp:147-179`, depends on random stage `tipo`, `fondo_combate.cpp:17-29`):

- Floor rect: x from `-0.12*escenarioAncho`, width `1.25*escenarioAncho`, top `Y_floor`.
- tipo 1 (dojo): dojo layer height `h = 341 * (W/1024) * 2.0`, centered vertically so its bottom is `(H + h)/2`; floor top = bottom - `62*1.3 (=80.6)`.
- tipo 2 (bamboo): dojo layer height = `H`, bottom = `H`; floor top = `H - 74*1.7*0.5 = H - 62.9`.
- Resulting numeric ground Y for a given resolution: formula above. Final sprite Y is **(UNKNOWN)** without frame sizes: `caerSuelo` snaps the **hurtbox bottom** to the floor top (`jugador.cpp:795-827`), and the hurtbox center is `bounds.top + bounds.height * ratioY`, which depends on the current frame's texture height.
- Landing only snaps when the hurtbox overlaps the floor. Nothing pulls a fighter back down onto the floor when a frame change leaves the hurtbox above it (see 11.8).

## 3. Attacks

### 3.1 Input to attack

| Action | P1 | P2 | Ref |
|---|---|---|---|
| Kick | F | K | `jugador.cpp:34,45` |
| Punch | Space | I | `jugador.cpp:35,46` |

Preconditions to start (`jugador.cpp:184-209`): fighter not shocked, not `estaAtacando`, key just pressed (rising edge vs. previous polled value), and `isDePie || saltando || state==CORRIENDO`, and the current state is not that same attack. Crouching fighters (`isDePie=false`) cannot attack.

Edge-detection detail: `m_sePresionoAtacar` / `m_wasAtaque_PunioPressed` are updated only while `!estaAtacando` (`jugador.cpp:194,207`), so presses during an attack are never recorded. `m_wasAtaque_PunioPressed` is **uninitialized** (`Jugador.h:50`).

### 3.2 Timing

| Attack | Startup | Active | Duration | Recovery |
|---|---|---|---|---|
| Both | 0 ticks | **1 tick**: the hit test runs once, synchronously, on the tick the attack starts (`jugador.cpp:192,204`; test in `:483`, `:523`) | = full animation: `frames * 6 ticks` | no separate recovery; the lock holds until the animation wraps |

Duration (6 ticks/frame, 60 tps):

| | Ryu | Joseph | Camila | Moon |
|---|---|---|---|---|
| Kick | 5 f = 30 t = 0.50 s | 5 f = 0.50 s | 6 f = 36 t = 0.60 s | 6 f = 0.60 s |
| Punch | 5 f = 0.50 s | 11 f = 66 t = 1.10 s | 7 f = 42 t = 0.70 s | 8 f = 48 t = 0.80 s |

(+/- 1 tick because the first animation tick also happens on the attack-start tick.)

The animation is the only thing that sets how long the fighter is committed. No attack has a cooldown in practice (see below). A held key does not retrigger.

Punch cooldown: designed as 3.0 s (`jugador.cpp:205,292`, `MaquinaDeEstados.cpp:297-301`), **but ineffective**: `actualizarTimers` is never called (rg: no callers), `canUsePunio` is never consulted in the attack condition (`jugador.cpp:274` discards the return value), and line 292 re-arms the cooldown every tick. Observable legacy behavior: **no cooldown at all**. See 11.4.

### 3.3 Hit test (hitbox vs. hurtbox)

Rectangles are `sf::RectangleShape`, tested with `FloatRect::intersects` (strict overlap; touching edges does not hit) (`box.cpp:10-13`). Both boxes have origin at their center.

Box size is a fixed pixel size per character (NOT multiplied by sprite scale). Box center is placed at a fractional point of the **current sprite's global bounds**:

```
cx = bounds.left + bounds.width  * (facingRight ? 1 - ratioX : ratioX)    // facingRight == scale.x < 0
cy = bounds.top  + bounds.height * ratioY
```
(`jugador.cpp:342-370, 396-427`). The sprite origin is `(spriteWidthOfFirstFrame/2, 0)` (`jugador.cpp:50`). The hitbox is the **same for kick and punch and for every state**; there is no per-attack or per-frame geometry. Sprite bounds vary per frame texture, so box position per frame is **(UNKNOWN)** without the PNG sizes.

| Character | Hurtbox W x H | Hitbox W x H | Hurt ratio X / Y | Hit ratio X / Y | Sprite scale X / Y | Ref |
|---|---|---|---|---|---|---|
| Ryu | 180 x 350 | 150 x 135 | 0.54 / 0.57 | 0.33 / 0.33 | 1.0 / 1.1 | `ParametroSprites.cpp:16-21,63-77` |
| Camila | 210 x 330 | 175 x 125 | 0.63 / 0.49 | 0.30 / 0.30 | 0.8 / 1.1 | `:22-27` |
| Moon | 160 x 320 | 150 x 150 | 0.50 / 0.50 | 0.20 / 0.35 | 1.0 / 1.1 | `:28-33` |
| Joseph | 200 x 390 | 175 x 125 | 0.62 / 0.48 | 0.30 / 0.40 | 1.0 / 1.1 | `:34-39` |
| Unknown name (fallback) | 180 x 350 | 150 x 135 | 0.5 / 0.5 | 0.5 / 0.5 | 1.0 / 1.1 | `:40-45` |

Hit is **blocked** if the defender has the crouch flag (`obj.agachado()`), which is the only defense (`jugador.cpp:485,525`). Crouched defenders are immune to both attacks (no damage, no knockback, no score for the attacker), regardless of attack height.

A single attack can hit **at most once** (one test per attack, executed on its first tick). The attacker's hitbox does not persist, so jumping attacks in the air only connect if the box overlaps at the first tick. Both fighters' attacks on the same tick are resolved in call order P1 then P2 (`Combate.cpp:384-386`).

### 3.4 Damage and score per attack

| Attack | Damage (life %) | Attacker score | Knockback impact | Knockback duration units | Ref |
|---|---|---|---|---|---|
| Punch | 10 | +300 | 110 | 0.5 | `jugador.cpp:468-470,493-494` |
| Kick | 5 | +100 | 160 | 0.5 | `jugador.cpp:509-511,534-535` |

Damage, knockback and score are identical for all four characters.

## 4. Hit reaction

On hit (`jugador.cpp:487-503`, `:527-544`), in this order: turn defender toward attacker; set knockback direction `+1` if `defender.x > attacker.x` else `-1`; set impact/duration, `knockbackTime = 0`; subtract life; call `Golpeado()`; add attacker score.

`Golpeado()` (`jugador.cpp:626-659`):
1. `rand() % 100` is consumed every hit.
2. If life <= 40 (after damage) and roll < 30 -> shock (section 5), return.
3. Else, if a GOLPEADO animation exists (all four have one): set the sprite texture directly to a random GOLPEADO frame (`rand() % frames`), `golpeado = true`, record `m_tiempoGolpeado = clock`. **FSM state is not changed.** The random texture is overwritten at the next animation frame change (about 6 ticks later), so the visual hit pose is short and the animation does not reflect the stun.

Hit stun (while `golpeado`), `jugador.cpp:113-147`, evaluated at the top of `Update`:
- If **any** key (up/down/left/right/kick/punch) is currently pressed: stun cancelled immediately (`golpeado=false`, `knockbackTime=0`) and normal logic runs that same tick. Practically: **stun is skippable by holding any key**.
- Else if less than **1.0 s real time** since the hit: the fighter is frozen. The rest of `Update` is skipped (`return`), so no movement, no gravity, no animation, no attack, no score tick. Knockback is applied per tick while `knockbackTime < 0.5`.
- Else (>= 1.0 s): stun ends.

Knockback in stun (per tick: `knockbackTime += 0.1`, `factor = (0.5 - t)/0.5`, `velocity = impact * factor`, `move(dir * velocity * 0.1, 0)`), `jugador.cpp:122-136`:
- Steps happen on 5 ticks (t = 0.1 .. 0.5).
- Punch (110): 8.8, 6.6, 4.4, 2.2, 0 px = **22 px total** over 5 ticks (0.083 s).
- Kick (160): 12.8, 9.6, 6.4, 3.2, 0 px = **32 px total** over 5 ticks.
- Not scaled by `W`. Not clamped to stage during stun (clamp runs next tick via `ValidateScreenLimits`, only when both alive).
- Shocked defenders get no knockback unless they were already `golpeado` (the shock branch returns before setting the flag).

Invulnerability: **none**. A fighter in stun, shock, knockback or an attack can be hit again immediately; each new hit resets the stun timer and knockback and rolls shock again. The only immunity is the crouch flag.

## 5. Shock (SHOKEADO)

| Item | Value | Ref |
|---|---|---|
| Trigger | After a hit, life (post-damage) `<= 40` and `rand() % 100 < 30` -> 30% per hit | `jugador.cpp:630-633` |
| Effect on entry | `setEstado(SHOKEADO)`, `shokeado=true`, timer start | `jugador.cpp:634-641` |
| Duration | **2.0 s real time** (`>= 2.0f`), checked only in the "both alive" block | `jugador.cpp:279-290` |
| While shocked | The whole input/movement/attack/gravity block is skipped (`if (!obj.shokeado())`, `jugador.cpp:157-276`): cannot move, jump, crouch or attack. Gravity also stops (see 11.6). Animation keeps looping | |
| Exit | `shokeado=false`, state QUIETO, `isDePie=true` | `jugador.cpp:286-288` |
| Can be re-hit | Yes. Any hit rolls again (30% when life <= 40); a successful roll restarts the 2 s timer | |
| Damage taken | Normal | |
| `restart()` | clears the flag, does not clear the timer | `jugador.cpp:599` |

## 6. Life

- Max life 100 (percentage, float): `Jugador.h:57`, ctor `jugador.cpp:94`, round reset `Combate.cpp:573-574`.
- No lower clamp on the model (`SetVida` just assigns, `jugador.cpp:553-556`); can go below 0. Death check is `<= 0`.
- Hits to kill from 100: 10 punches or 20 kicks (any mix summing to >= 100).
- No regeneration, no heal.
- Life bar: `scale.x = 4.25 * clamp(life, 0, 100) / 100`, y scale 2.25 (`BarraDeVida.cpp:54-71`). P1 bar anchored at its left edge, P2 at its right edge (`:92-97`). Positioned at `cameraCenter.x -/+ 0.275 * viewWidth`, y = 30 (`:77-83`).

## 7. Round and match

| Rule | Value | Ref |
|---|---|---|
| Rounds | `m_totalRounds = 3` max; first to **2** round wins ends the match | `Combate.h:65-67`, `Combate.cpp:198-201,322,346` |
| Round timer | `m_roundTime = 3` -> `Reloj(3)` = **3 minutes = 180 s** (see below) | `Combate.h:65,77`, `Reloj.cpp:11,28-32` |
| Round ends when | `p1.life <= 0` or `p2.life <= 0` or `SegundosRestantes() <= 0` | `Combate.cpp:219` |
| Time-out | Winner = fighter with more life; equal life = draw (nobody credited) | `Combate.cpp:265-284` |
| KO | Loser has life <= 0; the other (with life > 0) gets the round | same |
| Both KO same tick | Cannot happen: P1 `Update` skips combat once either life <= 0 (`jugador.cpp:98`), so the first KO wins | |
| Round win credit | `WonARound()` once per round via `finDeRonda` flag (`Combate.cpp:267-278`) | |
| Round counter | `m_actualRound++` in `EmpezarSiguienteRound()`; draw rounds also advance it (`Combate.cpp:571`) | |
| Match over | Either fighter has 2 wins at the moment the player confirms, or `m_actualRound > 3` (checked at top of `Update`, `:198`) | |
| Match winner | Computed in `Draw()`: more round wins; equal -> draw ("Es un empate!") (`Combate.cpp:495-521`) | |
| Between rounds (intended) | Banner "Jugador N Gano la ronda #R!" or "Es un empate!" for 6 s then auto-advance (`Combate.cpp:297,344-360`) | |
| Between rounds (actual) | `m_clock.restart()` runs every frame while the end condition holds (`:223`), so `elapsed < 6` is always true: **the banner never expires and only Enter advances** (`:320-333`) | |
| Banner appears when | `p1.caidoMuerto || p2.caidoMuerto || time-out` (`:287`) i.e. after the loser's fall animation completes | |
| Respawn | `EmpezarSiguienteRound`: life 100 both, `reloj.Start()`, `restart()` both, banner cleared (`Combate.cpp:568-580`) | |
| `restart()` | Clears shock/golpeado/caidoMuerto/knockback, `Depie()`, `saltando=true`, faces and positions reset to spawn (section 2), y = 300 | `jugador.cpp:589-625` |
| Not reset by `restart()` | score, round wins, jump speed, attack flags/lock, attack-key edge flags, `m_tiempoGolpeado`, `m_tiempoShokeado` | |
| Countdown / intro | None. The "Fight!" text is drawn all the time (`Combate.cpp:459`) | |

Round clock detail (`Reloj.cpp`): `SegundosRestantes() = 3*60 - round(elapsed)`; `round` rounds to nearest, so time-out triggers at **elapsed >= 179.5 s**. The display (`Reloj.cpp:35-56`) starts at `02:59` (not `03:00`) and reads `00:00` during the final second. The clock is real time and keeps running during pause.

Loser animation lengths (20 ticks per frame, 60 tps), at which point `caidoMuerto` is set and the banner can show:

| | Ryu | Joseph | Camila | Moon |
|---|---|---|---|---|
| CAYENDO | 4 f = 80 t = 1.33 s | 2 f = 0.67 s | 7 f = 2.33 s | 8 f = 2.67 s |
| MUERTE | 9 f = 3.00 s | 6 f = 2.00 s | 9 f = 3.00 s | 4 f = 1.33 s |

If the round clock hits 0 before that, `Update` stops (`Combate.cpp:380`) and the animation freezes; the banner shows immediately on time-out.

Fall/death knockback (`jugador.cpp:298-316`, set in `:697-699,722-724`): impact 80, duration 5.5, `t += 0.1`/tick, `move(dir * 80 * ((5.5 - t)/5.5) * 0.2, 0)`; **56 ticks (0.93 s), 431.7 px total** (float32 simulated). Direction: sprite `scale.x > 0` (facing left) -> `+1` (moves right, away from where it looks), else `-1`. Applied only in CAYENDO/MUERTE, clamped by `ValidateScreenLimits`.

### Score

- Per attack: +300 punch, +100 kick for the attacker, only on a connected (non-crouched) hit.
- Time bonus: +100 per whole second of wall clock since the `Jugador` was constructed, evaluated every tick of `Update` (`jugador.cpp:318-324`). Both fighters earn it (including the loser, during death animation and stun). Not earned while paused or after the round clock is 0 (because `Update` is not called). After a pause, only one +100 is granted (not the missed seconds).
- Score is cumulative across all rounds and never reset.
- `PuntosDelGanador` = winner's `GetPuntaje()` at the time `Draw()` first computes the winner (`Combate.cpp:501-511`), passed to the leaderboard on Enter (`:107,162`). On a draw it is **never assigned** (uninitialized `int`, `Combate.h:71`).

## 8. Per-character differences

Only these differ between Ryu, Joseph, Camila and Moon: hurtbox/hitbox size and ratios, sprite X scale (Camila 0.8), and animation frame counts (hence attack/fall/death durations). Speed, jump, gravity, damage, knockback, shock, score and life are identical.

See the tables in sections 1, 3.2, 3.3 and 7. Per character attack duration and fall/death duration are already listed there.

## 9. Controls (as action names)

| Action | P1 | P2 | Ref |
|---|---|---|---|
| MoveLeft | A | Left arrow | `jugador.cpp:33,44` |
| MoveRight | D | Right arrow | `:31,42` |
| Jump | W | Up arrow | `:30,41` |
| Crouch | S | Down arrow | `:32,43` |
| Kick | F | K | `:34,45` |
| Punch | Space | I | `:35,46` |

Other keys: `Escape` toggle pause; `Enter` while paused returns to menu; `Enter` on the round-over banner advances (polled, `Combate.cpp:320`); `Enter` on match over opens the leaderboard (`Combate.cpp:102-128`); mouse buttons on the menu/leaderboard rectangles (`:129-169`).

Gamepad: **no gamepad support in the legacy combat** (no joystick code outside `src/`). Map the new gamepad slots to the same six actions plus Pause/Confirm.

Input is polled with `Keyboard::isKeyPressed` inside `Update` (`jugador.cpp:103-108`), not event-driven; it ignores window focus.

## 10. Pause

`Escape` sets `menu_pausa` (`Combate.cpp:172-178`). While paused neither fighter's `Update` nor `reloj.Update()` run (`:380`), but `sf::Clock`s keep going: the round time **elapses during pause** and stun/shock timers expire during pause.

## 11. Legacy bugs, ambiguities and proposals

Confirmed from `docs/MIGRATION.md` (all verified) plus new findings. PROPOSAL = suggested sane behavior for the port.

1. **Per-tick physics and animation, `rand()` unseeded.** Confirmed (`jugador.cpp:173-174,212,326`; only two `rand()` call sites plus stage pick, no `srand`). Effectively the shock and stage sequence is identical every launch. PROPOSAL: fixed-step simulation (tick = 1/60 s) in `core`, injected RNG interface, seeded at match start. Convert values with the tables above.
2. **Resolution-dependent values.** Walk speed, spawn X, stage width, floor Y and max distance depend on desktop `W x H`; jump numbers do not. PROPOSAL: define a logical stage in `core` (e.g. 1920x1080 reference). Walk `0.252 * W` px/s -> 483.84 px/s at 1920; keep jump 1200 px/s / 2520 px/s^2 in the same logical space; spawn at `0.38 W` and `0.85 W`; max distance `0.97 W`; stage x range `[0, 1.25 W]`. NEEDS DECISION whether to keep the original look on 1920 or on 1366.
3. **Round clock restarted every frame** (`Combate.cpp:223`): auto-advance after 6 s never fires; Enter is required. Confirmed. PROPOSAL: start a "round over" countdown once when the round ends: 6 s banner then next round or match end; allow Enter to skip. NEEDS DECISION: keep Enter-only or auto-advance.
4. **Punch cooldown ineffective** (`jugador.cpp:205,274,292`, `actualizarTimers` unused). Confirmed. Effective legacy behavior: none. PROPOSAL: no cooldown (duration of the animation already limits spam), or implement 3.0 s only if the human wants it. NEEDS DECISION (intended design was 3 s).
5. **`PuntosDelGanador` uninitialized** on draws. Confirmed. PROPOSAL: initialize to 0; define winner/points in `core`'s match result; on a draw submit nothing.
6. **Gravity frozen while stunned/shocked.** The stun `return` (`jugador.cpp:140`) and the shock gate (`:157`) skip the jump update, so a fighter hit or shocked in mid-air hangs in place until the stun ends. PROPOSAL: gravity always applies; stun only blocks input.
7. **Hit stun is cancellable by any key and lasts 1.0 s real time** (`jugador.cpp:113-147`); the FSM never enters GOLPEADO; only a single pose frame is shown. PROPOSAL: explicit HIT_STUN state with fixed duration in ticks; animation freezes on the hit pose. NEEDS DECISION on the duration (legacy: 1.0 s unless cancelled by key, effectively 0 when any key is held) and whether stun should cancel an attack (legacy: it freezes the attack and resumes it afterward).
8. **Floor handling.** Snap-only, so a smaller frame can leave the hurtbox floating (`jugador.cpp:797`); ground Y depends on frame size. PROPOSAL: fixed `groundY` per stage; fighter feet at `groundY`; Y independent of frame.
9. **State not updated on landing / attack end in the air.** SALTO persists after landing until the next state replaces it; after an air attack ends the state becomes QUIETO even while airborne. PROPOSAL: derive state from flags each tick (airborne -> JUMP, grounded idle -> IDLE).
10. **Both attack keys in the same tick.** The kick starts, then the punch also starts: the FSM rejects the state change (lock) but `Jugador::setEstado` still swaps the texture and resets the frame, the lock is moved to PUNIO and **both attacks deal damage** (5 + 10) (`jugador.cpp:184-209`). PROPOSAL: one attack at a time; priority punch over kick (or whichever the human prefers).
11. **Crouch flag outlives the state.** `agachado` stays true until `Depie()` runs, which is skipped while any attack key is held; a fighter holding Down + attack key stays immune. Also `Agachar()` during an attack swaps texture without changing the FSM state (`jugador.cpp:260-268,660-668`). PROPOSAL: crouch is a real state; cannot enter while attacking; immunity only while crouching and not attacking.
12. **P1 acts before P2 each tick** (`Combate.cpp:384-386`). If P1 kills P2 in tick N, P2's attack that tick is suppressed (`jugador.cpp:98`). PROPOSAL: two-phase tick: all fighters read input and move, then resolve hits simultaneously; trades can KO both -> decide rule (NEEDS DECISION: draw, or lower life loses, or P1 wins).
13. **Decide-in-Draw.** Match winner is computed in `Combate::Draw` (`Combate.cpp:495-521`). Confirmed. PROPOSAL: pure `MatchState` in `core` produces `Winner`/`Draw` and `winnerScore`.
14. **Clock-based timers vs pause.** Round clock, stun, shock and score all use `sf::Clock` so pause does not freeze them. PROPOSAL: count ticks in the simulation; pause stops the tick.
15. **Round clock display off by one** (starts `02:59`, shows `00:00` for the last second; time-out at 179.5 s because of `round()`). PROPOSAL: 180 s countdown, display `ceil(remaining)` or mm:ss from remaining ticks. 
16. **Round win via time-out when life equal -> draw round** that still counts toward the 3-round cap. A match can end 0-0 or 1-1 as a draw ("Es un empate!"). PROPOSAL: keep (it is already how legacy behaves) unless the human wants sudden death.
17. **Winner can celebrate only after a KO that ends the match**; time-out and non-final KOs have no victory pose (`Combate.cpp:239-259`). PROPOSAL: keep; document in tests.
18. **Death direction.** Knockback pushes the loser in the direction its sprite is facing away from (`scale.x > 0` -> `+1`), not away from the opponent (`jugador.cpp:689-696`). Because defenders get turned toward the attacker when hit, it usually points away from the attacker, but a KO in the air/after turning does not guarantee it. PROPOSAL: use `sign(loser.x - winner.x)`.
19. **Uninitialized members**: `m_wasAtaque_PunioPressed`, `m_recoveryTime`, `MaquinaDeEstados::m_Saltando/m_Agachado/m_isDePie` before ctor setters. Jump speed is not reset by `restart()` (stale value at the next spawn; first spawn is 0). PROPOSAL: zero everything, reset vertical speed at spawn.
20. **`restart()` does not release the attack lock or `estaAtacando`.** If a fighter was mid-attack when the round ended, `cambiar(QUIETO)` is rejected until the animation wraps. PROPOSAL: full fighter reset.
21. **Fighters can pass through each other, face away from each other, and have hitboxes mirrored per facing.** PROPOSAL (NEEDS DECISION): add a pushbox with separation, and/or auto-face the opponent when grounded and idle.
22. **Texture-dependent box placement** (section 3.3): hit geometry changes every animation frame. PROPOSAL: fix per-character box rectangles relative to the fighter's feet position and facing, measured once from the standing pose; document in `core` as constants. The ratios above are the data to derive them from; exact pixel offsets need the PNG sizes.
23. **Shock at exactly 40% life** counts (`<= 40`), compared after damage (`jugador.cpp:630`).
24. **Held Enter at the banner.** `isKeyPressed(Return)` is polled per frame (`Combate.cpp:320`), so a held Enter skips banners instantly. PROPOSAL: edge-triggered confirm.
25. **Attack hits are tested only on the first tick**, so a fighter walking into range during the animation does not hit, and an attacker mid-air at first tick is judged only there. Treat as part of the design (see 3.2) unless the human wants active frames. NEEDS DECISION: if the port should add an active window (e.g. frames 2-3), values are not defined in legacy.
