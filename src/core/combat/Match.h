#pragma once

#include "core/CharacterSelection.h"
#include "core/combat/Round.h"

#include <cstddef>
#include <optional>

namespace wf::core {

enum class MatchPhase {
    Fighting,   // se está jugando una ronda
    RoundOver,  // cartel de resultado: avanza tras kRoundOverSeconds o al confirmar
    MatchOver,  // alguien ganó kRoundsToWin rondas; la escena decide qué sigue
};

enum class MatchOutcome {
    Winner,
    // La ronda de desempate también empató: nadie gana, sin entrada en el ranking. La futura función
    // de racha de victorias debe cortar las rachas de AMBOS jugadores.
    BothLose,
};

// Datos que necesita el ranking. En BothLose, winner/winnerCharacter están vacíos y winnerScore es 0.
struct MatchResult {
    MatchOutcome outcome = MatchOutcome::Winner;
    std::optional<Player> winner;
    std::optional<CharacterId> winnerCharacter;
    int winnerScore = 0;
    bool decidedByKnockOut = false;
};

// Al mejor de 3: gana quien primero llegue a kRoundsToWin rondas. Las rondas empatadas (doble KO,
// fin de tiempo con igual vida) no dan victoria a nadie y se repiten. Tras kDrawsBeforeTieBreak
// empates consecutivos, la siguiente ronda es un desempate: ganarla gana el combate directamente,
// sea cual sea el conteo de rondas; si también empata, el combate termina como BothLose. Cualquier
// otra ronda decisiva reinicia el contador de empates consecutivos.
class Match {
public:
    Match(Matchup matchup, RandomSource random);

    // `confirm` es un flanco (pulsado en este tick). Solo importa en RoundOver.
    void update(double dt, const FighterInput& player1, const FighterInput& player2, bool confirm);

    [[nodiscard]] MatchPhase phase() const { return phase_; }
    [[nodiscard]] const Round& round() const { return round_; }
    // Número (desde 1) de la ronda que se juega o muestra. Un empate repetido conserva su número.
    [[nodiscard]] int roundNumber() const { return roundNumber_; }
    [[nodiscard]] int roundWins(Player player) const { return wins_[index(player)]; }
    // Puntaje total, incluidos los golpes de la ronda actual.
    [[nodiscard]] int score(Player player) const;
    // Resultado de la ronda que acaba de terminar (válido en RoundOver y MatchOver).
    [[nodiscard]] const std::optional<RoundResult>& lastRoundResult() const { return lastRound_; }
    [[nodiscard]] double roundOverRemaining() const;
    [[nodiscard]] int consecutiveDraws() const { return consecutiveDraws_; }
    // Verdadero mientras la ronda en juego es el desempate.
    [[nodiscard]] bool isTieBreakRound() const {
        return phase_ == MatchPhase::Fighting && consecutiveDraws_ >= kDrawsBeforeTieBreak;
    }
    // Se conoce apenas termina la ronda decisiva (RoundOver de la última ronda) y en MatchOver.
    [[nodiscard]] const std::optional<MatchResult>& result() const { return result_; }

private:
    static std::size_t index(Player player) { return player == Player::One ? 0 : 1; }
    void endRound();
    void advance();

    Matchup matchup_;
    Round round_;
    MatchPhase phase_ = MatchPhase::Fighting;
    int roundNumber_ = 1;
    int consecutiveDraws_ = 0;
    int wins_[2] = {0, 0};
    int bankedScore_[2] = {0, 0};
    double roundOverElapsed_ = 0.0;
    std::optional<RoundResult> lastRound_;
    std::optional<MatchResult> result_;
};

}  // namespace wf::core
