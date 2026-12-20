#pragma once

#include "infra/TextureCache.h"

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <memory>
#include <string>

namespace wf::infra {

// Un fragmento de texto UTF-8. El tamaño se mide cuando cambia el texto; la textura se
// (re)renderiza de forma diferida al dibujar, solo tras cambiar el texto o el color.
// La fuente debe sobrevivir a la etiqueta (FontCache lo garantiza).
class TextLabel {
public:
    TextLabel(TTF_Font& font, std::string text, SDL_Color color = {255, 255, 255, 255});

    void setText(std::string text);
    void setColor(SDL_Color color);

    [[nodiscard]] int width() const noexcept { return width_; }
    [[nodiscard]] int height() const noexcept { return height_; }

    // Dibuja con la esquina superior izquierda en (x, y). Lanza std::runtime_error si falla.
    void draw(SDL_Renderer& renderer, float x, float y);

private:
    void measure();

    TTF_Font* font_;
    std::string text_;
    SDL_Color color_;
    int width_ = 0;
    int height_ = 0;
    std::unique_ptr<SDL_Texture, TextureDeleter> texture_;
};

}  // namespace wf::infra
