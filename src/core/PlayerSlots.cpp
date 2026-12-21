#include "core/PlayerSlots.h"

#include <algorithm>

using namespace std;

namespace wf::core {

namespace {

Player playerAt(size_t index) {
    return index == 0 ? Player::One : Player::Two;
}

}  // namespace

bool PlayerSlots::isKnown(DeviceId id) const {
    return ranges::find(slots_, optional<DeviceId>(id)) != slots_.end() ||
           ranges::find(waiting_, id) != waiting_.end();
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
    if (const auto queued = ranges::find(waiting_, id); queued != waiting_.end()) {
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

optional<Player> PlayerSlots::playerFor(DeviceId id) const {
    for (size_t i = 0; i < slots_.size(); ++i) {
        if (slots_[i] == id) {
            return playerAt(i);
        }
    }
    return nullopt;
}

}  // namespace wf::core
