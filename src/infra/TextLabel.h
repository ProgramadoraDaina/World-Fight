#pragma once

#include "infra/TextureCache.h"

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <memory>
#include <string>

namespace wf::infra {

// A piece of UTF-8 text. The size is measured when the text changes; the texture is
// (re)rendered lazily on draw, only after the text or color changed.
// The font must outlive the label (FontCache guarantees that).
class TextLabel {
public:
    TextLabel(TTF_Font& font, std::string text, SDL_Color color = {255, 255, 255, 255});

    void setText(std::string text);
    void setColor(SDL_Color color);

    [[nodiscard]] int width() const noexcept { return width_; }
    [[nodiscard]] int height() const noexcept { return height_; }

    // Draws with the top-left corner at (x, y). Throws std::runtime_error if rendering fails.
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
