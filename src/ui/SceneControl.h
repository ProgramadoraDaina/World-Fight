#pragma once

#include "ui/Scene.h"

#include <memory>

namespace wf::ui {

// What a scene may ask of whoever runs it. Implemented by app::SceneManager; scenes depend
// only on this interface, never on the app layer.
class SceneControl {
public:
    virtual ~SceneControl() = default;

    // Deferred: the change is applied at a safe point (end of frame). A nullptr is ignored.
    virtual void requestChange(std::unique_ptr<Scene> next) = 0;
    virtual void requestQuit() noexcept = 0;
};

}  // namespace wf::ui
