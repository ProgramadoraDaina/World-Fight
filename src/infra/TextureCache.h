#pragma once

#include <SDL3/SDL.h>

#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>

namespace wf::infra {

struct TextureDeleter {
    void operator()(SDL_Texture* texture) const noexcept { SDL_DestroyTexture(texture); }
};

// Loads textures once and keeps them alive. Returned pointers are non-owning and stay
// valid until the cache is destroyed.
class TextureCache {
public:
    TextureCache(SDL_Renderer& renderer, std::filesystem::path assetRoot)
        : renderer_(renderer), assetRoot_(std::move(assetRoot)) {}

    // relativePath is relative to the asset root. Throws std::runtime_error on failure.
    SDL_Texture* get(const std::string& relativePath);

private:
    SDL_Renderer& renderer_;
    std::filesystem::path assetRoot_;
    std::unordered_map<std::string, std::unique_ptr<SDL_Texture, TextureDeleter>> textures_;
};

}  // namespace wf::infra
