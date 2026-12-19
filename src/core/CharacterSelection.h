#pragma once

#include "core/Roster.h"

#include <optional>

namespace wf::core {

enum class Player { One, Two };

struct Matchup {
    CharacterId player1;
    CharacterId player2;
};

// The two players' character picks. Like the legacy selector, both players may pick the
// same character (mirror match) and either one may change their pick at any time.
class CharacterSelection {
public:
    void pick(Player player, CharacterId id);

    // Moves the pick one step on the roster grid (clamped at the edges). A player with no
    // pick yet starts from the first character, so the first move also makes the first pick.
    void move(Player player, int columnDelta, int rowDelta);

    [[nodiscard]] std::optional<CharacterId> pickOf(Player player) const;
    // True once both players have a pick.
    [[nodiscard]] bool isReady() const;
    [[nodiscard]] std::optional<Matchup> matchup() const;

private:
    std::optional<CharacterId> player1_;
    std::optional<CharacterId> player2_;
};

}  // namespace wf::core
