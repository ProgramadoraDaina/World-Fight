#pragma once

#include "infra/TextLabel.h"
#include "ui/Scene.h"
#include "ui/SceneContext.h"

#include <vector>

namespace wf::ui {

// Menú principal: tres botones (jugar, ranking, instrucciones). ESC sale.
class MenuScene final : public Scene {
public:
    explicit MenuScene(SceneContext context);

    void handleEvent(const SDL_Event& event) override;
    void update(double dt) override;
    void render(SDL_Renderer& renderer) override;

private:
    enum class Destination { Play, Leaderboard, Instructions };

    struct Button {
        Destination destination;
        infra::TextLabel label;
        SDL_FRect rect;
        float labelX;
        float labelY;
    };

    void select(int index);
    void activate(int index);
    [[nodiscard]] int buttonAt(float x, float y) const;

    SceneContext context_;
    SDL_Texture* background_;
    SDL_Texture* logo_;
    SDL_FRect logoRect_{};
    std::vector<Button> buttons_;
    int selected_ = 0;
};

}  // namespace wf::ui
