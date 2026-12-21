#include "ui/FighterSprite.h"

#include <utility>

using namespace std;
using namespace wf::core;
using namespace wf::infra;

namespace wf::ui {

FighterSprite::FighterSprite(TextureCache& textures, CharacterId id, RandomSource random)
    : id_(id), art_(fighterArt(id)), presentation_(id, move(random)) {
    for (size_t clip = 0; clip < kClipCount; ++clip) {
        for (const string& path : art_.frames[clip]) {
            SDL_Texture* texture = textures.get(path);
            SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_LINEAR);
            textures_[clip].push_back(texture);
        }
    }
}

void FighterSprite::update(double dt, const Fighter& self, const Fighter& opponent,
                           bool matchDecidedByKnockOut) {
    presentation_.update(dt, self, opponent, matchDecidedByKnockOut);
}

SDL_Texture* FighterSprite::texture(SpriteFrame frame) const {
    return textures_[static_cast<size_t>(frame.clip)][static_cast<size_t>(frame.index)];
}

void FighterSprite::drawFrame(SDL_Renderer& renderer, SpriteFrame frame, double x, double feetY,
                              Facing facing, double scale) const {
    SDL_Texture* tex = texture(frame);
    const SpriteRect rect = spriteRect(id_, x, feetY);
    // Con escala != 1 el sprite se encoge hacia los pies (el punto fijo es (x, feetY)).
    const SDL_FRect dest{static_cast<float>(x + (rect.x - x) * scale),
                         static_cast<float>(feetY + (rect.y - feetY) * scale),
                         static_cast<float>(rect.width * scale), static_cast<float>(rect.height * scale)};
    // Todos los cuadros se recortan al tamaño base del personaje, como hacía el legado (SFML conservaba
    // el recorte del primer cuadro): SpriteCMuerte2.png de Camila es más ancho y se ve cortado.
    const SDL_FRect source{0.0F, 0.0F, static_cast<float>(art_.frameWidth), static_cast<float>(art_.frameHeight)};
    // El arte mira a la izquierda: se espeja cuando el luchador mira a la derecha.
    const SDL_FlipMode flip = facing == Facing::Right ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
    SDL_RenderTextureRotated(&renderer, tex, &source, &dest, 0.0, nullptr, flip);
}

void FighterSprite::draw(SDL_Renderer& renderer, const Fighter& fighter, double cameraX) const {
    drawFrame(renderer, presentation_.frame(), fighter.x() - cameraX, fighter.y(), fighter.facing());
}

}  // namespace wf::ui
