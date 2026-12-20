#pragma once

#include <cstddef>
#include <span>
#include <string_view>

namespace wf::core {

// Luchadores jugables, en el orden de la grilla de selección (por filas, kRosterColumns por fila).
// El juego legado identificaba a los luchadores con estos mismos nombres ("Ryu", "Joseph", ...).
enum class CharacterId { Ryu, Joseph, Camila, Moon };

struct CharacterInfo {
    CharacterId id;
    std::string_view displayName;
};

// Cantidad de columnas de la grilla de selección de personajes.
inline constexpr std::size_t kRosterColumns = 2;

[[nodiscard]] std::span<const CharacterInfo> roster();
[[nodiscard]] const CharacterInfo& characterInfo(CharacterId id);
// Posición del personaje dentro de roster().
[[nodiscard]] std::size_t rosterIndex(CharacterId id);

}  // namespace wf::core
