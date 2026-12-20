#include "core/combat/Match.h"

#include <algorithm>
#include <utility>

namespace wf::core {

Match::Match(Matchup matchup, RandomSource random)
    : matchup_(matchup), round_(matchup, std::move(random)) {}

int Match::score(Player player) const {
    const std::size_t i = index(player);
    // Una vez acreditada la ronda (restart) sus ganancias son cero, así que nada se cuenta dos veces.
    return bankedScore_[i] + round_.scoreGained(player);
}

double Match::roundOverRemaining() const {
    if (phase_ != MatchPhase::RoundOver) return 0.0;
    return std::max(0.0, kRoundOverSeconds - roundOverElapsed_);
}

void Match::update(double dt, const FighterInput& player1, const FighterInput& player2, bool confirm) {
    switch (phase_) {
        case MatchPhase::Fighting:
            round_.update(dt, player1, player2);
            if (round_.isOver()) endRound();
            break;
        case MatchPhase::RoundOver: {
            const FighterInput none{};
            round_.update(dt, none, none);
            roundOverElapsed_ += dt;
            if (confirm || roundOverElapsed_ + kTimeEpsilon >= kRoundOverSeconds) advance();
            break;
        }
        case MatchPhase::MatchOver: {
            const FighterInput none{};
            round_.update(dt, none, none);
            break;
        }
    }
}

void Match::endRound() {
    lastRound_ = round_.result();
    phase_ = MatchPhase::RoundOver;
    roundOverElapsed_ = 0.0;

    const std::optional<Player> winner = lastRound_->winner;
    const bool wasTieBreak = consecutiveDraws_ >= kDrawsBeforeTieBreak;
    if (!winner) {  // empate: nadie suma una ronda ganada
        consecutiveDraws_ += 1;
        if (consecutiveDraws_ > kDrawsBeforeTieBreak) {  // el desempate también terminó empatado
            result_ = MatchResult{MatchOutcome::BothLose, std::nullopt, std::nullopt, 0, false};
        }
        return;  // en otro caso la ronda se repite
    }
    consecutiveDraws_ = 0;

    wins_[index(*winner)] += 1;
    // Ganar la ronda de desempate gana el combate directamente.
    if (!wasTieBreak && wins_[index(*winner)] < kRoundsToWin) return;

    const bool byKnockOut = lastRound_->reason == RoundEnd::KnockOut;
    result_ = MatchResult{MatchOutcome::Winner, *winner,
                          *winner == Player::One ? matchup_.player1 : matchup_.player2,
                          score(*winner), byKnockOut};
    // Legado: solo un KO que define el combate reproduce la pose de victoria.
    if (byKnockOut) round_.celebrate(*winner);
}

void Match::advance() {
    if (result_) {
        phase_ = MatchPhase::MatchOver;
        return;
    }
    bankedScore_[0] += round_.scoreGained(Player::One);
    bankedScore_[1] += round_.scoreGained(Player::Two);
    if (lastRound_ && lastRound_->winner) roundNumber_ += 1;
    round_.restart();
    lastRound_.reset();
    phase_ = MatchPhase::Fighting;
}

}  // namespace wf::core
