#include "infra/FontCache.h"

#include <stdexcept>

namespace wf::infra {

TTF_Font& FontCache::get(const std::string& relativePath, float pointSize) {
    const std::string key = relativePath + '#' + std::to_string(pointSize);
    if (const auto it = fonts_.find(key); it != fonts_.end()) {
        return *it->second;
    }

    const std::string fullPath = (assetRoot_ / std::filesystem::path(relativePath)).string();
    std::unique_ptr<TTF_Font, FontDeleter> font(TTF_OpenFont(fullPath.c_str(), pointSize));
    if (!font) {
        throw std::runtime_error("Failed to load font '" + fullPath + "': " + SDL_GetError());
    }
    TTF_Font& ref = *font;
    fonts_.emplace(key, std::move(font));
    return ref;
}

}  // namespace wf::infra
