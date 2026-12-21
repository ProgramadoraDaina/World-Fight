#include "infra/Screenshot.h"

#include <memory>
#include <stdexcept>

using namespace std;

namespace wf::infra {

void saveScreenshot(SDL_Renderer& renderer, const string& path) {
    struct Deleter {
        void operator()(SDL_Surface* s) const noexcept { SDL_DestroySurface(s); }
    };
    const unique_ptr<SDL_Surface, Deleter> surface(SDL_RenderReadPixels(&renderer, nullptr));
    if (!surface) {
        throw runtime_error(string("SDL_RenderReadPixels failed: ") + SDL_GetError());
    }
    if (!SDL_SaveBMP(surface.get(), path.c_str())) {
        throw runtime_error("Failed to save screenshot '" + path + "': " + SDL_GetError());
    }
}

}  // namespace wf::infra
