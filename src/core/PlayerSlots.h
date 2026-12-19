#pragma once

#include "core/CharacterSelection.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace wf::core {

// Assigns input devices (gamepads) to player slots. Devices are opaque ids chosen by the
// caller. A device keeps its slot until it disconnects, so one player leaving never changes
// another player's assignment. Devices beyond the available slots wait in connection order
// and receive the next slot that frees up.
class PlayerSlots {
public:
    using DeviceId = std::uint32_t;

    // No-op if the device is already known. Takes the lowest free slot, otherwise waits.
    void connect(DeviceId id);
    // No-op if the device is unknown. Frees its slot for the earliest waiting device.
    void disconnect(DeviceId id);

    [[nodiscard]] std::optional<Player> playerFor(DeviceId id) const;

private:
    static constexpr std::size_t kSlotCount = 2;

    [[nodiscard]] bool isKnown(DeviceId id) const;

    std::array<std::optional<DeviceId>, kSlotCount> slots_;  // index 0 = P1, 1 = P2
    std::vector<DeviceId> waiting_;
};

}  // namespace wf::core
