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

// Loads fonts once per (path, point size) and keeps them alive. Returned references stay
// valid until the cache is destroyed. TTF_Init must have run (SdlContext does it), and the
// cache must be destroyed before the SdlContext.
class FontCache {
public:
    explicit FontCache(std::filesystem::path assetRoot) : assetRoot_(std::move(assetRoot)) {}

    // relativePath is relative to the asset root. Throws std::runtime_error on failure.
    TTF_Font& get(const std::string& relativePath, float pointSize);

private:
    std::filesystem::path assetRoot_;
    std::unordered_map<std::string, std::unique_ptr<TTF_Font, FontDeleter>> fonts_;
};

}  // namespace wf::infra
