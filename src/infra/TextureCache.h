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

// Carga las texturas una sola vez y las mantiene vivas. Los punteros devueltos no son propietarios
// y siguen siendo válidos hasta que se destruye la caché.
class TextureCache {
public:
    TextureCache(SDL_Renderer& renderer, std::filesystem::path assetRoot)
        : renderer_(renderer), assetRoot_(std::move(assetRoot)) {}

    // relativePath es relativa a la raíz de assets. Lanza std::runtime_error si falla.
    SDL_Texture* get(const std::string& relativePath);

private:
    SDL_Renderer& renderer_;
    std::filesystem::path assetRoot_;
    std::unordered_map<std::string, std::unique_ptr<SDL_Texture, TextureDeleter>> textures_;
};

}  // namespace wf::infra
