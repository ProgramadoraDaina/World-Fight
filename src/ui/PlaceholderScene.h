#pragma once

#include "infra/TextLabel.h"
#include "ui/Scene.h"
#include "ui/SceneContext.h"

#include <string>

namespace wf::ui {

// Reemplazo de un destino que aún no está portado. ESC vuelve al menú principal.
class PlaceholderScene final : public Scene {
public:
    // Un subtítulo no vacío se muestra bajo el título (p. ej. los luchadores elegidos).
    PlaceholderScene(SceneContext context, const std::string& title, const std::string& subtitle = "");

    void handleEvent(const SDL_Event& event) override;
    void update(double dt) override;
    void render(SDL_Renderer& renderer) override;

private:
    SceneContext context_;
    SDL_Texture* background_;
    infra::TextLabel title_;
    infra::TextLabel subtitle_;
    infra::TextLabel soon_;
    infra::TextLabel hint_;
};

}  // namespace wf::ui
