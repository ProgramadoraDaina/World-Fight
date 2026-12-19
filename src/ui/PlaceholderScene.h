#pragma once

#include "infra/TextLabel.h"
#include "ui/Scene.h"
#include "ui/SceneContext.h"

#include <string>

namespace wf::ui {

// Stand-in for a destination that is not ported yet. ESC goes back to the main menu.
class PlaceholderScene final : public Scene {
public:
    // A non-empty subtitle is shown under the title (e.g. the chosen fighters).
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
