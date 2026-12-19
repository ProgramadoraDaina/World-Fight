#include "infra/AssetRoot.h"

#include <SDL3/SDL.h>

#include <cstdlib>
#include <stdexcept>
#include <string>

namespace wf::infra {

namespace {

// SDL strings are UTF-8; build the path from char8_t so non-ASCII directories work.
std::filesystem::path fromUtf8(const char* text) {
    return std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(text)));
}

}  // namespace

std::filesystem::path resolveAssetRoot() {
    std::filesystem::path root;
    if (const char* override = std::getenv("WF_ASSET_ROOT"); override != nullptr && *override != '\0') {
        root = fromUtf8(override);
    } else {
        const char* base = SDL_GetBasePath();  // owned by SDL, do not free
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
