#pragma once

#include <filesystem>

namespace wf::infra {

// Directory holding the game assets: $WF_ASSET_ROOT if set (development override),
// otherwise <executable dir>/assets. Throws std::runtime_error if it does not exist.
// Requires SDL to be usable for SDL_GetBasePath (no SDL_Init needed).
std::filesystem::path resolveAssetRoot();

}  // namespace wf::infra
