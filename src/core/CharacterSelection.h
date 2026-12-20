#pragma once

#include "core/Roster.h"

#include <optional>

namespace wf::core {

enum class Player { One, Two };

struct Matchup {
    CharacterId player1;
    CharacterId player2;
};

// Las elecciones de personaje de los dos jugadores. Como en el selector legado, ambos pueden
// elegir el mismo personaje (combate espejo) y cualquiera puede cambiar su elección en todo
// momento.
class CharacterSelection {
public:
    void pick(Player player, CharacterId id);

    // Mueve la elección un paso en la grilla del plantel (limitada en los bordes). Un jugador sin
    // elección aún parte del primer personaje, así que el primer movimiento también hace la
    // primera elección.
    void move(Player player, int columnDelta, int rowDelta);

    [[nodiscard]] std::optional<CharacterId> pickOf(Player player) const;
    // Verdadero cuando ambos jugadores ya tienen una elección.
    [[nodiscard]] bool isReady() const;
    [[nodiscard]] std::optional<Matchup> matchup() const;

private:
    std::optional<CharacterId> player1_;
    std::optional<CharacterId> player2_;
};

}  // namespace wf::core
