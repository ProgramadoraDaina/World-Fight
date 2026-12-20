#include "infra/AssetRoot.h"

#include <SDL3/SDL.h>

#include <cstdlib>
#include <stdexcept>
#include <string>

namespace wf::infra {

namespace {

// Las cadenas de SDL son UTF-8; se construye la ruta desde char8_t para que funcionen
// directorios no ASCII.
std::filesystem::path fromUtf8(const char* text) {
    return std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(text)));
}

}  // namespace

std::filesystem::path resolveAssetRoot() {
    std::filesystem::path root;
    if (const char* override = std::getenv("WF_ASSET_ROOT"); override != nullptr && *override != '\0') {
        root = fromUtf8(override);
    } else {
        const char* base = SDL_GetBasePath();  // propiedad de SDL, no liberar
        if (base == nullptr) {
            throw std::runtime_error(std::string("SDL_GetBasePath failed: ") + SDL_GetError());
        }
        root = fromUtf8(base) / "assets";
    }
    if (!std::filesystem::is_directory(root)) {
        throw std::runtime_error("Asset directory not found: " + root.string());
    }
    return root;
}

}  // namespace wf::infra
