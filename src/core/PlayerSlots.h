#pragma once

#include "core/CharacterSelection.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace wf::core {

// Asigna dispositivos de entrada (gamepads) a los slots de jugador. Los dispositivos son ids
// opacos elegidos por quien llama. Un dispositivo conserva su slot hasta desconectarse, así que
// la salida de un jugador nunca cambia la asignación de otro. Los dispositivos que exceden los
// slots disponibles esperan en orden de conexión y reciben el próximo slot que se libere.
class PlayerSlots {
public:
    using DeviceId = std::uint32_t;

    // No hace nada si el dispositivo ya es conocido. Toma el slot libre más bajo; si no hay, espera.
    void connect(DeviceId id);
    // No hace nada si el dispositivo es desconocido. Libera su slot para el que espera hace más.
    void disconnect(DeviceId id);

    [[nodiscard]] std::optional<Player> playerFor(DeviceId id) const;

private:
    static constexpr std::size_t kSlotCount = 2;

    [[nodiscard]] bool isKnown(DeviceId id) const;

    std::array<std::optional<DeviceId>, kSlotCount> slots_;  // índice 0 = P1, 1 = P2
    std::vector<DeviceId> waiting_;
};

}  // namespace wf::core
