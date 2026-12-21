#pragma once

#include "ui/Scene.h"

#include <memory>

namespace wf::ui {

// Lo que una escena puede pedirle a quien la ejecuta. Lo implementa app::SceneManager; las escenas
// dependen solo de esta interfaz, nunca de la capa app.
class SceneControl {
public:
    virtual ~SceneControl() = default;

    // Diferido: el cambio se aplica en un punto seguro (fin del cuadro). Un nullptr se ignora.
    virtual void requestChange(std::unique_ptr<Scene> next) = 0;
    virtual void requestQuit() noexcept = 0;
};

}  // namespace wf::ui
