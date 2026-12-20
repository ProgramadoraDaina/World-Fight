#include "core/CharacterSelection.h"

#include <algorithm>
#include <cstddef>

namespace wf::core {

void CharacterSelection::pick(Player player, CharacterId id) {
    (player == Player::One ? player1_ : player2_) = id;
}

void CharacterSelection::move(Player player, int columnDelta, int rowDelta) {
    const std::size_t total = roster().size();
    const auto columns = static_cast<int>(kRosterColumns);
    const auto rows = static_cast<int>((total + kRosterColumns - 1) / kRosterColumns);

    const std::optional<CharacterId> current = pickOf(player);
    const auto index = static_cast<int>(current ? rosterIndex(*current) : 0);

    const int column = std::clamp(index % columns + columnDelta, 0, columns - 1);
    const int row = std::clamp(index / columns + rowDelta, 0, rows - 1);
    const auto target = static_cast<std::size_t>(row * columns + column);
    // Una última fila incompleta no tiene personaje en sus celdas vacías: nos quedamos donde estamos.
    pick(player, roster()[target < total ? target : static_cast<std::size_t>(index)].id);
}

std::optional<CharacterId> CharacterSelection::pickOf(Player player) const {
    return player == Player::One ? player1_ : player2_;
}

bool CharacterSelection::isReady() const { return player1_.has_value() && player2_.has_value(); }

std::optional<Matchup> CharacterSelection::matchup() const {
    if (!isReady()) {
        return std::nullopt;
    }
    return Matchup{*player1_, *player2_};
}

}  // namespace wf::core
