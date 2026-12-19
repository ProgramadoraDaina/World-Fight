#include "infra/TextLabel.h"

#include <stdexcept>
#include <utility>

namespace wf::infra {

namespace {

struct SurfaceDeleter {
    void operator()(SDL_Surface* surface) const noexcept { SDL_DestroySurface(surface); }
};

}  // namespace

TextLabel::TextLabel(TTF_Font& font, std::string text, SDL_Color color)
    : font_(&font), text_(std::move(text)), color_(color) {
    measure();
}

void TextLabel::setText(std::string text) {
    if (text == text_) {
        return;
    }
    text_ = std::move(text);
    texture_.reset();
    measure();
}

void TextLabel::setColor(SDL_Color color) {
    if (color.r == color_.r && color.g == color_.g && color.b == color_.b && color.a == color_.a) {
        return;
    }
    color_ = color;
    texture_.reset();
}

void TextLabel::measure() {
    width_ = 0;
    height_ = 0;
    if (!text_.empty() && !TTF_GetStringSize(font_, text_.c_str(), 0, &width_, &height_)) {
        throw std::runtime_error(std::string("Failed to measure text: ") + SDL_GetError());
    }
}

void TextLabel::draw(SDL_Renderer& renderer, float x, float y) {
    if (text_.empty()) {
        return;
    }
    if (!texture_) {
        const std::unique_ptr<SDL_Surface, SurfaceDeleter> surface(
            TTF_RenderText_Blended(font_, text_.c_str(), 0, color_));
        if (!surface) {
            throw std::runtime_error(std::string("Failed to render text: ") + SDL_GetError());
        }
        texture_.reset(SDL_CreateTextureFromSurface(&renderer, surface.get()));
        if (!texture_) {
            throw std::runtime_error(std::string("Failed to create text texture: ") + SDL_GetError());
        }
    }
    float w = 0.0F;
    float h = 0.0F;
    SDL_GetTextureSize(texture_.get(), &w, &h);
    const SDL_FRect dst{x, y, w, h};
    SDL_RenderTexture(&renderer, texture_.get(), nullptr, &dst);
}

}  // namespace wf::infra
