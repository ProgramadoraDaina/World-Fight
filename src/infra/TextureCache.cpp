#include "infra/TextureCache.h"

#include <SDL3_image/SDL_image.h>

#include <stdexcept>

namespace wf::infra {

SDL_Texture* TextureCache::get(const std::string& relativePath) {
    if (const auto it = textures_.find(relativePath); it != textures_.end()) {
        return it->second.get();
    }

    const std::string fullPath = (assetRoot_ / std::filesystem::path(relativePath)).string();
    std::unique_ptr<SDL_Texture, TextureDeleter> texture(IMG_LoadTexture(&renderer_, fullPath.c_str()));
    if (!texture) {
        throw std::runtime_error("Failed to load texture '" + fullPath + "': " + SDL_GetError());
    }
    SDL_Texture* raw = texture.get();
    textures_.emplace(relativePath, std::move(texture));
    return raw;
}

}  // namespace wf::infra
