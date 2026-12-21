#pragma once

#include "ui/Scene.h"
#include "ui/SceneControl.h"

#include <memory>

namespace wf::app {

// Es dueño de la escena activa. Los cambios de escena solo se solicitan, nunca se aplican al instante:
// una escena puede pedir un cambio desde su propio handleEvent/update sin ser
// destruida mientras aún se ejecuta (el use-after-free de Juego::SetFondo en el legado).
class SceneManager final : public ui::SceneControl {
public:
    // Solo puede haber un cambio pendiente: si se llama varias veces en un cuadro, gana la última
    // (las solicitudes anteriores se descartan). Un nullptr se ignora.
    void requestChange(std::unique_ptr<ui::Scene> next) override;
    // Llamar en un punto seguro (fin del cuadro) para activar la escena pendiente, si la hay.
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
