#include "ui/CombatStage.h"

using namespace std;
using namespace wf::core;
using namespace wf::infra;

namespace wf::ui {

namespace {

constexpr const char* kIndicatorPlayer1 = "Fondo/P1.png";
constexpr const char* kIndicatorPlayer2 = "Fondo/P2.png";

SDL_FRect toFRect(const LayerRect& r) {
    return {static_cast<float>(r.x), static_cast<float>(r.y), static_cast<float>(r.width),
            static_cast<float>(r.height)};
}

SDL_Texture* loadSmooth(TextureCache& textures, const char* path) {
    SDL_Texture* texture = textures.get(path);
    // Interpolación lineal, como los sprites de los luchadores: las capas se escalan a tamaños no enteros.
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_LINEAR);
    return texture;
}

}  // namespace

CombatStage::CombatStage(TextureCache& textures, StageId id) : stage_(stageDescription(id)) {
    for (const StageLayer& layer : stage_.back) back_.push_back(load(textures, layer));
    for (const StageLayer& layer : stage_.front) front_.push_back(load(textures, layer));
    floor_ = loadSmooth(textures, stage_.floor.path);
    indicator1_ = loadSmooth(textures, kIndicatorPlayer1);
    indicator2_ = loadSmooth(textures, kIndicatorPlayer2);
}

CombatStage::LoadedLayer CombatStage::load(TextureCache& textures, const StageLayer& layer) const {
    return {&layer, loadSmooth(textures, layer.path)};
}

double CombatStage::cameraLeft(const Fighter& a, const Fighter& b) const {
    return stageCameraLeft(stage_, a.x(), b.x());
}

void CombatStage::drawLayer(SDL_Renderer& renderer, const LoadedLayer& loaded, double cameraLeft) const {
    const SDL_FRect dest = toFRect(layerOnScreen(*loaded.layer, cameraLeft));
    SDL_RenderTexture(&renderer, loaded.texture, nullptr, &dest);
}

void CombatStage::drawBack(SDL_Renderer& renderer, double cameraLeft) const {
    // El juego ya limpió la pantalla en negro (igual que el legado antes de dibujar las capas).
    for (const LoadedLayer& loaded : back_) drawLayer(renderer, loaded, cameraLeft);

    for (int i = 0; i < stage_.floor.count; ++i) {
        const SDL_FRect dest = toFRect(floorTileOnScreen(stage_.floor, i, cameraLeft));
        SDL_RenderTexture(&renderer, floor_, nullptr, &dest);
    }

    SDL_SetRenderDrawColor(&renderer, 0, 0, 0, 255);
    for (const LayerRect& band : stage_.blackBands) {
        const SDL_FRect dest = toFRect(bandOnScreen(band, cameraLeft));
        SDL_RenderFillRect(&renderer, &dest);
    }
}

void CombatStage::drawIndicators(SDL_Renderer& renderer, const Fighter& p1, const Fighter& p2,
                                 double cameraLeft) const {
    struct Entry {
        const Fighter& fighter;
        SDL_Texture* texture;
    };
    // P1 primero y P2 encima, como el resto del combate.
    for (const Entry& entry : {Entry{p1, indicator1_}, Entry{p2, indicator2_}}) {
        float w = 0.0F;
        float h = 0.0F;
        SDL_GetTextureSize(entry.texture, &w, &h);
        LayerRect rect = indicatorRect(entry.fighter.hurtbox(), w, h);
        rect.x -= cameraLeft;
        const SDL_FRect dest = toFRect(rect);
        SDL_RenderTexture(&renderer, entry.texture, nullptr, &dest);
    }
}

void CombatStage::drawFront(SDL_Renderer& renderer, double cameraLeft) const {
    for (const LoadedLayer& loaded : front_) drawLayer(renderer, loaded, cameraLeft);
}

}  // namespace wf::ui
