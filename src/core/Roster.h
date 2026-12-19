#pragma once

#include <cstddef>
#include <span>
#include <string_view>

namespace wf::core {

// Playable fighters, in selection-grid order (row-major, kRosterColumns per row).
// The legacy game identified fighters by these same names ("Ryu", "Joseph", ...).
enum class CharacterId { Ryu, Joseph, Camila, Moon };

struct CharacterInfo {
    CharacterId id;
    std::string_view displayName;
};

// Number of columns of the character selection grid.
inline constexpr std::size_t kRosterColumns = 2;

[[nodiscard]] std::span<const CharacterInfo> roster();
[[nodiscard]] const CharacterInfo& characterInfo(CharacterId id);
// Position of the character inside roster().
[[nodiscard]] std::size_t rosterIndex(CharacterId id);

}  // namespace wf::core
