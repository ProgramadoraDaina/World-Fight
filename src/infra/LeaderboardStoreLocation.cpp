#include "infra/LeaderboardStore.h"

#include "infra/AssetRoot.h"

#include <SDL3/SDL.h>

#include <cstdlib>

using namespace std;

namespace wf::infra {

LeaderboardStore LeaderboardStore::forGame(const filesystem::path& assetRoot) {
    filesystem::path saves;
    if (const char* override = getenv("WF_SAVE_ROOT"); override != nullptr && *override != '\0') {
        saves = pathFromUtf8(override);
    } else {
        const char* base = SDL_GetBasePath();  // propiedad de SDL, no liberar
        saves = (base != nullptr ? pathFromUtf8(base) : filesystem::path{}) / "saves";
    }
    return LeaderboardStore(saves / "leaderboard.dat", assetRoot / "data" / "legacy_leaderboard.dat");
}

}  // namespace wf::infra
