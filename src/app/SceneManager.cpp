#include "app/SceneManager.h"

#include <utility>

using namespace std;
using namespace wf::ui;

namespace wf::app {

void SceneManager::requestChange(unique_ptr<Scene> next) {
    if (!next) {
        return;  // una escena nula dejaría al juego sin nada que ejecutar
    }
    pending_ = move(next);
}

void SceneManager::applyPendingChange() {
    if (pending_) {
        current_ = move(pending_);
    }
}

}  // namespace wf::app
