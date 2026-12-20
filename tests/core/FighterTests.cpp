#include "TestHarness.h"

#include "CombatTestSupport.h"

#include <algorithm>
#include <cmath>

using namespace std;
using namespace wf::core;
using namespace wf::test;

namespace {

Fighter makeRyu(double x = 800.0, Facing facing = Facing::Right) {
    Fighter f(CharacterId::Ryu);
    f.reset(x, facing);
    return f;
}

// Acierta `count` puñetazos al luchador, desde la izquierda (lo empujan hacia la derecha).
void hitPunches(Fighter& f, int count, const RandomSource& rng) {
    for (int i = 0; i < count; ++i) f.receiveHit(AttackKind::Punch, 1, rng);
}

}  // namespace

// ---- Movimiento ----

TEST(walk_moves_at_legacy_speed_and_sets_facing) {
    Fighter f = makeRyu(400.0, Facing::Left);
    Pad pad;
    pad.held.right = true;
    run(f, pad, 60);
    CHECK(near(f.x(), 400.0 + kWalkSpeed, 0.01));
    CHECK(near(kWalkSpeed, 322.56, 0.01));
    CHECK(f.state() == FighterState::Walk);
    CHECK(f.facing() == Facing::Right);
}

TEST(idle_fighter_does_not_auto_face_anyone) {
    Fighter f = makeRyu(400.0, Facing::Right);
    Pad pad;
    run(f, pad, 30, 1000.0);  // oponente a la derecha, luego...
    run(f, pad, 30, 100.0);   // ...a la izquierda: la orientación no debe cambiar
    CHECK(f.facing() == Facing::Right);
    CHECK(f.state() == FighterState::Idle);
}

TEST(walk_stops_at_stage_bounds) {
    Fighter f = makeRyu(400.0);
    Pad pad;
    pad.held.left = true;
    run(f, pad, 600);
    const double half = combatData(CharacterId::Ryu).pushWidth * 0.5;
    CHECK(near(f.x(), half, 1e-9));
    pad.held.left = false;
    pad.held.right = true;
    run(f, pad, 1200);
    CHECK(near(f.x(), kStageWidth - half, 1e-9));
}

TEST(walking_apart_is_limited_but_approaching_is_not) {
    const double opponent = 100.0;
    Fighter f = makeRyu(opponent + kMaxFighterDistance + 1.0);
    Pad pad;
    pad.held.right = true;  // alejándose del oponente
    run(f, pad, 10, opponent);
    CHECK(near(f.x(), opponent + kMaxFighterDistance + 1.0, 1e-9));
    pad.held.right = false;
    pad.held.left = true;  // hacia el oponente
    run(f, pad, 10, opponent);
    CHECK(f.x() < opponent + kMaxFighterDistance + 1.0 - 10.0);
}

// Nota: la altura del salto NO es independiente de dt (Euler semiimplícito con paso fijo, por diseño);
// estos valores solo valen para el paso de 60 Hz. La distancia de los empujes sí lo es (ver más abajo).
TEST(jump_arc_matches_scaled_legacy_numbers) {
    Fighter f = makeRyu();
    Pad pad;
    pad.held.jump = true;
    double peak = 0.0;
    int airTicks = 0;
    do {
        f.update(kDt, pad.read());
        pad.held.jump = false;
        peak = max(peak, f.heightAboveGround());
        ++airTicks;
    } while (f.airborne() && airTicks < 200);
    CHECK(f.state() == FighterState::Idle);
    CHECK(near(f.y(), kGroundY, 1e-9));
    CHECK(near(peak, 197.0, 3.0));                // ~27% de la pantalla de 720 px
    CHECK(near(airTicks * kDt, 0.98, 0.03));      // legado: 59 ticks
}

TEST(jump_state_while_airborne_and_air_control_allowed) {
    Fighter f = makeRyu(400.0);
    Pad pad;
    pad.held.jump = true;
    pad.held.right = true;
    run(f, pad, 1);
    pad.held.jump = false;
    run(f, pad, 10);
    CHECK(f.state() == FighterState::Jump);
    CHECK(f.airborne());
    CHECK(near(f.x(), 400.0 + 11 * kWalkSpeed * kDt, 1e-6));
}

TEST(crouch_is_a_state_and_blocks_starting_attacks) {
    Fighter f = makeRyu();
    Pad pad;
    pad.held.crouch = true;
    run(f, pad, 3);
    CHECK(f.state() == FighterState::Crouch);
    CHECK(!f.canBeHit());
    pad.held.punch = true;
    run(f, pad, 3);
    CHECK(f.state() == FighterState::Crouch);
    CHECK(!f.attack().has_value());
}

// ---- Ataques ----

TEST(punch_phases_follow_the_character_timeline) {
    Fighter f = makeRyu();  // puño de Ryu: 5 cuadros, cuadros activos 2-3
    Pad pad;
    tapPunch(f, pad);
    CHECK(f.state() == FighterState::Punch);
    CHECK(f.attackPhase() == AttackPhase::Startup);
    CHECK(!f.hitbox().has_value());
    run(f, pad, 11);  // t = 0.183 s
    CHECK(f.attackPhase() == AttackPhase::Startup);
    run(f, pad, 1);  // t = 0.2 s
    CHECK(f.attackPhase() == AttackPhase::Active);
    CHECK(f.hitbox().has_value());
    run(f, pad, 11);  // t = 0.383 s
    CHECK(f.attackPhase() == AttackPhase::Active);
    run(f, pad, 1);  // t = 0.4 s
    CHECK(f.attackPhase() == AttackPhase::Recovery);
    CHECK(!f.hitbox().has_value());
    run(f, pad, 5);  // t = 0.483 s
    CHECK(f.state() == FighterState::Punch);
    run(f, pad, 1);  // t = 0.5 s: animación terminada
    CHECK(f.state() == FighterState::Idle);
    CHECK(f.attackPhase() == AttackPhase::None);
}

TEST(punch_cooldown_is_three_seconds_from_punch_start) {
    Fighter f = makeRyu();
    Pad pad;
    tapPunch(f, pad);  // tick 0
    run(f, pad, 60);   // animación terminada, aún en enfriamiento
    CHECK(f.state() == FighterState::Idle);
    CHECK(f.punchCooldownRemaining() > 1.9);
    tapPunch(f, pad);  // t ~ 1.0 s
    CHECK(f.state() == FighterState::Idle);
    run(f, pad, 116);  // ticks 62..177
    tapPunch(f, pad);  // tick 178: aún bloqueado
    CHECK(f.state() == FighterState::Idle);
    run(f, pad, 1);    // tick 179 (botón soltado)
    tapPunch(f, pad);  // tick 180 = 3.0 s tras el primer puñetazo: permitido
    CHECK(f.state() == FighterState::Punch);
}

TEST(kick_has_no_cooldown) {
    Fighter f = makeRyu();
    Pad pad;
    tapKick(f, pad);
    CHECK(f.state() == FighterState::Kick);
    run(f, pad, 30);  // la patada de Ryu dura 0.5 s
    CHECK(f.state() == FighterState::Idle);
    tapKick(f, pad);
    CHECK(f.state() == FighterState::Kick);
}

TEST(punch_wins_when_both_attacks_are_pressed_on_the_same_tick) {
    Fighter f = makeRyu();
    Pad pad;
    pad.held.punch = true;
    pad.held.kick = true;
    run(f, pad, 1);
    CHECK(f.state() == FighterState::Punch);
}

TEST(kick_wins_when_punch_is_cooling_down_and_both_are_pressed) {
    Fighter f = makeRyu();
    Pad pad;
    tapPunch(f, pad);
    run(f, pad, 40);  // puñetazo terminado, enfriamiento aún en curso
    pad.held.punch = true;
    pad.held.kick = true;
    run(f, pad, 1);
    CHECK(f.state() == FighterState::Kick);
}

TEST(kick_pressed_during_a_punch_is_ignored_and_never_fires_later) {
    Fighter f = makeRyu();
    Pad pad;
    tapPunch(f, pad);
    run(f, pad, 4);
    tapKick(f, pad);  // pulsada a mitad del puñetazo
    CHECK(f.state() == FighterState::Punch);
    bool sawKick = false;
    for (int i = 0; i < 60; ++i) {  // bastante después del final del puñetazo
        run(f, pad, 1);
        sawKick = sawKick || f.state() == FighterState::Kick;
    }
    CHECK(!sawKick);
    CHECK(f.state() == FighterState::Idle);
}

TEST(punch_pressed_during_a_kick_is_ignored_and_never_fires_later) {
    Fighter f = makeRyu();
    Pad pad;
    tapKick(f, pad);
    run(f, pad, 4);
    tapPunch(f, pad);  // pulsado a mitad de la patada
    CHECK(f.state() == FighterState::Kick);
    bool sawPunch = false;
    for (int i = 0; i < 60; ++i) {
        run(f, pad, 1);
        sawPunch = sawPunch || f.state() == FighterState::Punch;
    }
    CHECK(!sawPunch);
    CHECK(f.state() == FighterState::Idle);
}

TEST(a_fresh_press_after_the_animation_works) {
    Fighter f = makeRyu();
    Pad pad;
    tapPunch(f, pad);
    run(f, pad, 4);
    tapKick(f, pad);  // ignorada
    run(f, pad, 40);  // todo terminado
    CHECK(f.state() == FighterState::Idle);
    tapKick(f, pad);
    CHECK(f.state() == FighterState::Kick);
}

TEST(held_attack_button_does_not_retrigger) {
    Fighter f = makeRyu();
    Pad pad;
    pad.held.kick = true;
    int starts = 0;
    FighterState previous = f.state();
    for (int i = 0; i < 120; ++i) {
        run(f, pad, 1);
        if (f.state() == FighterState::Kick && previous != FighterState::Kick) ++starts;
        previous = f.state();
    }
    CHECK(starts == 1);
}

TEST(ground_attack_blocks_walking_but_air_attack_allows_it) {
    Fighter f = makeRyu(400.0);
    Pad pad;
    pad.held.right = true;
    pad.held.kick = true;
    run(f, pad, 10);  // la patada empieza en el tick 0 y bloquea el movimiento en el suelo
    CHECK(near(f.x(), 400.0, 1e-9));

    Fighter air = makeRyu(400.0);
    Pad airPad;
    airPad.held.jump = true;
    run(air, airPad, 1);
    airPad.held.jump = false;
    airPad.held.right = true;
    airPad.held.kick = true;
    const double before = air.x();
    run(air, airPad, 5);
    CHECK(air.attack().has_value());
    CHECK(air.x() > before + 4.0);
}

// ---- Reacciones al golpe ----

TEST(hit_stun_lasts_one_second) {
    Fighter f = makeRyu();
    f.receiveHit(AttackKind::Punch, 1, constantRandom(0.99));
    CHECK(f.state() == FighterState::HitStun);
    Pad pad;
    run(f, pad, 59);
    CHECK(f.state() == FighterState::HitStun);
    run(f, pad, 1);
    CHECK(f.state() == FighterState::Idle);
}

TEST(hit_stun_is_cancelled_at_once_by_any_held_action) {
    Fighter f = makeRyu();
    f.receiveHit(AttackKind::Kick, 1, constantRandom(0.99));
    Pad pad;
    pad.held.crouch = true;
    run(f, pad, 1);
    CHECK(f.state() == FighterState::Crouch);
}

TEST(hit_pushes_away_from_the_attacker_and_turns_the_defender) {
    Fighter punched = makeRyu(800.0, Facing::Right);
    punched.receiveHit(AttackKind::Punch, 1, constantRandom(0.99));
    Pad pad;
    run(punched, pad, 20);
    CHECK(near(punched.x() - 800.0, 22.0 * kLegacyToLogical, 0.01));
    CHECK(punched.facing() == Facing::Left);  // empujado a la derecha, mira al atacante a su izquierda

    Fighter kicked = makeRyu(800.0, Facing::Left);
    kicked.receiveHit(AttackKind::Kick, -1, constantRandom(0.99));
    run(kicked, pad, 20);
    CHECK(near(800.0 - kicked.x(), 32.0 * kLegacyToLogical, 0.01));
    CHECK(kicked.facing() == Facing::Right);
}

TEST(damage_is_ten_for_punch_and_five_for_kick) {
    Fighter f = makeRyu();
    const HitResult punch = f.receiveHit(AttackKind::Punch, 1, constantRandom(0.99));
    CHECK(near(punch.damage, 10.0, 1e-9));
    const HitResult kick = f.receiveHit(AttackKind::Kick, 1, constantRandom(0.99));
    CHECK(near(kick.damage, 5.0, 1e-9));
    CHECK(near(f.life(), 85.0, 1e-9));
}

TEST(being_hit_cancels_an_attack_in_progress) {
    Fighter f = makeRyu();
    Pad pad;
    tapKick(f, pad);
    run(f, pad, 3);
    CHECK(f.attack().has_value());
    f.receiveHit(AttackKind::Punch, 1, constantRandom(0.99));
    CHECK(f.state() == FighterState::HitStun);
    CHECK(!f.attack().has_value());
    run(f, pad, 60);  // la patada cancelada no se reanuda
    CHECK(f.state() == FighterState::Idle);
}

TEST(gravity_keeps_applying_while_hit_in_the_air) {
    Fighter f = makeRyu();
    Pad pad;
    pad.held.jump = true;
    run(f, pad, 1);
    pad.held.jump = false;
    run(f, pad, 10);
    CHECK(f.airborne());
    f.receiveHit(AttackKind::Punch, 1, constantRandom(0.99));
    CHECK(f.state() == FighterState::HitStun);
    CHECK(f.airborne());
    run(f, pad, 20);  // aún asciende/desciende, no está congelado
    const double y = f.y();
    run(f, pad, 1);
    CHECK(f.y() != y);
    run(f, pad, 60);
    CHECK(!f.airborne());
    CHECK(near(f.y(), kGroundY, 1e-9));
}

// ---- Shock ----

TEST(shock_needs_life_at_or_below_forty_after_damage) {
    int rolls = 0;
    const RandomSource counting = [&rolls] {
        ++rolls;
        return 0.0;  // siempre provocaría shock
    };
    Fighter f = makeRyu();
    hitPunches(f, 5, counting);  // vida 50: sin tirada, sin shock
    CHECK(rolls == 0);
    CHECK(f.state() == FighterState::HitStun);
    const HitResult result = f.receiveHit(AttackKind::Punch, 1, counting);  // vida 40: tirada
    CHECK(rolls == 1);
    CHECK(result.shocked);
    CHECK(f.state() == FighterState::Shock);
}

TEST(shock_chance_is_thirty_percent) {
    Fighter lucky = makeRyu();
    hitPunches(lucky, 5, constantRandom(0.99));
    CHECK(lucky.receiveHit(AttackKind::Punch, 1, constantRandom(0.299)).shocked);
    Fighter safe = makeRyu();
    hitPunches(safe, 5, constantRandom(0.99));
    const HitResult r = safe.receiveHit(AttackKind::Punch, 1, constantRandom(0.30));
    CHECK(!r.shocked);
    CHECK(safe.state() == FighterState::HitStun);
}

TEST(shock_blocks_all_input_for_two_seconds) {
    Fighter f = makeRyu(800.0);
    hitPunches(f, 6, constantRandom(0.0));
    CHECK(f.state() == FighterState::Shock);
    Pad pad;
    pad.held.right = true;
    pad.held.jump = true;
    pad.held.punch = true;
    run(f, pad, 119);
    CHECK(f.state() == FighterState::Shock);
    CHECK(near(f.x(), 800.0, 1e-9));
    CHECK(!f.airborne());
    pad.held = {};
    run(f, pad, 1);
    CHECK(f.state() == FighterState::Idle);
    tapKick(f, pad);
    CHECK(f.state() == FighterState::Kick);
}

// ---- Knockout (KO) ----

TEST(reaching_zero_life_knocks_out_without_rolling_for_shock) {
    int rolls = 0;
    const RandomSource counting = [&rolls] {
        ++rolls;
        return 0.0;
    };
    Fighter f = makeRyu(800.0);
    hitPunches(f, 9, constantRandom(0.99));
    rolls = 0;
    const HitResult r = f.receiveHit(AttackKind::Punch, 1, counting);
    CHECK(r.knockedOut);
    CHECK(rolls == 0);
    CHECK(f.isKnockedOut());
    CHECK(near(f.life(), 0.0, 1e-9));
}

TEST(knocked_out_fighter_is_pushed_away_then_stays_down_ignoring_input) {
    Fighter f = makeRyu(800.0);
    hitPunches(f, 10, constantRandom(0.99));
    Pad pad;
    pad.held.left = true;
    pad.held.punch = true;
    run(f, pad, 90);
    CHECK(f.state() == FighterState::Knockout);
    CHECK(near(f.x() - 800.0, kKnockoutPushDistance, 0.01));
    const double settled = f.x();
    run(f, pad, 30);
    CHECK(near(f.x(), settled, 1e-9));
    CHECK(!f.canBeHit());
}

TEST(victory_pose_does_not_override_a_knockout) {
    Fighter down = makeRyu();
    hitPunches(down, 10, constantRandom(0.99));
    down.celebrate();
    CHECK(down.state() == FighterState::Knockout);
    Fighter winner = makeRyu();
    winner.celebrate();
    CHECK(winner.state() == FighterState::Victory);
}

TEST(attack_frame_counts_match_the_legacy_animations) {
    // RutasSprites.cpp: duración de las animaciones de puño / patada por personaje.
    CHECK(combatData(CharacterId::Ryu).punch.frames == 5);
    CHECK(combatData(CharacterId::Ryu).kick.frames == 5);
    CHECK(combatData(CharacterId::Joseph).punch.frames == 11);
    CHECK(combatData(CharacterId::Joseph).kick.frames == 5);
    CHECK(combatData(CharacterId::Camila).punch.frames == 7);
    CHECK(combatData(CharacterId::Camila).kick.frames == 6);
    CHECK(combatData(CharacterId::Moon).punch.frames == 8);
    CHECK(combatData(CharacterId::Moon).kick.frames == 6);
}

TEST(character_boxes_are_derived_from_legacy_sprite_data) {
    // Ryu: hurtbox de 180x350 px del legado, escalada por 2/3.
    const CharacterCombatData& ryu = combatData(CharacterId::Ryu);
    CHECK(near(ryu.hurtbox.width, 120.0, 1e-9));
    CHECK(near(ryu.hurtbox.height, 350.0 * kLegacyToLogical, 1e-9));
    // La hitbox llega más adelante del cuerpo.
    CHECK(ryu.hitbox.forward > 0.0);
    // Todos los personajes: las líneas de tiempo de ataque son válidas (cuadros activos dentro de
    // la animación).
    for (const CharacterInfo& info : roster()) {
        const CharacterCombatData& d = combatData(info.id);
        for (const AttackTiming& t : {d.punch, d.kick}) {
            CHECK(t.activeFirst >= 0);
            CHECK(t.activeFirst <= t.activeLast);
            CHECK(t.activeLast < t.frames);
        }
    }
}

// El cuadro del sprite está centrado en x y la base de la hurtbox (los pies) queda dentro de él.
TEST(character_sprite_box_contains_hurtbox_and_is_centered) {
    const double k = kLegacyToLogical;
    for (const CharacterInfo& info : roster()) {
        const CharacterCombatData& d = combatData(info.id);
        for (const int facing : {-1, 1}) {
            const Rect hurt = worldRect(d.hurtbox, 640.0, 500.0, facing);
            const Rect sprite = worldRect(d.sprite, 640.0, 500.0, facing);
            CHECK(near(hurt.bottom(), 500.0, 1e-9));
            CHECK(near(sprite.centerX(), 640.0, 1e-9));
            CHECK(hurt.left >= sprite.left);
            CHECK(hurt.right() <= sprite.right());
            CHECK(hurt.top >= sprite.top);
            CHECK(hurt.bottom() <= sprite.bottom());
        }
    }
    CHECK(near(combatData(CharacterId::Ryu).sprite.width, 396.0 * k, 1e-9));
    CHECK(near(combatData(CharacterId::Camila).sprite.width, 576.0 * 0.8 * k, 1e-9));
}

// ---- Orientación bloqueada durante un ataque ----

namespace {

// Mantiene `held` la dirección contraria a la orientación mientras dura el ataque (empezado en el
// tick 0 por `start`). La orientación y el lado de la hitbox no deben cambiar hasta que el ataque
// termina; en ese mismo tick la dirección mantenida vuelve a girar al luchador.
// Devuelve la cantidad de ticks con ataque en curso.
int holdOppositeDirectionThroughAttack(Fighter& f, Pad& pad, Facing start, int maxTicks) {
    const bool startedRight = start == Facing::Right;
    pad.held.left = startedRight;
    pad.held.right = !startedRight;
    int attackTicks = 0;
    for (int i = 0; i < maxTicks; ++i) {
        run(f, pad, 1);
        if (!f.attack().has_value()) break;
        ++attackTicks;
        CHECK(f.facing() == start);
        if (const auto box = f.hitbox()) {
            // La hitbox sigue del lado original: delante de los pies según la orientación bloqueada.
            CHECK(startedRight ? box->centerX() > f.x() : box->centerX() < f.x());
        }
    }
    return attackTicks;
}

}  // namespace

TEST(facing_is_locked_during_a_grounded_punch_and_flips_after_it_ends) {
    Fighter f = makeRyu(800.0, Facing::Right);
    Pad pad;
    tapPunch(f, pad);
    const int attackTicks = holdOppositeDirectionThroughAttack(f, pad, Facing::Right, 60);
    CHECK(attackTicks == 29);  // el puño de Ryu dura 0.5 s: ticks 1..29 siguen en ataque
    // En el suelo no se camina durante el ataque: solo el tick en que termina ya avanza un paso.
    CHECK(near(f.x(), 800.0 - kWalkSpeed * kDt, 1e-9));
    CHECK(f.facing() == Facing::Left);  // al terminar, la dirección mantenida gira al luchador
    CHECK(f.state() == FighterState::Walk);
}

TEST(facing_is_locked_during_a_grounded_kick_facing_left) {
    Fighter f = makeRyu(800.0, Facing::Left);
    Pad pad;
    tapKick(f, pad);
    bool sawActive = false;
    pad.held.right = true;
    for (int i = 0; i < 60 && f.attack().has_value(); ++i) {
        run(f, pad, 1);
        if (!f.attack().has_value()) break;
        CHECK(f.facing() == Facing::Left);
        if (const auto box = f.hitbox()) {
            sawActive = true;
            CHECK(box->centerX() < f.x());
        }
    }
    CHECK(sawActive);  // se comprobó el lado de la hitbox al menos una vez
    CHECK(f.facing() == Facing::Right);
}

TEST(facing_is_locked_during_an_air_attack_and_flips_after_it_ends) {
    Fighter f = makeRyu(800.0, Facing::Right);
    Pad pad;
    pad.held.jump = true;
    run(f, pad, 1);
    pad.held.jump = false;
    run(f, pad, 3);
    const double startX = f.x();
    tapPunch(f, pad);
    CHECK(f.attack().has_value());
    CHECK(f.airborne());
    bool sawActive = false;
    pad.held.left = true;
    int attackTicks = 0;
    for (int i = 0; i < 60; ++i) {
        run(f, pad, 1);
        if (!f.attack().has_value()) break;
        ++attackTicks;
        CHECK(f.facing() == Facing::Right);
        if (const auto box = f.hitbox()) {
            sawActive = true;
            CHECK(box->centerX() > f.x());
        }
    }
    CHECK(sawActive);
    CHECK(attackTicks == 29);
    CHECK(f.x() < startX - 50.0);  // en el aire sí se mueve durante el ataque, pero sin girar
    CHECK(f.airborne());           // el ataque termina antes de aterrizar
    CHECK(f.state() == FighterState::Jump);
    CHECK(f.facing() == Facing::Left);
}

// ---- Cancelar el aturdimiento también detiene el empuje ----

TEST(cancelling_hit_stun_also_stops_the_knockback) {
    Pad idle;
    Fighter uncancelled = makeRyu(800.0);
    uncancelled.receiveHit(AttackKind::Punch, 1, constantRandom(0.99));
    run(uncancelled, idle, 20);
    const double fullKnockback = uncancelled.x() - 800.0;
    CHECK(near(fullKnockback, kPunchKnockbackDistance, 0.01));

    // Cancelación en el primer tick: no hay desplazamiento alguno.
    Fighter early = makeRyu(800.0);
    early.receiveHit(AttackKind::Punch, 1, constantRandom(0.99));
    Pad crouch;
    crouch.held.crouch = true;
    run(early, crouch, 1);
    CHECK(early.state() == FighterState::Crouch);
    run(early, crouch, 20);
    CHECK(near(early.x(), 800.0, 1e-9));

    // Cancelación a mitad del empuje: queda donde estaba y ya no avanza.
    Fighter mid = makeRyu(800.0);
    mid.receiveHit(AttackKind::Punch, 1, constantRandom(0.99));
    run(mid, idle, 2);
    const double partial = mid.x();
    CHECK(partial > 800.0 + 1.0);
    CHECK(partial < 800.0 + fullKnockback - 1.0);
    Pad crouchMid;
    crouchMid.held.crouch = true;
    run(mid, crouchMid, 20);
    CHECK(near(mid.x(), partial, 1e-9));
}

// ---- Shock: reglas adicionales ----

TEST(a_hit_while_shocked_deals_damage_but_no_knockback) {
    Fighter f = makeRyu(800.0);
    hitPunches(f, 6, constantRandom(0.0));  // vida 40: shock
    CHECK(f.state() == FighterState::Shock);
    const HitResult r = f.receiveHit(AttackKind::Punch, 1, constantRandom(0.99));
    CHECK(near(r.damage, 10.0, 1e-9));
    CHECK(near(f.life(), 30.0, 1e-9));
    CHECK(!r.shocked);
    CHECK(f.state() == FighterState::Shock);  // no pasa a aturdimiento por golpe
    Pad pad;
    run(f, pad, 20);
    CHECK(near(f.x(), 800.0, 1e-9));  // sin retroceso (un golpe normal sí desplazaría ~14.7 px)

    // También si la tirada acierta de nuevo: se reinicia el shock, sin retroceso.
    Fighter again = makeRyu(800.0);
    hitPunches(again, 6, constantRandom(0.0));
    again.receiveHit(AttackKind::Kick, 1, constantRandom(0.0));
    run(again, pad, 20);
    CHECK(near(again.x(), 800.0, 1e-9));
}

TEST(a_successful_shock_roll_while_shocked_restarts_the_two_second_timer) {
    Fighter f = makeRyu();
    hitPunches(f, 6, constantRandom(0.0));
    Pad pad;
    run(f, pad, 60);
    CHECK(near(f.shockRemaining(), 1.0, 1e-6));
    const HitResult r = f.receiveHit(AttackKind::Punch, 1, constantRandom(0.0));
    CHECK(r.shocked);
    CHECK(near(f.shockRemaining(), kShockSeconds, 1e-6));
    run(f, pad, 119);
    CHECK(f.state() == FighterState::Shock);  // sin el reinicio ya habría terminado
    run(f, pad, 1);
    CHECK(f.state() == FighterState::Idle);
}

TEST(a_failed_shock_roll_while_shocked_keeps_the_original_timer) {
    Fighter f = makeRyu();
    hitPunches(f, 6, constantRandom(0.0));
    Pad pad;
    run(f, pad, 60);
    const HitResult r = f.receiveHit(AttackKind::Punch, 1, constantRandom(0.99));
    CHECK(!r.shocked);
    CHECK(f.state() == FighterState::Shock);
    CHECK(near(f.shockRemaining(), 1.0, 1e-6));  // el temporizador original sigue corriendo
    run(f, pad, 59);
    CHECK(f.state() == FighterState::Shock);
    run(f, pad, 1);
    CHECK(f.state() == FighterState::Idle);  // termina a los 2 s totales, no a los 3 s
}

TEST(a_knockout_while_shocked_never_shocks_again) {
    int rolls = 0;
    const RandomSource counting = [&rolls] {
        ++rolls;
        return 0.0;  // siempre provocaría shock
    };
    Fighter f = makeRyu(800.0);
    hitPunches(f, 6, constantRandom(0.0));  // vida 40, en shock
    hitPunches(f, 3, constantRandom(0.99));  // vida 10, sigue en shock
    CHECK(f.state() == FighterState::Shock);
    const HitResult r = f.receiveHit(AttackKind::Punch, 1, counting);
    CHECK(r.knockedOut);
    CHECK(!r.shocked);
    CHECK(rolls == 0);
    CHECK(f.state() == FighterState::Knockout);
}

// ---- Reinicio total (reset) ----

TEST(reset_clears_an_attack_in_progress) {
    Fighter f = makeRyu(800.0, Facing::Left);
    Pad pad;
    tapKick(f, pad);
    run(f, pad, 10);
    CHECK(f.attack().has_value());
    f.reset(486.4, Facing::Right);
    checkFreshFighter(f, 486.4, Facing::Right);
}

TEST(reset_clears_the_punch_cooldown) {
    Fighter f = makeRyu();
    Pad pad;
    tapPunch(f, pad);
    run(f, pad, 70);
    CHECK(f.punchCooldownRemaining() > 1.5);  // precondición: sigue en enfriamiento
    f.reset(800.0, Facing::Right);
    checkFreshFighter(f, 800.0, Facing::Right);
}

TEST(reset_clears_shock) {
    Fighter f = makeRyu();
    hitPunches(f, 6, constantRandom(0.0));
    Pad pad;
    run(f, pad, 10);
    CHECK(f.state() == FighterState::Shock);
    f.reset(800.0, Facing::Right);
    checkFreshFighter(f, 800.0, Facing::Right);
}

TEST(reset_clears_hit_stun_and_the_pending_push) {
    Fighter f = makeRyu();
    f.receiveHit(AttackKind::Kick, 1, constantRandom(0.99));
    Pad pad;
    run(f, pad, 2);  // el empuje aún no terminó
    CHECK(f.state() == FighterState::HitStun);
    f.reset(800.0, Facing::Right);
    checkFreshFighter(f, 800.0, Facing::Right);
}

TEST(reset_clears_a_knockout_and_its_push) {
    Fighter f = makeRyu();
    hitPunches(f, 10, constantRandom(0.99));
    Pad pad;
    run(f, pad, 10);  // a mitad de la caída
    CHECK(f.state() == FighterState::Knockout);
    f.reset(800.0, Facing::Right);
    checkFreshFighter(f, 800.0, Facing::Right);
}

TEST(reset_clears_a_jump_in_progress) {
    Fighter f = makeRyu();
    Pad pad;
    pad.held.jump = true;
    run(f, pad, 1);
    pad.held.jump = false;
    run(f, pad, 10);
    CHECK(f.airborne());
    f.reset(800.0, Facing::Right);
    checkFreshFighter(f, 800.0, Facing::Right);
}

// ---- Enfriamiento del puño ----

TEST(punch_on_cooldown_alone_does_nothing_and_works_again_after_three_seconds) {
    Fighter f = makeRyu();
    Pad pad;
    tapPunch(f, pad);  // tick 0
    run(f, pad, 60);   // animación terminada; el enfriamiento sigue
    CHECK(f.state() == FighterState::Idle);
    int punchStartTick = -1;
    for (int tick = 61; tick < 400 && punchStartTick < 0; ++tick) {
        pad.held.punch = (tick % 2 == 1);  // un flanco cada dos ticks
        run(f, pad, 1);
        // Con el enfriamiento activo, el puño solo no inicia ataque alguno (tampoco una patada).
        if (f.state() == FighterState::Punch) {
            punchStartTick = tick;
        } else {
            CHECK(f.state() == FighterState::Idle);
            CHECK(!f.attack().has_value());
        }
    }
    CHECK(punchStartTick == 181);  // primer flanco tras cumplirse los 180 ticks (3 s) desde el tick 0
}

// ---- Independencia de dt de los empujes ----

namespace {

constexpr double kStepSizes[] = {1.0 / 30.0, 1.0 / 60.0, 1.0 / 120.0};

int ticksFor(double seconds, double dt) { return static_cast<int>(lround(seconds / dt)); }

}  // namespace

TEST(knockback_distance_is_the_same_at_30_60_and_120_hz) {
    for (const double dt : kStepSizes) {
        Fighter punched = makeRyu(800.0);
        punched.receiveHit(AttackKind::Punch, 1, constantRandom(0.99));
        for (int i = 0; i < ticksFor(0.5, dt); ++i) punched.update(dt, FighterInput{});
        CHECK(punched.state() == FighterState::HitStun);  // 0.5 s < 1 s de aturdimiento
        CHECK(near(punched.x() - 800.0, kPunchKnockbackDistance, 1e-6));

        Fighter kicked = makeRyu(800.0);
        kicked.receiveHit(AttackKind::Kick, -1, constantRandom(0.99));
        for (int i = 0; i < ticksFor(0.5, dt); ++i) kicked.update(dt, FighterInput{});
        CHECK(near(800.0 - kicked.x(), kKickKnockbackDistance, 1e-6));
    }
}

TEST(knockout_push_distance_is_the_same_at_30_60_and_120_hz) {
    for (const double dt : kStepSizes) {
        Fighter f = makeRyu(800.0);
        hitPunches(f, 10, constantRandom(0.99));
        CHECK(f.isKnockedOut());
        for (int i = 0; i < ticksFor(1.5, dt); ++i) f.update(dt, FighterInput{});
        CHECK(near(f.x() - 800.0, kKnockoutPushDistance, 1e-6));
    }
}

TEST(hit_stun_ends_after_one_second_at_30_60_and_120_hz) {
    for (const double dt : kStepSizes) {
        Fighter f = makeRyu();
        f.receiveHit(AttackKind::Punch, 1, constantRandom(0.99));
        int ticks = 0;
        while (f.state() == FighterState::HitStun && ticks < 1000) {
            f.update(dt, FighterInput{});
            ++ticks;
        }
        CHECK(f.state() == FighterState::Idle);
        CHECK(near(ticks * dt, kHitStunSeconds, dt));  // dentro de un paso
    }
}
