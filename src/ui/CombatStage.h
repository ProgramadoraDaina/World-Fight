#pragma once

#include "core/combat/Fighter.h"
#include "infra/TextureCache.h"
#include "ui/StageLayout.h"

#include <SDL3/SDL.h>

#include <vector>

namespace wf::ui {

// Dibuja el escenario de combate (capas traseras, suelo, franjas negras y capas delanteras) y los
// indicadores P1/P2. La geometría y la cámara viven en StageLayout (sin SDL, con tests).
class CombatStage {
public:
    CombatStage(infra::TextureCache& textures, StageId id);

    [[nodiscard]] const StageDescription& description() const { return stage_; }

    // Borde izquierdo de la cámara para los luchadores dados.
    [[nodiscard]] double cameraLeft(const core::Fighter& a, const core::Fighter& b) const;

    // Capas traseras 0..2, suelo en mosaico y franjas negras (todo lo que va debajo de los luchadores).
    void drawBack(SDL_Renderer& renderer, double cameraLeft) const;
    // Indicadores P1 y P2 sobre las hurtboxes.
    void drawIndicators(SDL_Renderer& renderer, const core::Fighter& p1, const core::Fighter& p2,
                        double cameraLeft) const;
    // Capas delanteras (encima de los luchadores y de los indicadores).
    void drawFront(SDL_Renderer& renderer, double cameraLeft) const;

private:
    struct LoadedLayer {
        const StageLayer* layer;
        SDL_Texture* texture;
    };

    LoadedLayer load(infra::TextureCache& textures, const StageLayer& layer) const;
    void drawLayer(SDL_Renderer& renderer, const LoadedLayer& loaded, double cameraLeft) const;

    const StageDescription& stage_;
    std::vector<LoadedLayer> back_;
    std::vector<LoadedLayer> front_;
    SDL_Texture* floor_ = nullptr;
    SDL_Texture* indicator1_ = nullptr;
    SDL_Texture* indicator2_ = nullptr;
};

}  // namespace wf::ui
