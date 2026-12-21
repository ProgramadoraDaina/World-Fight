#include "infra/FontCache.h"

#include <stdexcept>

using namespace std;

namespace wf::infra {

TTF_Font& FontCache::get(const string& relativePath, float pointSize) {
    const string key = relativePath + '#' + to_string(pointSize);
    if (const auto it = fonts_.find(key); it != fonts_.end()) {
        return *it->second;
    }

    const string fullPath = (assetRoot_ / filesystem::path(relativePath)).string();
    unique_ptr<TTF_Font, FontDeleter> font(TTF_OpenFont(fullPath.c_str(), pointSize));
    if (!font) {
        throw runtime_error("Failed to load font '" + fullPath + "': " + SDL_GetError());
    }
    TTF_Font& ref = *font;
    fonts_.emplace(key, move(font));
    return ref;
}

}  // namespace wf::infra
