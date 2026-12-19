#include "core/PlayerSlots.h"

#include <algorithm>

namespace wf::core {

namespace {

Player playerAt(std::size_t index) {
    return index == 0 ? Player::One : Player::Two;
}

}  // namespace

bool PlayerSlots::isKnown(DeviceId id) const {
    return std::ranges::find(slots_, std::optional<DeviceId>(id)) != slots_.end() ||
           std::ranges::find(waiting_, id) != waiting_.end();
}

void PlayerSlots::connect(DeviceId id) {
    if (isKnown(id)) {
        return;
    }
    for (auto& slot : slots_) {
        if (!slot) {
            slot = id;
            return;
        }
    }
    waiting_.push_back(id);
}

void PlayerSlots::disconnect(DeviceId id) {
    if (const auto queued = std::ranges::find(waiting_, id); queued != waiting_.end()) {
        waiting_.erase(queued);
        return;
    }
    for (auto& slot : slots_) {
        if (slot == id) {
            slot.reset();
            if (!waiting_.empty()) {
                slot = waiting_.front();
                waiting_.erase(waiting_.begin());
            }
            return;
        }
    }
}

std::optional<Player> PlayerSlots::playerFor(DeviceId id) const {
    for (std::size_t i = 0; i < slots_.size(); ++i) {
        if (slots_[i] == id) {
            return playerAt(i);
        }
    }
    return std::nullopt;
}

}  // namespace wf::core
