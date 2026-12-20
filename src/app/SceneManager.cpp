#include "app/SceneManager.h"

#include <utility>

namespace wf::app {

void SceneManager::requestChange(std::unique_ptr<ui::Scene> next) {
    if (!next) {
        return;  // una escena nula dejaría al juego sin nada que ejecutar
    }
    pending_ = std::move(next);
}

void SceneManager::applyPendingChange() {
    if (pending_) {
        current_ = std::move(pending_);
    }
}

}  // namespace wf::app
