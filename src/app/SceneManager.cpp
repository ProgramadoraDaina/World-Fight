#include "app/SceneManager.h"

#include <utility>

namespace wf::app {

void SceneManager::requestChange(std::unique_ptr<ui::Scene> next) {
    if (!next) {
        return;  // a null scene would leave the game with nothing to run
    }
    pending_ = std::move(next);
}

void SceneManager::applyPendingChange() {
    if (pending_) {
        current_ = std::move(pending_);
    }
}

}  // namespace wf::app
