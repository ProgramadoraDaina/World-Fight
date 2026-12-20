#include "infra/TextureCache.h"

#include <SDL3_image/SDL_image.h>

#include <stdexcept>

using namespace std;

namespace wf::infra {

SDL_Texture* TextureCache::get(const string& relativePath) {
    if (const auto it = textures_.find(relativePath); it != textures_.end()) {
        return it->second.get();
    }

    const string fullPath = (assetRoot_ / filesystem::path(relativePath)).string();
    unique_ptr<SDL_Texture, TextureDeleter> texture(IMG_LoadTexture(&renderer_, fullPath.c_str()));
    if (!texture) {
        throw runtime_error("Failed to load texture '" + fullPath + "': " + SDL_GetError());
    }
    SDL_Texture* raw = texture.get();
    textures_.emplace(relativePath, move(texture));
    return raw;
}

}  // namespace wf::infra
