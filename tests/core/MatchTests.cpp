#include "TestHarness.h"

#include "CombatTestSupport.h"
#include "core/combat/Match.h"

#include <cmath>

using namespace std;
using namespace wf::core;
using namespace wf::test;

namespace {

struct MatchSim {
    Match match;
    Pad pad1;
    Pad pad2;

    explicit MatchSim(CharacterId a = CharacterId::Ryu, CharacterId b = CharacterId::Moon)
        : match(Matchup{a, b}, constantRandom(0.99)) {}

    void step(bool confirm = false) { match.update(kDt, pad1.read(), pad2.read(), confirm); }
    void run(int ticks) {
        for (int i = 0; i < ticks; ++i) step();
    }

    // `winner` camina hasta el otro luchador y lo patea hasta que termina la ronda. 20 patadas = KO.
    // Ambos quedan inactivos hasta que se acaba el reloj (igual vida = ronda empatada) y luego
    // confirman para avanzar.
    void drawByTimeOut() {
        pad1.held = {};
        pad2.held = {};
        for (int i = 0; i < 11000 && match.phase() == MatchPhase::Fighting; ++i) step();
        step(true);
    }

    void knockOut(Player winner) {
        Pad& pad = winner == Player::One ? pad1 : pad2;
        pad.held = {};
        const Player loser = winner == Player::One ? Player::Two : Player::One;
        for (int i = 0; i < 8000 && match.phase() == MatchPhase::Fighting; ++i) {
            const Fighter& self = match.round().fighter(winner);
            const Fighter& other = match.round().fighter(loser);
            const double distance = fabs(self.x() - other.x());
            pad.held.left = pad.held.right = false;
            if (distance > 130.0) {
                pad.held.kick = false;
                (other.x() > self.x() ? pad.held.right : pad.held.left) = true;
            } else if (self.state() == FighterState::Kick) {
                pad.held.kick = false;
            } else {
                pad.held.kick = !pad.held.kick;
            }
            step();
        }
        pad.held = {};
    }
};

}  // namespace

TEST(new_match_starts_in_round_one_with_nothing_scored) {
    MatchSim sim;
    CHECK(sim.match.phase() == MatchPhase::Fighting);
    CHECK(sim.match.roundNumber() == 1);
    CHECK(sim.match.roundWins(Player::One) == 0);
    CHECK(sim.match.roundWins(Player::Two) == 0);
    CHECK(sim.match.score(Player::One) == 0);
    CHECK(!sim.match.result().has_value());
}

TEST(round_over_advances_automatically_after_six_seconds) {
    MatchSim sim;
    sim.knockOut(Player::One);
    CHECK(sim.match.phase() == MatchPhase::RoundOver);
    CHECK(sim.match.roundWins(Player::One) == 1);
    CHECK(sim.match.lastRoundResult()->winner == Player::One);
    sim.run(359);
    CHECK(sim.match.phase() == MatchPhase::RoundOver);
    CHECK(near(sim.match.roundOverRemaining(), 1.0 / 60.0, 1e-6));
    sim.run(1);
    CHECK(sim.match.phase() == MatchPhase::Fighting);
}

TEST(confirm_skips_the_round_over_wait) {
    MatchSim sim;
    sim.knockOut(Player::One);
    sim.run(10);
    sim.step(true);
    CHECK(sim.match.phase() == MatchPhase::Fighting);
    CHECK(sim.match.roundNumber() == 2);
}

TEST(confirm_is_ignored_while_fighting) {
    MatchSim sim;
    sim.step(true);
    CHECK(sim.match.phase() == MatchPhase::Fighting);
    CHECK(sim.match.roundNumber() == 1);
}

TEST(next_round_respawns_both_fighters_with_full_life) {
    MatchSim sim;
    sim.knockOut(Player::One);
    sim.step(true);
    const Round& round = sim.match.round();
    CHECK(near(round.fighter(Player::One).life(), 100.0, 1e-9));
    CHECK(near(round.fighter(Player::Two).life(), 100.0, 1e-9));
    CHECK(near(round.fighter(Player::One).x(), kSpawnPlayer1X, 1e-6));
    CHECK(near(round.fighter(Player::Two).x(), kSpawnPlayer2X, 1e-6));
    CHECK(round.fighter(Player::Two).state() == FighterState::Idle);
    CHECK(near(round.secondsRemaining(), 180.0, 1e-9));
}

TEST(best_of_three_flow_with_score_accumulation) {
    MatchSim sim;
    sim.knockOut(Player::One);  // 1-0
    sim.step(true);
    // Determinista: 20 patadas (2000) + 10 puntos por segundo peleado, también para el perdedor.
    CHECK(sim.match.score(Player::One) == 2125);
    CHECK(sim.match.score(Player::Two) == 125);
    sim.knockOut(Player::Two);  // 1-1
    CHECK(sim.match.roundWins(Player::Two) == 1);
    CHECK(!sim.match.result().has_value());
    sim.step(true);
    CHECK(sim.match.roundNumber() == 3);
    CHECK(sim.match.score(Player::One) == 2269);
    CHECK(sim.match.score(Player::Two) == 2269);
    sim.knockOut(Player::One);  // 2-1: combate decidido
    CHECK(sim.match.phase() == MatchPhase::RoundOver);
    CHECK(sim.match.roundWins(Player::One) == 2);
    CHECK(sim.match.result().has_value());
    CHECK(sim.match.result()->winner == Player::One);
    CHECK(sim.match.result()->winnerCharacter == CharacterId::Ryu);
    CHECK(sim.match.result()->winnerScore == sim.match.score(Player::One));
    CHECK(sim.match.result()->winnerScore == 4394);
    sim.step(true);
    CHECK(sim.match.phase() == MatchPhase::MatchOver);
    sim.run(600);  // sigue terminado
    CHECK(sim.match.phase() == MatchPhase::MatchOver);
    CHECK(sim.match.score(Player::One) == sim.match.result()->winnerScore);
}

TEST(match_ends_two_zero_without_a_third_round) {
    MatchSim sim;
    sim.knockOut(Player::Two);
    sim.step(true);
    sim.knockOut(Player::Two);
    CHECK(sim.match.result()->winner == Player::Two);
    CHECK(sim.match.result()->winnerCharacter == CharacterId::Moon);
    CHECK(sim.match.result()->decidedByKnockOut);
    sim.step(true);
    CHECK(sim.match.phase() == MatchPhase::MatchOver);
}

TEST(a_knockout_that_decides_the_match_plays_the_victory_pose) {
    MatchSim sim;
    sim.knockOut(Player::One);
    CHECK(sim.match.round().fighter(Player::One).state() != FighterState::Victory);  // solo 1-0
    sim.step(true);
    sim.knockOut(Player::One);
    CHECK(sim.match.round().fighter(Player::One).state() == FighterState::Victory);
    CHECK(sim.match.round().fighter(Player::Two).state() == FighterState::Knockout);
}

TEST(time_out_with_equal_life_is_a_draw_and_the_round_is_replayed) {
    MatchSim sim;
    sim.run(10801);
    CHECK(sim.match.phase() == MatchPhase::RoundOver);
    CHECK(!sim.match.lastRoundResult()->winner.has_value());
    CHECK(sim.match.roundWins(Player::One) == 0);
    CHECK(sim.match.roundWins(Player::Two) == 0);
    sim.step(true);
    CHECK(sim.match.phase() == MatchPhase::Fighting);
    CHECK(sim.match.roundNumber() == 1);  // repetida, no avanzada
}

TEST(double_knock_out_is_a_draw_and_the_round_is_replayed) {
    MatchSim sim(CharacterId::Ryu, CharacterId::Ryu);  // luchadores idénticos se golpean en sincronía
    for (int i = 0; i < 12000 && sim.match.phase() == MatchPhase::Fighting; ++i) {
        for (Player p : {Player::One, Player::Two}) {
            Pad& pad = p == Player::One ? sim.pad1 : sim.pad2;
            const Fighter& self = sim.match.round().fighter(p);
            const Fighter& other = sim.match.round().fighter(p == Player::One ? Player::Two : Player::One);
            pad.held.left = pad.held.right = false;
            if (fabs(self.x() - other.x()) > 130.0) {
                pad.held.kick = false;
                (p == Player::One ? pad.held.right : pad.held.left) = true;
            } else if (self.state() == FighterState::Kick) {
                pad.held.kick = false;
            } else {
                pad.held.kick = !pad.held.kick;
            }
        }
        sim.step();
    }
    CHECK(sim.match.phase() == MatchPhase::RoundOver);
    CHECK(sim.match.lastRoundResult()->reason == RoundEnd::DoubleKnockOut);
    CHECK(!sim.match.lastRoundResult()->winner.has_value());
    CHECK(sim.match.roundWins(Player::One) == 0);
    CHECK(sim.match.roundWins(Player::Two) == 0);
    const int scoreOne = sim.match.score(Player::One);
    CHECK(scoreOne == sim.match.score(Player::Two));
    sim.pad1.held = {};
    sim.pad2.held = {};
    sim.step(true);
    CHECK(sim.match.phase() == MatchPhase::Fighting);
    CHECK(sim.match.roundNumber() == 1);
    CHECK(near(sim.match.round().fighter(Player::One).life(), 100.0, 1e-9));
    CHECK(sim.match.score(Player::One) == scoreOne);  // los puntos de una ronda empatada se conservan
}

TEST(time_out_winner_takes_the_round_and_can_decide_the_match_without_victory_pose) {
    MatchSim sim;
    sim.knockOut(Player::One);  // 1-0
    sim.step(true);
    // Ronda 2: P1 acierta una patada a distancia de aparición y luego ambos quedan inactivos hasta
    // que se agota el tiempo.
    sim.pad1.held = {};
    const double gap = sim.match.round().fighter(Player::Two).x() - sim.match.round().fighter(Player::One).x();
    CHECK(gap > 400.0);
    for (int i = 0; i < 20000 && sim.match.phase() == MatchPhase::Fighting; ++i) {
        const Fighter& self = sim.match.round().fighter(Player::One);
        const Fighter& other = sim.match.round().fighter(Player::Two);
        const bool hasHit = other.life() < 100.0;
        sim.pad1.held.left = sim.pad1.held.right = false;
        if (hasHit) {
            sim.pad1.held.kick = false;
        } else if (fabs(self.x() - other.x()) > 130.0) {
            sim.pad1.held.right = true;
        } else {
            sim.pad1.held.kick = !sim.pad1.held.kick;
        }
        sim.step();
    }
    CHECK(sim.match.phase() == MatchPhase::RoundOver);
    CHECK(sim.match.lastRoundResult()->reason == RoundEnd::TimeOut);
    CHECK(sim.match.roundWins(Player::One) == 2);
    CHECK(sim.match.result()->winner == Player::One);
    CHECK(!sim.match.result()->decidedByKnockOut);
    CHECK(sim.match.round().fighter(Player::One).state() != FighterState::Victory);
}

TEST(time_bonus_accrues_while_fighting_but_not_during_round_over) {
    MatchSim sim;
    sim.run(120);
    CHECK(sim.match.score(Player::One) == 20);
    CHECK(sim.match.score(Player::Two) == 20);
    sim.pad1.held = {};
    sim.knockOut(Player::One);
    const int p1 = sim.match.score(Player::One);
    const int p2 = sim.match.score(Player::Two);
    sim.run(200);
    CHECK(sim.match.phase() == MatchPhase::RoundOver);
    CHECK(sim.match.score(Player::One) == p1);
    CHECK(sim.match.score(Player::Two) == p2);
}

TEST(three_draws_lead_to_a_tie_break_round_whose_winner_wins_the_match) {
    MatchSim sim;
    for (int i = 0; i < 3; ++i) {
        CHECK(!sim.match.isTieBreakRound());
        sim.drawByTimeOut();
        CHECK(sim.match.phase() == MatchPhase::Fighting);
        CHECK(sim.match.consecutiveDraws() == i + 1);
    }
    CHECK(sim.match.isTieBreakRound());
    CHECK(sim.match.roundNumber() == 1);
    sim.knockOut(Player::One);
    CHECK(sim.match.phase() == MatchPhase::RoundOver);
    CHECK(sim.match.roundWins(Player::One) == 1);
    CHECK(sim.match.result().has_value());  // 1-0 alcanza: el desempate define el combate
    CHECK(sim.match.result()->outcome == MatchOutcome::Winner);
    CHECK(sim.match.result()->winner == Player::One);
    CHECK(sim.match.result()->winnerCharacter == CharacterId::Ryu);
    CHECK(sim.match.result()->decidedByKnockOut);
    CHECK(sim.match.result()->winnerScore == sim.match.score(Player::One));
    CHECK(sim.match.round().fighter(Player::One).state() == FighterState::Victory);
    sim.step(true);
    CHECK(sim.match.phase() == MatchPhase::MatchOver);
}

TEST(a_tie_break_won_by_the_trailing_player_still_wins_the_match) {
    MatchSim sim;
    sim.knockOut(Player::One);  // 1-0 para P1
    sim.step(true);
    for (int i = 0; i < 3; ++i) sim.drawByTimeOut();
    CHECK(sim.match.isTieBreakRound());
    sim.knockOut(Player::Two);  // 1-1 en rondas, pero P2 ganó el desempate
    CHECK(sim.match.result().has_value());
    CHECK(sim.match.result()->winner == Player::Two);
    CHECK(sim.match.result()->winnerCharacter == CharacterId::Moon);
}

TEST(a_drawn_tie_break_ends_the_match_with_both_players_losing) {
    MatchSim sim;
    for (int i = 0; i < 3; ++i) sim.drawByTimeOut();
    CHECK(sim.match.isTieBreakRound());
    sim.pad1.held = {};
    sim.pad2.held = {};
    for (int i = 0; i < 11000 && sim.match.phase() == MatchPhase::Fighting; ++i) sim.step();
    CHECK(sim.match.phase() == MatchPhase::RoundOver);
    CHECK(sim.match.result().has_value());
    CHECK(sim.match.result()->outcome == MatchOutcome::BothLose);
    CHECK(!sim.match.result()->winner.has_value());
    CHECK(!sim.match.result()->winnerCharacter.has_value());
    CHECK(sim.match.roundWins(Player::One) == 0);
    CHECK(sim.match.roundWins(Player::Two) == 0);
    sim.step(true);
    CHECK(sim.match.phase() == MatchPhase::MatchOver);
    CHECK(sim.match.result()->outcome == MatchOutcome::BothLose);
}

TEST(a_decisive_round_resets_the_consecutive_draw_counter) {
    MatchSim sim;
    sim.drawByTimeOut();
    sim.drawByTimeOut();
    CHECK(sim.match.consecutiveDraws() == 2);
    sim.knockOut(Player::Two);
    CHECK(sim.match.consecutiveDraws() == 0);
    sim.step(true);
    sim.drawByTimeOut();
    sim.drawByTimeOut();
    sim.drawByTimeOut();
    CHECK(sim.match.consecutiveDraws() == 3);
    CHECK(sim.match.isTieBreakRound());  // 3 empates nuevos, no 5 en total
    CHECK(!sim.match.result().has_value());
}

TEST(inputs_are_ignored_during_round_over) {
    MatchSim sim;
    sim.knockOut(Player::One);
    CHECK(sim.match.phase() == MatchPhase::RoundOver);
    sim.run(90);  // termina la caída del perdedor y la animación del sobreviviente
    const Round& round = sim.match.round();
    CHECK(round.fighter(Player::One).state() == FighterState::Idle);
    CHECK(round.fighter(Player::Two).isKnockedOut());

    const FighterSnapshot before1 = snapshot(round.fighter(Player::One));
    const FighterSnapshot before2 = snapshot(round.fighter(Player::Two));
    const int score1 = sim.match.score(Player::One);
    const int score2 = sim.match.score(Player::Two);
    const double lifeTwo = round.fighter(Player::Two).life();

    for (int i = 0; i < 60; ++i) {  // 90 + 60 ticks < 6 s: la fase no cambia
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
    CHECK(sim.match.phase() == MatchPhase::RoundOver);
    CHECK(snapshot(round.fighter(Player::One)) == before1);
    CHECK(snapshot(round.fighter(Player::Two)) == before2);
    CHECK(near(round.fighter(Player::Two).life(), lifeTwo, 1e-12));
    CHECK(sim.match.score(Player::One) == score1);
    CHECK(sim.match.score(Player::Two) == score2);
    CHECK(sim.match.roundWins(Player::One) == 1);
    CHECK(sim.match.roundWins(Player::Two) == 0);
}

TEST(next_round_fully_resets_fighters_that_ended_the_round_mid_action) {
    MatchSim sim;
    sim.knockOut(Player::One);
    const Round& round = sim.match.round();
    // Precondiciones: el sobreviviente termina a mitad de una patada y el perdedor en plena caída.
    CHECK(round.fighter(Player::One).attack().has_value());
    CHECK(round.fighter(Player::Two).isKnockedOut());
    sim.step(true);
    CHECK(sim.match.phase() == MatchPhase::Fighting);
    checkFreshFighter(round.fighter(Player::One), kSpawnPlayer1X, Facing::Right);
    checkFreshFighter(round.fighter(Player::Two), kSpawnPlayer2X, Facing::Left);
}

TEST(a_regular_win_reports_the_winner_outcome) {
    MatchSim sim;
    sim.knockOut(Player::One);
    sim.step(true);
    sim.knockOut(Player::One);
    CHECK(sim.match.result()->outcome == MatchOutcome::Winner);
    CHECK(sim.match.result()->winner == Player::One);
}
