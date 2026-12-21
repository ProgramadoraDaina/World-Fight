#pragma once

#include <SDL3_ttf/SDL_ttf.h>

#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>

namespace wf::infra {

struct FontDeleter {
    void operator()(TTF_Font* font) const noexcept { TTF_CloseFont(font); }
};

// Carga las fuentes una vez por (ruta, tamaño en puntos) y las mantiene vivas. Las referencias
// devueltas siguen siendo válidas hasta que se destruye la caché. TTF_Init debe haberse ejecutado
// (lo hace SdlContext) y la caché debe destruirse antes que el SdlContext.
class FontCache {
public:
    explicit FontCache(std::filesystem::path assetRoot) : assetRoot_(std::move(assetRoot)) {}

    // relativePath es relativa a la raíz de assets. Lanza std::runtime_error si falla.
    TTF_Font& get(const std::string& relativePath, float pointSize);

private:
    std::filesystem::path assetRoot_;
    std::unordered_map<std::string, std::unique_ptr<TTF_Font, FontDeleter>> fonts_;
};

}  // namespace wf::infra
