#include "core/Roster.h"

#include <array>

namespace wf::core {

namespace {

constexpr std::array<CharacterInfo, 4> kRoster{{
    {CharacterId::Ryu, "Ryu"},
    {CharacterId::Joseph, "Joseph"},
    {CharacterId::Camila, "Camila"},
    {CharacterId::Moon, "Moon"},
}};

}  // namespace

std::span<const CharacterInfo> roster() { return kRoster; }

std::size_t rosterIndex(CharacterId id) {
    for (std::size_t i = 0; i < kRoster.size(); ++i) {
        if (kRoster[i].id == id) {
            return i;
        }
    }
    return 0;  // inalcanzable para valores válidos del enum
}

const CharacterInfo& characterInfo(CharacterId id) { return kRoster[rosterIndex(id)]; }

}  // namespace wf::core
