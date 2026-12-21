#pragma once

#include "core/CharacterSelection.h"
#include "core/combat/Fighter.h"
#include "core/combat/FighterInput.h"
#include "core/combat/Random.h"

#include <cstddef>
#include <optional>

namespace wf::core {

enum class RoundEnd { KnockOut, DoubleKnockOut, TimeOut };

// `winner` está vacío en un empate (doble KO, o fin de tiempo con igual vida).
struct RoundResult {
    std::optional<Player> winner;
    RoundEnd reason = RoundEnd::KnockOut;
};

struct SpawnPositions {
    double player1X = kSpawnPlayer1X;
    double player2X = kSpawnPlayer2X;
};

// Una ronda de combate entre dos luchadores: reloj, movimiento, separación de pushboxes y
// resolución de golpes. Los golpes de ambos se evalúan contra el mismo estado previo al daño y luego
// se aplican juntos, así que no hay ventaja por orden de jugador.
class Round {
public:
    Round(Matchup matchup, RandomSource random);

    // Reaparece a ambos luchadores (vida completa, P1 mirando a la derecha, P2 a la izquierda) y
    // reinicia reloj/resultado.
    void restart(SpawnPositions spawn = {});

    // Avanza un tick. Terminada la ronda, los luchadores siguen animándose con sus entradas ignoradas.
    void update(double dt, const FighterInput& player1, const FighterInput& player2);

    // Pose de victoria para el ganador (la llama Match cuando un KO define el combate).
    void celebrate(Player player);

    [[nodiscard]] const Fighter& fighter(Player player) const;
    [[nodiscard]] double secondsRemaining() const { return secondsRemaining_; }
    // Segundos enteros para el reloj en pantalla: de 180 a 0.
    [[nodiscard]] int displaySeconds() const;
    [[nodiscard]] bool isOver() const { return result_.has_value(); }
    [[nodiscard]] const std::optional<RoundResult>& result() const { return result_; }
    // Puntos ganados en esta ronda: golpes más la bonificación de tiempo (Match los acumula entre
    // rondas).
    [[nodiscard]] int scoreGained(Player player) const { return hitScore(player) + timeBonus(); }
    [[nodiscard]] int hitScore(Player player) const { return score_[index(player)]; }
    // Igual para ambos luchadores: kTimeBonusPerSecond por segundo de ronda transcurrido, congelado
    // al terminar la ronda.
    [[nodiscard]] int timeBonus() const;

private:
    static std::size_t index(Player player) { return player == Player::One ? 0 : 1; }
    Fighter& mutableFighter(Player player) { return fighters_[index(player)]; }
    void resolveHits(Fighter& p1, Fighter& p2);
    void checkEnd();

    Fighter fighters_[2];
    RandomSource random_;
    double secondsRemaining_ = kRoundSeconds;
    int score_[2] = {0, 0};
    double bonusPoints_ = 0.0;
    std::optional<RoundResult> result_;
};

}  // namespace wf::core
