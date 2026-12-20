#include "ui/CombatHudLogic.h"

#include <algorithm>
#include <cstdio>

using namespace std;
using namespace wf::core;

namespace wf::ui {

namespace {

constexpr double kW = kLogicalWidth;
constexpr double kH = kLogicalHeight;
constexpr double kK = kLegacyToLogical;

constexpr double kBarTop = 30.0 * kK;
constexpr double kBarCenterOffset = 0.275 * kW;  // desde el centro de la cámara
constexpr double kScoreOffset = 0.1 * kW;

constexpr double kPauseButtonW = 330.0 * kK;
constexpr double kButtonH = 80.0 * kK;
constexpr double kSaveButtonPadding = 40.0 * kK;
constexpr double kSaveButtonCenterY = (kH / 2.0) / 1.2;

int playerNumber(Player player) { return player == Player::One ? 1 : 2; }

}  // namespace

double lifeFraction(double life) { return clamp(life, 0.0, kMaxLife) / kMaxLife; }

LayerRect lifeBarRect(Player player, double textureWidth, double textureHeight) {
    const double width = textureWidth * kLifeBarScaleX;
    const double centerX = player == Player::One ? kW / 2.0 - kBarCenterOffset : kW / 2.0 + kBarCenterOffset;
    return {centerX - width / 2.0, kBarTop, width, textureHeight * kLifeBarScaleY};
}

LayerRect lifeFillRect(Player player, double textureWidth, double textureHeight, double life) {
    const LayerRect bar = lifeBarRect(player, textureWidth, textureHeight);
    const double width = bar.width * lifeFraction(life);
    const double x = player == Player::One ? bar.x : bar.x + bar.width - width;
    return {x, bar.y, width, bar.height};
}

string clockText(int displaySeconds) {
    const int seconds = max(displaySeconds, 0);
    char buffer[16];
    snprintf(buffer, sizeof buffer, "%02d:%02d", seconds / 60, seconds % 60);
    return buffer;
}

double centeredLeft(double textWidth) { return (kW - textWidth) / 2.0; }

double scoreLeft(Player player, double textWidth) {
    return player == Player::One ? kW / 2.0 - kScoreOffset - textWidth : kW / 2.0 + kScoreOffset;
}

LayerRect pauseButtonRect() {
    return {(kW - kPauseButtonW) / 2.0, (kH - kButtonH) / 2.0, kPauseButtonW, kButtonH};
}

LayerRect saveButtonRect(double textWidth) {
    const double width = textWidth + kSaveButtonPadding;
    return {(kW - width) / 2.0, kSaveButtonCenterY - kButtonH / 2.0, width, kButtonH};
}

double screenCenterX() { return kW / 2.0; }
double screenCenterY() { return kH / 2.0; }

string roundResultText(const optional<Player>& winner, int roundNumber) {
    if (!winner) return kHudDrawText;
    return "Jugador " + to_string(playerNumber(*winner)) + " Gano la ronda #" + to_string(roundNumber) + "!";
}

string matchResultText(const optional<MatchResult>& result) {
    if (!result || result->outcome != MatchOutcome::Winner || !result->winner) return kHudDrawText;
    return "Jugador " + to_string(playerNumber(*result->winner)) + " gano la batalla!";
}

HudMessage hudMessage(const HudMessageInput& input) {
    switch (input.phase) {
        case MatchPhase::Fighting: return {};
        case MatchPhase::RoundOver: {
            if (!input.knockoutsFinished || !input.lastRound) return {};
            return {HudMessageKind::RoundResult, roundResultText(input.lastRound->winner, input.roundNumber), false};
        }
        case MatchPhase::MatchOver: {
            const bool hasWinner = input.result && input.result->outcome == MatchOutcome::Winner;
            return {HudMessageKind::MatchResult, matchResultText(input.result), hasWinner};
        }
    }
    return {};
}

string topLabelText(bool tieBreakRound) { return tieBreakRound ? kHudTieBreakText : kHudFightText; }

}  // namespace wf::ui
