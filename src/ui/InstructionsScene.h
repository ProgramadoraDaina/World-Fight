#pragma once

#include "infra/TextLabel.h"
#include "ui/Scene.h"
#include "ui/SceneContext.h"

#include <vector>

namespace wf::ui {

// How-to-play screen: controls per player, character selection and match rules.
// ESC, the "go back" button (mouse) or the gamepad B/back button return to the main menu.
class InstructionsScene final : public Scene {
public:
    explicit InstructionsScene(SceneContext context);

    void handleEvent(const SDL_Event& event) override;
    void update(double dt) override;
    void render(SDL_Renderer& renderer) override;

private:
    struct Line {
        infra::TextLabel label;
        float x;
        float y;
    };

    void addLine(float fontSize, const char* text, float x, float y);
    void goBack();

    SceneContext context_;
    SDL_Texture* background_;
    SDL_Texture* logo_;
    SDL_FRect logoRect_{};
    SDL_FRect buttonRect_{};
    float scale_;  // logical width / background width (legacy design space)
    std::vector<Line> lines_;
    infra::TextLabel buttonLabel_;
    float buttonLabelX_ = 0.0F;
    float buttonLabelY_ = 0.0F;
};

}  // namespace wf::ui
