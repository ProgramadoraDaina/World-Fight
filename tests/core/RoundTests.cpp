#include "TestHarness.h"

#include "CombatTestSupport.h"

#include <cmath>

using namespace std;
using namespace wf::core;
using namespace wf::test;

namespace {

// Dos luchadores Ryu separados `gap` px: P1 mira a la derecha, P2 a la izquierda.
Sim makeSim(double gap = 125.0, double p1x = 600.0) {
    Sim sim;
    sim.round.restart({p1x, p1x + gap});
    return sim;
}

// Luchador con guion: camina hacia el oponente hasta `range` y luego presiona patada (un flanco
// por intento). Se espeja para P2, así que dos luchadores así se comportan igual (se usa para
// intercambios sincronizados).
void chaseAndKick(Pad& pad, const Fighter& self, const Fighter& other, bool movesRight, double range) {
    const double distance = fabs(self.x() - other.x());
    pad.held.left = false;
    pad.held.right = false;
    if (distance > range) {
        pad.held.kick = false;
        (movesRight ? pad.held.right : pad.held.left) = true;
    } else if (self.state() == FighterState::Kick) {
        pad.held.kick = false;
    } else {
        pad.held.kick = !pad.held.kick;
    }
}

// P1 patea a P2 hasta noquearlo (P1 sobrevive). Deja la ronda terminada.
void knockOutPlayerTwo(Sim& sim) {
    for (int i = 0; i < 6000 && !sim.round.isOver(); ++i) {
        chaseAndKick(sim.pad1, sim.p1(), sim.p2(), true, 130.0);
        sim.step();
    }
}

}  // namespace

TEST(spawn_positions_and_facing_follow_the_legacy_layout) {
    Sim sim;
    CHECK(near(sim.p1().x(), 0.38 * kLogicalWidth, 1e-6));
    CHECK(near(sim.p2().x(), 0.85 * kLogicalWidth, 1e-6));
    CHECK(sim.p1().facing() == Facing::Right);
    CHECK(sim.p2().facing() == Facing::Left);
    CHECK(near(sim.p1().life(), 100.0, 1e-9));
    CHECK(near(sim.round.secondsRemaining(), 180.0, 1e-9));
}

TEST(attack_hits_only_during_its_active_window_and_only_once) {
    Sim sim = makeSim(125.0);
    sim.pad1.held.punch = true;
    sim.step();
    sim.pad1.held.punch = false;
    for (int i = 0; i < 11; ++i) sim.step();  // t = 0.183 s: aún en inicio
    CHECK(near(sim.p2().life(), 100.0, 1e-9));
    sim.step();  // t = 0.2 s: activo, conecta
    CHECK(near(sim.p2().life(), 90.0, 1e-9));
    // P2 sigue al alcance durante el resto de la ventana activa y no debe recibir otro golpe.
    sim.run(60);
    CHECK(near(sim.p2().life(), 90.0, 1e-9));
    CHECK(sim.round.hitScore(Player::One) == 300);
}

TEST(attack_out_of_reach_whiffs) {
    Sim sim = makeSim(400.0);
    sim.pad1.held.punch = true;
    sim.step();
    sim.pad1.held.punch = false;
    sim.run(60);
    CHECK(near(sim.p2().life(), 100.0, 1e-9));
    CHECK(sim.round.hitScore(Player::One) == 0);
}

TEST(hit_deals_damage_knockback_and_score) {
    Sim punch = makeSim(125.0);
    punch.pad1.held.punch = true;
    punch.step();
    punch.pad1.held.punch = false;
    punch.run(40);
    CHECK(near(punch.p2().life(), 90.0, 1e-9));
    CHECK(near(punch.p2().x() - (600.0 + 125.0), 22.0 * kLegacyToLogical, 0.01));
    CHECK(punch.round.hitScore(Player::One) == 300);

    Sim kick = makeSim(125.0);
    kick.pad1.held.kick = true;
    kick.step();
    kick.pad1.held.kick = false;
    kick.run(40);
    CHECK(near(kick.p2().life(), 95.0, 1e-9));
    CHECK(near(kick.p2().x() - (600.0 + 125.0), 32.0 * kLegacyToLogical, 0.01));
    CHECK(kick.round.hitScore(Player::One) == 100);
}

TEST(crouching_defender_is_immune_to_punch_and_kick) {
    Sim sim = makeSim(125.0);
    sim.pad2.held.crouch = true;
    sim.pad1.held.punch = true;
    sim.step();
    sim.pad1.held.punch = false;
    sim.run(40);
    sim.pad1.held.kick = true;
    sim.step();
    sim.pad1.held.kick = false;
    sim.run(40);
    CHECK(sim.p2().state() == FighterState::Crouch);
    CHECK(near(sim.p2().life(), 100.0, 1e-9));
    CHECK(sim.round.hitScore(Player::One) == 0);
}

TEST(simultaneous_trade_is_symmetric) {
    Sim sim = makeSim(125.0);
    sim.pad1.held.punch = true;
    sim.pad2.held.punch = true;
    sim.step();
    sim.pad1.held.punch = false;
    sim.pad2.held.punch = false;
    sim.run(40);
    CHECK(near(sim.p1().life(), 90.0, 1e-9));
    CHECK(near(sim.p2().life(), 90.0, 1e-9));
    CHECK(sim.round.hitScore(Player::One) == 300);
    CHECK(sim.round.hitScore(Player::Two) == 300);
    // Imagen espejo: cada uno es empujado la misma distancia lejos del otro.
    CHECK(near(600.0 - sim.p1().x(), sim.p2().x() - 725.0, 1e-9));
    CHECK(near(600.0 - sim.p1().x(), 22.0 * kLegacyToLogical, 0.01));
}

TEST(being_hit_before_the_active_window_cancels_your_attack) {
    Sim sim = makeSim(125.0);
    sim.pad1.held.kick = true;   // la patada de Ryu se activa a los 0.3 s
    sim.pad2.held.punch = true;  // el puño de Ryu se activa a los 0.2 s
    sim.step();
    sim.pad1.held.kick = false;
    sim.pad2.held.punch = false;
    sim.run(60);
    CHECK(near(sim.p1().life(), 90.0, 1e-9));
    CHECK(near(sim.p2().life(), 100.0, 1e-9));
    CHECK(sim.round.hitScore(Player::One) == 0);
}

TEST(a_fighter_hit_in_mid_air_keeps_falling_to_the_ground) {
    Sim sim = makeSim(125.0);
    sim.pad2.held.jump = true;
    sim.step();
    sim.pad2.held.jump = false;
    sim.run(2);
    sim.pad1.held.punch = true;  // activo a los 0.2 s, mientras P2 sigue en el aire
    sim.step();
    sim.pad1.held.punch = false;
    sim.run(12);
    CHECK(sim.p2().airborne());
    CHECK(sim.p2().state() == FighterState::HitStun);
    CHECK(near(sim.p2().life(), 90.0, 1e-9));
    sim.run(70);
    CHECK(!sim.p2().airborne());
    CHECK(near(sim.p2().y(), kGroundY, 1e-9));
}

TEST(fighters_cannot_pass_through_each_other_and_are_pushed_symmetrically) {
    Sim sim = makeSim(200.0, 400.0);
    sim.pad1.held.right = true;
    sim.pad2.held.left = true;
    const double minGap = combatData(CharacterId::Ryu).pushWidth;
    for (int i = 0; i < 180; ++i) {
        sim.step();
        CHECK(sim.p2().x() - sim.p1().x() >= minGap - 1e-6);
    }
    CHECK(near(sim.p1().x() + sim.p2().x(), 1000.0, 1e-6));  // ninguno gana terreno
}

TEST(pushing_against_a_wall_makes_the_other_fighter_stop) {
    Sim sim = makeSim(300.0, 60.0);  // P1 ya en la pared izquierda
    sim.pad2.held.left = true;
    sim.run(180);
    const double minGap = combatData(CharacterId::Ryu).pushWidth;
    CHECK(near(sim.p1().x(), 60.0, 1e-6));
    CHECK(near(sim.p2().x() - sim.p1().x(), minGap, 1e-6));
}

TEST(round_clock_counts_down_from_180) {
    Sim sim = makeSim(400.0);
    CHECK(sim.round.displaySeconds() == 180);
    sim.run(60);
    CHECK(sim.round.displaySeconds() == 179);
    CHECK(near(sim.round.secondsRemaining(), 179.0, 1e-6));
}

TEST(knockout_ends_the_round_for_the_survivor) {
    Sim sim = makeSim(400.0, 300.0);
    knockOutPlayerTwo(sim);
    CHECK(sim.round.isOver());
    const auto& result = *sim.round.result();
    CHECK(result.winner == Player::One);
    CHECK(result.reason == RoundEnd::KnockOut);
    CHECK(sim.p2().isKnockedOut());
    CHECK(near(sim.p2().life(), 0.0, 1e-9));
    CHECK(sim.round.hitScore(Player::One) == 20 * 100);
    CHECK(sim.round.hitScore(Player::Two) == 0);
    // Tras el final, los golpes cesan y las entradas se ignoran (ver los tests dedicados más abajo).
}

TEST(inputs_of_the_survivor_are_ignored_after_a_knockout) {
    Sim sim = makeSim(400.0, 300.0);
    knockOutPlayerTwo(sim);
    CHECK(sim.round.isOver());
    sim.pad1.held = {};
    sim.run(90);  // termina la caída del perdedor y la animación del sobreviviente
    CHECK(sim.p1().state() == FighterState::Idle);
    CHECK(sim.p2().isKnockedOut());

    const FighterSnapshot before1 = snapshot(sim.p1());
    const FighterSnapshot before2 = snapshot(sim.p2());
    const int score1 = sim.round.hitScore(Player::One);
    const int score2 = sim.round.hitScore(Player::Two);
    const int bonus = sim.round.timeBonus();
    const double remaining = sim.round.secondsRemaining();

    // El sobreviviente mantiene puño, patada, salto y una dirección (con flancos nuevos cada tick).
    for (int i = 0; i < 60; ++i) {
        const bool on = i % 2 == 0;
        sim.pad1.held = {};
        sim.pad1.held.right = i % 20 < 10;
        sim.pad1.held.left = !sim.pad1.held.right;
        sim.pad1.held.jump = on;
        sim.pad1.held.punch = on;
        sim.pad1.held.kick = !on;
        sim.pad2.held = sim.pad1.held;
        sim.step();
    }
    CHECK(snapshot(sim.p1()) == before1);  // sin movimiento, salto, ataque ni cambio de estado
    CHECK(snapshot(sim.p2()) == before2);
    CHECK(near(sim.p2().life(), 0.0, 1e-9));
    CHECK(sim.round.hitScore(Player::One) == score1);
    CHECK(sim.round.hitScore(Player::Two) == score2);
    CHECK(sim.round.timeBonus() == bonus);
    CHECK(near(sim.round.secondsRemaining(), remaining, 1e-12));
    CHECK(sim.round.result()->reason == RoundEnd::KnockOut);
}

TEST(an_attack_that_would_connect_after_the_round_ends_does_not_hit) {
    Sim sim = makeSim(125.0);  // a distancia de golpe
    while (sim.round.secondsRemaining() > 0.15) sim.step();
    sim.pad1.held.kick = true;  // la patada de Ryu se activa a los 0.3 s: después del fin de la ronda
    sim.step();
    sim.pad1.held.kick = false;
    CHECK(!sim.round.isOver());
    while (!sim.round.isOver()) sim.step();
    CHECK(sim.round.result()->reason == RoundEnd::TimeOut);
    CHECK(sim.p1().attackPhase() == AttackPhase::Startup);  // precondición: aún no era activa
    sim.run(60);  // el ataque pasa por su ventana activa con la ronda terminada
    CHECK(near(sim.p2().life(), 100.0, 1e-9));
    CHECK(sim.p2().state() == FighterState::Idle);
    CHECK(sim.round.hitScore(Player::One) == 0);
    CHECK(!sim.round.result()->winner.has_value());  // sigue siendo un empate
}

TEST(restart_fully_resets_fighters_that_ended_the_round_mid_action) {
    Sim sim = makeSim(400.0, 300.0);
    bool punched = false;
    for (int i = 0; i < 6000 && !sim.round.isOver(); ++i) {
        chaseAndKick(sim.pad1, sim.p1(), sim.p2(), true, 130.0);
        // P2 lanza un puñetazo cuando está a un golpe del KO: la ronda termina con su enfriamiento activo.
        sim.pad2.held.punch = !punched && sim.p2().life() <= 5.0;
        punched = punched || sim.pad2.held.punch;
        sim.step();
    }
    CHECK(sim.round.isOver());
    CHECK(sim.round.result()->winner == Player::One);
    // Precondiciones: sobreviviente a mitad de un ataque; perdedor noqueado, en caída y con enfriamiento.
    CHECK(sim.p1().attack().has_value());
    CHECK(sim.p2().isKnockedOut());
    CHECK(sim.p2().punchCooldownRemaining() > 0.5);
    CHECK(sim.round.hitScore(Player::One) > 0);

    sim.round.restart();
    checkFreshFighter(sim.p1(), kSpawnPlayer1X, Facing::Right);
    checkFreshFighter(sim.p2(), kSpawnPlayer2X, Facing::Left);
    CHECK(!sim.round.isOver());
    CHECK(near(sim.round.secondsRemaining(), kRoundSeconds, 1e-9));
    CHECK(sim.round.hitScore(Player::One) == 0);
    CHECK(sim.round.timeBonus() == 0);
}

TEST(identical_fighters_trading_hits_in_lockstep_double_knock_out) {
    Sim sim = makeSim(400.0, 500.0);
    for (int i = 0; i < 12000 && !sim.round.isOver(); ++i) {
        chaseAndKick(sim.pad1, sim.p1(), sim.p2(), true, 130.0);
        chaseAndKick(sim.pad2, sim.p2(), sim.p1(), false, 130.0);
        sim.step();
    }
    CHECK(sim.round.isOver());
    CHECK(!sim.round.result()->winner.has_value());
    CHECK(sim.round.result()->reason == RoundEnd::DoubleKnockOut);
    CHECK(sim.p1().isKnockedOut());
    CHECK(sim.p2().isKnockedOut());
    CHECK(sim.round.hitScore(Player::One) == sim.round.hitScore(Player::Two));
}

TEST(time_out_goes_to_the_fighter_with_more_life) {
    Sim sim = makeSim(125.0);
    sim.pad1.held.kick = true;
    sim.step();
    sim.pad1.held.kick = false;
    int ticks = 1;
    while (!sim.round.isOver() && ticks < 12000) {
        sim.step();
        ++ticks;
    }
    CHECK(ticks >= 10799 && ticks <= 10801);
    CHECK(sim.round.result()->reason == RoundEnd::TimeOut);
    CHECK(sim.round.result()->winner == Player::One);
    CHECK(sim.round.displaySeconds() == 0);
}

TEST(time_out_with_equal_life_is_a_draw) {
    Sim sim = makeSim(400.0);
    sim.run(10801);
    CHECK(sim.round.isOver());
    CHECK(sim.round.result()->reason == RoundEnd::TimeOut);
    CHECK(!sim.round.result()->winner.has_value());
}

TEST(same_seed_gives_the_same_shock_sequence) {
    RandomSource a = makeSeededRandom(1234);
    RandomSource b = makeSeededRandom(1234);
    for (int i = 0; i < 20; ++i) {
        const double v = a();
        CHECK(v >= 0.0 && v < 1.0);
        CHECK(v == b());
    }
}

TEST(both_fighters_earn_a_time_bonus_of_ten_points_per_round_second) {
    Sim sim = makeSim(400.0);
    sim.run(60);
    CHECK(sim.round.timeBonus() == 10);
    CHECK(sim.round.scoreGained(Player::One) == 10);
    CHECK(sim.round.scoreGained(Player::Two) == 10);
    sim.run(600 - 60);
    CHECK(sim.round.timeBonus() == 100);
}

TEST(time_bonus_is_capped_by_the_round_length_and_stops_when_the_round_ends) {
    Sim sim = makeSim(400.0);
    sim.run(10801);
    CHECK(sim.round.isOver());
    CHECK(sim.round.timeBonus() == 1800);
    sim.run(300);
    CHECK(sim.round.timeBonus() == 1800);
}

TEST(hit_score_and_time_bonus_add_up) {
    Sim sim = makeSim(125.0);
    sim.pad1.held.punch = true;
    sim.step();
    sim.pad1.held.punch = false;
    sim.run(59);
    CHECK(sim.round.hitScore(Player::One) == 300);
    CHECK(sim.round.scoreGained(Player::One) == 310);
    CHECK(sim.round.scoreGained(Player::Two) == 10);
}
