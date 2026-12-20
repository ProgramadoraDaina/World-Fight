#pragma once

#include "core/Roster.h"
#include "infra/TextLabel.h"
#include "ui/FighterAnimations.h"
#include "ui/FighterSprite.h"
#include "ui/Scene.h"
#include "ui/SceneContext.h"

#include <vector>

namespace wf::ui {

// Escena SOLO de desarrollo (--start-scene sprites): una página por personaje con todos los cuadros de
// puño y patada lado a lado, los cuadros activos de core marcados y las cajas dibujadas. Sirve para
// verificar a ojo los cuadros activos (TODO(visual-check) de CharacterCombatData.cpp).
//   Izquierda/derecha (o A/D): cambia de personaje. ESC vuelve al menú.
class SpriteSheetScene final : public Scene {
public:
    // `page` es el índice del personaje en core::roster().
    SpriteSheetScene(SceneContext context, int page);

    void handleEvent(const SDL_Event& event) override;
    void update(double dt) override;
    void render(SDL_Renderer& renderer) override;

private:
    struct Cell {
        SpriteFrame frame;
        bool active;
        SDL_FRect box;    // celda completa
        float centerX;    // x de los pies
        float feetY;
        infra::TextLabel label;
    };
    struct SectionLabel {
        infra::TextLabel label;
        float y;
    };

    void loadPage(int page);

    SceneContext context_;
    std::vector<FighterSprite> sprites_;  // uno por personaje, en orden de roster()
    int page_ = 0;
    core::CharacterId character_ = core::CharacterId::Ryu;
    float scale_ = 1.0F;
    std::vector<infra::TextLabel> headings_;
    std::vector<SectionLabel> sections_;
    std::vector<Cell> cells_;
};

}  // namespace wf::ui
