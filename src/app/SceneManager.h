#pragma once

#include "ui/Scene.h"
#include "ui/SceneControl.h"

#include <memory>

namespace wf::app {

// Owns the active scene. Scene changes are only requested, never applied immediately:
// a scene can ask for a change from inside its own handleEvent/update without being
// destroyed while still executing (the legacy Juego::SetFondo use-after-free).
class SceneManager final : public ui::SceneControl {
public:
    // Only one change can be pending: if called several times in a frame, the last wins
    // (earlier requests are discarded). A nullptr is ignored.
    void requestChange(std::unique_ptr<ui::Scene> next) override;
    // Call at a safe point (end of frame) to swap in the pending scene, if any.
    void applyPendingChange();

    void requestQuit() noexcept override { quitRequested_ = true; }
    [[nodiscard]] bool quitRequested() const noexcept { return quitRequested_; }

    [[nodiscard]] ui::Scene* current() const noexcept { return current_.get(); }

private:
    std::unique_ptr<ui::Scene> current_;
    std::unique_ptr<ui::Scene> pending_;
    bool quitRequested_ = false;
};

}  // namespace wf::app
