#pragma once

#include "core/CharacterSelection.h"
#include "core/combat/Match.h"

namespace wf::core {

// Rachas de victorias por lugar (P1 / P2), solo durante la sesión (no se guardan en disco). Un lugar
// y no un jugador: el juego no sabe quién está sentado, y el legado tampoco lo seguía por nombre.
class WinStreaks {
public:
    // Un combate con ganador suma 1 a su lugar y corta la racha del otro. Un BothLose (desempate
    // también empatado) corta las dos.
    void record(const MatchResult& result);

    [[nodiscard]] int current(Player player) const { return streaks_[player == Player::One ? 0 : 1]; }

private:
    int streaks_[2] = {0, 0};
};

}  // namespace wf::core
