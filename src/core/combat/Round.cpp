#include "core/combat/Round.h"

#include "core/combat/CombatResolution.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace wf::core {

Round::Round(Matchup matchup, RandomSource random)
    : fighters_{Fighter(matchup.player1), Fighter(matchup.player2)}, random_(std::move(random)) {
    restart();
}

void Round::restart(SpawnPositions spawn) {
    fighters_[0].reset(spawn.player1X, Facing::Right);
    fighters_[1].reset(spawn.player2X, Facing::Left);
    secondsRemaining_ = kRoundSeconds;
    score_[0] = 0;
    score_[1] = 0;
    bonusPoints_ = 0.0;
    result_.reset();
}

const Fighter& Round::fighter(Player player) const { return fighters_[index(player)]; }

void Round::celebrate(Player player) { mutableFighter(player).celebrate(); }

int Round::timeBonus() const { return static_cast<int>(bonusPoints_ + kTimeEpsilon); }

int Round::displaySeconds() const {
    return std::max(0, static_cast<int>(std::ceil(secondsRemaining_ - kTimeEpsilon)));
}

void Round::update(double dt, const FighterInput& player1, const FighterInput& player2) {
    Fighter& p1 = fighters_[0];
    Fighter& p2 = fighters_[1];
    const bool over = isOver();
    static const FighterInput kNoInput{};

    // Ambos luchadores leen las mismas posiciones previas al tick.
    const double x1 = p1.x();
    const double x2 = p2.x();
    p1.update(dt, over ? kNoInput : player1, x2);
    p2.update(dt, over ? kNoInput : player2, x1);
    separateFighters(p1, p2);
    if (over) return;

    resolveHits(p1, p2);
    secondsRemaining_ = std::max(0.0, secondsRemaining_ - dt);
    bonusPoints_ += kTimeBonusPerSecond * dt;
    checkEnd();
}

void Round::resolveHits(Fighter& p1, Fighter& p2) {
    // Primero se deciden ambos golpes, desde el mismo estado, y luego se aplican.
    const std::optional<Hit> onP2 = findHit(p1, p2);
    const std::optional<Hit> onP1 = findHit(p2, p1);

    const auto points = [](AttackKind kind) { return kind == AttackKind::Punch ? kPunchScore : kKickScore; };
    if (onP2) {
        p1.registerAttackConnected();
        p2.receiveHit(onP2->kind, onP2->pushDirection, random_);
        score_[0] += points(onP2->kind);
    }
    if (onP1) {
        p2.registerAttackConnected();
        p1.receiveHit(onP1->kind, onP1->pushDirection, random_);
        score_[1] += points(onP1->kind);
    }
}

void Round::checkEnd() {
    const Fighter& p1 = fighters_[0];
    const Fighter& p2 = fighters_[1];
    const bool ko1 = p1.life() <= 0.0;
    const bool ko2 = p2.life() <= 0.0;

    if (ko1 && ko2) {
        result_ = RoundResult{std::nullopt, RoundEnd::DoubleKnockOut};
    } else if (ko1 || ko2) {
        result_ = RoundResult{ko1 ? Player::Two : Player::One, RoundEnd::KnockOut};
    } else if (secondsRemaining_ <= kTimeEpsilon) {
        std::optional<Player> winner;
        if (p1.life() > p2.life()) winner = Player::One;
        else if (p2.life() > p1.life()) winner = Player::Two;
        result_ = RoundResult{winner, RoundEnd::TimeOut};
    }
}

}  // namespace wf::core
